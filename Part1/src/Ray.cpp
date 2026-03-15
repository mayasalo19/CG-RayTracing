#include "Ray.h"

Ray::Ray(const glm::vec3 &s, const glm::vec3 &d):
    startP(s), directionV(d) {}

glm::vec3 Ray::at(float t) const {
    return startP + t * directionV;
}

Ray::~Ray()
{}
