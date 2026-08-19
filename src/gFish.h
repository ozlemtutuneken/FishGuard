/*
 * gFish.h
 *
 *  Created on: 3 May 2026
 *      Author: Ozlem Tutuneken
 */

#ifndef SRC_GFISH_H_
#define SRC_GFISH_H_

class gFish {
public:
	gFish();
	virtual ~gFish();

	int getFx() const;
	void setFx(int fx);

	int getFy() const;
	void setFy(int fy);

	int getFcounter() const;
	void setFcounter(int fcounter);

	float getFdx() const;
	void setFdx(float fdx);

	float getFdy() const;
	void setFdy(float fdy);

	bool getCaught() const;
	void setCaught(bool caught);

	float getSize() const;
	void setSize(float size);

	float getPhase() const;
	void setPhase(float phase);

	bool getFlip() const;
	void setFlip(bool flip);

	int getImageIndex() const;
	void setImageIndex(int imageindex);

private:
	int Fx, Fy;
	int fcounter;
	float fdy, fdx;

	bool caught;

	float size;
	float phase;
	bool flip;
	int imageindex;
};

#endif /* SRC_GFISH_H_ */
