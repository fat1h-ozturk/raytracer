// Sahne. Kitap: Bölüm 2, "The Sphere Equation" ve Şekil 2-10.
#pragma once

#include <vector>

#include "vec3.h"

struct Sphere {
    Vec3 center;    // C
    double radius;  // r
    Color color;
};

struct Scene {
    double viewport_width = 1.0;   // Vw
    double viewport_height = 1.0;  // Vh
    double d = 1.0;                // kamera ile viewport arasındaki uzaklık
    std::vector<Sphere> spheres;
    Color background{1.0, 1.0, 1.0};  // BACKGROUND_COLOR (beyaz)
};

// Kitaptaki örnek sahne (s. 26).
inline Scene book_scene() {
    Scene s;
    s.spheres = {
        {{0, -1, 3}, 1, {1, 0, 0}},  // kırmızı
        {{2, 0, 4}, 1, {0, 0, 1}},   // mavi
        {{-2, 0, 4}, 1, {0, 1, 0}},  // yeşil
    };
    return s;
}
