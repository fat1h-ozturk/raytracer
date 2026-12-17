// Kitap: Bölüm 2 "Basic Raytracing", Bölüm 3 "Light", Bölüm 4 "Shadows and Reflections".
#pragma once

#include <limits>

#include "scene.h"

const double kInfinity = std::numeric_limits<double>::infinity();

// Gölge ve yansıma ışınları yüzeyin kendisine çarpmasın diye t = 0 yerine ε'dan başlar (Bölüm 4).
const double kEpsilon = 0.001;

// Liste 2-3: tuval noktası (x, y) → viewport noktası V.
// Kamera orijinde olduğu için ışının yönü D = V − O = V.
Vec3 canvas_to_viewport(const Scene& scene, int canvas_width, int canvas_height, int x, int y);

// Liste 2-5: ışın P = O + tD ile kürenin kesiştiği t değerleri.
// Kesişim yoksa ikisi de sonsuz.
void intersect_ray_sphere(const Vec3& O, const Vec3& D, const Sphere& sphere, double& t1, double& t2);

// Liste 4-1: [t_min, t_max] aralığındaki en yakın küre ve onun t değeri. Küre yoksa sphere = nullptr.
struct Hit {
    const Sphere* sphere;
    double t;
};
Hit closest_intersection(const Scene& scene, const Vec3& O, const Vec3& D, double t_min, double t_max);

// Liste 3-1, 3-2, 4-3: P noktasına gelen toplam ışık şiddeti.
// N: birim normal, V: noktadan kameraya yön, s: parlaklık üssü (−1 = mat).
double compute_lighting(const Scene& scene, const Vec3& P, const Vec3& N, const Vec3& V, double s);

// Bölüm 4, "Mirrors and Reflection": R ışınının N normaline göre yansıması.
Vec3 reflect_ray(const Vec3& R, const Vec3& N);

// Liste 4-4: ışının getirdiği renk. recursion_depth, iç içe yansıma sayısını sınırlar.
Color trace_ray(const Scene& scene, const Vec3& O, const Vec3& D, double t_min, double t_max,
                int recursion_depth);

// ML için ilk geçiş (FORMAT.md, bölüm 2): pikselin merkezinden tek ışının rengi ve ilk çarpma bilgisi.
// Çarpma yoksa depth = −1, normal = (0,0,0), object_id = −1.
struct FirstHit {
    Color color;
    double depth;      // kameradan ilk çarpma noktasına uzaklık: t · |D|
    Vec3 normal;       // ilk çarpmadaki birim normal
    int object_id;     // çarpılan kürenin scene.spheres içindeki sırası
};
FirstHit first_hit(const Scene& scene, const Vec3& O, const Vec3& D, int recursion_depth);
