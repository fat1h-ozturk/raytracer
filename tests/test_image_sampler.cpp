// test_image_sampler.cpp — Image, SampleBudget, render_image ve clamp_value için birim testleri
// Sahibi: Kerem Köken (Kişi 2)
//
// Çalıştırma:  cmake --build . && ctest --output-on-failure
//         ya da doğrudan: ./test_image_sampler

#include "image.h"
#include "sampler.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <random>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// ---- Küçük test altyapısı (harici kütüphane gerektirmesin diye) ----
static int g_failed = 0;
static int g_passed = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) { ++g_passed; }                                                \
        else { ++g_failed;                                                       \
               std::cerr << "  BASARISIZ: " #cond "  (" __FILE__ ":"            \
                         << __LINE__ << ")\n"; }                                 \
    } while (0)

// İfade belirtilen türde exception fırlatıyor mu?
#define CHECK_THROWS(expr, ExType)                                               \
    do {                                                                         \
        bool thrown = false;                                                     \
        try { expr; } catch (const ExType&) { thrown = true; } catch (...) {}    \
        CHECK(thrown && #expr " -> " #ExType);                                  \
    } while (0)

static bool near(double a, double b, double eps = 1e-4) { return std::fabs(a - b) < eps; }

static void run(const char* name, const std::function<void()>& test) {
    const int before = g_failed;
    test();
    std::cout << (g_failed == before ? "[ OK ] " : "[HATA] ") << name << "\n";
}

// -------------------------------- Testler --------------------------------

static void test_clamp() {
    CHECK(clamp_value(5, 0, 10) == 5);
    CHECK(clamp_value(-3, 0, 10) == 0);
    CHECK(clamp_value(1.5f, 0.0f, 1.0f) == 1.0f);
    CHECK(clamp_value(0.25, 0.0, 1.0) == 0.25);
}

static void test_image_basics() {
    Image img(4, 3);
    CHECK(img.width() == 4);
    CHECK(img.height() == 3);
    CHECK(near(img.get(2, 1).x, 0.0f));                 // başlangıçta siyah

    img.set(2, 1, Color{0.1f, 0.2f, 0.3f});
    CHECK(near(img.get(2, 1).y, 0.2f));
    CHECK(near(img.get(1, 2).y, 0.0f));                 // başka piksel etkilenmedi

    CHECK_THROWS(Image(0, 5), std::invalid_argument);
    CHECK_THROWS(Image(5, -1), std::invalid_argument);
}

static void test_crop_and_scale() {
    Image img(4, 4);
    img.set(2, 3, Color{1.0f, 0.0f, 0.0f});

    Image part = img.crop(1, 2, 3, 2);
    CHECK(part.width() == 3 && part.height() == 2);
    CHECK(near(part.get(1, 1).x, 1.0f));                // (2,3) -> (1,1)
    CHECK_THROWS(img.crop(3, 3, 2, 2), std::out_of_range);

    Image big = part.scaled(3);
    CHECK(big.width() == 9 && big.height() == 6);
    CHECK(near(big.get(3, 3).x, 1.0f));                 // (1,1) pikselinin bloğu: x 3-5, y 3-5
    CHECK(near(big.get(5, 5).x, 1.0f));
    CHECK(near(big.get(6, 3).x, 0.0f));
    CHECK_THROWS(part.scaled(0), std::invalid_argument);
}

static void test_write_files() {
    Image img(3, 2);
    img.set(0, 0, Color{0.5f, 0.25f, 1.0f});

    CHECK(img.write_csv("test_tmp.csv"));
    {
        std::ifstream f("test_tmp.csv");
        std::string header, first;
        std::getline(f, header);
        std::getline(f, first);
        int lines = 2;
        std::string tmp;
        while (std::getline(f, tmp)) ++lines;
        CHECK(header == "x,y,r,g,b");
        CHECK(first == "0,0,0.5,0.25,1");
        CHECK(lines == 1 + 3 * 2);                      // başlık + her piksel bir satır
    }

    CHECK(img.write_png("test_tmp.png"));
    {
        std::ifstream f("test_tmp.png", std::ios::binary);
        unsigned char sig[4] = {};
        f.read(reinterpret_cast<char*>(sig), 4);
        CHECK(sig[1] == 'P' && sig[2] == 'N' && sig[3] == 'G');   // PNG imzası
    }
    std::remove("test_tmp.csv");
    std::remove("test_tmp.png");

    CHECK(!img.write_csv("olmayan_klasor/x.csv"));      // yazılamayan yol -> false
}

static void test_budget_uniform() {
    SampleBudget b(10, 5, 4);
    CHECK(b.at(0, 0) == 4 && b.at(9, 4) == 4);
    CHECK(b.total() == 10 * 5 * 4);
    CHECK(near(static_cast<float>(b.average()), 4.0f));
    CHECK_THROWS(SampleBudget(2, 2, 0), std::invalid_argument);
    CHECK_THROWS(SampleBudget(-2, 2, 4), std::invalid_argument);
}

static void test_budget_weights() {
    const int W = 10, H = 10;

    // Tüm ağırlıklar 0 -> eşit dağıtım
    std::vector<float> zeros(W * H, 0.0f);
    SampleBudget u = SampleBudget::from_weights(zeros, W, H, 4, 64);
    CHECK(u.at(3, 3) == 4);

    // Tek bir "zor" piksel: bütçenin fazlası ona gider ama üst sınırı aşamaz
    std::vector<float> w(W * H, 0.0f);
    w[5 * W + 5] = 1.0f;
    SampleBudget b = SampleBudget::from_weights(w, W, H, 4, 64);
    CHECK(b.at(5, 5) == 64);                            // sınıra dayandı
    CHECK(b.at(0, 0) >= 1);                             // kolay pikseller en az 1 alır
    CHECK(b.total() == W * H * 4);                      // bütçe tam harcandı, aşılmadı

    // Ağırlıklar orantılı dağıtılmalı: 3 kat ağırlık ~3 kat ekstra ışın
    std::vector<float> w2(W * H, 1.0f);
    for (int x = 0; x < W; ++x) w2[x] = 3.0f;           // ilk satır 3 kat zor
    SampleBudget b2 = SampleBudget::from_weights(w2, W, H, 8, 1000);
    CHECK(b2.at(0, 0) > b2.at(0, 5));
    CHECK(b2.total() == W * H * 8);

    // Rastgele ağırlıklarda da toplam tam bütçe, hiçbir piksel sınırı aşmaz
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    std::vector<float> w3(W * H);
    for (float& v : w3) v = dist(rng) * dist(rng);
    SampleBudget b3 = SampleBudget::from_weights(w3, W, H, 7, 20);
    CHECK(b3.total() == W * H * 7);
    bool in_range = true;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) in_range = in_range && b3.at(x, y) >= 1 && b3.at(x, y) <= 20;
    CHECK(in_range);

    CHECK_THROWS(SampleBudget::from_weights(w, W, H + 1, 4, 64), std::invalid_argument);
    CHECK_THROWS(SampleBudget::from_weights(w, W, H, 4, 2), std::invalid_argument);
}

static void test_budget_csv() {
    {
        std::ofstream f("test_budget.csv");
        f << "x,y,weight\n" << "1,1,5\n" << "0,0,0\n";
    }
    SampleBudget b = SampleBudget::from_csv("test_budget.csv", 3, 3, 2, 50);
    CHECK(b.at(1, 1) > b.at(0, 0));

    {
        std::ofstream f("test_budget.csv");
        f << "x,y,weight\n" << "1;1;5\n";               // yanlış ayraç
    }
    CHECK_THROWS(SampleBudget::from_csv("test_budget.csv", 3, 3, 2, 50), std::runtime_error);

    {
        std::ofstream f("test_budget.csv");
        f << "x,y,weight\n" << "7,1,5\n";               // piksel dışarıda
    }
    CHECK_THROWS(SampleBudget::from_csv("test_budget.csv", 3, 3, 2, 50), std::runtime_error);
    std::remove("test_budget.csv");

    CHECK_THROWS(SampleBudget::from_csv("yok.csv", 3, 3, 2, 50), std::runtime_error);
}

static void test_render() {
    // Sabit renk döndüren sahne: kaç ışın gönderilirse gönderilsin sonuç aynı olmalı
    Image img(8, 8);
    render_image(img, SampleBudget(8, 8, 16), [](float, float) { return Color{0.2f, 0.4f, 0.6f}; });
    CHECK(near(img.get(0, 0).x, 0.2f) && near(img.get(7, 7).z, 0.6f));

    // Dikey kenar 3.5'te: 3. pikselin sol yarısı beyaz, sağ yarısı siyah
    auto edge = [](float px, float) { return px < 3.5f ? Color{1, 1, 1} : Color{0, 0, 0}; };

    Image one(8, 1);
    render_image(one, SampleBudget(8, 1, 1), edge);
    CHECK(near(one.get(3, 0).x, 0.0f));                 // tek ışın ortadan (3.5) -> siyah, tırtık

    Image many(8, 1);
    render_image(many, SampleBudget(8, 1, 256), edge);
    CHECK(many.get(3, 0).x > 0.4f && many.get(3, 0).x < 0.6f);   // ~yarı gri: kenar yumuşadı
    CHECK(near(many.get(0, 0).x, 1.0f) && near(many.get(7, 0).x, 0.0f));

    // Aynı seed -> aynı sonuç (tekrarlanabilirlik)
    Image again(8, 1);
    render_image(again, SampleBudget(8, 1, 256), edge);
    CHECK(again.get(3, 0).x == many.get(3, 0).x);
}

static void test_stratified() {
    // 16 ışın -> 4x4 ızgara: her hücreye tam olarak bir nokta düşmeli
    std::mt19937 rng(7);
    int hits[4][4] = {};
    for (int s = 0; s < 16; ++s) {
        float ox, oy;
        sample_offset(s, 16, SamplingMode::Stratified, rng, ox, oy);
        CHECK(ox >= 0.0f && ox < 1.0f && oy >= 0.0f && oy < 1.0f);
        ++hits[static_cast<int>(oy * 4)][static_cast<int>(ox * 4)];
    }
    bool all_one = true;
    for (auto& row : hits) for (int h : row) all_one = all_one && (h == 1);
    CHECK(all_one);

    // Aynı ışın sayısıyla stratified, kenar pikselinde gerçek değere (0.5) daha yakın olmalı
    auto edge = [](float px, float) { return px < 3.5f ? Color{1, 1, 1} : Color{0, 0, 0}; };
    double err_random = 0, err_strat = 0;
    for (unsigned seed = 1; seed <= 50; ++seed) {
        Image a(8, 1), b(8, 1);
        render_image(a, SampleBudget(8, 1, 16), edge, SamplingMode::Random, seed);
        render_image(b, SampleBudget(8, 1, 16), edge, SamplingMode::Stratified, seed);
        err_random += std::fabs(a.get(3, 0).x - 0.5);
        err_strat  += std::fabs(b.get(3, 0).x - 0.5);
    }
    CHECK(err_strat < err_random);
}

int main() {
    run("clamp_value sablonu", test_clamp);
    run("Image temel islemler", test_image_basics);
    run("Image crop ve scaled", test_crop_and_scale);
    run("PNG ve CSV yazma", test_write_files);
    run("SampleBudget esit dagitim", test_budget_uniform);
    run("SampleBudget agirlikli dagitim", test_budget_weights);
    run("SampleBudget CSV okuma", test_budget_csv);
    run("render_image supersampling", test_render);
    run("stratified ornekleme", test_stratified);

    std::cout << "\n" << g_passed << " kontrol gecti, " << g_failed << " basarisiz\n";
    return g_failed == 0 ? 0 : 1;
}
