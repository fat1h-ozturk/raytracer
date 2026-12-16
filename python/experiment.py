# experiment.py — eşit bütçeyle üç yöntemin karşılaştırması: sabit, kurallı, ML
# Sahibi: Ahmet Burak Kaynak (Kişi 4)
#
# Eşit bütçe kuralı: her yöntemde piksel başına ortalama B kamera ışını.
#   sabit:         --spp B
#   kurallı ve ML: ilk geçiş (1 ışın) + skora göre dağıtılan B-1 ışın (--budget)
# Toplam ışın sayısı her çalıştırmada denetlenir.
#
# Önce train.py'deki adımlar. Kullanım (repo kökünden): python3 python/experiment.py --test 51-60

import argparse
import csv
import re
import statistics
import time
from pathlib import Path
import subprocess

import joblib

from features import rule_scores
from metrics import mse
from plots import LABELS, plot_budget_curve, plot_relative_mse
from predict import predict_scores
from rtio import read_gbuffer, read_image_csv, write_scores
from train import parse_range, scene_dir

BUDGETS = [4, 8, 16]
MAIN_BUDGET = 16  # kare sayı: sabit örnekleme tam ızgara kullanır, karşılaştırma ona karşı en zor hâlinde
METHODS = ["uniform", "rule", "ml"]
MAX_SPP = 64


def raytracer(*args):
    """C++ programını çalıştırır, ekrana yazdıklarını döndürür. Hata olursa exception."""
    cmd = ["build/raytracer", *map(str, args)]
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def seconds(out, label):
    return float(re.search(rf"{label}: ([0-9.e+-]+) sn", out).group(1))


def run_scene(i, model, args):
    d = scene_dir(args.data, i)
    n = args.width * args.height
    common = ["--scene", Path(args.data) / "scenes" / f"scene_{i:04d}.txt",
              "--width", args.width, "--height", args.height]
    ref = read_image_csv(d / "ref_256.csv")

    # İlk geçiş ve iki skor haritası (sahne başına bir kez; bütün bütçelerde aynısı kullanılır)
    t_first = seconds(raytracer(*common, "--gbuffer", d / "gbuffer.csv"), "Ilk gecis") * 1000
    t0 = time.perf_counter()
    write_scores(d / "score_rule.csv", rule_scores(read_gbuffer(d / "gbuffer.csv")))
    t_score = {"uniform": 0.0, "rule": (time.perf_counter() - t0) * 1000,
               "ml": predict_scores(model, d / "gbuffer.csv", d / "score_ml.csv")}

    rows = []
    for b in BUDGETS:
        for m in METHODS:
            png = d / f"final_{m}_{b}.png"
            if m == "uniform":
                out = raytracer(*common, "--spp", b, "--out", png)
                first = 0.0
            else:
                out = raytracer(*common, "--spp", b - 1, "--budget", d / f"score_{m}.csv",
                                "--max-spp", MAX_SPP, "--out", png)
                first = t_first
            camera_rays = int(re.search(r"toplam (\d+) isin", out).group(1)) + (n if first else 0)
            assert camera_rays == b * n, f"sahne {i}, {m}: {camera_rays} isin, beklenen {b * n}"
            render = seconds(out, "Render") * 1000
            rows.append({"scene_id": i, "method": m, "budget": b, "camera_rays": camera_rays,
                         "mse": mse(read_image_csv(png.with_suffix(".csv")), ref),
                         "t_first_ms": round(first, 2), "t_score_ms": round(t_score[m], 2),
                         "t_render_ms": round(render, 2), "t_total_ms": round(first + t_score[m] + render, 2)})
    return rows


def summarize(rows, test_ids, out_dir):
    out_dir.mkdir(parents=True, exist_ok=True)
    with open(out_dir / "results.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)

    def pick(m, b):
        return {r["scene_id"]: r for r in rows if r["method"] == m and r["budget"] == b}

    curve = {m: [statistics.fmean(r["mse"] for r in pick(m, b).values()) for b in BUDGETS] for m in METHODS}
    md = ["# Sonuçlar", "",
          f"Test sahneleri {test_ids[0]}–{test_ids[-1]}. Oran: sahne başına MSE(yöntem) / MSE(sabit), "
          "sahneler üzerinden geometrik ortalama (1'in altı sabitten iyi).", "",
          "| Bütçe | " + " | ".join(f"MSE {LABELS[m]}" for m in METHODS) + " | Oran kurallı | Oran ML | ML < kurallı |",
          "|---|" + "---|" * (len(METHODS) + 3)]
    ratios = {}
    for k, b in enumerate(BUDGETS):
        u, r, ml = pick("uniform", b), pick("rule", b), pick("ml", b)
        ratio = {m: [pick(m, b)[i]["mse"] / u[i]["mse"] for i in test_ids] for m in ("rule", "ml")}
        if b == MAIN_BUDGET:
            ratios = ratio
        wins = sum(ml[i]["mse"] < r[i]["mse"] for i in test_ids)
        md.append(f"| {b} | " + " | ".join(f"{curve[m][k]:.3e}" for m in METHODS)
                  + f" | {statistics.geometric_mean(ratio['rule']):.3f} | {statistics.geometric_mean(ratio['ml']):.3f}"
                  + f" | {wins}/{len(test_ids)} |")

    md += ["", f"Ortalama süre (ms), bütçe {MAIN_BUDGET}:", "",
           "| Yöntem | İlk geçiş | Skor | Render | Toplam |", "|---|---|---|---|---|"]
    for m in METHODS:
        t = pick(m, MAIN_BUDGET).values()
        md.append(f"| {LABELS[m]} | " + " | ".join(
            f"{statistics.fmean(r[k] for r in t):.1f}" for k in ("t_first_ms", "t_score_ms", "t_render_ms", "t_total_ms")) + " |")

    (out_dir / "RESULTS.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    plot_budget_curve(BUDGETS, curve, out_dir / "budget_curve.png")
    plot_relative_mse(test_ids, ratios, MAIN_BUDGET, out_dir / "relative_mse.png")
    print("\n".join(md))


def main():
    p = argparse.ArgumentParser(description="Eşit bütçeyle sabit, kurallı ve ML örneklemeyi karşılaştırır.")
    p.add_argument("--data", default="data")
    p.add_argument("--test", type=parse_range, required=True, help="ör. 51-60")
    p.add_argument("--model", default="models/rf.joblib")
    p.add_argument("--width", type=int, default=128)
    p.add_argument("--height", type=int, default=128)
    p.add_argument("--out", default="results")
    args = p.parse_args()

    model = joblib.load(args.model)
    rows = []
    for i in args.test:
        print(f"[sahne {i}]", flush=True)
        rows += run_scene(i, model, args)
    summarize(rows, args.test, Path(args.out))


if __name__ == "__main__":
    main()
