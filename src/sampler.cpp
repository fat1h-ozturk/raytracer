// sampler.cpp — SampleBudget fonksiyonlarının gövdeleri
#include "sampler.h"

#include <algorithm>
#include <fstream>
#include <numeric>
#include <sstream>
#include <stdexcept>

// Boyutları bellek ayrılmadan önce kontrol eder (bkz. image.cpp'deki açıklama)
static size_t checked_pixel_count(int width, int height) {
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("SampleBudget boyutlari pozitif olmali");
    return static_cast<size_t>(width) * static_cast<size_t>(height);
}

SampleBudget::SampleBudget(int width, int height)
    : width_(width), height_(height), spp_(checked_pixel_count(width, height), 1) {}

SampleBudget::SampleBudget(int width, int height, int spp)
    : SampleBudget(width, height) {          // önce her piksel 1 ışınla oluşturulur
    if (spp < 1) throw std::invalid_argument("spp en az 1 olmali");
    std::fill(spp_.begin(), spp_.end(), spp);
}

SampleBudget SampleBudget::from_weights(const std::vector<float>& weights,
                                        int width, int height, int avg_spp, int max_spp) {
    const size_t count = checked_pixel_count(width, height);
    if (weights.size() != count)
        throw std::invalid_argument("Agirlik sayisi piksel sayisina esit olmali");
    if (avg_spp < 1 || max_spp < avg_spp)
        throw std::invalid_argument("Gecersiz avg_spp / max_spp");

    SampleBudget budget(width, height);       // herkes 1 ışınla başlar

    // Toplam bütçe: ortalama * piksel sayısı.
    // Herkese 1 ışın zaten verildi; geriye kalanı ağırlıklara göre paylaştıracağız.
    const double total = static_cast<double>(avg_spp) * count;
    double remaining = total - count;

    double weight_sum = 0.0;
    for (float w : weights) weight_sum += std::max(0.0f, w);

    // Hiç ağırlık yoksa (ör. model her yere 0 dediyse) eşit dağıt
    if (weight_sum <= 0.0) return SampleBudget(width, height, avg_spp);

    long long used = 0;
    for (size_t i = 0; i < count; ++i) {
        const double share = remaining * std::max(0.0f, weights[i]) / weight_sum;
        const int extra = static_cast<int>(share);          // aşağı yuvarla
        budget.spp_[i] = std::min(1 + extra, max_spp);       // üst sınırı aşma
        used += budget.spp_[i];
    }

    // Yuvarlama ve üst sınır yüzünden artan ışınlar, en yüksek ağırlıklı pikselden başlanarak
    // birer birer verilir. Böylece toplam her zaman tam avg_spp · piksel sayısı olur (FORMAT.md §4)
    // ve yöntemler eşit bütçeyle karşılaştırılabilir. avg_spp <= max_spp olduğu için döngü biter.
    std::vector<size_t> order(count);
    std::iota(order.begin(), order.end(), size_t{0});
    std::stable_sort(order.begin(), order.end(),
                     [&weights](size_t a, size_t b) { return weights[a] > weights[b]; });
    long long left = static_cast<long long>(avg_spp) * static_cast<long long>(count) - used;
    while (left > 0) {
        for (size_t i : order) {
            if (left == 0) break;
            if (budget.spp_[i] < max_spp) {
                ++budget.spp_[i];
                --left;
            }
        }
    }
    return budget;
}

SampleBudget SampleBudget::from_csv(const std::string& path,
                                    int width, int height, int avg_spp, int max_spp) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Butce dosyasi acilamadi: " + path);

    std::vector<float> weights(static_cast<size_t>(width) * height, 0.0f);
    std::string line;
    int line_no = 0;

    std::getline(file, line);   // başlık satırını atla: x,y,weight
    ++line_no;

    while (std::getline(file, line)) {
        ++line_no;
        if (line.empty()) continue;

        std::stringstream ss(line);
        int x, y;
        float w;
        char comma1, comma2;
        if (!(ss >> x >> comma1 >> y >> comma2 >> w) || comma1 != ',' || comma2 != ',')
            throw std::runtime_error(path + " satir " + std::to_string(line_no) + ": bicim hatali");
        if (x < 0 || x >= width || y < 0 || y >= height)
            throw std::runtime_error(path + " satir " + std::to_string(line_no) + ": piksel disarida");

        weights[static_cast<size_t>(y) * width + x] = w;
    }
    return from_weights(weights, width, height, avg_spp, max_spp);
}

long long SampleBudget::total() const {
    long long sum = 0;
    for (int n : spp_) sum += n;
    return sum;
}

double SampleBudget::average() const {
    return static_cast<double>(total()) / spp_.size();
}
