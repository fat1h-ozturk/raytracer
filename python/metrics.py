# metrics.py — görüntü hata ölçüleri
# Sahibi: Ahmet Burak Kaynak (Kişi 4)

import numpy as np


def mse(img, ref):
    """Ortalama kare hata. FORMAT.md'ye göre kırpılmamış float değerlerle hesaplanır."""
    img = np.asarray(img, dtype=float)
    ref = np.asarray(ref, dtype=float)
    if img.shape != ref.shape:
        raise ValueError(f"boyutlar farkli: {img.shape} ve {ref.shape}")
    return float(np.mean((img - ref) ** 2))
