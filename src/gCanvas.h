/*
 * gCanvas.h
 *
 * Cat & Fish
 *
 * Author: Ozlem Tutuneken
 * 2026
 *
 * Built using GlistEngine.
 */

#ifndef GCANVAS_H_
#define GCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "gImage.h"
#include "gFish.h"
#include "gHazard.h"
#include "gFont.h"
#include "gSound.h"
#include "gGameRng.h"

#include <vector>
#include <chrono>
#include <cstdint>

class gCanvas : public gBaseCanvas {

public:

	gCanvas(gApp* root);
	virtual ~gCanvas();

	void setup();
	void update();
	void draw();

	void keyPressed(int key);
	void keyReleased(int key);
	void charPressed(unsigned int codepoint);

	void mouseMoved(int x, int y);
	void mouseDragged(int x, int y, int button);
	void mousePressed(int x, int y, int button);
	void mouseReleased(int x, int y, int button);
	void mouseScrolled(int x, int y);
	void mouseEntered();
	void mouseExited();

	void windowResized(int w, int h);

	void showNotify();
	void hideNotify();

	void updateCharacter();
	void updateCamera();
	void isFlying();

	void updateFish();
	void checkFishCollision();

	void resetGame();

	void resetHazards();
	void drawHazards();
	void checkHazardCollision();

	void updateDebugFps();
	void drawDebug();

	struct HitBox {
		float left;
		float top;
		float right;
		float bottom;
	};

	HitBox getCatHitbox() const;
	HitBox getFishHitbox(int i) const;
	void getFishPosition(int i, float& x, float& y) const;
	static bool intersects(const HitBox& a, const HitBox& b);

	static const int fishlimit = 10;

	void updateHazards();

private:
	gApp* root;

	gImage logo;
	gImage character;
	gImage background;

	gImage fish[fishlimit];

	static const int bombcount = 8;
	static const int fishbonecount = 4;

	static const int hazardlimit = bombcount + fishbonecount;

	gImage bombimage;
	gImage fishboneimage;

	std::vector<gHazard> hazards;

	float hazardanim;

	static const int catrunlimit = 10;

	gImage catrunimages[catrunlimit];

	int catrunframe;
	int catruncounter;

	float catanim;

	bool catflip;

	static const int KEY_NONE = 0;

	static const int KEY_W = 1;
	static const int KEY_A = 2;
	static const int KEY_S = 4;
	static const int KEY_D = 8;

	int keystate;

	float camx;
	float camy;

	int camw;
	int camh;

	int backgroundw;
	int backgroundh;

	int cx;
	int cy;

	int cw;
	int ch;

	int csize;

	float cangle;
	float cspeed;

	float cdx;
	float cdy;

	int crightlimit;
	int cleftlimit;
	int cbottomlimit;

	bool isflying;

	float jumpstrength;
	float gravity;

	int fx;
	int fy;

	int fw;
	int fh;

	int fsize;

	float fdx;
	float fdy;

	float fishanim;

	static const int counterlimit = 100;

	std::vector<gFish> fishes;

	gFont scorefont;
	gFont titlefont;

	gSound fishcatchsound;
	gSound jumpsound;
	gSound winsound;
	gSound bombhitsound;
	gSound fishbonehitsound;

	int score;

	static const int GAME_MENU = 0;
	static const int GAME_PLAYING = 1;
	static const int GAME_WON = 2;

	int gamestate;

	struct CatchParticle {
		float x;
		float y;

		float dx;
		float dy;

		float life;
		float size;
	};

	struct ScorePopup {
		float x;
		float y;

		float life;

		int value;
	};

	std::vector<CatchParticle> catchparticles;
	std::vector<ScorePopup> scorepopups;

	void spawnCatchEffect(float x, float y);
	void updateCatchEffects();
	void drawCatchEffects();

	bool debugmode;

	bool paused;

	float debugfps;

	int debugframecounter;

	std::chrono::steady_clock::time_point debuglasttime;

	// Deterministic gameplay randomness. A round = (roundseed + inputs).
	gGameRng rng;
	uint64_t roundseed;

};


#endif /* GCANVAS_H_ */
