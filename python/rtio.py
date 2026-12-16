# rtio.py — C++ tarafının yazdığı CSV dosyalarını okur, skor dosyasını yazar
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
# Formatlar: FORMAT.md bölüm 2 (gbuffer), 3 (görüntü), 4 (skor)

from typing import NamedTuple

import numpy as np


def _read_pixels(path, columns):
    """CSV'deki istenen sütunları (H, W, len(columns)) dizisine koyar. arr[y, x] = o pikselin değerleri"""
    with open(path, encoding="utf-8") as f:
        header = f.readline().strip().split(",")
        for col in ("x", "y", *columns):
            if col not in header:
                raise ValueError(f"{path}: '{col}' sutunu yok")
        data = np.loadtxt(f, delimiter=",", ndmin=2)

    x = data[:, header.index("x")].astype(int)
    y = data[:, header.index("y")].astype(int)
    w, h = x.max() + 1, y.max() + 1
    if len(data) != w * h:
        raise ValueError(f"{path}: {w}x{h} goruntu icin {w * h} satir olmali, {len(data)} var")

    arr = np.zeros((h, w, len(columns)))
    # satır sırasına güvenmeden her pikseli kendi yerine koy
    arr[y, x] = data[:, [header.index(c) for c in columns]]
    return arr


def read_image_csv(path):
    """CSV görüntüyü (H, W, 3) boyutlu numpy dizisine okur. img[y, x] = (r, g, b)"""
    return _read_pixels(path, ("r", "g", "b"))


class GBuffer(NamedTuple):
    rgb: np.ndarray        # (H, W, 3) ilk geçiş rengi
    depth: np.ndarray      # (H, W) uzaklık; çarpma yoksa -1
    normal: np.ndarray     # (H, W, 3) birim normal; çarpma yoksa 0
    object_id: np.ndarray  # (H, W) küre numarası; çarpma yoksa -1


def read_gbuffer(path):
    """İlk geçiş dosyasını (gbuffer.csv) okur."""
    a = _read_pixels(path, ("r", "g", "b", "depth", "nx", "ny", "nz", "object_id"))
    return GBuffer(rgb=a[..., 0:3], depth=a[..., 3], normal=a[..., 4:7], object_id=a[..., 7].astype(int))


def write_scores(path, scores):
    """(H, W) skor haritasını x,y,score biçiminde yazar; C++ bunu --budget ile okur."""
    h, w = scores.shape
    ys, xs = np.mgrid[0:h, 0:w]
    table = np.column_stack([xs.ravel(), ys.ravel(), np.maximum(scores.ravel(), 0.0)])
    np.savetxt(path, table, delimiter=",", header="x,y,score", comments="", fmt=["%d", "%d", "%.6f"])
