// Bölüm 2–4 testleri. Örnekler, kitabı çalışırken elle çözülen sorulardan alındı.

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
    const Color c = trace_ray(scene, O, {0, 0, 1}, 1, kInfinity, 0);
    check(near(c.x, 1) && near(c.y, 1) && near(c.z, 1), "arkadaki küre yerine arka plan görünmeli");
}

void test_closest_sphere_wins() {
    // Aynı ışın üzerinde iki küre: öndeki (yeşil) görünmeli.
    Scene scene;
    scene.spheres = {
        {{0, 0, 10}, 1, {1, 0, 0}},  // arkada, kırmızı
        {{0, 0, 4}, 1, {0, 1, 0}},   // önde, yeşil
    };
    scene.lights = {{LightType::Ambient, 1.0, {}}};  // ışık 1 iken renk kürenin kendi rengi
    const Color c = trace_ray(scene, O, {0, 0, 1}, 1, kInfinity, 0);
    check(near(c.y, 1) && near(c.x, 0), "en yakın küre (yeşil) görünmeli");
}

// Bölüm 3–4. Ortak düzen: P = (0,0,5) noktası, normali kameraya (−z) bakıyor.
const Vec3 P{0, 0, 5};
const Vec3 N{0, 0, -1};
const Vec3 V{0, 0, -1};  // P'den kameraya

void test_ambient_only() {
    Scene scene;
    scene.lights = {{LightType::Ambient, 0.2, {}}};
    check(near(compute_lighting(scene, P, N, V, -1), 0.2), "yalnız ortam ışığı: şiddet 0,2 olmalı");
}

void test_point_light_head_on() {
    // Işık kamerada: L = (0,0,−5), ⟨N, L⟩ / (|N|·|L|) = 5 / 5 = 1 → 0,6 · 1
    Scene scene;
    scene.lights = {{LightType::Point, 0.6, {0, 0, 0}}};
    check(near(compute_lighting(scene, P, N, V, -1), 0.6), "dik gelen nokta ışık: şiddet 0,6 olmalı");
}

void test_specular_adds_light() {
    // Yansıyan ışın R = (0,0,−5) tam kameraya bakıyor: parlak terim 0,6 · 1^s = 0,6 daha ekler
    Scene scene;
    scene.lights = {{LightType::Point, 0.6, {0, 0, 0}}};
    check(near(compute_lighting(scene, P, N, V, 10), 1.2), "parlak yüzey: 0,6 + 0,6 = 1,2 olmalı");
}

void test_shadow_blocks_light() {
    // P ile ışık arasında (z = 2,5) bir küre var: gölge ışını t = 0,3'te çarpar → ışık yok
    Scene scene;
    scene.lights = {{LightType::Point, 0.6, {0, 0, 0}}};
    scene.spheres = {{{0, 0, 2.5}, 1, {1, 1, 1}}};
    check(near(compute_lighting(scene, P, N, V, -1), 0), "arada küre varsa gölge: şiddet 0 olmalı");
}

void test_sphere_behind_light_casts_no_shadow() {
    // Küre ışığın arkasında (z = −3): gölge ışını ona t = 1,4'te çarpar, t_max = 1 → gölge yok
    Scene scene;
    scene.lights = {{LightType::Point, 0.6, {0, 0, 0}}};
    scene.spheres = {{{0, 0, -3}, 1, {1, 1, 1}}};
    check(near(compute_lighting(scene, P, N, V, -1), 0.6), "ışığın arkasındaki küre gölge yapmamalı");
}

void test_reflect_ray() {
    // R = (1,1,0), N = (0,1,0): 2N⟨N, R⟩ − R = (−1, 1, 0)
    const Vec3 R = reflect_ray({1, 1, 0}, {0, 1, 0});
    check(near(R.x, -1) && near(R.y, 1) && near(R.z, 0), "yansıma: (1,1,0) → (−1,1,0) olmalı");
}

void test_mirror_reflects_and_depth_limits() {
    // Siyah bir ayna (z = 5) ışını geri yansıtır; kameranın arkasındaki yeşil küre (z = −5)
    // yalnız yansımada görünür. Derinlik 0'da yansıma hesaplanmaz, aynanın kendi rengi (siyah) kalır.
    Scene scene;
    scene.lights = {{LightType::Ambient, 1.0, {}}};
    scene.spheres = {
        {{0, 0, 5}, 1, {0, 0, 0}, -1, 1.0},  // ayna
        {{0, 0, -5}, 1, {0, 1, 0}},          // kameranın arkasında, yeşil
    };
    const Color c1 = trace_ray(scene, O, {0, 0, 1}, 1, kInfinity, 1);
    check(near(c1.x, 0) && near(c1.y, 1) && near(c1.z, 0), "aynada arkadaki yeşil küre görünmeli");
    const Color c0 = trace_ray(scene, O, {0, 0, 1}, 1, kInfinity, 0);
    check(near(c0.x, 0) && near(c0.y, 0) && near(c0.z, 0), "derinlik 0: yansıma olmamalı");
}

void test_first_hit() {
    // İkinci küreye (id 1) çarpan ışın: |D| = 2 olduğu için t = 2, uzaklık 4; normal kameraya bakar.
    Scene scene;
    scene.lights = {{LightType::Ambient, 1.0, {}}};
    scene.spheres = {
        {{5, 5, 5}, 1, {1, 0, 0}},
        {{0, 0, 5}, 1, {0, 0, 1}},
    };
    const FirstHit g = first_hit(scene, O, {0, 0, 2}, 3);
    check(g.object_id == 1, "ilk geçiş: çarpılan kürenin sırası 1 olmalı");
    check(near(g.depth, 4), "ilk geçiş: uzaklık t·|D| = 4 olmalı");
    check(near(g.normal.x, 0) && near(g.normal.y, 0) && near(g.normal.z, -1), "ilk geçiş: normal (0,0,−1) olmalı");
    check(near(g.color.z, 1) && near(g.color.x, 0), "ilk geçiş: renk trace_ray ile aynı (mavi) olmalı");

    const FirstHit bos = first_hit(scene, O, {0, 1, 0}, 3);
    check(bos.object_id == -1 && near(bos.depth, -1), "boşluğa giden ışın: id −1, uzaklık −1 olmalı");
}

}  // namespace

int main() {
    test_two_solutions();
    test_no_solution();
    test_tangent();
    test_canvas_to_viewport();
    test_sphere_behind_camera_is_ignored();
    test_closest_sphere_wins();
    test_ambient_only();
    test_point_light_head_on();
    test_specular_adds_light();
    test_shadow_blocks_light();
    test_sphere_behind_light_casts_no_shadow();
    test_reflect_ray();
    test_mirror_reflects_and_depth_limits();
    test_first_hit();

    if (failures == 0) {
        std::printf("Tüm testler geçti.\n");
        return 0;
    }
    std::printf("%d kontrol başarısız.\n", failures);
    return 1;
}
