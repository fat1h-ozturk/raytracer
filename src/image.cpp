// image.cpp — Image sınıfının fonksiyonlarının gövdeleri
#include "image.h"

#include <cassert>
#include <fstream>
#include <stdexcept>

// stb_image_write'ın kodu projede YALNIZCA bu dosyada üretilir
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// Boyutları bellek ayrılmadan ÖNCE kontrol eder.
// (Kontrol kurucunun gövdesinde olsaydı, ör. -1 genişlik vector'a dev bir sayı olarak
//  gider ve hata mesajımız yerine bellek hatası alırdık.)
static size_t checked_pixel_count(int width, int height) {
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("Image boyutlari pozitif olmali");
    return static_cast<size_t>(width) * static_cast<size_t>(height);
}

Image::Image(int width, int height)
    : width_(width), height_(height), pixels_(checked_pixel_count(width, height)) {}

void Image::set(int x, int y, const Color& c) {
    assert(x >= 0 && x < width_ && y >= 0 && y < height_);   // hata ayıklarken sınır kontrolü
    pixels_[index(x, y)] = c;
}

const Color& Image::get(int x, int y) const {
    assert(x >= 0 && x < width_ && y >= 0 && y < height_);
    return pixels_[index(x, y)];
}

// 0.0-1.0 arası rengi 0-255 arası bayta çevirir
static unsigned char to_byte(double v) {
    return static_cast<unsigned char>(clamp_value(v, 0.0, 1.0) * 255.0 + 0.5);
}

bool Image::write_png(const std::string& path) const {
    // PNG için her piksel 3 bayt: R, G, B
    std::vector<unsigned char> bytes(pixels_.size() * 3);
    for (size_t i = 0; i < pixels_.size(); ++i) {
        bytes[i * 3 + 0] = to_byte(pixels_[i].x);
        bytes[i * 3 + 1] = to_byte(pixels_[i].y);
        bytes[i * 3 + 2] = to_byte(pixels_[i].z);
    }
    // son parametre: bir satırın kaç bayt olduğu (stride)
    return stbi_write_png(path.c_str(), width_, height_, 3, bytes.data(), width_ * 3) != 0;
}

bool Image::write_csv(const std::string& path) const {
    std::ofstream file(path);   // RAII: dosya burada açılır...
    if (!file) return false;

    file << "x,y,r,g,b\n";
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const Color& c = get(x, y);
            file << x << ',' << y << ',' << c.x << ',' << c.y << ',' << c.z << '\n';
        }
    }
    return static_cast<bool>(file);   // yazma sırasında hata olduysa false
}                                     // ...ve burada kendiliğinden kapanır

Image Image::crop(int x, int y, int w, int h) const {
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > width_ || y + h > height_)
        throw std::out_of_range("crop: kesilecek bolge goruntunun disina tasiyor");

    Image result(w, h);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i)
            result.set(i, j, get(x + i, y + j));
    return result;
}

Image Image::scaled(int factor) const {
    if (factor < 1) throw std::invalid_argument("scaled: kat en az 1 olmali");

    Image result(width_ * factor, height_ * factor);
    for (int y = 0; y < result.height(); ++y)
        for (int x = 0; x < result.width(); ++x)
            result.set(x, y, get(x / factor, y / factor));   // tam sayı bölmesi: en yakın piksel
    return result;
}
