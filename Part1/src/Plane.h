#include <Object.h>
#include <string>
#include <Ray.h>
#include <Intersection.h>

class Plane : public Object
{
    private:
        Vec3 normal;
        float d;

    public:
        Plane(Vec3 n, float d, opticalT t);

       Vec3 get_point_on_plane();
        Vec3 get_intersection(Ray ray);


    bool is_plane() const override;
    Vec3 get_normal(const Vec3& p) const override;


        ~Plane();

};

