// Sahibi: Kerem Köken: Izgaralı supersampling ve eşit bütçe dağıtımı
#include "sampler.h"

#include <algorithm>
#include <fstream>
#include <numeric>
#include <random>

Vec3 pixel_dir(const Scene& sc, int w, int h, double x, double y) {
    return {(x - w * 0.5) * sc.vw / w, (h * 0.5 - y) * sc.vh / h, sc.d};
}

std::vector<int> weights_to_budget(const std::vector<float>& w, int avg_spp) {
    size_t n = w.size();
    std::vector<int> spp(n, 1);
    double wsum = 0.0;
    for (float v : w) wsum += std::max(0.0f, v);
    if (wsum <= 0.0) return std::vector<int>(n, avg_spp);

    double remaining = static_cast<double>(avg_spp - 1) * n;
    long long used = 0;
    for (size_t i = 0; i < n; ++i) {
        spp[i] = std::min(1 + static_cast<int>(remaining * std::max(0.0f, w[i]) / wsum), kMaxSpp);
        used += spp[i];
    }
    std::vector<size_t> order(n);
    std::iota(order.begin(), order.end(), size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return w[a] > w[b]; });
    for (long long left = static_cast<long long>(avg_spp) * n - used; left > 0;)
        for (size_t i : order)
            if (left > 0 && spp[i] < kMaxSpp) { ++spp[i]; --left; }
    return spp;
}

void write_floats(const std::string& path, const std::vector<float>& data) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()), data.size() * sizeof(float));
}

void render(const Scene& sc, int w, int h, const std::vector<int>& spp, const std::string& out_path) {
    std::vector<float> buf(static_cast<size_t>(w) * h * 3);
    std::uniform_real_distribution<double> u01(0.0, 1.0);
    for (int y = 0; y < h; ++y) {
        std::mt19937 rng(1234u + static_cast<unsigned>(y));
        for (int x = 0; x < w; ++x) {
            int n = spp[static_cast<size_t>(y) * w + x];
            int k = 1;
            while ((k + 1) * (k + 1) <= n) ++k;
            Color sum;
            for (int s = 0; s < n; ++s) {
                double ox = 0.5, oy = 0.5;
                if (n > 1) {
                    ox = (s < k * k) ? ((s % k) + u01(rng)) / k : u01(rng);
                    oy = (s < k * k) ? ((s / k) + u01(rng)) / k : u01(rng);
                }
                sum = sum + trace_ray(sc, sc.camera, pixel_dir(sc, w, h, x + ox, y + oy), 1.0, kInf, kMaxDepth);
            }
            size_t idx = (static_cast<size_t>(y) * w + x) * 3;
            buf[idx] = static_cast<float>(sum.x / n);
            buf[idx + 1] = static_cast<float>(sum.y / n);
            buf[idx + 2] = static_cast<float>(sum.z / n);
        }
    }
    write_floats(out_path, buf);
}
