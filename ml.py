# Yalnızca ML eğitimi, tahmini ve eşit bütçe (uniform vs ML) MSE kıyaslaması.
# Kullanım: python3 ml.py  (veya ../raytracer/.venv/bin/python ml.py)

import subprocess
from pathlib import Path

import numpy as np
from PIL import Image
from sklearn.ensemble import RandomForestRegressor

ROOT = Path(__file__).resolve().parent
BIN = str(ROOT / "raytracer")
DATA = ROOT / "data"
OUT = ROOT / "out"
W, H = 600, 600               # varsayılan çıktı çözünürlüğü
TRAIN_W, TRAIN_H = 128, 128   # eğitim ve 256 ışınlı referans (hız için)
TRAIN_SEEDS = range(42, 82)   # 40 eğitim sahnesi
TEST_SEEDS = range(82, 92)    # 10 test sahnesi
BUDGET = 16
PIXELS_PER_SCENE = 6000
LUMA = np.array([0.2126, 0.7152, 0.0722])


def run_rt(*args):
    subprocess.run([BIN, *map(str, args)], check=True)


def load_rgb(path, w=W, h=H):
    return np.fromfile(path, dtype=np.float32).reshape(h, w, 3).astype(np.float64)


def load_gbuffer(path, w=W, h=H):
    return np.fromfile(path, dtype=np.float32).reshape(h, w, 8).astype(np.float64)


def neighbor(arr, dy, dx):
    h, w = arr.shape[:2]
    r = max(abs(dy), abs(dx))
    pad = [(r, r), (r, r)] + [(0, 0)] * (arr.ndim - 2)
    p = np.pad(arr, pad, mode="edge")
    return p[r + dy : r + dy + h, r + dx : r + dx + w]


def neighbors(arr, radius):
    return [neighbor(arr, dy, dx)
            for dy in range(-radius, radius + 1)
            for dx in range(-radius, radius + 1)
            if (dy, dx) != (0, 0)]


def compute_features(gb):
    color = np.clip(gb[..., :3], 0.0, 1.0)
    depth = gb[..., 3]
    normal = gb[..., 4:7]
    obj = gb[..., 7].astype(np.int32)
    hit = obj >= 0
    depth = np.where(hit, depth, 0.0)
    luma = color @ LUMA

    c_diffs, n_diffs, d_diffs, obj3 = [], [], [], []
    for nc, nn, nd, nh, no in zip(neighbors(color, 1), neighbors(normal, 1),
                                  neighbors(depth, 1), neighbors(hit, 1), neighbors(obj, 1)):
        c_diffs.append(np.mean(np.abs(color - nc), axis=2))
        n_diffs.append(1.0 - np.sum(normal * nn, axis=2))
        rel = np.abs(depth - nd) / (np.maximum(depth, nd) + 1e-9)
        d_diffs.append(np.where(hit & nh, rel, np.where(hit != nh, 1.0, 0.0)))
        obj3.append(obj != no)

    obj5 = [obj != no for no in neighbors(obj, 2)]
    luma_win = np.stack([luma] + neighbors(luma, 1))
    cols = [
        np.max(c_diffs, axis=0), np.mean(c_diffs, axis=0), np.std(luma_win, axis=0),
        np.max(n_diffs, axis=0), np.max(d_diffs, axis=0),
        np.mean(obj3, axis=0), np.mean(obj5, axis=0),
        luma, hit.astype(float), np.log1p(depth),
    ]
    return np.stack([c.ravel() for c in cols], axis=1)


def save_png(path, rgb):
    Image.fromarray((np.clip(rgb, 0.0, 1.0) * 255).round().astype(np.uint8)).save(path)


def per_pixel_se(a, b):
    return np.mean((np.clip(a, 0.0, 1.0) - np.clip(b, 0.0, 1.0)) ** 2, axis=2)


def main():
    DATA.mkdir(exist_ok=True)
    OUT.mkdir(exist_ok=True)
    rng = np.random.default_rng(0)

    # 1. Eğitim verisi üret ve yükle (128x128)
    print(f"Eğitim verisi üretiliyor ({len(TRAIN_SEEDS)} sahne, {TRAIN_W}x{TRAIN_H})...")
    xs, ys = [], []
    for s in TRAIN_SEEDS:
        gb_p, s4_p, s16_p, ref_p = [DATA / f"s{s}_{k}.bin" for k in ("gb", "4", "16", "256")]
        if not ref_p.exists():
            run_rt("gbuffer", s, TRAIN_W, TRAIN_H, gb_p)
            run_rt("render", s, TRAIN_W, TRAIN_H, 4, s4_p)
            run_rt("render", s, TRAIN_W, TRAIN_H, 16, s16_p)
            run_rt("render", s, TRAIN_W, TRAIN_H, 256, ref_p)
        ref = load_rgb(ref_p, TRAIN_W, TRAIN_H)
        gain = (per_pixel_se(load_rgb(s4_p, TRAIN_W, TRAIN_H), ref)
                - per_pixel_se(load_rgb(s16_p, TRAIN_W, TRAIN_H), ref)).ravel()
        x = compute_features(load_gbuffer(gb_p, TRAIN_W, TRAIN_H))
        idx = rng.choice(len(gain), PIXELS_PER_SCENE, replace=False)
        xs.append(x[idx])
        ys.append(gain[idx])

    # 2. RandomForest eğitimi
    print("Model eğitiliyor...")
    model = RandomForestRegressor(
        n_estimators=60, max_depth=12, min_samples_leaf=20, n_jobs=-1, random_state=0
    )
    model.fit(np.concatenate(xs), np.concatenate(ys))

    # 3. Eşit bütçe (B=16) ile MSE testi (128x128) + 600x600 görsel çıktılar
    print(f"\nTest ({len(TEST_SEEDS)} sahne, bütçe={BUDGET}):")
    u_mses, m_mses = [], []
    for s in TEST_SEEDS:
        gb_p, ref_p, u_p, w_p, m_p = [DATA / f"s{s}_{k}.bin" for k in ("gb", "256", "u", "w", "m")]
        if not ref_p.exists():
            run_rt("render", s, TRAIN_W, TRAIN_H, 256, ref_p)
        run_rt("render", s, TRAIN_W, TRAIN_H, BUDGET, u_p)
        run_rt("gbuffer", s, TRAIN_W, TRAIN_H, gb_p)

        pred = model.predict(compute_features(load_gbuffer(gb_p, TRAIN_W, TRAIN_H)))
        np.sqrt(np.maximum(pred, 0.0)).astype(np.float32).tofile(w_p)
        run_rt("budget", s, TRAIN_W, TRAIN_H, BUDGET - 1, w_p, m_p)

        ref = load_rgb(ref_p, TRAIN_W, TRAIN_H)
        u_mse = float(np.mean(per_pixel_se(load_rgb(u_p, TRAIN_W, TRAIN_H), ref)))
        m_mse = float(np.mean(per_pixel_se(load_rgb(m_p, TRAIN_W, TRAIN_H), ref)))
        u_mses.append(u_mse)
        m_mses.append(m_mse)
        print(f"  sahne {s}: Uniform MSE={u_mse:.3e} | ML MSE={m_mse:.3e} | iyileşme={u_mse / m_mse:.2f}x")

    print(f"\nOrtalama: Uniform MSE={np.mean(u_mses):.3e} | ML MSE={np.mean(m_mses):.3e} "
          f"| ortalama iyileşme={np.mean(u_mses) / np.mean(m_mses):.2f}x")

    # 4. Varsayılan 600x600 görsel çıktılar (kitap sahnesi + 10 test sahnesi)
    print(f"\n{W}x{H} görseller üretiliyor...")
    for name, s in [("kitap", 0), *[(f"sahne_{i}", i) for i in TEST_SEEDS]]:
        gb_p, u_p, w_p, m_p = [DATA / f"{name}_{W}_{k}.bin" for k in ("gb", "u", "w", "m")]
        run_rt("render", s, W, H, BUDGET, u_p)
        run_rt("gbuffer", s, W, H, gb_p)
        gb = load_gbuffer(gb_p, W, H)
        pred = model.predict(compute_features(gb))
        np.sqrt(np.maximum(pred, 0.0)).astype(np.float32).tofile(w_p)
        run_rt("budget", s, W, H, BUDGET - 1, w_p, m_p)
        save_png(OUT / f"{name}_1spp.png", gb[..., :3])
        save_png(OUT / f"{name}_uniform.png", load_rgb(u_p, W, H))
        save_png(OUT / f"{name}_ml.png", load_rgb(m_p, W, H))

    print(f"Görseller kaydedildi ({W}x{H}): {OUT}")


if __name__ == "__main__":
    main()
