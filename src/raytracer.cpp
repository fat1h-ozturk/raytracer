#include "raytracer.h"

#include <cmath>

Vec3 canvas_to_viewport(const Scene& scene, int canvas_width, int canvas_height, int x, int y) {
    return {x * scene.viewport_width / canvas_width,    // x · Vw/Cw
            y * scene.viewport_height / canvas_height,  // y · Vh/Ch
            scene.d};
}

void intersect_ray_sphere(const Vec3& O, const Vec3& D, const Sphere& sphere, double& t1, double& t2) {
    const double r = sphere.radius;
    const Vec3 CO = O - sphere.center;  // C'den O'ya

    const double a = dot(D, D);
    const double b = 2 * dot(CO, D);
    const double c = dot(CO, CO) - r * r;

    const double discriminant = b * b - 4 * a * c;
    if (discriminant < 0) {  // ışın küreyi ıskalıyor
        t1 = kInfinity;
        t2 = kInfinity;
        return;
    }

    t1 = (-b + std::sqrt(discriminant)) / (2 * a);
    t2 = (-b - std::sqrt(discriminant)) / (2 * a);
}

Color trace_ray(const Scene& scene, const Vec3& O, const Vec3& D, double t_min, double t_max) {
    double closest_t = kInfinity;
    const Sphere* closest_sphere = nullptr;

    for (const Sphere& sphere : scene.spheres) {
        double t1, t2;
        intersect_ray_sphere(O, D, sphere, t1, t2);
        if (t1 >= t_min && t1 <= t_max && t1 < closest_t) {
            closest_t = t1;
            closest_sphere = &sphere;
        }
        if (t2 >= t_min && t2 <= t_max && t2 < closest_t) {
            closest_t = t2;
            closest_sphere = &sphere;
        }
    }

    if (closest_sphere == nullptr) {
        return scene.background;
    }
    return closest_sphere->color;
}
