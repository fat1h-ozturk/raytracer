// Sahne. Kitap: Bölüm 2 (küreler), Bölüm 3 (ışıklar, parlaklık), Bölüm 4 (yansıma).
#pragma once

#include <vector>

#include "vec3.h"

struct Sphere {
    Vec3 center;            // C
    double radius;          // r
    Color color;
    double specular = -1;   // s: parlaklık üssü, −1 = mat yüzey (Bölüm 3)
    double reflective = 0;  // r: 0 = hiç yansıtmaz, 1 = ayna (Bölüm 4)
};

// Bölüm 3, "Light Sources"
enum class LightType { Ambient, Point, Directional };

struct Light {
    LightType type;
    double intensity;
    Vec3 v;  // nokta ışıkta konum, yönlü ışıkta yön; ortam ışığında kullanılmaz
};

struct Scene {
    double viewport_width = 1.0;   // Vw
    double viewport_height = 1.0;  // Vh
    double d = 1.0;                // kamera ile viewport arasındaki uzaklık
    Vec3 camera{0, 0, 0};          // O: kameranın konumu
    std::vector<Sphere> spheres;
    std::vector<Light> lights;
    Color background{1.0, 1.0, 1.0};  // BACKGROUND_COLOR (beyaz)
};

// Kitaptaki örnek sahne. Küreler ve ışıklar Bölüm 3'teki gibi, yansıma değerleri Bölüm 4'ten.
// Sarı zemin, kitaptaki gibi dev bir küredir.
inline Scene book_scene() {
    Scene s;
    s.spheres = {
        {{0, -1, 3}, 1, {1, 0, 0}, 500, 0.2},         // kırmızı, parlak
        {{2, 0, 4}, 1, {0, 0, 1}, 500, 0.3},          // mavi, parlak
        {{-2, 0, 4}, 1, {0, 1, 0}, 10, 0.4},          // yeşil, az parlak
        {{0, -5001, 0}, 5000, {1, 1, 0}, 1000, 0.5},  // sarı zemin, çok parlak
    };
    s.lights = {
        {LightType::Ambient, 0.2, {}},
        {LightType::Point, 0.6, {2, 1, 0}},
        {LightType::Directional, 0.2, {1, 4, 4}},
    };
    return s;
}
