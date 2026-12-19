# Makine Öğrenmesi Destekli Uyarlamalı Örnekleme ile Raytracer

**BM201 İleri Programlama · Şube 2 · Grup 6**

Gabriel Gambetta'nın *Computer Graphics from Scratch* kitabının 2–4. bölümlerine (ışın-küre kesişimi, ışıklandırma, gölgeler ve özyinelemeli yansımalar) dayanan, C++17 ile modüler olarak geliştirilmiş bir raytracer ve üzerine kurulu Python makine öğrenmesi (ML) destekli uyarlamalı örnekleme (adaptive sampling) hattı.

Her piksele sabit sayıda ışın göndermek yerine önce piksel başına 1 ışınlık ucuz bir ilk geçiş (G-buffer) alınır; `RandomForestRegressor` modeli bu veriden çıkardığı 10 komşuluk özelliğiyle ek ışından en çok fayda görecek zor pikselleri (küre kenarları, gölge sınırları, yansıma bölgeleri) tahmin eder ve toplam ışın bütçesini bu piksellere orantılı olarak dağıtır.

40 rastgele sahnede eğitilen model, eğitimde hiç görmediği 10 test sahnesinde piksel başına **eşit 16 ışın bütçesiyle** (Sabit `16` ışın vs. ML `1 ilk geçiş + 15 uyarlamalı` ışın) **10 sahnenin 10'unda** sabit örneklemeyi geçerek ortalama kare hatayı (MSE) **5,31 kat** azaltmıştır ($4{,}737 \times 10^{-6} \rightarrow 8{,}916 \times 10^{-7}$).

---

## Ekip ve Modül Dağılımı

| Ad Soyad | Öğrenci Numarası | Sorumluluk | Dosyalar |
| :--- | :--- | :--- | :--- |
| **Fatih Öztürk** | `24118080072` | Raytracer çekirdeği ve G-buffer ilk geçişi | `raytracer.h`, `raytracer.cpp` |
| **Kerem Köken** | `24118080015` | Izgaralı supersampling, eşit bütçe dağıtımı ve CLI giriş noktası | `sampler.h`, `sampler.cpp`, `main.cpp` |
| **Yunus Emre Uğraş** | `23118080040` | Kitap sahnesi ve tekrarlanabilir rastgele sahne üretimi | `scenes.h`, `scenes.cpp` |
| **Ahmet Burak Kaynak** | `24118080004` | ML özellik çıkarımı, RandomForest eğitimi ve MSE değerlendirmesi | `ml.py` |

---

## Problem ve Yaklaşım

- **Tırtık (Aliasing):** Temel raytracer her pikselin merkezinden tek bir ışın gönderir. Bu nedenle küre kenarları, gölge sınırları ve yansıma geçişleri merdiven biçiminde tırtıklı görünür.
- **Sabit Supersampling Maliyeti:** Her piksele birden çok alt-ışın (örneğin 16 ışın) gönderip ortalamasını almak tırtığı azaltır; ancak düz zemin, gökyüzü ve kürelerin iç kısımları gibi tek ışınla zaten doğru çıkan bölgelerde ışınların boşa harcanmasına yol açar.
- **ML Destekli Uyarlamalı Örnekleme:** Aynı toplam kamera ışını bütçesini (piksel başına 16 ışın) tüm piksellere eşit dağıtmak yerine:
  1. **1. Geçiş (`gbuffer`):** Piksel başına 1 ışın ile renk, derinlik, yüzey normali ve nesne kimliği toplanır.
  2. **ML Tahmini (`ml.py`):** G-buffer'dan çıkarılan 10 özellikle her pikselin ek ışından sağlayacağı hata azalması tahmin edilir ve $\sqrt{\max(\text{tahmin}, 0)}$ ağırlık haritası üretilir.
  3. **2. Geçiş (`budget`):** Ortalama 15 ek ışın bu ağırlıklara göre dağıtılır (`1 + 15 = 16` toplam kamera ışını) ve her piksel kendine ayrılan ışın sayısıyla ızgaralı (stratified) olarak yeniden örneklenir.

---

## Sistem Mimarisi ve Proje Yapısı

Proje, hesaplama yoğun ışın izleme ve bütçe dağıtımını **C++17**, özellik çıkarımı ve model eğitimini **Python (NumPy + scikit-learn)** tarafında yürüten hibrit bir mimari kullanır. İki katman arasında metin ayrıştırma maliyeti ve 8-bit kırpılma kaybı olmaması için ham `float32` ikili dosyalar (`.bin`) kullanılır.

```text
scenes.h/.cpp  ──►  raytracer + sampler (C++17)  ⇄  data/*.bin (ham float32)  ⇄  ml.py (Python ML)  ──►  out/*.png
Kitap & rastgele    Çekirdek, G-buffer ve           1. geçiş: 8 float G-buffer    10 özellik,              600×600 PNG
sahneler            eşit bütçeli örnekleme          2. geçiş: ağırlık haritası    RandomForest & MSE       çıktıları
```

### Dizin Yapısı

```text
raytracer/
├── raytracer.h / raytracer.cpp   # Kesişim, ışık/gölge, özyinelemeli yansıma ve first_hit (G-buffer)
├── sampler.h / sampler.cpp       # k×k ızgaralı supersampling, weights_to_budget ve ikili I/O
├── scenes.h / scenes.cpp         # Kitap sahnesi (seed=0) ve rastgele sahne üreteci (seed>0)
├── main.cpp                      # CLI giriş noktası: gbuffer / render / budget modları
├── ml.py                         # Veri üretimi, 10 özellik, RandomForest eğitimi, MSE testi ve PNG çıktıları
├── data/                         # Ara float32 ikili dosyaları (G-buffer, referanslar, ağırlıklar)
└── out/                          # Kitap sahnesi ve 10 test sahnesinin 600×600 PNG karşılaştırmaları
```

---

## Teknik Detaylar

### 1. Raytracer Çekirdeği (`raytracer.h`, `raytracer.cpp`)
- **Işın-Küre Kesişimi (`intersect_ray_sphere`, `closest_intersection`):** $P = O + t \cdot D$ ışınını küre denklemiyle kesiştirir ve $[t_{\min}, t_{\max}]$ aralığındaki en yakın çarpmayı döndürür.
- **Işık ve Gölge (`compute_lighting`):** Ortam (`Ambient`), nokta (`Point`) ve yönlü (`Directional`) ışıkları birleştirir. Nokta ve yönlü ışıklar için $t_{\min} = 0{,}001$ (nokta ışıkta $t_{\max} = 1$, yönlü ışıkta $\infty$) gölge ışını atar; gölgede olmayan yüzeylere yaygın (diffuse) ve parlak (specular) bileşenleri ekler.
- **Yansıma (`trace_ray`):** Yansıtıcı kürelerde bakış yönünü yüzey normaline göre yansıtıp en fazla `kMaxDepth = 3` derinliğe kadar özyinelemeli çağrı yapar ve yerel renkle yansıyan rengi karıştırır.
- **İlk Geçiş (`first_hit`):** Her pikselin merkezinden 1 ışın atarak 8 `float32` değer yazar: `(r, g, b, depth, nx, ny, nz, object_id)`. Çarpma yoksa `depth` ve `object_id` değerleri `-1` olarak kaydedilir.

### 2. Örnekleme ve Eşit Bütçe (`sampler.h`, `sampler.cpp`, `main.cpp`)
- **Izgaralı (Stratified) Supersampling (`render`):** Bir piksele $n$ ışın gönderilirken piksel $k \times k$ hücreye ($k^2 \le n$) bölünür ve her hücreden bir rastgele alt-ışın alınır; artan $n - k^2$ ışın piksel içine rastgele dağıtılır. Her satır kendi deterministik `std::mt19937(1234 + y)` üretecini kullandığından sonuçlar birebir tekrarlanabilir.
- **Kayıpsız Bütçe Dağıtımı (`weights_to_budget`):** Python'dan gelen piksel ağırlıklarını her piksele en az `1`, en çok `kMaxSpp = 64` ışın düşecek şekilde tam sayılara dönüştürür. Aşağı yuvarlamadan artan ışınları en yüksek ağırlıklı piksellerden başlayarak birer birer dağıttığı için toplam kamera ışını tam olarak `avg_spp * W * H` değerine eşit olur.

### 3. Sahne Üretimi (`scenes.h`, `scenes.cpp`)
- `seed = 0`: Kitabın örnek sahnesi (kırmızı, mavi, yeşil küreler ve yansıtıcı sarı zemin; beyaz arka plan).
- `seed > 0`: `std::mt19937(seed)` ile deterministik olarak üretilen 1 yansıtıcı zemin ve birbirleriyle çakışmayan 6 rastgele küre (konum, yarıçap, renk, parlaklık ve yansıtıcılık).
- **Sahne Bazlı Ayrım:** Eğitim ve test ayrımı piksel değil sahne bazında yapılmıştır: `seed 42–81` (40 eğitim sahnesi) ve `seed 82–91` (10 test sahnesi). Test sahneleri eğitimde hiç kullanılmaz.

### 4. Makine Öğrenmesi Hattı (`ml.py`)
- **10 G-Buffer Özelliği (`compute_features`):**
  1. 8 komşudaki en büyük renk farkı
  2. 8 komşudaki ortalama renk farkı
  3. 3×3 penceredeki parlaklık (luma) standart sapması
  4. 8 komşudaki en büyük yüzey normali farkı ($1 - N \cdot N'$)
  5. 8 komşudaki en büyük göreli uzaklık farkı
  6. 3×3 penceredeki farklı nesne (`object_id`) oranı
  7. 5×5 penceredeki farklı nesne (`object_id`) oranı
  8. Piksel parlaklığı (luma)
  9. Çarpma bayrağı (`hit`)
  10. $\log(1 + \text{depth})$
- **Eğitim Hedefi ve Model:** 40 eğitim sahnesinin (`128×128`) her birinden rastgele 6.000 piksel seçilir (toplam 240.000 örnek). Hedef değer, 4 ışın yerine 16 ışın kullanmanın 256 ışınlı referansa göre sağladığı karesel hata kazancıdır:
  $$\text{gain} = \text{SE}(\text{spp}_4, \text{ref}_{256}) - \text{SE}(\text{spp}_{16}, \text{ref}_{256})$$
  Bu hedef üzerinde `RandomForestRegressor(n_estimators=60, max_depth=12, min_samples_leaf=20, random_state=0)` eğitilir.
- **Skor Dönüşümü:** Bir pikselin hatası ışın sayısıyla ters orantılı ($\approx v / n$) azaldığından, sabit toplam bütçede toplam hatayı en aza indiren dağılım $n \propto \sqrt{v}$ olur. Bu nedenle model tahmini C++ tarafına `sqrt(max(pred, 0))` olarak aktarılır.

---

## Kurulum ve Çalıştırma

### Gereksinimler
- C++17 destekli derleyici (`g++`)
- Python 3 ve aşağıdaki paketler:

```bash
pip install numpy pillow scikit-learn
```

### Uçtan Uca Derleme ve Çalıştırma

Proje iki komutla derlenip baştan sona çalıştırılabilir (~1,5 dakika):

```bash
g++ -O2 -std=c++17 main.cpp raytracer.cpp sampler.cpp scenes.cpp -o raytracer
python3 ml.py
```

`ml.py` sırasıyla:
1. Eksikse 40 eğitim sahnesini (`128×128`, G-buffer + 4 / 16 / 256 spp) `data/` klasörüne üretir,
2. 240.000 piksel ile `RandomForestRegressor` modelini eğitir,
3. 10 test sahnesinde (`seed 82–91`, `128×128`) eşit bütçe (`B = 16`) Uniform vs. ML MSE sonuçlarını yazdırır,
4. Kitap sahnesi (`seed 0`) ve 10 test sahnesi için `600×600` çözünürlükte `*_1spp.png`, `*_uniform.png` ve `*_ml.png` görsellerini `out/` klasörüne kaydeder.

### C++ İkilisinin Doğrudan Kullanımı

Derlenen `./raytracer` ikilisi üç modda doğrudan çağrılabilir:

```bash
# 1. İlk geçiş (piksel başına 8 float32 G-buffer)
./raytracer gbuffer <seed> <genislik> <yukseklik> <cikti.bin>

# 2. Sabit (uniform) ızgaralı örnekleme (piksel başına 3 float32 RGB)
./raytracer render <seed> <genislik> <yukseklik> <spp> <cikti.bin>

# 3. Ağırlık haritasıyla uyarlamalı örnekleme
./raytracer budget <seed> <genislik> <yukseklik> <ortalama_spp> <agirliklar.bin> <cikti.bin>
```

Örnek:

```bash
./raytracer render 0 600 600 16 data/kitap_u.bin
```

---

## Deney Sonuçları (10 Test Sahnesi, Bütçe = 16)

Eğitimde hiç görülmemiş 10 test sahnesinde (`128×128`, 256 ışınlı referansa göre MSE):

| Test Sahnesi (`seed`) | Sabit MSE (16 ışın) | ML MSE (1 + 15 ışın) | İyileşme |
| :--- | :---: | :---: | :---: |
| Sahne 82 | $3{,}790 \times 10^{-6}$ | $9{,}244 \times 10^{-7}$ | 4,10× |
| Sahne 83 | $6{,}127 \times 10^{-6}$ | $9{,}628 \times 10^{-7}$ | 6,36× |
| Sahne 84 | $4{,}224 \times 10^{-6}$ | $7{,}000 \times 10^{-7}$ | 6,03× |
| Sahne 85 | $4{,}840 \times 10^{-6}$ | $7{,}974 \times 10^{-7}$ | 6,07× |
| Sahne 86 | $5{,}412 \times 10^{-6}$ | $8{,}405 \times 10^{-7}$ | 6,44× |
| Sahne 87 | $3{,}577 \times 10^{-6}$ | $1{,}091 \times 10^{-6}$ | 3,28× |
| Sahne 88 | $6{,}884 \times 10^{-6}$ | $1{,}261 \times 10^{-6}$ | 5,46× |
| Sahne 89 | $4{,}831 \times 10^{-6}$ | $9{,}145 \times 10^{-7}$ | 5,28× |
| Sahne 90 | $2{,}652 \times 10^{-6}$ | $5{,}474 \times 10^{-7}$ | 4,84× |
| Sahne 91 | $5{,}039 \times 10^{-6}$ | $8{,}764 \times 10^{-7}$ | 5,75× |
| **Ortalama (10/10 kazanım)** | **$4{,}737 \times 10^{-6}$** | **$8{,}916 \times 10^{-7}$** | **5,31×** |

### Örnek Görsel Çıktılar (`600×600`)

| Sahne | 1 Işın (İlk Geçiş) | Sabit (16 Işın) | ML Uyarlamalı (1 + 15 Işın) |
| :--- | :---: | :---: | :---: |
| **Kitap Sahnesi (`seed=0`)** | ![Kitap 1 spp](out/kitap_1spp.png) | ![Kitap Uniform](out/kitap_uniform.png) | ![Kitap ML](out/kitap_ml.png) |
| **Test Sahnesi 83 (6,36×)** | ![Sahne 83 1 spp](out/sahne_83_1spp.png) | ![Sahne 83 Uniform](out/sahne_83_uniform.png) | ![Sahne 83 ML](out/sahne_83_ml.png) |

---

## Kaynakça

- Gabriel Gambetta, *Computer Graphics from Scratch: A Programmer's Introduction to 3D Rendering*, Bölüm 2–4.
