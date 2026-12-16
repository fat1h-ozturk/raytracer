// sampler.h — Supersampling ve ışın bütçesi dağıtıcısı
// Sahibi: Kerem Köken (Kişi 2)
#pragma once

#include "image.h"

#include <random>
#include <string>
#include <vector>

// ------------------------------------------------------------
// SampleBudget: "hangi piksele kaç ışın?" haritası
// ------------------------------------------------------------
// Sampler kendisi hiçbir şeye karar vermez; bu haritada ne yazıyorsa onu uygular.
//   - Şimdilik: her piksele eşit sayıda ışın (uniform)
//   - İleride: Python'daki ML modeli her piksel için bir "zorluk" (ağırlık) yazar,
//              from_weights / from_csv bu ağırlıklara göre ışınları dağıtır.
class SampleBudget {
public:
    // Eşit dağıtım: her piksele spp ışın
    SampleBudget(int width, int height, int spp);

    // Ağırlığa göre dağıtım. Toplam ışın her zaman tam avg_spp · piksel sayısıdır (bütçe sabit),
    // her piksel en az 1, en fazla max_spp ışın alır.
    static SampleBudget from_weights(const std::vector<float>& weights,
                                     int width, int height, int avg_spp, int max_spp);

    // ML çıktısını dosyadan okur. Beklenen satırlar: x,y,weight  (ilk satır başlık)
    static SampleBudget from_csv(const std::string& path,
                                 int width, int height, int avg_spp, int max_spp);

    int at(int x, int y) const { return spp_[static_cast<size_t>(y) * width_ + x]; }

    long long total() const;   // harcanan toplam ışın
    double average() const;    // piksel başına ortalama ışın

private:
    SampleBudget(int width, int height);   // herkes 1 ışınla başlar (yalnızca içeride kullanılır)
    int width_;
    int height_;
    std::vector<int> spp_;
};

// ------------------------------------------------------------
// render_image: her pikselin ışınlarını gönderip ortalamasını alır
// ------------------------------------------------------------
// ŞABLON: TraceFn, "piksel koordinatı ver, renk al" şeklinde çağrılabilen HERHANGİ bir şey
// olabilir (fonksiyon, lambda...). Böylece Sampler, Fatih'in kodunun içini bilmek zorunda değil.
//
//   trace(px, py) -> Color
//   px: 0 ile width arası, py: 0 ile height arası ondalıklı piksel koordinatı
//       (ör. px = 10.5 -> 10. pikselin tam ortası)
//
// Bir pikselin içindeki ışın noktaları nasıl seçilecek?
//   Random:     her nokta piksel içinde tamamen rastgele. Şans eseri noktalar bir köşede
//               toplanabilir, diğer köşe hiç örneklenmez -> kenarlar "kumlu" görünür.
//   Stratified: piksel k x k küçük hücreye bölünür, HER hücreye bir rastgele nokta düşer.
//               Noktalar pikseli düzgün kaplar -> aynı ışın sayısıyla daha temiz kenar.
enum class SamplingMode { Random, Stratified };

// s'inci ışının (toplam n ışın) piksel içindeki konumunu (0-1 arası ox, oy) hesaplar
template <typename Rng>
void sample_offset(int s, int n, SamplingMode mode, Rng& rng, float& ox, float& oy) {
    std::uniform_real_distribution<float> uniform(0.0f, 1.0f);

    if (n == 1) {                       // tek ışın: pikselin tam ortası
        ox = oy = 0.5f;
        return;
    }
    if (mode == SamplingMode::Stratified) {
        // k x k ızgara: n = 16 -> 4x4, n = 10 -> 3x3 (kalan 1 ışın rastgele)
        int k = 1;
        while ((k + 1) * (k + 1) <= n) ++k;
        if (s < k * k) {
            const int cx = s % k;           // hücrenin sütunu
            const int cy = s / k;           // hücrenin satırı
            ox = (cx + uniform(rng)) / k;   // hücre içinde rastgele
            oy = (cy + uniform(rng)) / k;
            return;
        }
    }
    ox = uniform(rng);                  // Random modu ya da ızgaraya sığmayan ışınlar
    oy = uniform(rng);
}

// Şablon olduğu için gövdesi .cpp'de değil, burada (başlıkta) olmak zorunda.
template <typename TraceFn>
void render_image(Image& image, const SampleBudget& budget, TraceFn trace,
                  SamplingMode mode = SamplingMode::Stratified, unsigned seed = 1234) {
    const int W = image.width();
    const int H = image.height();

    // OpenMP: satırları çekirdeklere paylaştırır.
    // schedule(dynamic): bir çekirdek işini bitirince sıradaki satırı alır.
    // Uyarlamalı örneklemede bazı satırlar çok daha fazla ışın içerdiği için önemli;
    // aksi hâlde bir çekirdek çalışırken diğerleri boş bekler.
    #pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < H; ++y) {
        // Her satırın kendi rastgele sayı üreteci:
        //  1) iş parçacıkları ortak bir üreteci aynı anda kullanıp bozmaz
        //  2) aynı seed -> her çalıştırmada aynı görüntü (tekrarlanabilir deney)
        std::mt19937 rng(seed + static_cast<unsigned>(y));

        for (int x = 0; x < W; ++x) {
            const int n = budget.at(x, y);
            Color sum;

            for (int s = 0; s < n; ++s) {
                float ox, oy;
                sample_offset(s, n, mode, rng, ox, oy);   // piksel içindeki nokta

                const Color c = trace(x + ox, y + oy);   // <- render çekirdeği (Fatih) burada çağrılır
                sum.x += c.x;
                sum.y += c.y;
                sum.z += c.z;
            }

            image.set(x, y, Color{sum.x / n, sum.y / n, sum.z / n});   // ortalama
        }
    }
}
