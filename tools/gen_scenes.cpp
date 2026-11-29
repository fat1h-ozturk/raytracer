#include "scene_io.h"

#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

double dist3d(const rt::Vec3f& a, const rt::Vec3f& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    const double dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

rt::SceneData generate_random_scene(unsigned int seed, int num_spheres) {
    std::mt19937 rng(seed);

    std::uniform_real_distribution<double> dist_x(-3.5, 3.5);
    std::uniform_real_distribution<double> dist_z(3.0, 9.5);
    std::uniform_real_distribution<double> dist_r(0.35, 1.15);
    std::uniform_real_distribution<double> dist_color(0.05, 0.98);
    std::uniform_real_distribution<double> dist_refl(0.0, 0.75);
    std::uniform_int_distribution<int> dist_spec_choice(0, 4);

    rt::SceneData scene;
    scene.format_version = 1;
    scene.camera = {{0.0, 0.2, -1.5}, 0.0, 0.0};
    scene.viewport = {1.0, 1.0, 1.0};
    scene.ambient_intensity = 0.2;

    std::uniform_real_distribution<double> light_x(-3.0, 3.0);
    std::uniform_real_distribution<double> light_y(2.0, 5.0);
    scene.point_lights.push_back({0.6, {light_x(rng), light_y(rng), 0.5}});
    scene.directional_lights.push_back({0.2, {1.0, 4.0, 4.0}});

    rt::SphereSpec ground;
    ground.object_id = 0;
    ground.center = {0.0, -5001.0, 0.0};
    ground.radius = 5000.0;
    ground.color = {0.85, 0.85, 0.80};
    ground.specular = 100.0;
    ground.reflective = 0.25;
    scene.spheres.push_back(ground);

    const double spec_table[] = {-1.0, 10.0, 50.0, 500.0, 1000.0};

    int attempts = 0;
    while (static_cast<int>(scene.spheres.size()) < num_spheres + 1 && attempts < 2000) {
        ++attempts;
        const double r = dist_r(rng);
        const rt::Vec3f center{dist_x(rng), -1.0 + r, dist_z(rng)};

        bool overlaps = false;
        for (std::size_t i = 1; i < scene.spheres.size(); ++i) {
            if (dist3d(center, scene.spheres[i].center) < (r + scene.spheres[i].radius + 0.15)) {
                overlaps = true;
                break;
            }
        }
        if (overlaps) continue;

        rt::SphereSpec sp;
        sp.object_id = static_cast<int>(scene.spheres.size());
        sp.center = center;
        sp.radius = r;
        sp.color = {dist_color(rng), dist_color(rng), dist_color(rng)};
        sp.specular = spec_table[dist_spec_choice(rng)];
        sp.reflective = dist_refl(rng);
        scene.spheres.push_back(sp);
    }

    return scene;
}

} // namespace

int main(int argc, char* argv[]) {
    std::string out_dir = "data/scenes";
    int count = 6;
    unsigned int base_seed = 42;
    int spheres_per_scene = 6;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--out-dir" && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (arg == "--count" && i + 1 < argc) {
            count = std::stoi(argv[++i]);
        } else if (arg == "--seed" && i + 1 < argc) {
            base_seed = static_cast<unsigned int>(std::stoul(argv[++i]));
        } else if (arg == "--spheres" && i + 1 < argc) {
            spheres_per_scene = std::stoi(argv[++i]);
        } else if (arg == "--help") {
            std::cout << "Kullanim: gen_scenes [--out-dir data/scenes] [--count 6] [--seed 42] [--spheres 6]\n";
            return 0;
        }
    }

    try {
        fs::create_directories(out_dir);
        for (int idx = 1; idx <= count; ++idx) {
            const unsigned int scene_seed = base_seed + static_cast<unsigned int>(idx - 1);
            const rt::SceneData scene = generate_random_scene(scene_seed, spheres_per_scene);

            std::ostringstream fname;
            fname << "scene_" << std::setw(4) << std::setfill('0') << idx << ".txt";
            const fs::path full_path = fs::path(out_dir) / fname.str();

            rt::save_scene_to_file(full_path.string(), scene);
            std::cout << "[OK] " << full_path.string()
                      << " uretildi (seed=" << scene_seed
                      << ", kure=" << scene.spheres.size() << ")\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "Hata: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
