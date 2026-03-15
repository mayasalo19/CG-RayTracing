#pragma once
#include <glm/glm.hpp>

class Ray {
private:
    glm::vec3 startP;
    glm::vec3 directionV;

public:
    Ray(const glm::vec3& s, const glm::vec3& d);

    glm::vec3 at(float t) const;
    const glm::vec3& get_startP() const { return startP;}
    const glm::vec3& get_directionV() const { return directionV; }

    ~Ray();
};
