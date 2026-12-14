/*
 * test_target.cpp
 *
 * Tiny stand-in for the game, used to test score_trainer without playing.
 * Keeps a heap int (like gCanvas::score): 1337 for 3 s, then 4242,
 * then prints the final value after 5 more seconds.
 * If the trainer works, the final value is whatever the trainer wrote.
 */

#include <windows.h>
#include <cstdio>

int main() {
	volatile int* score = new int(1337);

	std::printf("[target] score = %d\n", *score);
	std::fflush(stdout);
	Sleep(3000);

	*score = 4242;
	std::printf("[target] score = %d\n", *score);
	std::fflush(stdout);
	Sleep(5000);

	std::printf("[target] final score = %d\n", *score);
	return 0;
}
