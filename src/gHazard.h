/*
 * gHazard.h
 *
 *  Created on: 18 Aðu 2026
 *      Author: Ozlem Tutuneken
 */

#ifndef GHAZARD_H_
#define GHAZARD_H_

class gHazard {
public:

	static const int TYPE_BOMB = 0;
	static const int TYPE_FISHBONE = 1;

	gHazard();
	virtual ~gHazard();

	int getX() const;
	void setX(int x);

	int getY() const;
	void setY(int y);

	int getType() const;
	void setType(int type);

	float getSize() const;
	void setSize(float size);

	bool getActive() const;
	void setActive(bool active);

	float getDy() const;
	void setDy(float dy);

	int getRespawnCounter() const;
	void setRespawnCounter(int counter);

private:

	int x;
	int y;

	int type;

	float size;

	bool active;

	float dy;
	int respawncounter;
};

#endif /* GHAZARD_H_ */
