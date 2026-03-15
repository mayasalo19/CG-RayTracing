#pragma once
#include <glm/glm.hpp>
using Vec3 = glm::vec3;
#include <limits> 

class Light {
protected:
    glm::vec3 direction;  // normalized
    glm::vec3 intensity;  
    bool intensitySet = false;


public:
    Light(const Vec3& dir) : direction(glm::normalize(dir)) {};

    virtual ~Light() = default;

    void set_intensity(float r, float g, float b)
    {
        intensity = Vec3(r, g, b);
        intensitySet = true;
    }

    bool isIntensitySet()
    {
        return intensitySet;
    }

    virtual bool is_spotlight() = 0;
    virtual bool is_ambient() = 0;

    const Vec3& get_direction() const { return direction; }
    const Vec3& get_intensity() const { return intensity; }

};
  
