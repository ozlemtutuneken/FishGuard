/*
 * gCanvas.cpp
 *
 * Cat & Fish
 *
 * Author: Ozlem Tutuneken
 * 2026
 *
 * Built using GlistEngine.
 */

#include "gCanvas.h"
#include <cmath>
#include <random>
#include <string>


gCanvas::gCanvas(gApp* root) : gBaseCanvas(root) {
	this->root = root;
}


gCanvas::~gCanvas() {
}

void gCanvas::setup() {
	logo.loadImage("glistengine_logo.png");
	background.loadImage("oyun/background/background.png");
	character.loadImage("oyun/character/cat/cat/cat1.png");
	character.setFiltering(gTexture::TEXTUREMINMAGFILTER_NEAREST, gTexture::TEXTUREMINMAGFILTER_NEAREST);
	scorefont.loadFont("PressStart2P-Regular.ttf", 20);
	titlefont.loadFont("PressStart2P-Regular.ttf", 52);
	fishcatchsound.loadSound("fish_catch.wav");
	fishcatchsound.setVolume(0.6f);
	jumpsound.loadSound("jump.wav");
	jumpsound.setVolume(0.5f);
	winsound.loadSound("win.wav");
	winsound.setVolume(0.9f);
	bombimage.loadImage("oyun/hazards/bomb.png");
	fishboneimage.loadImage("oyun/hazards/fishbone.png");
	bombimage.setFiltering(gTexture::TEXTUREMINMAGFILTER_NEAREST, gTexture::TEXTUREMINMAGFILTER_NEAREST);
	fishboneimage.setFiltering(gTexture::TEXTUREMINMAGFILTER_NEAREST, gTexture::TEXTUREMINMAGFILTER_NEAREST);
	bombhitsound.loadSound("bomb_hit.wav");
	bombhitsound.setVolume(0.9f);
	fishbonehitsound.loadSound("fishbone_hit.wav");
	fishbonehitsound.setVolume(0.9f);

	gLogi("HazardImage") << "Bomb: " << bombimage.getWidth()  << " x " << bombimage.getHeight() << " | Fishbone: " << fishboneimage.getWidth() << " x " << fishboneimage.getHeight();

	for(int i = 0; i < catrunlimit; i++) {
		catrunimages[i].loadImage("oyun/character/cat/catrun/run" + gToStr(i + 1) + ".png");
		catrunimages[i].setFiltering(gTexture::TEXTUREMINMAGFILTER_NEAREST, gTexture::TEXTUREMINMAGFILTER_NEAREST);
	}

	for(int i = 0; i < fishlimit; i++) {
		int eo = gRandom(5);
		fish[i].loadImage("oyun/character/fish/fishs/fish_0" + gToStr(eo) + ".png");
		fish[i].setFiltering(gTexture::TEXTUREMINMAGFILTER_NEAREST, gTexture::TEXTUREMINMAGFILTER_NEAREST);
	}

	camx = 0.0f;
	camy = 0.0f;

	camw = getWidth();
	camh = getHeight();

	backgroundw = background.getWidth();
	backgroundh = background.getHeight();

	cw = character.getWidth();
	ch = character.getHeight();

	fw = fish[0].getWidth();
	fh = fish[0].getHeight();

	cx = 200;
	cy = 585;

	csize = 150;

	cdx = 0.0f;
	cdy = 0.0f;

	cangle = 180.0f;
	cspeed = 6.0f;

	crightlimit = 1064;
	cleftlimit = 76;

	cbottomlimit = cy;

	keystate = KEY_NONE;

	isflying = false;

	jumpstrength = -30.0f;
	gravity = 1.0f;

	catanim = 0.0f;

	catrunframe = 0;
	catruncounter = 0;

	catflip = false;

	fx = 200;
	fy = 640;

	fsize = 48;

	fdx = 0.0f;
	fdy = 0.0f;

	fishanim = 0.0f;
	hazardanim = 0.0f;

	fishes.clear();

	for(int i = 0; i < fishlimit; i++) {
		gFish e;
		fishes.push_back(e);
	}

	hazards.clear();

	for(int i = 0; i < hazardlimit; i++) {
		gHazard hazard;
		hazards.push_back(hazard);
	}

	gamestate = GAME_MENU;

	resetGame();

	debugmode = false;

	debugfps = 0.0f;

	debugframecounter = 0;

	debuglasttime = std::chrono::steady_clock::now();
}

void gCanvas::resetGame() {
	// New random seed for every round. Later the server will receive this seed
	// together with the player's inputs and replay the round to verify it.
	std::random_device rd;
	roundseed = (static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd());
	rng.setSeed(roundseed);

	score = 0;

	paused = false;

	cx = 200;
	cy = 585;

	cdx = 0.0f;
	cdy = 0.0f;

	catflip = false;

	catanim = 0.0f;
	fishanim = 0.0f;
	hazardanim = 0.0f;

	catrunframe = 0;
	catruncounter = 0;

	isflying = false;

	keystate = KEY_NONE;

	for(int i = 0; i < fishlimit; i++) {
		int ex = rng.nextInt(crightlimit);
		int cf = rng.nextInt(counterlimit);

		fishes[i].setFx(ex);
		fishes[i].setFy(fy);

		fishes[i].setFcounter(cf);

		fishes[i].setFdx(0.0f);
		fishes[i].setFdy(0.0f);

		fishes[i].setCaught(false);

		fishes[i].setSize(38 + rng.nextInt(20));

		fishes[i].setPhase(i * 0.7f);
		fishes[i].setFlip(rng.nextInt(2) == 0);
		fishes[i].setImageIndex(rng.nextInt(5));
	}

	resetHazards();
}

void gCanvas::resetHazards() {
	for(int i = 0; i < hazardlimit; i++) {
		if(i < bombcount) {
			hazards[i].setType(gHazard::TYPE_BOMB);
			hazards[i].setSize(42.0f + rng.nextInt(10));
		} else {
			hazards[i].setType(gHazard::TYPE_FISHBONE);
			hazards[i].setSize(48.0f + rng.nextInt(10));
		}

		hazards[i].setActive(false);
		hazards[i].setDy(0.0f);
		hazards[i].setRespawnCounter(20 + rng.nextInt(180));
	}
}

void gCanvas::update() {
	updateDebugFps();

	if(paused) {
		return;
	}

	updateCatchEffects();

	if(gamestate != GAME_PLAYING) {
		return;
	}

	updateCharacter();
	isFlying();
	updateFish();
	updateHazards();

	fishanim += 0.06f;
	catanim += 0.08f;

	checkFishCollision();
	checkHazardCollision();

	bool catmoving =(keystate & KEY_A) || (keystate & KEY_D);
	if(catmoving && !isflying) {
		catruncounter++;
		if(catruncounter >= 5) {
			catruncounter = 0;
			catrunframe++;
			if(catrunframe >= catrunlimit) {
				catrunframe = 0;
			}
		}
	} else {
		catrunframe = 0;
		catruncounter = 0;
	}

	bool allfishcaught = true;

	for(int i = 0; i < fishlimit; i++) {
		if(!fishes[i].getCaught()) {
			allfishcaught = false;
			break;
		}
	}

	if(allfishcaught) {
		winsound.stop();
		winsound.play();

		gamestate = GAME_WON;

		keystate = KEY_NONE;

		cdx = 0.0f;
		cdy = 0.0f;
	}
}

void gCanvas::draw() {
	background.drawSub(0, 0, camw, camh, 0, 0, backgroundw,	backgroundh);

	if(gamestate == GAME_MENU) {
		std::string title ="CAT & FISH";
		float titlex = (getWidth() -titlefont.getStringWidth(title)) / 2.0f;
		float titley = 200.0f;

		renderer->setColor(80, 45, 25, 255);

		titlefont.drawText(title, titlex - 4, titley);
		titlefont.drawText(title, titlex + 4, titley);
		titlefont.drawText(title, titlex, titley - 4);
		titlefont.drawText(title, titlex, titley + 4);

		renderer->setColor(255, 155, 45, 255);

		titlefont.drawText(title, titlex, titley);

		std::string starttext = "PRESS ENTER TO START";

		float startx = (getWidth() - scorefont.getStringWidth(starttext)) / 2.0f;
		float starty = 360.0f;

		renderer->setColor(70, 45, 30, 255);
		scorefont.drawText(starttext, startx + 3, starty + 3);

		renderer->setColor(255, 205, 90, 255);
		scorefont.drawText(starttext, startx, starty);

		std::string controltext ="WASD TO MOVE  P TO PAUSE";

		float controlx = (getWidth() - scorefont.getStringWidth(controltext)) / 2.0f;
		float controly = 420.0f;

		renderer->setColor(30, 70, 75, 255);
		scorefont.drawText(controltext, controlx + 3, controly + 3);

		renderer->setColor(110, 235, 210, 255);
		scorefont.drawText(controltext, controlx, controly);

		renderer->setColor(255, 255, 255, 255);
		return;
	}

	float catOffsetY = 0.0f;

	bool catmoving = (keystate & KEY_A) || (keystate & KEY_D);
	if(!isflying && !catmoving) {
		catOffsetY = std::sin(catanim) * 2.0f;
	}

	if(catmoving && !isflying) {
		int runw = catrunimages[catrunframe].getWidth();
		int runh = catrunimages[catrunframe].getHeight();

		int runsize = 85;

		int runx = cx +	(csize - runsize) / 2;
		int runy = cy - runsize - static_cast<int>(catOffsetY);

		catrunimages[catrunframe].drawSub(runx, runy, runsize, runsize, 0, 0, runw, runh, runsize / 2, runsize / 2, 0.0f, catflip);
	} else {
		character.drawSub(cx, cy - csize - static_cast<int>(catOffsetY), csize, csize, 32,  32, cw, ch, csize / 2, csize / 2, 0.0f, catflip);
	}

	for(int i = 0; i < fishlimit; i++) {
		if(fishes[i].getCaught()) {
			continue;
		}

		float phase = fishes[i].getPhase();
		float fishRotate = std::sin(fishanim * 2.0f + phase) * 6.0f;

		float fishX;
		float fishY;
		getFishPosition(i, fishX, fishY);

		int drawsize = static_cast<int>(fishes[i].getSize());
		int drawx = static_cast<int>(fishX);
		int drawy = static_cast<int>(fishY);

		int imgindex = fishes[i].getImageIndex();

		fish[imgindex].drawSub(drawx, drawy, drawsize, drawsize, 0, 0, fw, fh, drawsize / 2, drawsize / 2, fishRotate, fishes[i].getFlip());
	}

	drawCatchEffects();

	drawHazards();

	renderer->setColor(70, 45, 20, 255);
	scorefont.drawText("SCORE: " + gToStr(score), 33, 43);

	renderer->setColor(255, 220, 90, 255);
	scorefont.drawText("SCORE: " + gToStr(score), 30, 40);

	if(gamestate == GAME_WON) {
		std::string wintext ="YOU WIN!";
		float winx = (getWidth() - titlefont.getStringWidth(wintext)) / 2.0f;
		float winy = getHeight() / 2.0f;

		renderer->setColor(70, 45, 20, 255);

		titlefont.drawText(wintext, winx - 4, winy);
		titlefont.drawText(wintext, winx + 4, winy);
		titlefont.drawText(wintext, winx, winy - 4);
		titlefont.drawText(wintext, winx, winy + 4);

		renderer->setColor(255, 180, 45, 255);

		titlefont.drawText(wintext, winx, winy);

		std::string finalscore = "SCORE: " + gToStr(score);

		float finalscorex = (getWidth() - scorefont.getStringWidth(finalscore)) / 2.0f;

		renderer->setColor(255, 235, 140, 255);
		scorefont.drawText(finalscore, finalscorex, winy + 70);

		std::string restarttext = "PRESS R TO PLAY AGAIN";

		float restartx = (getWidth() - scorefont.getStringWidth(restarttext)) / 2.0f;

		renderer->setColor(30, 70, 75, 255);
		scorefont.drawText(restarttext, restartx + 3, winy + 133);

		renderer->setColor(110, 235, 210, 255);
		scorefont.drawText(restarttext, restartx, winy + 130);
	}

	if(paused && gamestate == GAME_PLAYING) {
		std::string pausetext = "PAUSED";
		float pausex = (getWidth() - titlefont.getStringWidth(pausetext)) / 2.0f;
		float pausey = getHeight() / 2.0f;

		renderer->setColor(70, 45, 20, 255);
		titlefont.drawText(pausetext, pausex + 4, pausey + 4);

		renderer->setColor(255, 220, 90, 255);
		titlefont.drawText(pausetext, pausex, pausey);

		std::string resumetext = "PRESS P TO CONTINUE";
		float resumex = (getWidth() - scorefont.getStringWidth(resumetext)) / 2.0f;

		renderer->setColor(110, 235, 210, 255);
		scorefont.drawText(resumetext, resumex, pausey + 70);
	}

	renderer->setColor(255, 255, 255, 255);

	drawDebug();
}

void gCanvas::drawDebug() {
	if(!debugmode) {
		return;
	}

	renderer->setColor(255, 255, 255, 255);
	std::string statestr = "UNKNOWN";

	if(gamestate == GAME_MENU) {
		statestr = "MENU";
	} else if(gamestate == GAME_PLAYING) {
		statestr = "PLAYING";
	} else if(gamestate == GAME_WON) {
		statestr = "WON";
	}

	scorefont.drawText("DEBUG MODE", 20, 90);
	scorefont.drawText("FPS: " + gToStr(static_cast<int>(debugfps)), 20, 120);
	scorefont.drawText("STATE: " + statestr, 20, 150);
	scorefont.drawText("SCORE: " + gToStr(score), 20, 180);
	scorefont.drawText("CAT X: " + gToStr(cx) + " Y: " + gToStr(cy), 20, 210);
	scorefont.drawText("SEED: " + std::to_string(roundseed), 20, 240);

	// These are the exact boxes the collision code uses.
	HitBox cat = getCatHitbox();
	renderer->setColor(255, 50, 50, 255);
	gDrawRectangle(cat.left, cat.top, cat.right - cat.left, cat.bottom - cat.top, false);

	renderer->setColor(50, 255, 100, 255);
	for(int i = 0; i < fishlimit; i++) {
		if(fishes[i].getCaught()) {
			continue;
		}
		HitBox f = getFishHitbox(i);
		gDrawRectangle(f.left, f.top, f.right - f.left, f.bottom - f.top, false);
	}

	renderer->setColor(255, 255, 255, 255);
}

void gCanvas::drawHazards() {
	for(int i = 0; i < hazardlimit; i++) {
		if(!hazards[i].getActive()) {
			continue;
		}

		int x = hazards[i].getX();
		int y = hazards[i].getY();
		int size = static_cast<int>(hazards[i].getSize());

		if(hazards[i].getType() == gHazard::TYPE_BOMB) {
			bombimage.drawSub(x, y, size, size, 0, 0, bombimage.getWidth(), bombimage.getHeight());
		} else {
			fishboneimage.drawSub(x, y, size, size, 0, 0, fishboneimage.getWidth(), fishboneimage.getHeight());
		}
	}
}

void gCanvas::updateCharacter() {
	cdx = 0.0f;
	cdy += 1.0f;

	if(keystate & KEY_A) {
		cdx = std::cos(gDegToRad(cangle)) * cspeed;
		catflip = true;
	} else if(keystate & KEY_D) {
		cdx = -std::cos(gDegToRad(cangle)) * cspeed;
		catflip = false;
	}
	if(keystate & KEY_S) {
		cdy += 5.0f;
	} else if(keystate & KEY_W && !isflying) {
		cdy = -16.0f;

		jumpsound.stop();
		jumpsound.play();
	}

	cx += cdx;
	cy += cdy;

	if(cx < cleftlimit || cx + cw >= crightlimit) {
		cx -= cdx;
		camx += cdx;
		if(camx <= 0) {
			camx = 0;
			cleftlimit = 0;
		}
	}

	if(cy >= cbottomlimit) {
		cy = cbottomlimit;
		cdy = 0.0f;
	}
}

void gCanvas::isFlying() {
	// cy is the cat's feet; on the ground exactly when cy reaches the floor.
	isflying = cy < cbottomlimit;
}

void gCanvas::updateFish() {
	fdx = 0.0f;
	fdy += 1.0f;

	for(int i = 0; i < fishlimit; i++) {
		if(fishes[i].getCaught()) {
			continue;
		}

		if(fishes[i].getFcounter() > counterlimit) {
			fishes[i].setFdy(fishes[i].getFdy() + gravity);
			if(fishes[i].getFy() + fh > cbottomlimit) {
				int randomx = 40 + rng.nextInt(crightlimit - 100);
				fishes[i].setFx(randomx);
				fishes[i].setFy(cbottomlimit);
				fishes[i].setFdy(jumpstrength);
			}
		}
		fishes[i].setFx(fishes[i].getFx() + fishes[i].getFdx());
		fishes[i].setFy(fishes[i].getFy() + fishes[i].getFdy());
		fishes[i].setFcounter(fishes[i].getFcounter() + 1);
	}
}

void gCanvas::updateDebugFps() {
	debugframecounter++;
	auto now = std::chrono::steady_clock::now();
	float elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - debuglasttime).count() / 1000.0f;

	if(elapsed >= 1.0f) {
		debugfps = debugframecounter / elapsed;
		debugframecounter = 0;
		debuglasttime = now;
	}
}

void gCanvas::updateHazards() {
	int caughtFishCount = 0;

	for(int i = 0; i < fishlimit; i++) {
		if(fishes[i].getCaught()) {
			caughtFishCount++;
		}
	}

	int maxActiveHazards = 2;
	if(caughtFishCount >= 2) {
		maxActiveHazards = 4;
	}

	if(caughtFishCount >= 4) {
		maxActiveHazards = 6;
	}

	if(caughtFishCount >= 6) {
		maxActiveHazards = 8;
	}

	if(caughtFishCount >= 8) {
		maxActiveHazards = 10;
	}

	if(caughtFishCount >= 9) {
		maxActiveHazards = hazardlimit;
	}

	int activeHazardCount = 0;
	for(int i = 0; i < hazardlimit; i++) {
		if(hazards[i].getActive()) {
			activeHazardCount++;
		}
	}

	for(int i = 0; i < hazardlimit; i++) {
		if(!hazards[i].getActive()) {
			if(activeHazardCount >= maxActiveHazards) {
				continue;
			}

			int counter = hazards[i].getRespawnCounter();
			counter--;

			hazards[i].setRespawnCounter(counter);

			if(counter <= 0) {
				int size = static_cast<int>(hazards[i].getSize());
				int randomx = 40 + rng.nextInt(crightlimit - size - 80);
				hazards[i].setX(randomx);
				hazards[i].setY(getHeight() + size);
				float launchspeed = -22.0f - static_cast<float>(rng.nextInt(7));
				hazards[i].setDy(launchspeed);
				hazards[i].setActive(true);

				activeHazardCount++;
			}

			continue;
		}

		float dy = hazards[i].getDy();
		dy += 0.65f;

		int newy = static_cast<int>(hazards[i].getY() + dy);
		hazards[i].setDy(dy);
		hazards[i].setY(newy);

		if(dy > 0.0f && hazards[i].getY() > getHeight() + hazards[i].getSize()) {
			hazards[i].setActive(false);
			hazards[i].setDy(0.0f);
			hazards[i].setRespawnCounter(60 + rng.nextInt(140));

			activeHazardCount--;
		}
	}
}

gCanvas::HitBox gCanvas::getCatHitbox() const {
	bool catmoving = (keystate & KEY_A) || (keystate & KEY_D);

	float catX;
	float catY;
	float catW;
	float catH;

	if(catmoving && !isflying) {
		float runsize = 85.0f;
		catX = cx + (csize - runsize) / 2.0f;
		catY = cy - runsize;
		catW = runsize;
		catH = runsize;
	} else {
		catX = cx;
		catY = cy - csize;
		catW = csize;
		catH = csize;
	}

	HitBox box;
	box.left = catX + catW * 0.20f;
	box.right = catX + catW * 0.80f;
	box.top = catY + catH * 0.15f;
	box.bottom = catY + catH * 0.95f;
	return box;
}

// Where fish i is drawn this frame. draw(), drawDebug() and the collision
// check all use this, so what you see is exactly what you can catch.
void gCanvas::getFishPosition(int i, float& x, float& y) const {
	float phase = fishes[i].getPhase();
	float swimY = std::sin(fishanim + phase) * 8.0f;
	float swimX = std::cos(fishanim * 1.2f + phase) * 5.0f;
	x = fishes[i].getFx() + swimX;
	y = fishes[i].getFy() + swimY;
}

gCanvas::HitBox gCanvas::getFishHitbox(int i) const {
	float x;
	float y;
	getFishPosition(i, x, y);
	float size = fishes[i].getSize();

	HitBox box;
	box.left = x + size * 0.10f;
	box.right = x + size * 0.90f;
	box.top = y + size * 0.10f;
	box.bottom = y + size * 0.90f;
	return box;
}

bool gCanvas::intersects(const HitBox& a, const HitBox& b) {
	return a.right > b.left && a.left < b.right && a.bottom > b.top && a.top < b.bottom;
}

void gCanvas::checkFishCollision() {
	HitBox cat = getCatHitbox();

	for(int i = 0; i < fishlimit; i++) {
		if(fishes[i].getCaught()) {
			continue;
		}

		if(intersects(cat, getFishHitbox(i))) {
			float fishX;
			float fishY;
			getFishPosition(i, fishX, fishY);

			float effectX = fishX + fishes[i].getSize() / 2.0f;
			float effectY = fishY + fishes[i].getSize() / 2.0f;

			fishes[i].setCaught(true);
			score += 10;
			spawnCatchEffect(effectX, effectY);

			fishcatchsound.stop();
			fishcatchsound.play();

			gLogi("CatAndFish") << "Fish caught! Score: " << score;
		}
	}
}

void gCanvas::checkHazardCollision() {
	HitBox cat = getCatHitbox();

	for(int i = 0; i < hazardlimit; i++) {
		if(!hazards[i].getActive()) {
			continue;
		}

		float size = hazards[i].getSize();
		float hazardX = hazards[i].getX();
		float hazardY = hazards[i].getY();
		float hazardLeft;
		float hazardRight;
		float hazardTop;
		float hazardBottom;

		if(hazards[i].getType() == gHazard::TYPE_BOMB) {
			hazardLeft = hazardX + size * 0.15f;
			hazardRight = hazardX + size * 0.85f;
			hazardTop = hazardY + size * 0.15f;
			hazardBottom = hazardY + size * 0.90f;
		} else {
			hazardLeft = hazardX + size * 0.05f;
			hazardRight = hazardX + size * 0.95f;
			hazardTop = hazardY + size * 0.30f;
			hazardBottom = hazardY + size * 0.70f;
		}

		bool collision = cat.right > hazardLeft && cat.left < hazardRight && cat.bottom > hazardTop && cat.top < hazardBottom;
		if(collision) {
			if(hazards[i].getType() == gHazard::TYPE_BOMB) {
				score -= 5;
				bombhitsound.play();

				ScorePopup popup;

				popup.x = hazardX + size / 2.0f;
				popup.y = hazardY;

				popup.life = 1.0f;
				popup.value = -5;

				scorepopups.push_back(popup);

				gLogi("CatAndFish") << "BOMB SOUND PLAYED! -5 | Score: " << score;
			}
			else {
				score -= 2;
				fishbonehitsound.play();

				ScorePopup popup;

				popup.x = hazardX + size / 2.0f;
				popup.y = hazardY;

				popup.life = 1.0f;
				popup.value = -2;

				scorepopups.push_back(popup);

				gLogi("CatAndFish") << "FISHBONE SOUND PLAYED! -2 | Score: " << score;
			}

			hazards[i].setActive(false);
			hazards[i].setDy(0.0f);
			hazards[i].setRespawnCounter(100 + rng.nextInt(180));
		}
	}
}

void gCanvas::spawnCatchEffect(float x, float y) {
	for(int i = 0; i < 10; i++) {
		CatchParticle p;
		p.x = x;
		p.y = y;
		p.dx = (gRandom(100) / 100.0f - 0.5f) * 6.0f;
		p.dy = -2.0f - (gRandom(100) / 100.0f) * 4.0f;
		p.life = 1.0f;
		p.size = 3.0f +gRandom(5);
		catchparticles.push_back(p);
	}

	ScorePopup popup;

	popup.x = x;
	popup.y = y;

	popup.life = 1.0f;

	popup.value = 10;

	scorepopups.push_back(popup);
}

void gCanvas::updateCatchEffects() {
	for(int i = catchparticles.size() - 1; i >= 0; i--) {
		catchparticles[i].x += catchparticles[i].dx;
		catchparticles[i].y += catchparticles[i].dy;
		catchparticles[i].dy += 0.18f;
		catchparticles[i].life -= 0.04f;

		if(catchparticles[i].life <= 0.0f) {
			catchparticles.erase(catchparticles.begin() + i);
		}
	}

	for(int i = scorepopups.size() - 1; i >= 0; i--) {
		scorepopups[i].y -= 1.2f;
		scorepopups[i].life -= 0.025f;

		if(scorepopups[i].life <= 0.0f) {
			scorepopups.erase(scorepopups.begin() + i);
		}
	}
}

void gCanvas::drawCatchEffects() {
	for(int i = 0; i < catchparticles.size(); i++) {
		int alpha = static_cast<int>(catchparticles[i].life * 255.0f);

		renderer->setColor(255, 210, 70, alpha);
		gDrawRectangle(catchparticles[i].x, catchparticles[i].y, catchparticles[i].size, catchparticles[i].size, true);
	}

	for(int i = 0; i < scorepopups.size(); i++) {
		int alpha = static_cast<int>(scorepopups[i].life * 255.0f);

		renderer->setColor(255, 235, 90, alpha);
		std::string popuptext;
		if(scorepopups[i].value > 0) {
			popuptext = "+" + gToStr(scorepopups[i].value);
		} else {
			popuptext = gToStr(scorepopups[i].value);
		}

		scorefont.drawText(popuptext, scorepopups[i].x, scorepopups[i].y);
	}

	renderer->setColor(255, 255, 255, 255);
}

void gCanvas::keyPressed(int key) {
	if(key == G_KEY_H) {
		debugmode = !debugmode;
		gLogi("CatAndFish") << "Debug mode: " << debugmode;
		return;
	}

	if(gamestate == GAME_MENU) {
		if(key == G_KEY_ENTER) {
			resetGame();
			gamestate = GAME_PLAYING;
			gLogi("CatAndFish") << "Game started!";
		}
		return;
	}

	if(gamestate == GAME_WON) {
		if(key == G_KEY_R) {
			resetGame();
			gamestate = GAME_PLAYING;
		}
		return;
	}

	if(key == G_KEY_P) {
		paused = !paused;
		keystate = KEY_NONE;
		gLogi("CatAndFish") << (paused ? "Paused" : "Resumed");
		return;
	}

	if(paused) {
		return;
	}

	int pressedkey = KEY_NONE;

	if(key == G_KEY_W) {
		pressedkey = KEY_W;
	} else if(key == G_KEY_A) {
		pressedkey = KEY_A;
	}
	if(key == G_KEY_S) {
		pressedkey = KEY_S;
	} else if(key == G_KEY_D) {
		pressedkey = KEY_D;
	}

	keystate |= pressedkey;
}

void gCanvas::keyReleased(int key) {
	if(gamestate != GAME_PLAYING) {
		return;
	}

	int pressedkey = KEY_NONE;

	if(key == G_KEY_W) {
		pressedkey = KEY_W;
	} else if(key == G_KEY_S) {
		pressedkey = KEY_S;
	}
	if(key == G_KEY_A) {
		pressedkey = KEY_A;
	} else if(key == G_KEY_D) {
		pressedkey = KEY_D;
	}

	keystate &= ~pressedkey;
}

void gCanvas::charPressed(unsigned int codepoint) {

}

void gCanvas::mouseMoved(int x, int y) {

}

void gCanvas::mouseDragged(int x, int y, int button) {

}

void gCanvas::mousePressed(int x, int y, int button) {
	gLogi("gCanvas") << "mousePressed" << ", x:" << x << ", y:" << y << ", b:" << button;

	if(gamestate == GAME_MENU) {
			resetGame();
			gamestate = GAME_PLAYING;
			keystate = KEY_NONE;
			gLogi("CatAndFish") << "Game started with mouse!";
			return;
		}
}

void gCanvas::mouseReleased(int x, int y, int button) {

}

void gCanvas::mouseScrolled(int x, int y) {

}

void gCanvas::mouseEntered() {

}

void gCanvas::mouseExited() {

}

void gCanvas::windowResized(int w, int h) {

}

void gCanvas::showNotify() {

}

void gCanvas::hideNotify() {

}
