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

Hit closest_intersection(const Scene& scene, const Vec3& O, const Vec3& D, double t_min, double t_max) {
    Hit hit{nullptr, kInfinity};
    for (const Sphere& sphere : scene.spheres) {
        double t1, t2;
        intersect_ray_sphere(O, D, sphere, t1, t2);
        if (t1 >= t_min && t1 <= t_max && t1 < hit.t) {
            hit = {&sphere, t1};
        }
        if (t2 >= t_min && t2 <= t_max && t2 < hit.t) {
            hit = {&sphere, t2};
        }
    }
    return hit;
}

double compute_lighting(const Scene& scene, const Vec3& P, const Vec3& N, const Vec3& V, double s) {
    double i = 0.0;
    for (const Light& light : scene.lights) {
        if (light.type == LightType::Ambient) {
            i += light.intensity;
            continue;
        }

        Vec3 L;        // P'den ışığa doğru
        double t_max;  // gölge ışını nereye kadar aranır
        if (light.type == LightType::Point) {
            L = light.v - P;
            t_max = 1;  // t = 1 ışığın kendisi; ışığın arkasındaki küreler gölge yapmaz
        } else {
            L = light.v;
            t_max = kInfinity;
        }

        // Gölge: P ile ışık arasında bir küre varsa bu ışık katkı vermez (Liste 4-3)
        if (closest_intersection(scene, P, L, kEpsilon, t_max).sphere != nullptr) {
            continue;
        }

        // Yaygın yansıma (diffuse): ışık yüzeye ne kadar dik gelirse o kadar parlak
        const double n_dot_l = dot(N, L);
        if (n_dot_l > 0) {
            i += light.intensity * n_dot_l / (length(N) * length(L));
        }

        // Parlak yansıma (specular): yansıyan ışık kameraya ne kadar yakınsa o kadar parlak
        if (s != -1) {
            const Vec3 R = reflect_ray(L, N);
            const double r_dot_v = dot(R, V);
            if (r_dot_v > 0) {
                i += light.intensity * std::pow(r_dot_v / (length(R) * length(V)), s);
            }
        }
    }
    return i;
}

Vec3 reflect_ray(const Vec3& R, const Vec3& N) {
    return 2 * dot(N, R) * N - R;  // 2N⟨N, R⟩ − R
}

Color trace_ray(const Scene& scene, const Vec3& O, const Vec3& D, double t_min, double t_max,
                int recursion_depth) {
    const Hit hit = closest_intersection(scene, O, D, t_min, t_max);
    if (hit.sphere == nullptr) {
        return scene.background;
    }

    // Yerel renk: çarpma noktası, kürenin normali ve o noktadaki ışık
    const Sphere& sphere = *hit.sphere;
    const Vec3 P = O + hit.t * D;
    Vec3 N = P - sphere.center;  // kürede normal, merkezden P'ye doğrudur (Bölüm 3)
    N = (1 / length(N)) * N;
    const Color local_color = compute_lighting(scene, P, N, -D, sphere.specular) * sphere.color;

    // Derinlik bittiyse ya da küre yansıtmıyorsa burada biter
    const double r = sphere.reflective;
    if (recursion_depth <= 0 || r <= 0) {
        return local_color;
    }

    // Yansıyan renk: trace_ray kendini bir eksik derinlikle çağırır (özyineleme)
    const Vec3 R = reflect_ray(-D, N);
    const Color reflected_color = trace_ray(scene, P, R, kEpsilon, kInfinity, recursion_depth - 1);
    return (1 - r) * local_color + r * reflected_color;
}

FirstHit first_hit(const Scene& scene, const Vec3& O, const Vec3& D, int recursion_depth) {
    const Color color = trace_ray(scene, O, D, 1, kInfinity, recursion_depth);
    const Hit hit = closest_intersection(scene, O, D, 1, kInfinity);
    if (hit.sphere == nullptr) {
        return {color, -1, Vec3{0, 0, 0}, -1};
    }
    const Vec3 N = O + hit.t * D - hit.sphere->center;
    return {color, hit.t * length(D), (1 / length(N)) * N, static_cast<int>(hit.sphere - scene.spheres.data())};
}
