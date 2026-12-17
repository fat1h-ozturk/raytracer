// 3 boyutlu vektör. Aynı tip hem nokta (O, C, P) hem vektör (D, CO) için kullanılır.
// Kitap: Computer Graphics from Scratch, Ek "Linear Algebra".
#pragma once

#include <cmath>

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

// A + B, A − B
inline Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

// −V  (ters yön)
inline Vec3 operator-(const Vec3& v) { return {-v.x, -v.y, -v.z}; }

// t · D  (sayı ile vektör çarpımı)
inline Vec3 operator*(double k, const Vec3& v) { return {k * v.x, k * v.y, k * v.z}; }

// ⟨A, B⟩  iç çarpım (dot product)
inline double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// |V| = √⟨V, V⟩  vektörün uzunluğu
inline double length(const Vec3& v) { return std::sqrt(dot(v, v)); }

// Renk de üç sayıdır (kırmızı, yeşil, mavi). Kitaptaki 0–255 değerleri burada 0–1 aralığında.
using Color = Vec3;
