// Sahibi: Fatih Öztürk: Render çekirdeği (Kitap Bölüm 2–4: kesişim, ışık, gölge, yansıma)
#include "raytracer.h"

#include <cmath>

void intersect_ray_sphere(Vec3 O, Vec3 D, const Sphere& s, double& t1, double& t2) {
    Vec3 CO = O - s.center;
    double a = dot(D, D);
    double b = 2.0 * dot(CO, D);
    double c = dot(CO, CO) - s.radius * s.radius;
    double disc = b * b - 4.0 * a * c;
    if (disc < 0) { t1 = t2 = kInf; return; }
    t1 = (-b + std::sqrt(disc)) / (2.0 * a);
    t2 = (-b - std::sqrt(disc)) / (2.0 * a);
}

Hit closest_intersection(const Scene& sc, Vec3 O, Vec3 D, double t_min, double t_max) {
    Hit best;
    for (const Sphere& s : sc.spheres) {
        double t1, t2;
        intersect_ray_sphere(O, D, s, t1, t2);
        if (t1 >= t_min && t1 <= t_max && t1 < best.t) best = {&s, t1};
        if (t2 >= t_min && t2 <= t_max && t2 < best.t) best = {&s, t2};
    }
    return best;
}

Vec3 reflect_ray(Vec3 R, Vec3 N) { return 2.0 * dot(N, R) * N - R; }

double compute_lighting(const Scene& sc, Vec3 P, Vec3 N, Vec3 V, double spec) {
    double intensity = 0.0;
    for (const Light& l : sc.lights) {
        if (l.type == LightType::Ambient) { intensity += l.intensity; continue; }
        Vec3 L = (l.type == LightType::Point) ? (l.v - P) : l.v;
        double t_max = (l.type == LightType::Point) ? 1.0 : kInf;
        if (closest_intersection(sc, P, L, kEps, t_max).sphere != nullptr) continue;

        double n_dot_l = dot(N, L);
        if (n_dot_l > 0) intensity += l.intensity * n_dot_l / (length(N) * length(L));

        if (spec != -1.0) {
            Vec3 R = reflect_ray(L, N);
            double r_dot_v = dot(R, V);
            if (r_dot_v > 0)
                intensity += l.intensity * std::pow(r_dot_v / (length(R) * length(V)), spec);
        }
    }
    return intensity;
}

Color trace_ray(const Scene& sc, Vec3 O, Vec3 D, double t_min, double t_max, int depth) {
    Hit hit = closest_intersection(sc, O, D, t_min, t_max);
    if (!hit.sphere) return sc.background;

    const Sphere& s = *hit.sphere;
    Vec3 P = O + hit.t * D;
    Vec3 N = (1.0 / length(P - s.center)) * (P - s.center);
    Color local = compute_lighting(sc, P, N, -D, s.specular) * s.color;

    if (depth <= 0 || s.reflective <= 0.0) return local;
    Color refl = trace_ray(sc, P, reflect_ray(-D, N), kEps, kInf, depth - 1);
    return (1.0 - s.reflective) * local + s.reflective * refl;
}

FirstHit first_hit(const Scene& sc, Vec3 O, Vec3 D) {
    Color c = trace_ray(sc, O, D, 1.0, kInf, kMaxDepth);
    Hit hit = closest_intersection(sc, O, D, 1.0, kInf);
    if (!hit.sphere) return {c, -1.0, {0, 0, 0}, -1};
    Vec3 N = O + hit.t * D - hit.sphere->center;
    return {c, hit.t * length(D), (1.0 / length(N)) * N,
            static_cast<int>(hit.sphere - sc.spheres.data())};
}
