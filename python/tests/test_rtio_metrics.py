# rtio.py ve metrics.py testleri
# Çalıştırma (repo kökünden): python3 -m unittest discover -s python/tests

import os
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from metrics import mse  # noqa: E402
from rtio import read_image_csv  # noqa: E402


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


if __name__ == "__main__":
    unittest.main()
