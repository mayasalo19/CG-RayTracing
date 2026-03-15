#include "Object.h"


void Object::set_rgb(float r, float g, float b, float n) {
    K_da = Vec3(r, g, b);
    n_shiny = n;
    is_set = true;
}

bool Object::is_rgb_set() const {
    return is_set;
}

Vec3 Object::get_rgb() const {
    return K_da;
}


bool Object::is_normal() const {
    return type == NORMAL;
}

bool Object::is_reflective() const {
    return type == REFLECTIVE;
}

bool Object::is_transparent() const {
    return type == TRANSPARENT;
}


