/*
 * gGameRng.h
 *
 * Cat & Fish / FishGuard
 *
 * Deterministic, seedable random number generator (xorshift64*).
 *
 * Every gameplay random value (fish positions, hazard spawns, ...) comes
 * from this generator. Given the same seed and the same player inputs,
 * a round plays out exactly the same way. This is what later lets the
 * server re-simulate a submitted round and verify its score.
 */

#ifndef GGAMERNG_H_
#define GGAMERNG_H_

#include <cstdint>

class gGameRng {
public:
	explicit gGameRng(uint64_t seed = 1) {
		setSeed(seed);
	}

	void setSeed(uint64_t seed) {
		// xorshift must never have an all-zero state
		state = (seed != 0) ? seed : 0x9E3779B97F4A7C15ULL;
	}

	uint64_t next() {
		state ^= state >> 12;
		state ^= state << 25;
		state ^= state >> 27;
		return state * 0x2545F4914F6CDD1DULL;
	}

	// Uniform integer in [0, max). Same range as (int)gRandom(max).
	int nextInt(int max) {
		if(max <= 0) {
			return 0;
		}
		return static_cast<int>(next() % static_cast<uint64_t>(max));
	}

private:
	uint64_t state;
};

#endif /* GGAMERNG_H_ */
