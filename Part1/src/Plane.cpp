#include "Plane.h"

Plane::Plane(Vec3 n, float d, opticalT t):
    Object(t), normal(n), d(-1*d) {}

Vec3 Plane::get_point_on_plane()
{
    Vec3 p(0,0,0);

    if(normal.x != 0) p.x = d / normal.x;
    else if(normal.y != 0) p.y = d / normal.y;
    else if(normal.z != 0) p.z = d / normal.z;
    else throw std::invalid_argument("Plane get_point_on_plane failed");

    return p;
}


Vec3 Plane::get_intersection(Ray ray)
{
    Vec3 P0 = ray.get_startP();
    Vec3 V = ray.get_directionV();
    Vec3 Q0 = get_point_on_plane();

    float NV = glm::dot(normal, V);

    if(std::abs(NV) < 1e-6) return  Vec3(std::numeric_limits<float>::infinity());

    float t = glm::dot(normal, (Q0 - P0)) / NV;
    if(t < 0) return glm::vec3(std::numeric_limits<float>::infinity());

    return ray.at(t);
}


bool Plane::is_plane() const { return true; }

Vec3 Plane::get_normal(const Vec3& p) const {
    return glm::normalize(-normal);
}

Plane::~Plane(){}
