#include "gbuffer.h"

#include <cstdio>
#include <memory>
#include <stdexcept>

void write_gbuffer_csv(const std::string& path, const std::vector<FirstHit>& gbuffer, int width, int height) {
    if (gbuffer.size() != static_cast<std::size_t>(width) * height) {
        throw std::invalid_argument("gbuffer boyutu cozunurlukle uyusmuyor");
    }
    // RAII: dosya, fonksiyondan nasıl çıkılırsa çıkılsın (exception dahil) kapanır
    std::unique_ptr<std::FILE, int (*)(std::FILE*)> f(std::fopen(path.c_str(), "w"), &std::fclose);
    if (!f) throw std::runtime_error("Dosyaya yazilamadi: " + path);

    std::fputs("x,y,r,g,b,depth,nx,ny,nz,object_id\n", f.get());
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const FirstHit& g = gbuffer[static_cast<std::size_t>(y) * width + x];
            std::fprintf(f.get(), "%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d\n", x, y, g.color.x, g.color.y,
                         g.color.z, g.depth, g.normal.x, g.normal.y, g.normal.z, g.object_id);
        }
    }
}
