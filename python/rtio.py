# rtio.py — C++ tarafının yazdığı CSV görüntüleri okur
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
# Format: FORMAT.md bölüm 3 -> x,y,r,g,b (samples sütunu varsa yok sayılır)

import numpy as np


def read_image_csv(path):
    """CSV görüntüyü (H, W, 3) boyutlu numpy dizisine okur. img[y, x] = (r, g, b)"""
    with open(path, encoding="utf-8") as f:
        header = f.readline().strip().split(",")
        for col in ("x", "y", "r", "g", "b"):
            if col not in header:
                raise ValueError(f"{path}: '{col}' sutunu yok")
        data = np.loadtxt(f, delimiter=",", ndmin=2)

    x = data[:, header.index("x")].astype(int)
    y = data[:, header.index("y")].astype(int)
    w, h = x.max() + 1, y.max() + 1
    if len(data) != w * h:
        raise ValueError(f"{path}: {w}x{h} goruntu icin {w * h} satir olmali, {len(data)} var")

    img = np.zeros((h, w, 3))
    # satır sırasına güvenmeden her pikseli kendi yerine koy
    img[y, x] = data[:, [header.index("r"), header.index("g"), header.index("b")]]
    return img
