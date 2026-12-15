/*
 * test_target.cpp
 *
 * Tiny stand-in for the game, used to test score_trainer without playing.
 *
 * Mimics the real object layout: `score` immediately followed by `state`
 * (like gCanvas::score and gCanvas::gamestate). Both live in one heap struct,
 * so `state` sits at `score_address + 4`.
 *
 *   score : starts 1337, +10 three times (1 s apart), like catching fish,
 *           next to a +1 frame-counter decoy that 'hunt' must reject.
 *   state : starts 1 (PLAYING). If it becomes 2 (WON) the target reports it
 *           and exits early -- this is the RT-02 'poke to win' test.
 *
 * Trainer test:
 *   hunt 1337            -> finds score
 *   peek <score> 2       -> shows score and state(=1) side by side
 *   poke <score+4> 2     -> target prints "WON via poke" (RT-02)
 *   set 9999             -> target's final score is 9999 (RT-01)
 */

#include <windows.h>
#include <cstdio>

struct GameState {
	volatile int score;  // RT-01 target
	volatile int state;  // RT-02 target: 1 = PLAYING, 2 = WON
};

int main() {
	GameState* g = new GameState{1337, 1};
	volatile int* decoy = new int(1337);

	std::printf("[target] score = %d, state = %d (1=PLAYING)\n", g->score, g->state);
	std::fflush(stdout);

	for(int step = 0; step < 3; step++) {
		for(int t = 0; t < 20; t++) {  // 20 x 50 ms = 1 s
			Sleep(50);
			*decoy = *decoy + 1;
			if(g->state == 2) {
				std::printf("[target] WON via poke! state = 2\n");
				return 0;
			}
		}
		g->score = g->score + 10;
		std::printf("[target] score = %d\n", g->score);
		std::fflush(stdout);
	}

	Sleep(4000);
	std::printf("[target] final score = %d, state = %d\n", g->score, g->state);
	return 0;
}
