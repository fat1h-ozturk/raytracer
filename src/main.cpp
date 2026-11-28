// Liste 2-2: ana döngü. Kitabın sahnesini çizip PPM resim dosyası olarak kaydeder.
// Kullanım: ./raytracer [genişlik] [yükseklik] [çıktı.ppm]

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "raytracer.h"

int main(int argc, char** argv) {
    const int Cw = argc > 1 ? std::atoi(argv[1]) : 600;
    const int Ch = argc > 2 ? std::atoi(argv[2]) : 600;
    const std::string out = argc > 3 ? argv[3] : "output.ppm";

    const Scene scene = book_scene();
    std::vector<unsigned char> image(static_cast<size_t>(Cw) * Ch * 3);

    const Vec3 O{0, 0, 0};
    for (int x = -Cw / 2; x < Cw / 2; ++x) {
        for (int y = -Ch / 2; y < Ch / 2; ++y) {
            const Vec3 D = canvas_to_viewport(scene, Cw, Ch, x, y);
            const Color color = trace_ray(scene, O, D, 1, kInfinity);

            // PutPixel (Bölüm 1): tuvalde (0,0) ortada ve y yukarı artar;
            // resim dosyasında (0,0) sol üstte ve satırlar aşağı artar.
            const int sx = Cw / 2 + x;
            const int sy = Ch / 2 - y - 1;
            const size_t i = (static_cast<size_t>(sy) * Cw + sx) * 3;
            image[i + 0] = static_cast<unsigned char>(color.x * 255);
            image[i + 1] = static_cast<unsigned char>(color.y * 255);
            image[i + 2] = static_cast<unsigned char>(color.z * 255);
        }
    }

    std::ofstream f(out, std::ios::binary);
    if (!f) {
        std::fprintf(stderr, "Dosya açılamadı: %s\n", out.c_str());
        return 1;
    }
    f << "P6\n" << Cw << ' ' << Ch << "\n255\n";
    f.write(reinterpret_cast<const char*>(image.data()), static_cast<std::streamsize>(image.size()));
    std::printf("%s yazıldı (%dx%d)\n", out.c_str(), Cw, Ch);
    return 0;
}
