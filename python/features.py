# features.py — ilk geçişten (gbuffer) piksel başına özellikler ve kurallı skor
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
#
# Fikir: ek ışın en çok, bir pikselin içinde birden fazla şeyin göründüğü yerde işe yarar:
# küre kenarları, gölge sınırları, yansımadaki kenarlar. Bu yerler ilk geçişte komşu pikseller
# arasındaki farklarla kendini belli eder. Özellikler yalnız ilk geçişten gelir; yeni bir sahnede
# tahmin için referans görüntü gerekmez.

import numpy as np

FEATURE_NAMES = [
    "color_diff_max",      # 8 komşuya göre en büyük renk farkı
    "color_diff_mean",     # 8 komşuya göre ortalama renk farkı
    "luma_std",            # 3x3 penceredeki parlaklık standart sapması
    "normal_diff_max",     # 8 komşuya göre en büyük normal farkı (1 - <N, N'>)
    "depth_diff_max",      # 8 komşuya göre en büyük göreli uzaklık farkı
    "object_edge_3x3",     # 8 komşudan başka kürede olanların oranı
    "object_edge_5x5",     # 24 komşudan başka kürede olanların oranı
    "luma",                # pikselin parlaklığı
    "hit",                 # ışın bir küreye çarptı mı
    "log_depth",           # log(1 + uzaklık); çarpma yoksa 0
]

_LUMA = np.array([0.2126, 0.7152, 0.0722])


def _neighbor(arr, dy, dx):
    """Her pikselin (dy, dx) yönündeki komşusu. Görüntünün kenarında komşu yerine en yakın kenar pikseli."""
    h, w = arr.shape[:2]
    r = max(abs(dy), abs(dx))
    pad = [(r, r), (r, r)] + [(0, 0)] * (arr.ndim - 2)
    padded = np.pad(arr, pad, mode="edge")
    return padded[r + dy : r + dy + h, r + dx : r + dx + w]


def _neighbors(arr, radius):
    """Merkez hariç (2·radius+1)² - 1 komşunun hepsi."""
    return [_neighbor(arr, dy, dx)
            for dy in range(-radius, radius + 1) for dx in range(-radius, radius + 1) if (dy, dx) != (0, 0)]


def compute_features(gb):
    """(H·W, 10) özellik matrisi; satır sırası FORMAT.md'deki piksel sırasıyla aynı (önce y, sonra x)."""
    color = np.clip(gb.rgb, 0.0, 1.0)
    luma = color @ _LUMA
    hit = gb.object_id >= 0
    depth = np.where(hit, gb.depth, 0.0)

    color_diffs, normal_diffs, depth_diffs, obj3 = [], [], [], []
    for nc, nn, nd, nh, no in zip(_neighbors(color, 1), _neighbors(gb.normal, 1), _neighbors(depth, 1),
                                  _neighbors(hit, 1), _neighbors(gb.object_id, 1)):
        color_diffs.append(np.mean(np.abs(color - nc), axis=2))
        normal_diffs.append(1.0 - np.sum(gb.normal * nn, axis=2))
        # göreli uzaklık farkı; yalnız biri bir küreye çarpmışsa en büyük fark (1)
        rel = np.abs(depth - nd) / (np.maximum(depth, nd) + 1e-9)
        depth_diffs.append(np.where(hit & nh, rel, np.where(hit != nh, 1.0, 0.0)))
        obj3.append(gb.object_id != no)

    obj5 = [gb.object_id != no for no in _neighbors(gb.object_id, 2)]
    luma_windows = np.stack([luma] + _neighbors(luma, 1))

    columns = [
        np.max(color_diffs, axis=0),
        np.mean(color_diffs, axis=0),
        np.std(luma_windows, axis=0),
        np.max(normal_diffs, axis=0),
        np.max(depth_diffs, axis=0),
        np.mean(obj3, axis=0),
        np.mean(obj5, axis=0),
        luma,
        hit.astype(float),
        np.log1p(depth),
    ]
    return np.stack([c.ravel() for c in columns], axis=1)


def rule_scores(gb):
    """Kurallı yöntem (FORMAT.md bölüm 4): 4 komşudaki en büyük renk farkı + (bir komşu başka küredeyse 1)."""
    color = np.clip(gb.rgb, 0.0, 1.0)
    diffs = []
    edge = np.zeros(gb.object_id.shape, dtype=bool)
    for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
        diffs.append(np.mean(np.abs(color - _neighbor(color, dy, dx)), axis=2))
        edge |= gb.object_id != _neighbor(gb.object_id, dy, dx)
    return np.max(diffs, axis=0) + edge
