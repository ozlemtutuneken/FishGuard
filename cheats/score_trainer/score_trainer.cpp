/*
 * score_trainer.cpp
 *
 * FishGuard - Red Team Tool #1: external memory trainer
 *
 * EDUCATIONAL USE ONLY. Written to attack our own game (Cat & Fish /
 * FishGuard) so that we can later build and measure defenses against it.
 * Do not use it against software you do not own.
 *
 * How it works (the same idea as Cheat Engine's value scan):
 *   1. Find the game process by its exe name and open it with
 *      read/write access to its memory.
 *   2. "scan <v>": walk every committed, private, read-write memory region
 *      (the heap, where `new gCanvas` lives) and remember every 4-byte
 *      aligned int equal to <v>. Usually thousands of hits.
 *   3. Change the value in the game (catch a fish), then "next <v>": keep only
 *      the addresses that now hold the new value. Repeat until 1 is left.
 *   4. "set <v>" writes the new value with WriteProcessMemory.
 *
 * Commands:
 *   scan <int>             first scan
 *   next <int>             filter candidates by new value
 *   hunt <int> [sec]       scan, then watch while you play normally: keeps
 *                          only addresses whose changes look like score
 *                          changes (+10 fish, -5 bomb, -2 fishbone). No need
 *                          to pause the game. Default 120 s.
 *   list                   show candidates (max 20)
 *   set <int>              write value to all candidates (if <= 10)
 *   setoff <off> <int>     write <int> at (candidate + <off> bytes). After the
 *                          score is found, 'setoff 4 2' sets gamestate=WON (RT-02):
 *                          gamestate sits 4 bytes after score in memory.
 *   freeze <int> <sec>     keep writing value for <sec> seconds
 *   speed <mult>           SPEED HACK. The game is frame-capped and its physics
 *                          are per-frame, so game speed == FPS. The engine's
 *                          per-frame budget is an int64 of ~16393442 ns
 *                          (1e9/61). Dividing it by <mult> raises the FPS cap
 *                          and speeds the whole game up. 'speed 1' restores.
 *   godmode [off]          GOD MODE (code patch). Finds the two hazard-penalty
 *                          instructions in the code (add eax,-5 / add eax,-2
 *                          inside a load-score / store-score pair) and NOPs
 *                          them, so bombs and fishbones stop reducing the score.
 *                          'godmode off' restores the original bytes.
 *   peek <hexaddr> [n]     dump n ints starting at address (neighbors!)
 *   poke <hexaddr> <int>   write one int at any address
 *   quit
 */

#include <windows.h>
#include <tlhelp32.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <array>
#include <map>
#include <vector>

static DWORD findProcess(const char* exename) {
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if(snap == INVALID_HANDLE_VALUE) {
		return 0;
	}

	PROCESSENTRY32 pe;
	pe.dwSize = sizeof(pe);
	DWORD pid = 0;

	if(Process32First(snap, &pe)) {
		do {
			if(_stricmp(pe.szExeFile, exename) == 0) {
				pid = pe.th32ProcessID;
				break;
			}
		} while(Process32Next(snap, &pe));
	}

	CloseHandle(snap);
	return pid;
}

static bool isScannable(const MEMORY_BASIC_INFORMATION& mbi) {
	return mbi.State == MEM_COMMIT
		&& mbi.Type == MEM_PRIVATE
		&& (mbi.Protect & 0xFF) == PAGE_READWRITE
		&& !(mbi.Protect & PAGE_GUARD);
}

static bool isExecutable(const MEMORY_BASIC_INFORMATION& mbi) {
	if(mbi.State != MEM_COMMIT) return false;
	DWORD p = mbi.Protect & 0xFF;
	return p == PAGE_EXECUTE || p == PAGE_EXECUTE_READ
	    || p == PAGE_EXECUTE_READWRITE || p == PAGE_EXECUTE_WRITECOPY;
}

// Write bytes into a (possibly read-only, executable) code page: temporarily
// make it writable, write, restore protection, flush the instruction cache.
static bool patchBytes(HANDLE proc, uintptr_t addr, const uint8_t* data, size_t len) {
	DWORD oldProt = 0;
	if(!VirtualProtectEx(proc, reinterpret_cast<LPVOID>(addr), len, PAGE_EXECUTE_READWRITE, &oldProt)) {
		return false;
	}
	SIZE_T written = 0;
	bool ok = WriteProcessMemory(proc, reinterpret_cast<LPVOID>(addr), data, len, &written) && written == len;
	DWORD tmp = 0;
	VirtualProtectEx(proc, reinterpret_cast<LPVOID>(addr), len, oldProt, &tmp);
	FlushInstructionCache(proc, reinterpret_cast<LPCVOID>(addr), len);
	return ok;
}

// Scan executable code regions for the 3-byte instruction `add eax, imm8`
// (opcode 83 C0 imm8) that is wrapped by  mov eax,[rcx+disp32] (8B 81 ..)
// and  mov [rcx+disp32],eax (89 81 ..). That is exactly `score -= imm`.
static std::vector<uintptr_t> findScorePenalty(HANDLE proc, uint8_t imm8) {
	std::vector<uintptr_t> hits;
	SYSTEM_INFO si; GetSystemInfo(&si);
	uintptr_t addr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
	uintptr_t end = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
	MEMORY_BASIC_INFORMATION mbi;
	std::vector<uint8_t> buf;
	while(addr < end && VirtualQueryEx(proc, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == sizeof(mbi)) {
		if(isExecutable(mbi)) {
			buf.resize(mbi.RegionSize);
			SIZE_T got = 0;
			if(ReadProcessMemory(proc, mbi.BaseAddress, buf.data(), mbi.RegionSize, &got)) {
				uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
				for(size_t i = 6; i + 9 <= got; i++) {
					if(buf[i] == 0x83 && buf[i+1] == 0xC0 && buf[i+2] == imm8
					   && buf[i-6] == 0x8B && buf[i-5] == 0x81      // mov eax,[rcx+disp32]
					   && buf[i+3] == 0x89 && buf[i+4] == 0x81) {   // mov [rcx+disp32],eax
						hits.push_back(base + i);
					}
				}
			}
		}
		addr = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
	}
	return hits;
}

static const int64_t ENGINE_FRAME_BUDGET_NS = 1000000000LL / 61;  // default targettimestep

static bool readI64(HANDLE proc, uintptr_t addr, int64_t& out) {
	SIZE_T got = 0;
	return ReadProcessMemory(proc, reinterpret_cast<LPCVOID>(addr), &out, sizeof(out), &got) && got == sizeof(out);
}

static bool writeI64(HANDLE proc, uintptr_t addr, int64_t value) {
	SIZE_T w = 0;
	return WriteProcessMemory(proc, reinterpret_cast<LPVOID>(addr), &value, sizeof(value), &w) && w == sizeof(value);
}

static std::vector<uintptr_t> scanInt64(HANDLE proc, int64_t value) {
	std::vector<uintptr_t> hits;
	SYSTEM_INFO si;
	GetSystemInfo(&si);
	uintptr_t addr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
	uintptr_t end = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
	MEMORY_BASIC_INFORMATION mbi;
	std::vector<uint8_t> buffer;
	while(addr < end && VirtualQueryEx(proc, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == sizeof(mbi)) {
		if(isScannable(mbi)) {
			buffer.resize(mbi.RegionSize);
			SIZE_T got = 0;
			if(ReadProcessMemory(proc, mbi.BaseAddress, buffer.data(), mbi.RegionSize, &got)) {
				uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
				for(size_t i = 0; i + sizeof(int64_t) <= got; i += sizeof(int64_t)) {
					int64_t v;
					std::memcpy(&v, &buffer[i], sizeof(v));
					if(v == value) {
						hits.push_back(base + i);
					}
				}
			}
		}
		addr = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
	}
	return hits;
}

static std::vector<uintptr_t> firstScan(HANDLE proc, int32_t value) {
	std::vector<uintptr_t> hits;

	SYSTEM_INFO si;
	GetSystemInfo(&si);
	uintptr_t addr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
	uintptr_t end = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);

	MEMORY_BASIC_INFORMATION mbi;
	std::vector<uint8_t> buffer;
	size_t regions = 0;
	size_t bytes = 0;

	while(addr < end && VirtualQueryEx(proc, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == sizeof(mbi)) {
		if(isScannable(mbi)) {
			buffer.resize(mbi.RegionSize);
			SIZE_T got = 0;
			if(ReadProcessMemory(proc, mbi.BaseAddress, buffer.data(), mbi.RegionSize, &got)) {
				uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
				for(size_t i = 0; i + sizeof(int32_t) <= got; i += sizeof(int32_t)) {
					int32_t v;
					std::memcpy(&v, &buffer[i], sizeof(v));
					if(v == value) {
						hits.push_back(base + i);
					}
				}
				regions++;
				bytes += got;
			}
		}
		addr = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
	}

	std::printf("Scanned %zu regions (%.1f MB).\n", regions, bytes / (1024.0 * 1024.0));
	return hits;
}

static bool readInt(HANDLE proc, uintptr_t addr, int32_t& out) {
	SIZE_T got = 0;
	return ReadProcessMemory(proc, reinterpret_cast<LPCVOID>(addr), &out, sizeof(out), &got) && got == sizeof(out);
}

static bool writeInt(HANDLE proc, uintptr_t addr, int32_t value) {
	SIZE_T written = 0;
	return WriteProcessMemory(proc, reinterpret_cast<LPVOID>(addr), &value, sizeof(value), &written) && written == sizeof(value);
}

static bool processExited(HANDLE proc) {
	return WaitForSingleObject(proc, 0) == WAIT_OBJECT_0;
}

// Score deltas the game can produce in one poll: fish +10, bomb -5,
// fishbone -2, and combinations of two events landing in the same poll.
static bool isScoreDelta(int32_t d) {
	static const int32_t allowed[] = {10, -5, -2, 20, 8, 5, -7, -10, -4, 3};
	for(int32_t a : allowed) {
		if(d == a) {
			return true;
		}
	}
	return false;
}

static void printCandidates(HANDLE proc, const std::vector<uintptr_t>& cands) {
	std::printf("%zu candidate(s).\n", cands.size());
	size_t shown = cands.size() < 20 ? cands.size() : 20;
	for(size_t i = 0; i < shown; i++) {
		int32_t v = 0;
		readInt(proc, cands[i], v);
		std::printf("  [%zu] 0x%016llx = %d\n", i, static_cast<unsigned long long>(cands[i]), v);
	}
	if(cands.size() > shown) {
		std::printf("  ... change the value in game and use 'next <value>'\n");
	}
}

int main(int argc, char** argv) {
	const char* exename = (argc > 1) ? argv[1] : "GlistApp.exe";

	std::printf("FishGuard score trainer (educational, own game only)\n");
	std::printf("Target process: %s\n", exename);

	DWORD pid = findProcess(exename);
	if(pid == 0) {
		std::printf("Process not found. Start the game first.\n");
		return 1;
	}

	HANDLE proc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION | SYNCHRONIZE, FALSE, pid);
	if(!proc) {
		std::printf("OpenProcess failed (error %lu).\n", GetLastError());
		return 1;
	}
	std::printf("Attached to PID %lu. Type 'hunt <score on screen>' to begin.\n", pid);

	std::vector<uintptr_t> cands;
	std::vector<uintptr_t> speedcands;  // engine frame-budget addresses (speed hack)
	std::map<uintptr_t, std::array<uint8_t,3>> godmodeSites;  // addr -> original bytes
	std::string line;

	while(true) {
		std::printf("> ");
		std::fflush(stdout);
		if(!std::getline(std::cin, line)) {
			break;
		}

		// Some shells prepend a UTF-8 BOM when piping input; drop it.
		if(line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
			line.erase(0, 3);
		}

		std::istringstream in(line);
		std::string cmd;
		in >> cmd;

		if(cmd == "quit" || cmd == "exit") {
			break;
		}

		if(processExited(proc)) {
			std::printf("The game has closed. Restart the game, then restart the trainer.\n");
			break;
		}

		if(cmd == "scan") {
			int32_t v;
			if(!(in >> v)) { std::printf("usage: scan <int>\n"); continue; }
			cands = firstScan(proc, v);
			printCandidates(proc, cands);
		} else if(cmd == "next") {
			int32_t v;
			if(!(in >> v)) { std::printf("usage: next <int>\n"); continue; }
			std::vector<uintptr_t> kept;
			for(uintptr_t a : cands) {
				int32_t cur;
				if(readInt(proc, a, cur) && cur == v) {
					kept.push_back(a);
				}
			}
			if(kept.empty()) {
				std::printf("No address holds %d right now - keeping the previous %zu candidates.\n"
				            "Check the score on screen and try 'next' again.\n", v, cands.size());
				continue;
			}
			cands.swap(kept);
			printCandidates(proc, cands);
		} else if(cmd == "hunt") {
			int32_t v;
			int seconds = 120;
			if(!(in >> v)) { std::printf("usage: hunt <current score> [seconds]\n"); continue; }
			in >> seconds;

			std::vector<uintptr_t> start = firstScan(proc, v);
			struct Track {
				uintptr_t addr;
				int32_t last;
				int changes;
			};
			std::vector<Track> tracks;
			for(uintptr_t a : start) {
				tracks.push_back({a, v, 0});
			}
			std::printf("%zu candidate(s). Now just PLAY: catch 2-3 fish. Bomb hits are fine.\n", tracks.size());
			std::printf("Watching for up to %d s...\n", seconds);

			auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
			size_t lastTotal = 0;
			int lastProven = -1;
			bool found = false;

			while(std::chrono::steady_clock::now() < until && !tracks.empty()) {
				if(processExited(proc)) {
					std::printf("The game has closed.\n");
					break;
				}

				std::vector<Track> kept;
				kept.reserve(tracks.size());
				for(Track t : tracks) {
					int32_t cur;
					if(!readInt(proc, t.addr, cur)) {
						continue;
					}
					if(cur != t.last) {
						if(!isScoreDelta(cur - t.last)) {
							continue;  // changed, but not like a score does
						}
						t.last = cur;
						t.changes++;
					}
					kept.push_back(t);
				}
				tracks.swap(kept);

				int proven = 0;
				const Track* best = nullptr;
				for(const Track& t : tracks) {
					if(t.changes >= 2) {
						proven++;
						best = &t;
					}
				}

				if(tracks.size() != lastTotal || proven != lastProven) {
					std::printf("  candidates: %zu | changed like a score 2+ times: %d\n", tracks.size(), proven);
					lastTotal = tracks.size();
					lastProven = proven;
				}

				if(proven == 1) {
					cands.assign(1, best->addr);
					std::printf("FOUND the score at 0x%016llx (current value %d).\n",
					            static_cast<unsigned long long>(best->addr), best->last);
					std::printf("Now type:  set 9999\n");
					found = true;
					break;
				}

				std::this_thread::sleep_for(std::chrono::milliseconds(15));
			}

			if(!found) {
				std::printf("Not found yet. Run 'hunt <score on screen>' again and catch a few fish.\n");
			}
		} else if(cmd == "list") {
			printCandidates(proc, cands);
		} else if(cmd == "set") {
			int32_t v;
			if(!(in >> v)) { std::printf("usage: set <int>\n"); continue; }
			if(cands.empty() || cands.size() > 10) {
				std::printf("Refusing: %zu candidates. Narrow down with 'next' first.\n", cands.size());
				continue;
			}
			for(uintptr_t a : cands) {
				std::printf("  0x%016llx <- %d : %s\n", static_cast<unsigned long long>(a), v, writeInt(proc, a, v) ? "ok" : "FAILED");
			}
		} else if(cmd == "setoff") {
			int off;
			int32_t v;
			if(!(in >> off >> v)) { std::printf("usage: setoff <byte offset> <int>\n"); continue; }
			if(cands.size() != 1) {
				std::printf("Need exactly 1 candidate (found via hunt/next). Have %zu.\n", cands.size());
				continue;
			}
			uintptr_t a = cands[0] + off;
			int32_t before = 0;
			readInt(proc, a, before);
			std::printf("  0x%016llx (+%d) was %d -> %s\n",
			            static_cast<unsigned long long>(a), off, before,
			            writeInt(proc, a, v) ? "ok" : "FAILED");
		} else if(cmd == "freeze") {
			int32_t v;
			int seconds;
			if(!(in >> v >> seconds) || cands.empty() || cands.size() > 10) {
				std::printf("usage: freeze <int> <seconds>  (needs 1-10 candidates)\n");
				continue;
			}
			std::printf("Freezing at %d for %d s...\n", v, seconds);
			auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
			while(std::chrono::steady_clock::now() < until) {
				for(uintptr_t a : cands) {
					writeInt(proc, a, v);
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
			std::printf("Done.\n");
		} else if(cmd == "godmode") {
			std::string arg;
			in >> arg;
			struct Site { uint8_t imm; const char* name; };
			Site sites[] = { {0xFB, "bomb (-5)"}, {0xFE, "fishbone (-2)"} };
			if(arg == "off") {
				int restored = 0;
				if(godmodeSites.empty()) {
					std::printf("God mode was not active in this session.\n");
				} else {
					for(auto& kv : godmodeSites) {
						if(patchBytes(proc, kv.first, kv.second.data(), 3)) restored++;
					}
					std::printf("Restored %d original instruction(s). Hazards hurt again.\n", restored);
					godmodeSites.clear();
				}
				continue;
			}
			int patched = 0;
			for(const Site& st : sites) {
				std::vector<uintptr_t> found = findScorePenalty(proc, st.imm);
				if(found.empty()) {
					std::printf("  %s: instruction not found (already patched, or different build).\n", st.name);
					continue;
				}
				for(uintptr_t a : found) {
					uint8_t orig[3] = {0,0,0};
					ReadProcessMemory(proc, reinterpret_cast<LPCVOID>(a), orig, 3, nullptr);
					uint8_t nop[3] = {0x90, 0x90, 0x90};
					if(patchBytes(proc, a, nop, 3)) {
						godmodeSites[a] = {orig[0], orig[1], orig[2]};
						patched++;
						std::printf("  %s: NOPed add instruction at 0x%016llx\n", st.name, static_cast<unsigned long long>(a));
					}
				}
			}
			if(patched > 0) {
				std::printf("God mode ON: %d penalty instruction(s) disabled. Bombs/fishbones no longer hurt.\n", patched);
			}
		} else if(cmd == "speed") {
			double mult;
			if(!(in >> mult) || mult <= 0) { std::printf("usage: speed <multiplier>  (e.g. speed 3, speed 1 to restore)\n"); continue; }
			if(speedcands.empty()) {
				speedcands = scanInt64(proc, ENGINE_FRAME_BUDGET_NS);
				std::printf("Found %zu frame-budget value(s) (= %lld ns).\n",
				            speedcands.size(), static_cast<long long>(ENGINE_FRAME_BUDGET_NS));
			}
			if(speedcands.empty()) {
				std::printf("Could not find the engine frame budget. Is this the game, at default 60 FPS?\n");
				continue;
			}
			if(speedcands.size() > 20) {
				std::printf("Too many matches (%zu); refusing to write to avoid corruption.\n", speedcands.size());
				speedcands.clear();
				continue;
			}
			int64_t newbudget = static_cast<int64_t>(ENGINE_FRAME_BUDGET_NS / mult);
			if(newbudget < 1) newbudget = 1;
			int ok = 0;
			for(uintptr_t a : speedcands) {
				if(writeI64(proc, a, newbudget)) ok++;
			}
			std::printf("Set frame budget to %lld ns at %d/%zu address(es). ~%.1fx speed (FPS cap ~%.0f).\n",
			            static_cast<long long>(newbudget), ok, speedcands.size(), mult, 1e9 / newbudget);
		} else if(cmd == "peek") {
			std::string hex;
			int n = 8;
			in >> hex >> n;
			uintptr_t a = static_cast<uintptr_t>(std::stoull(hex, nullptr, 16));
			for(int i = 0; i < n; i++) {
				int32_t v = 0;
				bool ok = readInt(proc, a + i * 4, v);
				std::printf("  0x%016llx (+%2d) = %s%d\n", static_cast<unsigned long long>(a + i * 4), i * 4, ok ? "" : "?? ", v);
			}
		} else if(cmd == "poke") {
			std::string hex;
			int32_t v;
			if(!(in >> hex >> v)) { std::printf("usage: poke <hexaddr> <int>\n"); continue; }
			uintptr_t a = static_cast<uintptr_t>(std::stoull(hex, nullptr, 16));
			std::printf("  %s\n", writeInt(proc, a, v) ? "ok" : "FAILED");
		} else if(!cmd.empty()) {
			std::printf("commands: hunt scan next list set setoff freeze speed godmode peek poke quit\n");
		}
	}

	CloseHandle(proc);
	return 0;
}
