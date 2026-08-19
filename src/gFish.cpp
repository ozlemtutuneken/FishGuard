/*
 * gFish.cpp
 *
 *  Created on: 3 May 2026
 *      Author: Ozlem Tutuneken
 */

#include "gFish.h"

gFish::gFish() {
	Fx = 0;
	Fy = 0;

	fcounter = 0;

	fdx = 0.0f;
	fdy = 0.0f;

	caught = false;

	size = 48.0f;
	phase = 0.0f;
	flip = false;
	imageindex = 0;
}

gFish::~gFish() {

}

int gFish::getFx() const {
	return Fx;
}

void gFish::setFx(int fx) {
	Fx = fx;
}

int gFish::getFy() const {
	return Fy;
}

void gFish::setFy(int fy) {
	Fy = fy;
}

int gFish::getFcounter() const {
	return fcounter;
}

void gFish::setFcounter(int fcounter) {
	this->fcounter = fcounter;
}

float gFish::getFdx() const {
	return fdx;
}

void gFish::setFdx(float fdx) {
	this->fdx = fdx;
}

float gFish::getFdy() const {
	return fdy;
}

void gFish::setFdy(float fdy) {
	this->fdy = fdy;
}

bool gFish::getCaught() const {
	return caught;
}

void gFish::setCaught(bool caught) {
	this->caught = caught;
}

float gFish::getSize() const {
	return size;
}

void gFish::setSize(float size) {
	this->size = size;
}

float gFish::getPhase() const {
	return phase;
}

void gFish::setPhase(float phase) {
	this->phase = phase;
}

bool gFish::getFlip() const {
	return flip;
}

void gFish::setFlip(bool flip) {
	this->flip = flip;
}

int gFish::getImageIndex() const {
	return imageindex;
}

void gFish::setImageIndex(int imageindex) {
	this->imageindex = imageindex;
}
