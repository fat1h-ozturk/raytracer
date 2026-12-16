# train.py — ML modelinin eğitimi
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
#
# Her eğitim örneği bir pikseldir.
#   Girdi: ilk geçişten çıkarılan 10 özellik (features.py)
#   Hedef: piksele 4 yerine 16 ışın verince referansa göre karesel hatanın ne kadar azaldığı,
#          yani "bu piksele ek ışın vermenin faydası"
# Eğitim, doğrulama ve test farklı sahnelerdir; bir sahnenin pikselleri iki kümeye bölünmez.
# Model ayarı doğrulama sahnelerinde seçilir; test sahneleri burada hiç kullanılmaz.
#
# Önce (repo kökünden): ./build/run_experiments --count 60 --width 128 --height 128 --out-dir data/out
# Kullanım:             python3 python/train.py --train 1-40 --val 41-50

import argparse
import json
import time
from pathlib import Path

import joblib
import numpy as np
from sklearn.ensemble import RandomForestRegressor
from sklearn.metrics import r2_score

from features import FEATURE_NAMES, compute_features
from metrics import per_pixel_se
from rtio import read_gbuffer, read_image_csv

PIXELS_PER_SCENE = 6000  # her sahneden rastgele seçilen piksel (bellek ve süre için)
CANDIDATES = [           # doğrulama sahnelerinde denenen ayarlar
    {"max_depth": 8, "min_samples_leaf": 20},
    {"max_depth": 12, "min_samples_leaf": 20},
    {"max_depth": 16, "min_samples_leaf": 40},
]


def scene_dir(data, scene_id):
    return Path(data) / "out" / f"scene_{scene_id:04d}"


def scene_samples(data, scene_id, rng):
    """Bir sahnenin (özellikler, hedef) çiftleri. rng verilirse piksel alt kümesi seçilir."""
    d = scene_dir(data, scene_id)
    ref = read_image_csv(d / "ref_256.csv")
    gain = per_pixel_se(read_image_csv(d / "spp_4.csv"), ref) - per_pixel_se(read_image_csv(d / "spp_16.csv"), ref)
    x = compute_features(read_gbuffer(d / "gbuffer.csv"))
    y = gain.ravel()
    if rng is not None and len(y) > PIXELS_PER_SCENE:
        idx = rng.choice(len(y), PIXELS_PER_SCENE, replace=False)
        x, y = x[idx], y[idx]
    return x, y


def load_split(data, ids, rng):
    parts = [scene_samples(data, i, rng) for i in ids]
    return np.concatenate([p[0] for p in parts]), np.concatenate([p[1] for p in parts])


def train(data, train_ids, val_ids, model_path, seed=0):
    rng = np.random.default_rng(seed)
    x_train, y_train = load_split(data, train_ids, rng)
    x_val, y_val = load_split(data, val_ids, rng)

    results, best = [], None
    t0 = time.perf_counter()
    for params in CANDIDATES:
        model = RandomForestRegressor(n_estimators=60, n_jobs=-1, random_state=seed, **params)
        model.fit(x_train, y_train)
        score = r2_score(y_val, model.predict(x_val))
        results.append({**params, "val_r2": round(float(score), 4)})
        if best is None or score > best[0]:
            best = (score, params, model)
    train_seconds = time.perf_counter() - t0

    _, params, model = best
    model_path = Path(model_path)
    model_path.parent.mkdir(parents=True, exist_ok=True)
    joblib.dump(model, model_path)

    meta = {
        "train_scenes": f"{train_ids[0]}-{train_ids[-1]}",
        "val_scenes": f"{val_ids[0]}-{val_ids[-1]}",
        "train_pixels": int(len(y_train)),
        "val_pixels": int(len(y_val)),
        "candidates": results,
        "chosen": params,
        "train_seconds_all_candidates": round(train_seconds, 2),
        "feature_importances": dict(zip(FEATURE_NAMES, (round(float(v), 4) for v in model.feature_importances_))),
    }
    model_path.with_suffix(".json").write_text(json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8")
    return meta


def parse_range(text):
    lo, hi = (int(v) for v in text.split("-"))
    return list(range(lo, hi + 1))


def main():
    p = argparse.ArgumentParser(description="RandomForest modelini eğitir.")
    p.add_argument("--data", default="data")
    p.add_argument("--train", type=parse_range, required=True, help="ör. 1-40")
    p.add_argument("--val", type=parse_range, required=True, help="ör. 41-50")
    p.add_argument("--model", default="models/rf.joblib")
    p.add_argument("--seed", type=int, default=0)
    args = p.parse_args()
    meta = train(args.data, args.train, args.val, args.model, args.seed)
    print(json.dumps(meta, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
