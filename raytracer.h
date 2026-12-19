// Sahibi: Fatih Öztürk: Render çekirdeği (Kitap Bölüm 2–4 + ML ilk geçiş)
#pragma once

#include <cmath>
#include <limits>
#include <vector>

constexpr double kInf = std::numeric_limits<double>::infinity();
constexpr double kEps = 0.001;
constexpr int kMaxDepth = 3;

struct Vec3 {
    double x = 0, y = 0, z = 0;
};
using Color = Vec3;

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(Vec3 v) { return {-v.x, -v.y, -v.z}; }
inline Vec3 operator*(double k, Vec3 v) { return {k * v.x, k * v.y, k * v.z}; }
inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double length(Vec3 v) { return std::sqrt(dot(v, v)); }

struct Sphere {
    Vec3 center;
    double radius;
    Color color;
    double specular;
    double reflective;
};

enum class LightType { Ambient, Point, Directional };

struct Light {
    LightType type;
    double intensity;
    Vec3 v;
};

struct Scene {
    Vec3 camera{0.0, 0.2, -1.5};
    double vw = 1.0, vh = 1.0, d = 1.0;
    Color background{0.0, 0.0, 0.0};
    std::vector<Sphere> spheres;
    std::vector<Light> lights;
};

struct Hit {
    const Sphere* sphere = nullptr;
    double t = kInf;
};

struct FirstHit {
    Color color;
    double depth;
    Vec3 normal;
    int object_id;
};

void intersect_ray_sphere(Vec3 O, Vec3 D, const Sphere& s, double& t1, double& t2);
Hit closest_intersection(const Scene& sc, Vec3 O, Vec3 D, double t_min, double t_max);
Vec3 reflect_ray(Vec3 R, Vec3 N);
double compute_lighting(const Scene& sc, Vec3 P, Vec3 N, Vec3 V, double spec);
Color trace_ray(const Scene& sc, Vec3 O, Vec3 D, double t_min, double t_max, int depth);
FirstHit first_hit(const Scene& sc, Vec3 O, Vec3 D);
