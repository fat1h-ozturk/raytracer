// Sahibi: Kerem Köken: Giriş noktası (gbuffer / render / budget)
// Derleme: g++ -O2 -std=c++17 main.cpp raytracer.cpp sampler.cpp scenes.cpp -o raytracer

#include "raytracer.h"
#include "sampler.h"
#include "scenes.h"

#include <fstream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    if (argc < 6) return 1;
    std::string mode = argv[1];
    unsigned seed = static_cast<unsigned>(std::stoul(argv[2]));
    int w = std::stoi(argv[3]), h = std::stoi(argv[4]);
    Scene sc = make_scene(seed);

    if (mode == "gbuffer") {
        std::vector<float> buf(static_cast<size_t>(w) * h * 8);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                FirstHit fh = first_hit(sc, sc.camera, pixel_dir(sc, w, h, x + 0.5, y + 0.5));
                size_t idx = (static_cast<size_t>(y) * w + x) * 8;
                buf[idx] = static_cast<float>(fh.color.x);
                buf[idx + 1] = static_cast<float>(fh.color.y);
                buf[idx + 2] = static_cast<float>(fh.color.z);
                buf[idx + 3] = static_cast<float>(fh.depth);
                buf[idx + 4] = static_cast<float>(fh.normal.x);
                buf[idx + 5] = static_cast<float>(fh.normal.y);
                buf[idx + 6] = static_cast<float>(fh.normal.z);
                buf[idx + 7] = static_cast<float>(fh.object_id);
            }
        }
        write_floats(argv[5], buf);
    } else if (mode == "render" && argc >= 7) {
        int spp = std::stoi(argv[5]);
        render(sc, w, h, std::vector<int>(static_cast<size_t>(w) * h, spp), argv[6]);
    } else if (mode == "budget" && argc >= 8) {
        int avg_spp = std::stoi(argv[5]);
        std::vector<float> weights(static_cast<size_t>(w) * h);
        std::ifstream in(argv[6], std::ios::binary);
        in.read(reinterpret_cast<char*>(weights.data()), weights.size() * sizeof(float));
        render(sc, w, h, weights_to_budget(weights, avg_spp), argv[7]);
    }
    return 0;
}
