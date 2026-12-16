# predict.py — eğitilmiş modelle skor haritası (score_ml.csv) üretir
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
#
# Model, piksele ek ışın vermenin hatayı ne kadar azaltacağını (v) tahmin eder. Skor olarak √v kullanılır:
# bir pikselin hatası yaklaşık v / n ile azalır; sabit bütçe (Σ n = B) altında toplam hatayı en aza
# indiren dağıtım n ∝ √v'dir (Lagrange çarpanı). C++ ışınları skorla orantılı dağıttığı için skor = √v.
#
# Kullanım: python3 python/predict.py --gbuffer gbuffer.csv --out score_ml.csv

import argparse
import sys
import time
from pathlib import Path

import joblib
import numpy as np

from features import compute_features
from rtio import read_gbuffer, write_scores


def predict_scores(model, gbuffer_path, out_path):
    """Skor dosyasını yazar; okuma + özellik + tahmin + yazma süresini (ms) döndürür."""
    t0 = time.perf_counter()
    gb = read_gbuffer(gbuffer_path)
    gain = model.predict(compute_features(gb)).reshape(gb.depth.shape)
    write_scores(out_path, np.sqrt(np.maximum(gain, 0.0)))
    return (time.perf_counter() - t0) * 1000.0


def main():
    p = argparse.ArgumentParser(description="ML skor haritası üretir.")
    p.add_argument("--gbuffer", required=True)
    p.add_argument("--model", default="models/rf.joblib")
    p.add_argument("--out", required=True)
    args = p.parse_args()
    if not Path(args.model).exists():
        sys.exit(f"Model bulunamadi: {args.model}. Once train.py calistirilmali.")
    ms = predict_scores(joblib.load(args.model), args.gbuffer, args.out)
    print(f"Yazildi: {args.out} ({ms:.1f} ms)")


if __name__ == "__main__":
    main()
