// Kitap: Bölüm 2, "Basic Raytracing".
#pragma once

#include <limits>

#include "scene.h"

const double kInfinity = std::numeric_limits<double>::infinity();

// Liste 2-3: tuval noktası (x, y) → viewport noktası V.
// Kamera orijinde olduğu için ışının yönü D = V − O = V.
Vec3 canvas_to_viewport(const Scene& scene, int canvas_width, int canvas_height, int x, int y);

// Liste 2-5: ışın P = O + tD ile kürenin kesiştiği t değerleri.
// Kesişim yoksa ikisi de sonsuz.
void intersect_ray_sphere(const Vec3& O, const Vec3& D, const Sphere& sphere, double& t1, double& t2);

// Liste 2-4: [t_min, t_max] aralığındaki en yakın kürenin rengi; yoksa arka plan rengi.
Color trace_ray(const Scene& scene, const Vec3& O, const Vec3& D, double t_min, double t_max);
