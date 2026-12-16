# metrics.py — görüntü hata ölçüleri
# Sahibi: Ahmet Burak Kaynak (Kişi 4)

import numpy as np


def per_pixel_se(img, ref):
    """Piksel başına karesel hata (3 kanalın ortalaması): (H, W, 3) -> (H, W)."""
    img = np.asarray(img, dtype=float)
    ref = np.asarray(ref, dtype=float)
    if img.shape != ref.shape:
        raise ValueError(f"boyutlar farkli: {img.shape} ve {ref.shape}")
    return np.mean((img - ref) ** 2, axis=2)


def mse(img, ref):
    """Ortalama kare hata. FORMAT.md'ye göre kırpılmamış float değerlerle hesaplanır."""
    return float(np.mean(per_pixel_se(img, ref)))
