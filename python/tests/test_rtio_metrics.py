# rtio.py, metrics.py ve features.py testleri
# Çalıştırma (repo kökünden): python3 -m unittest discover -s python/tests

import os
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from features import FEATURE_NAMES, compute_features, rule_scores  # noqa: E402
from metrics import mse, per_pixel_se  # noqa: E402
from rtio import GBuffer, read_gbuffer, read_image_csv, write_scores  # noqa: E402


def write_temp_csv(text):
    f = tempfile.NamedTemporaryFile("w", suffix=".csv", delete=False)
    f.write(text)
    f.close()
    return f.name


class TestRtio(unittest.TestCase):
    def test_piksel_yerleri(self):
        # 2x2 görüntü, satırlar karışık sırada
        path = write_temp_csv("x,y,r,g,b\n1,1,0.4,0.5,0.6\n0,0,0.1,0.2,0.3\n1,0,0,0,0\n0,1,0,0,0\n")
        img = read_image_csv(path)
        os.remove(path)
        self.assertEqual(img.shape, (2, 2, 3))
        self.assertEqual(list(img[0, 0]), [0.1, 0.2, 0.3])
        self.assertEqual(list(img[1, 1]), [0.4, 0.5, 0.6])

    def test_eksik_sutun(self):
        path = write_temp_csv("x,y,r,g\n0,0,1,1\n")
        with self.assertRaises(ValueError):
            read_image_csv(path)
        os.remove(path)


class TestMse(unittest.TestCase):
    def test_ayni_goruntu(self):
        img = np.random.rand(4, 4, 3)
        self.assertEqual(mse(img, img), 0.0)

    def test_bilinen_deger(self):
        # 2x2x3 = 12 değerden sadece biri 1 farklı -> 1/12
        ref = np.zeros((2, 2, 3))
        img = ref.copy()
        img[1, 0, 2] = 1.0
        self.assertAlmostEqual(mse(img, ref), 1 / 12)

    def test_boyut_farkli(self):
        with self.assertRaises(ValueError):
            mse(np.zeros((2, 2, 3)), np.zeros((3, 3, 3)))


def yapay_gbuffer():
    """4x4 sahne: sol iki sütun 0 numaralı kırmızı küre, sağ iki sütun boşluk (beyaz)."""
    oid = np.full((4, 4), -1)
    oid[:, :2] = 0
    rgb = np.ones((4, 4, 3))
    rgb[:, :2] = [1.0, 0.0, 0.0]
    depth = np.where(oid >= 0, 3.0, -1.0)
    normal = np.zeros((4, 4, 3))
    normal[:, :2] = [0.0, 0.0, -1.0]
    return GBuffer(rgb=rgb, depth=depth, normal=normal, object_id=oid)


class TestGbufferVeSkor(unittest.TestCase):
    def test_gbuffer_okuma(self):
        path = write_temp_csv("x,y,r,g,b,depth,nx,ny,nz,object_id\n"
                              "1,0,1,1,1,-1,0,0,0,-1\n0,0,0.5,0,0,4.25,0,1,0,3\n")
        gb = read_gbuffer(path)
        os.remove(path)
        self.assertEqual(gb.object_id.tolist(), [[3, -1]])
        self.assertEqual(gb.depth[0, 0], 4.25)
        self.assertEqual(list(gb.normal[0, 0]), [0, 1, 0])

    def test_skor_yazma_ve_okuma(self):
        path = write_temp_csv("")
        write_scores(path, np.array([[0.5, -1.0]]))   # negatif skor 0 yazılır
        with open(path, encoding="utf-8") as f:
            lines = f.read().split()
        os.remove(path)
        self.assertEqual(lines, ["x,y,score", "0,0,0.500000", "1,0,0.000000"])

    def test_piksel_hatasi(self):
        ref = np.zeros((1, 2, 3))
        img = ref.copy()
        img[0, 1] = [1.0, 1.0, 1.0]
        self.assertEqual(per_pixel_se(img, ref).tolist(), [[0.0, 1.0]])

    def test_kural_skoru_kenarda_yuksek(self):
        s = rule_scores(yapay_gbuffer())
        # sütun 1 ve 2 kenarda: başka nesne (1) + renk farkı (2/3); sütun 0 ve 3 içeride: 0
        self.assertTrue(np.allclose(s[:, 1], 1 + 2 / 3) and np.allclose(s[:, 2], 1 + 2 / 3))
        self.assertTrue(np.allclose(s[:, 0], 0) and np.allclose(s[:, 3], 0))

    def test_ozellik_boyutu(self):
        x = compute_features(yapay_gbuffer())
        self.assertEqual(x.shape, (16, len(FEATURE_NAMES)))
        self.assertTrue(np.isfinite(x).all())


if __name__ == "__main__":
    unittest.main()
