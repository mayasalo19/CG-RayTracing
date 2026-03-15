#include "SpotLight.h"

Spotlight::Spotlight(const Vec3& dir) : Light(dir), point(0.0f), angle(-1.0f), pointSet(false) {}

void Spotlight::set_angle(float a) { angle = a; }

float Spotlight::get_angle() const { return angle; }

void Spotlight::set_point(const Vec3& p) { point = p; pointSet = true; }

const Vec3& Spotlight::get_point() const { return point; }

bool Spotlight::isPointSet() const { return pointSet; }

bool Spotlight::is_spotlight() {return true;}
bool Spotlight::is_ambient() {return false;}

