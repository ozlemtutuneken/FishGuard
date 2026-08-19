/*
 * gHazard.cpp
 *
 *  Created on: 18 Ağu 2026
 *      Author: Ozlem Tutuneken
 */


#include "gHazard.h"

gHazard::gHazard() {
	x = 0;
	y = 0;

	type = TYPE_BOMB;

	size = 44.0f;

	active = false;

	dy = 0.0f;

	respawncounter = 0;
}

gHazard::~gHazard() {

}

int gHazard::getX() const {
	return x;
}

void gHazard::setX(int x) {
	this->x = x;
}

int gHazard::getY() const {
	return y;
}

void gHazard::setY(int y) {
	this->y = y;
}

int gHazard::getType() const {
	return type;
}

void gHazard::setType(int type) {
	this->type = type;
}

float gHazard::getSize() const {
	return size;
}

void gHazard::setSize(float size) {
	this->size = size;
}

bool gHazard::getActive() const {
	return active;
}

void gHazard::setActive(bool active) {
	this->active = active;
}

float gHazard::getDy() const {
	return dy;
}

void gHazard::setDy(float dy) {
	this->dy = dy;
}

int gHazard::getRespawnCounter() const {
	return respawncounter;
}

void gHazard::setRespawnCounter(int counter) {
	this->respawncounter = counter;
}
