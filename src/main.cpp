// main.cpp — Programın giriş kapısı: ayarları okur, herkesin kodunu sırayla çağırır
// Sahibi: Kerem Köken (Kişi 2)
//
// Örnek kullanım:
//   ./raytracer --spp 1  --out spp1.png
//   ./raytracer --spp 16 --out spp16.png
//   ./raytracer --spp 16 --out spp16.png --zoom 360,288,48,8    (kenarın yakın planı da yazılır)
//   ./raytracer --spp 16 --benchmark                            (tek çekirdek vs tüm çekirdekler)
//   ./raytracer --spp 4 --budget agirlik.csv --max-spp 32 --out uyarlamali.png
//   ./raytracer --scene s.txt --width 128 --height 128 --gbuffer gbuffer.csv   (ML için ilk geçiş)

#include "gbuffer.h"   // ML için ilk geçiş dosyası
#include "image.h"
#include "raytracer.h"   // Fatih: trace_ray, book_scene
#include "sampler.h"
#include "scene_io.h"   // Yunus Emre: sahne dosyası okuyucu
#include "timer.h"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

// Demo için yakınlaştırma ayarı: (x, y) köşesinden size x size'lık kare, factor kat büyütülür
struct ZoomOptions {
    bool enabled = false;
    int x = 0, y = 0, size = 0, factor = 1;
};

// Komut satırından gelen tüm ayarlar tek bir yerde
struct Options {
    std::string scene_path;            // --scene  (Yunus Emre'nin okuyucusu hazır olunca)
    std::string out_path = "out.png";  // --out    (aynı adla .csv de yazılır)
    std::string budget_path;           // --budget (ML'in ürettiği ağırlık dosyası)
    std::string gbuffer_path;          // --gbuffer (ML için ilk geçiş; render yapılmaz)
    int width   = 512;                 // --width
    int height  = 512;                 // --height
    int spp     = 1;                   // --spp      (ortalama ışın/piksel)
    int max_spp = 64;                  // --max-spp  (uyarlamalı modda bir pikselin üst sınırı)
    int threads = 0;                   // --threads  (0 = tüm çekirdekler)
    SamplingMode sampling = SamplingMode::Stratified;   // --sampling random|stratified
    bool benchmark = false;            // --benchmark
    bool no_csv = false;               // --no-csv   (büyük görüntülerde CSV yazmayı atla)
    ZoomOptions zoom;                  // --zoom x,y,boyut,kat
};

static void print_usage() {
    std::cerr <<
        "Kullanim: raytracer [secenekler]\n"
        "  --scene  DOSYA     sahne dosyasi\n"
        "  --out    DOSYA     cikti PNG (ayni adla .csv de yazilir)     [out.png]\n"
        "  --width  N         genislik                                  [512]\n"
        "  --height N         yukseklik                                 [512]\n"
        "  --spp    N         piksel basina (ortalama) isin             [1]\n"
        "  --budget DOSYA     agirlik dosyasi (x,y,weight) -> uyarlamali ornekleme\n"
        "  --gbuffer DOSYA    yalniz ilk gecisi (piksel merkezi) yazar, render yapmaz\n"
        "  --max-spp N        uyarlamali modda piksel basina ust sinir  [64]\n"
        "  --threads N        is parcacigi sayisi, 0 = hepsi            [0]\n"
        "  --sampling MOD     random | stratified                      [stratified]\n"
        "  --zoom X,Y,B,K     (X,Y)'den BxB bolgeyi K kat buyutup <out>_zoom.png yazar\n"
        "  --benchmark        tek cekirdek ve tum cekirdeklerle sureyi karsilastirir\n"
        "  --no-csv           CSV yazma\n"
        "  --help             bu mesaj\n";
}

// "abc" gibi sayı olmayan değerleri yakalayan güvenli dönüştürme
static bool parse_int(const std::string& text, int& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    long value = std::strtol(text.c_str(), &end, 10);
    if (*end != '\0') return false;
    out = static_cast<int>(value);
    return true;
}

// "150,60,48,8" -> ZoomOptions
static bool parse_zoom(const std::string& text, ZoomOptions& z) {
    std::stringstream ss(text);
    std::string part;
    int values[4];
    for (int i = 0; i < 4; ++i) {
        if (!std::getline(ss, part, ',') || !parse_int(part, values[i])) return false;
    }
    if (std::getline(ss, part, ',')) return false;   // fazladan değer var
    z = {true, values[0], values[1], values[2], values[3]};
    return z.size > 0 && z.factor > 0 && z.x >= 0 && z.y >= 0;
}

static bool parse_args(int argc, char* argv[], Options& opt) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        // Değer almayan seçenekler (bayraklar)
        if (arg == "--help" || arg == "-h") return false;
        if (arg == "--benchmark") { opt.benchmark = true; continue; }
        if (arg == "--no-csv")    { opt.no_csv = true;    continue; }

        // Buradan sonraki tüm seçenekler bir değer bekliyor
        if (i + 1 >= argc) {
            std::cerr << "Hata: " << arg << " icin deger verilmedi\n";
            return false;
        }
        const std::string value = argv[++i];

        bool ok = true;
        if      (arg == "--scene")   opt.scene_path  = value;
        else if (arg == "--out")     opt.out_path    = value;
        else if (arg == "--budget")  opt.budget_path = value;
        else if (arg == "--gbuffer") opt.gbuffer_path = value;
        else if (arg == "--width")   ok = parse_int(value, opt.width);
        else if (arg == "--height")  ok = parse_int(value, opt.height);
        else if (arg == "--spp")     ok = parse_int(value, opt.spp);
        else if (arg == "--max-spp") ok = parse_int(value, opt.max_spp);
        else if (arg == "--threads") ok = parse_int(value, opt.threads);
        else if (arg == "--zoom")    ok = parse_zoom(value, opt.zoom);
        else if (arg == "--sampling") {
            if      (value == "random")     opt.sampling = SamplingMode::Random;
            else if (value == "stratified") opt.sampling = SamplingMode::Stratified;
            else ok = false;
        }
        else {
            std::cerr << "Hata: bilinmeyen secenek " << arg << "\n";
            return false;
        }
        if (!ok) {
            std::cerr << "Hata: " << arg << " icin gecersiz deger: " << value << "\n";
            return false;
        }
    }

    if (opt.width < 1 || opt.height < 1 || opt.spp < 1 || opt.threads < 0) {
        std::cerr << "Hata: boyutlar ve spp en az 1, threads en az 0 olmali\n";
        return false;
    }
    // Üst sınır yalnızca uyarlamalı modda (--budget verildiğinde) anlamlı
    if (!opt.budget_path.empty() && opt.max_spp < opt.spp) {
        std::cerr << "Hata: --max-spp, --spp'den kucuk olamaz\n";
        return false;
    }
    const ZoomOptions& z = opt.zoom;
    if (z.enabled && (z.x + z.size > opt.width || z.y + z.size > opt.height)) {
        std::cerr << "Hata: --zoom bolgesi goruntunun disina tasiyor\n";
        return false;
    }
    return true;
}

// "cikti/spp16.png" -> "cikti/spp16"
static std::string strip_extension(const std::string& path) {
    const size_t dot = path.find_last_of('.');
    const size_t slash = path.find_last_of("/\\");
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return path;
    return path.substr(0, dot);
}

// Yunus Emre'nin okuyucusunun verdiği SceneData'yı render çekirdeğinin Scene'ine çevirir
static Scene to_scene(const rt::SceneData& data) {
    const auto v = [](const rt::Vec3f& p) { return Vec3{p.x, p.y, p.z}; };
    Scene s;
    s.viewport_width = data.viewport.width;
    s.viewport_height = data.viewport.height;
    s.d = data.viewport.distance;
    s.camera = v(data.camera.position);
    if (data.camera.yaw_deg != 0 || data.camera.pitch_deg != 0)
        std::cerr << "Uyari: kamera dondurme (kitap Bolum 5) desteklenmiyor, yaw/pitch yok sayildi\n";

    s.lights.push_back({LightType::Ambient, data.ambient_intensity, {}});
    for (const auto& p : data.point_lights)
        s.lights.push_back({LightType::Point, p.intensity, v(p.position)});
    for (const auto& d : data.directional_lights)
        s.lights.push_back({LightType::Directional, d.intensity, v(d.direction)});
    for (const auto& sp : data.spheres)
        s.spheres.push_back({v(sp.center), sp.radius, v(sp.color), sp.specular, sp.reflective});
    return s;
}

// --benchmark: aynı render'ı önce tek, sonra tüm iş parçacıklarıyla çalıştırıp süreleri kıyaslar
template <typename TraceFn>
static void run_benchmark(const Options& opt, const SampleBudget& budget, TraceFn trace) {
#ifdef _OPENMP
    const int all_threads = (opt.threads > 0) ? opt.threads : omp_get_num_procs();

    auto time_with = [&](int threads) {
        omp_set_num_threads(threads);
        Image image(opt.width, opt.height);
        Timer timer;
        render_image(image, budget, trace, opt.sampling);
        return timer.elapsed_seconds();
    };

    time_with(all_threads);                     // ısınma turu (önbellek vs. için), ölçülmez
    const double t1 = time_with(1);
    const double tn = time_with(all_threads);

    std::cout << "Benchmark (" << opt.width << "x" << opt.height << ", "
              << budget.average() << " isin/piksel)\n"
              << "  1 is parcacigi : " << t1 << " sn\n"
              << "  " << all_threads << " is parcacigi : " << tn << " sn\n"
              << "  Hizlanma       : " << (t1 / tn) << " kat\n";
#else
    (void)opt; (void)budget; (void)trace;
    std::cout << "Benchmark icin OpenMP gerekli; program OpenMP olmadan derlenmis.\n";
#endif
}

int main(int argc, char* argv[]) {
    Options opt;
    if (!parse_args(argc, argv, opt)) {
        print_usage();
        return 1;
    }

#ifdef _OPENMP
    if (opt.threads > 0) omp_set_num_threads(opt.threads);
    std::cout << "Is parcacigi: " << omp_get_max_threads() << "\n";
#else
    std::cout << "OpenMP yok, tek is parcacigi\n";
#endif

    try {
        // 1) Sahne: dosya verildiyse Yunus Emre'nin okuyucusuyla, yoksa kitaptaki örnek sahne (Fatih)
        const Scene scene = opt.scene_path.empty()
            ? book_scene()
            : to_scene(rt::load_scene_from_file(opt.scene_path));

        // 2) Işın bütçesi: dosya verildiyse ML ağırlıklarına göre, yoksa eşit
        const SampleBudget budget = opt.budget_path.empty()
            ? SampleBudget(opt.width, opt.height, opt.spp)
            : SampleBudget::from_csv(opt.budget_path, opt.width, opt.height, opt.spp, opt.max_spp);

        // 3) Render çekirdeğine (Fatih'in trace_ray'i) bağlayıcı lambda.
        //    Sampler resim koordinatı verir: px soldan sağa 0..W, py yukarıdan aşağı 0..H.
        //    Kitabın tuvali ise ortada (0,0) olan, y'si yukarı artan bir düzlem (Bölüm 1).
        //    canvas_to_viewport tam sayı aldığı için aynı formül (x · Vw/Cw, y · Vh/Ch, d)
        //    burada ondalıklı koordinatla uygulanır; böylece alt piksel konumları kaybolmaz.
        const double W = opt.width;
        const double H = opt.height;
        const Vec3 O = scene.camera;
        const int depth = 3;     // iç içe yansıma sınırı, kitaptaki gibi 3 (Bölüm 4)
        auto ray_dir = [&scene, W, H](float px, float py) {
            const double cx = px - W / 2;   // tuval x: sağa artar
            const double cy = H / 2 - py;   // tuval y: yukarı artar
            return Vec3{cx * scene.viewport_width / W, cy * scene.viewport_height / H, scene.d};
        };
        auto trace = [&scene, &ray_dir, O, depth](float px, float py) {
            return trace_ray(scene, O, ray_dir(px, py), 1, kInfinity, depth);
        };

        // 3a) ML için ilk geçiş: her pikselin merkezinden tek ışın; renk, uzaklık, normal ve küre
        //     numarası gbuffer.csv'ye yazılır (FORMAT.md bölüm 2). Python bundan skor üretir.
        if (!opt.gbuffer_path.empty()) {
            std::vector<FirstHit> gbuffer(static_cast<std::size_t>(opt.width) * opt.height);
            {
                ScopedTimer timer("Ilk gecis");
                #pragma omp parallel for schedule(dynamic, 4)
                for (int y = 0; y < opt.height; ++y) {
                    for (int x = 0; x < opt.width; ++x) {
                        gbuffer[static_cast<std::size_t>(y) * opt.width + x] =
                            first_hit(scene, O, ray_dir(x + 0.5f, y + 0.5f), depth);
                    }
                }
            }
            const std::filesystem::path dir = std::filesystem::path(opt.gbuffer_path).parent_path();
            if (!dir.empty()) std::filesystem::create_directories(dir);
            write_gbuffer_csv(opt.gbuffer_path, gbuffer, opt.width, opt.height);
            std::cout << "Yazildi: " << opt.gbuffer_path << "\n";
            return 0;
        }

        // 3b) Yalnızca hız ölçümü istendiyse onu yap ve çık
        if (opt.benchmark) {
            run_benchmark(opt, budget, trace);
            return 0;
        }

        // 4) Render (süre ölçülerek)
        Image image(opt.width, opt.height);
        {
            ScopedTimer timer("Render");
            render_image(image, budget, trace, opt.sampling);
        }

        // 5) Kaydet
        // Çıktı klasörü yoksa oluştur (ör. --out cikti/spp16.png -> "cikti" klasörü)
        const std::filesystem::path out_dir = std::filesystem::path(opt.out_path).parent_path();
        if (!out_dir.empty()) std::filesystem::create_directories(out_dir);

        const std::string base = strip_extension(opt.out_path);
        if (!image.write_png(opt.out_path))
            throw std::runtime_error("PNG yazilamadi: " + opt.out_path);
        std::cout << "Yazildi: " << opt.out_path << "\n";

        if (!opt.no_csv) {
            if (!image.write_csv(base + ".csv"))
                throw std::runtime_error("CSV yazilamadi: " + base + ".csv");
            std::cout << "Yazildi: " << base << ".csv\n";
        }

        if (opt.zoom.enabled) {
            const ZoomOptions& z = opt.zoom;
            const Image zoomed = image.crop(z.x, z.y, z.size, z.size).scaled(z.factor);
            if (!zoomed.write_png(base + "_zoom.png"))
                throw std::runtime_error("PNG yazilamadi: " + base + "_zoom.png");
            std::cout << "Yazildi: " << base << "_zoom.png\n";
        }

        std::cout << opt.width << "x" << opt.height
                  << " | ortalama " << budget.average() << " isin/piksel"
                  << " | toplam " << budget.total() << " isin\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Hata: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
