// Bölüm 2 testleri. Örnekler, kitabı çalışırken elle çözülen sorulardan alındı.

#include <cmath>
#include <cstdio>

#include "raytracer.h"

namespace {

int failures = 0;

void check(bool cond, const char* what) {
    if (!cond) {
        std::printf("BAŞARISIZ: %s\n", what);
        ++failures;
    }
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

const Vec3 O{0, 0, 0};

void test_two_solutions() {
    // C = (0,0,5), r = 1, D = (0,0,1): a = 1, b = −10, c = 24 → t = 4 ve 6
    const Sphere s{{0, 0, 5}, 1, {1, 1, 1}};
    double t1, t2;
    intersect_ray_sphere(O, {0, 0, 1}, s, t1, t2);
    check(near(t1, 6) && near(t2, 4), "iki çözüm: t = 6 ve t = 4 olmalı");
}

void test_no_solution() {
    // Aynı küre, D = (0,1,0): b = 0, c = 24, diskriminant = −96 → ıskalar
    const Sphere s{{0, 0, 5}, 1, {1, 1, 1}};
    double t1, t2;
    intersect_ray_sphere(O, {0, 1, 0}, s, t1, t2);
    check(t1 == kInfinity && t2 == kInfinity, "yukarı bakan ışın küreyi ıskalamalı");
}

void test_tangent() {
    // Kırmızı küre C = (0,−1,3), D = (0,0,1): a = 1, b = −6, c = 9 → (t − 3)² = 0
    const Sphere s{{0, -1, 3}, 1, {1, 0, 0}};
    double t1, t2;
    intersect_ray_sphere(O, {0, 0, 1}, s, t1, t2);
    check(near(t1, 3) && near(t2, 3), "teğet ışın: tek çözüm t = 3 olmalı");
}

void test_canvas_to_viewport() {
    // Cw = Ch = 600, Vw = Vh = 1, d = 1: piksel (−300, 150) → (−0.5, 0.25, 1)
    const Scene scene = book_scene();
    const Vec3 V = canvas_to_viewport(scene, 600, 600, -300, 150);
    check(near(V.x, -0.5) && near(V.y, 0.25) && near(V.z, 1), "(−300, 150) → (−0.5, 0.25, 1) olmalı");
}

void test_sphere_behind_camera_is_ignored() {
    // Kameranın arkasındaki küre (t < 1) görünmemeli.
    Scene scene;
    scene.spheres = {{{0, 0, -5}, 1, {1, 0, 0}}};
    const Color c = trace_ray(scene, O, {0, 0, 1}, 1, kInfinity);
    check(near(c.x, 1) && near(c.y, 1) && near(c.z, 1), "arkadaki küre yerine arka plan görünmeli");
}

void test_closest_sphere_wins() {
    // Aynı ışın üzerinde iki küre: öndeki (yeşil) görünmeli.
    Scene scene;
    scene.spheres = {
        {{0, 0, 10}, 1, {1, 0, 0}},  // arkada, kırmızı
        {{0, 0, 4}, 1, {0, 1, 0}},   // önde, yeşil
    };
    const Color c = trace_ray(scene, O, {0, 0, 1}, 1, kInfinity);
    check(near(c.y, 1) && near(c.x, 0), "en yakın küre (yeşil) görünmeli");
}

}  // namespace

int main() {
    test_two_solutions();
    test_no_solution();
    test_tangent();
    test_canvas_to_viewport();
    test_sphere_behind_camera_is_ignored();
    test_closest_sphere_wins();

    if (failures == 0) {
        std::printf("Tüm testler geçti.\n");
        return 0;
    }
    std::printf("%d kontrol başarısız.\n", failures);
    return 1;
}
