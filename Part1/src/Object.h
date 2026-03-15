#pragma once

#include <glm/glm.hpp>
#include <string>
#include <limits>

#include "Ray.h"

using Vec3 = glm::vec3;

enum opticalT {
    NORMAL,
    REFLECTIVE,
    TRANSPARENT
};

class Object {
protected:
    opticalT type;
    Vec3 K_da; 
    float n_shiny;         // rgb (Ka=Kd in your current design)
    bool is_set;

public:
    Object(opticalT t)
        : type(t), K_da(0.0f), n_shiny(0.0f), is_set(false) {}

    virtual ~Object() = default;


    void set_rgb(float r, float g, float b, float n);
    bool is_rgb_set() const;

    Vec3 get_rgb() const;;

    bool is_normal() const;
    bool is_reflective() const;
    bool is_transparent() const;

    virtual bool is_plane() const = 0;
    virtual Vec3 get_normal(const Vec3& p) const = 0;
    virtual Vec3 get_intersection(Ray ray) = 0;

    float get_shininess() const { return n_shiny; }

    

};
