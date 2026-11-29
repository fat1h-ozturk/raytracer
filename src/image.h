// image.h — Görüntüyü bellekte tutan ve dosyaya yazan sınıf
// Sahibi: Kerem Köken (Kişi 2)
#pragma once   // bu dosya bir derlemede birden fazla kez eklenirse yalnızca bir kez işlensin

#include <string>
#include <vector>

#include "vec3.h"   // Color türü: ekibin ortak rengi (Fatih'in vec3.h'si), Color = Vec3

// Renk: x = kırmızı, y = yeşil, z = mavi; 0.0 (karanlık) ile 1.0 (tam parlak) arası.
// FORMAT.md: renkler kırpılmadan tutulur (1'i geçebilir), kırpma yalnızca PNG yazarken yapılır.

// ŞABLON: her sayı türüyle çalışan kırpma fonksiyonu (float, int, double...)
// Şablonların gövdesi başlık dosyasında olmak zorunda, çünkü derleyici
// her tür için kodu kullanıldığı yerde üretir.
template <typename T>
T clamp_value(T value, T low, T high) {
    if (value < low)  return low;
    if (value > high) return high;
    return value;
}

class Image {
public:
    // Kurucu: width x height boyutunda, siyah bir görüntü
    Image(int width, int height);

    int width()  const { return width_; }
    int height() const { return height_; }

    void set(int x, int y, const Color& c);
    const Color& get(int x, int y) const;

    // Göz için: 8 bitlik PNG (0-255'e yuvarlanır, hassasiyet kaybolur)
    bool write_png(const std::string& path) const;

    // Python için: float değerler kayıpsız yazılır
    // Sütunlar: x,y,r,g,b  (kesin düzen FORMAT.md'de ekipçe sabitlenecek)
    bool write_csv(const std::string& path) const;

    // Demo için: (x, y) köşesinden başlayan w x h'lik parçayı kesip yeni bir Image döndürür
    Image crop(int x, int y, int w, int h) const;

    // Demo için: her pikseli factor x factor'lük bir kareye büyütür (yumuşatmadan),
    // böylece yakınlaştırınca tırtıklar net görünür
    Image scaled(int factor) const;

private:
    // (x, y) -> tek boyutlu dizideki sıra
    int index(int x, int y) const { return y * width_ + x; }

    int width_;
    int height_;
    std::vector<Color> pixels_;   // belleği vector yönetir -> RAII, elle delete yok
};
