/*
 * test_target.cpp
 *
 * Tiny stand-in for the game, used to test score_trainer without playing.
 *
 *   score   : heap int, starts at 1337, +10 three times (1 s apart), like
 *             catching fish, then stays still for 4 s.
 *   decoy1  : also starts at 1337 but counts +1 every 50 ms, like a frame
 *             counter. 'hunt' must reject it.
 *   decoy2  : starts at 1337 and never changes. 'hunt' must not pick it.
 *
 * At the end the target prints the final score. If the trainer did
 * 'hunt 1337' + 'set 9999', the final score is 9999.
 */

#include <windows.h>
#include <cstdio>

int main() {
	volatile int* score = new int(1337);
	volatile int* decoy1 = new int(1337);
	volatile int* decoy2 = new int(1337);
	(void)decoy2;

	std::printf("[target] score = %d\n", *score);
	std::fflush(stdout);

	for(int step = 0; step < 3; step++) {
		for(int t = 0; t < 20; t++) {  // 20 x 50 ms = 1 s
			Sleep(50);
			*decoy1 = *decoy1 + 1;
		}
		*score = *score + 10;
		std::printf("[target] score = %d\n", *score);
		std::fflush(stdout);
	}

	Sleep(4000);
	std::printf("[target] final score = %d\n", *score);
	return 0;
}
