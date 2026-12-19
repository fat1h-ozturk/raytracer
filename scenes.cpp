// Sahibi: Yunus Emre Uğraş: Kitap sahnesi (seed=0) ve rastgele eğitim/test sahneleri
#include "scenes.h"

#include <random>

Scene make_scene(unsigned seed) {
    if (seed == 0) {
        Scene sc;
        sc.camera = {0.0, 0.0, 0.0};
        sc.background = {1.0, 1.0, 1.0};
        sc.spheres = {
            {{0, -1, 3}, 1, {1, 0, 0}, 500, 0.2},
            {{2, 0, 4}, 1, {0, 0, 1}, 500, 0.3},
            {{-2, 0, 4}, 1, {0, 1, 0}, 10, 0.4},
            {{0, -5001, 0}, 5000, {1, 1, 0}, 1000, 0.5},
        };
        sc.lights = {
            {LightType::Ambient, 0.2, {}},
            {LightType::Point, 0.6, {2, 1, 0}},
            {LightType::Directional, 0.2, {1, 4, 4}},
        };
        return sc;
    }

    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dx(-3.5, 3.5), dz(3.0, 9.5), dr(0.35, 1.15);
    std::uniform_real_distribution<double> dc(0.05, 0.98), drefl(0.0, 0.75);
    std::uniform_real_distribution<double> lx(-3.0, 3.0), ly(2.0, 5.0);
    std::uniform_int_distribution<int> dspec(0, 4);
    const double spec_table[] = {-1.0, 10.0, 50.0, 500.0, 1000.0};

    Scene sc;
    sc.lights = {
        {LightType::Ambient, 0.2, {}},
        {LightType::Point, 0.6, {lx(rng), ly(rng), 0.5}},
        {LightType::Directional, 0.2, {1.0, 4.0, 4.0}},
    };
    sc.spheres.push_back({{0.0, -5001.0, 0.0}, 5000.0, {0.85, 0.85, 0.80}, 100.0, 0.25});

    for (int attempts = 0; sc.spheres.size() < 7 && attempts < 2000; ++attempts) {
        double r = dr(rng);
        Vec3 c{dx(rng), -1.0 + r, dz(rng)};
        bool overlaps = false;
        for (size_t i = 1; i < sc.spheres.size(); ++i)
            if (length(c - sc.spheres[i].center) < r + sc.spheres[i].radius + 0.15)
                overlaps = true;
        if (!overlaps)
            sc.spheres.push_back({c, r, {dc(rng), dc(rng), dc(rng)},
                                  spec_table[dspec(rng)], drefl(rng)});
    }
    return sc;
}
