# plots.py — sonuç grafikleri
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
#
# Şimdilik: örnek sayısı - hata grafiği.
# Klasörde spp_1.csv ... spp_16.csv ve ref_256.csv olmalı. Repo kökünden:
#   mkdir -p data/out/book
#   for n in 1 2 4 8 16; do ./build/raytracer --width 128 --height 128 --spp $n --out data/out/book/spp_$n.png; done
#   ./build/raytracer --width 128 --height 128 --spp 256 --out data/out/book/ref_256.png
#   python3 python/plots.py data/out/book

import sys
from pathlib import Path

import matplotlib.pyplot as plt

from metrics import mse
from rtio import read_image_csv

SPP = [1, 2, 4, 8, 16]


def plot_mse_vs_spp(spp, errors, out_path):
    plt.figure(figsize=(6, 4))
    plt.plot(spp, errors, "o-", label="MSE")
    # karşılaştırma için 1/N eğrisi (örnek sayısı 2 katına çıkınca hata yarıya iner)
    plt.plot(spp, [errors[0] / n for n in spp], "--", color="gray", label="1/N")
    plt.xscale("log", base=2)
    plt.yscale("log")
    plt.xticks(spp, [str(n) for n in spp])
    plt.minorticks_off()
    plt.xlabel("Örnek / piksel (spp)")
    plt.ylabel("MSE (256 spp referansa göre)")
    plt.title("Örnek sayısı - hata")
    plt.grid(alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(out_path, dpi=150)
    plt.close()


def main():
    if len(sys.argv) != 2:
        print("Kullanim: python3 plots.py KLASOR")
        return 1

    folder = Path(sys.argv[1])
    ref = read_image_csv(folder / "ref_256.csv")
    errors = [mse(read_image_csv(folder / f"spp_{n}.csv"), ref) for n in SPP]

    print("spp   MSE")
    for n, e in zip(SPP, errors):
        print(f"{n:<5} {e:.4e}")

    out = folder / "mse_vs_spp.png"
    plot_mse_vs_spp(SPP, errors, out)
    print("Yazildi:", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
