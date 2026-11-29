// timer.h — Süre ölçümü (std::chrono)
// Sahibi: Kerem Köken (Kişi 2)
#pragma once

#include <chrono>
#include <iostream>
#include <string>

// Elle kullanılan kronometre: istediğin an elapsed() ile süreyi sorarsın.
class Timer {
public:
    Timer() : start_(Clock::now()) {}

    void reset() { start_ = Clock::now(); }

    double elapsed_seconds() const {
        return std::chrono::duration<double>(Clock::now() - start_).count();
    }

private:
    // steady_clock: bilgisayarın saati değiştirilse bile geri gitmez, ölçüm için doğru seçim
    using Clock = std::chrono::steady_clock;
    Clock::time_point start_;
};

// RAII kronometre: oluşturulunca başlar, kapsamdan çıkınca süreyi kendisi yazdırır.
//   {
//       ScopedTimer t("Render");
//       ...
//   }   // <- burada "Render: 0.42 sn" yazılır
class ScopedTimer {
public:
    explicit ScopedTimer(std::string label) : label_(std::move(label)) {}

    ~ScopedTimer() {
        std::cout << label_ << ": " << timer_.elapsed_seconds() << " sn\n";
    }

    // Kopyalanmasını engelle: iki kopya olursa süre iki kez yazdırılırdı
    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    std::string label_;
    Timer timer_;
};
