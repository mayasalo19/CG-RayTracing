#include <Sphere.h>

Sphere::Sphere(Vec3 c, float r, opticalT t)
        : Object(t), center(c), radius(r) {
        }


Vec3 Sphere::get_intersection(Ray ray)
{
    Vec3 V = glm::normalize(ray.get_directionV());
    Vec3 P0 = ray.get_startP();
    Vec3 L = center - P0;
    float t_m = glm::dot(V,L);

    float d_sq = glm::dot(L,L) - (t_m*t_m);
    float r_sq = radius*radius;

    if(d_sq>r_sq){
        return glm::vec3(std::numeric_limits<float>::infinity());
    }

    float t_h = glm::sqrt(r_sq-d_sq);
    float t_1 = t_m - t_h;
    float t_2 = t_m + t_h;

    if(t_1 >= 0) {return ray.at(t_1); }
    if( t_2 >= 0) {return ray.at(t_2); }
    return Vec3(std::numeric_limits<float>::infinity());
}



bool Sphere::is_plane() const { return false; }

Vec3 Sphere::get_normal(const Vec3& p) const {
    return glm::normalize(p - center); 
}



Sphere::~Sphere() {}


