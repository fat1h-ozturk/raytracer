# Dosya Formatları (sürüm 1)

C++ raytracer ile Python tarafı arasında veri **yalnızca bu dosyalarla** aktarılır.
Bir format değişecekse önce bu belge güncellenir, sonra kod.

## Genel kurallar

| Konu | Karar |
|---|---|
| Metin dosyaları | UTF-8, satır sonu `\n`, ondalık ayırıcı **nokta** (`0.5`) |
| CSV | Virgülle ayrılmış, ilk satır başlık, tırnak yok |
| Float yazımı | `%.6f` (C++: `std::fixed << std::setprecision(6)`) |
| Piksel koordinatı | `x` soldan sağa `0..W-1`, `y` yukarıdan aşağıya `0..H-1` (sol üst köşe `0,0`) |
| Satır sırası | Önce `y`, sonra `x` (satır satır): `index = y * W + x` |
| Renk | Doğrusal float, **0–1 aralığı**, **kırpılmamış** (1'i geçebilir). Kitaptaki 0–255 renkler 255'e bölünerek girilir. Kırpma yalnızca PNG yazarken yapılır. |
| Uzunluk | Dünya birimi (sahne dosyasındaki birim) |
| Sahne kimliği | Dosya adından gelir: `scene_0007.txt` → `scene_id = 7` |

## Klasör düzeni

```
data/
  scenes/            scene_0001.txt ...            (Kişi 2 üretir)
  out/scene_0001/
    gbuffer.csv      ilk geçiş özellikleri         (C++ → Python)
    ref_256.csv      referans görüntü              (C++ → Python)
    spp_4.csv        eğitim için düşük örnekleme   (C++ → Python)
    spp_16.csv       eğitim için orta örnekleme    (C++ → Python)
    score_rule.csv   kurallı yöntem skoru          (C++ veya Python)
    score_ml.csv     ML tahmin skoru               (Python → C++)
    final_uniform.csv, final_rule.csv, final_ml.csv   son görüntüler (C++ → Python)
    *.png            yalnızca bakmak için
  runs.csv           tüm çalıştırmaların ölçümleri (C++ ekler, Python okur)
```

---

## 1. Sahne dosyası — `scenes/scene_NNNN.txt`

Satır tabanlı metin. `#` ile başlayan satırlar ve boş satırlar yok sayılır.
Her satır bir anahtar kelimeyle başlar; değerler boşlukla ayrılır.

```
format 1
camera     px py pz   yaw_deg pitch_deg
viewport   vw vh d
ambient    intensity
point      intensity   x y z
directional intensity  dx dy dz
sphere     cx cy cz radius   r g b   specular reflective
```

- `sphere` satırlarının **sırası nesne kimliğidir**: ilk küre `object_id = 0`.
- `specular`: parlaklık üssü, `-1` = mat (kitaptaki gibi).
- `reflective`: 0–1 arası yansıma oranı.
- Zemin, kitaptaki gibi dev bir küredir (`radius 5000`).
- Çözünürlük, bütçe ve yöntem sahne dosyasında **değil**, komut satırı argümanında verilir.

Örnek (kitabın sahnesi):

```
format 1
camera 0 0 0  0 0
viewport 1 1 1
ambient 0.2
point 0.6  2 1 0
directional 0.2  1 4 4
sphere 0 -1 3 1        1 0 0       500  0.2
sphere 2 0 4 1         0 0 1       500  0.3
sphere -2 0 4 1        0 1 0       10   0.4
sphere 0 -5001 0 5000  1 1 0       1000 0.5
```

## 2. İlk geçiş özellikleri — `gbuffer.csv`

Piksel başına bir satır, pikselin **merkezinden** tek kamera ışını.
Komşu farkları gibi türetilmiş özellikleri **Python hesaplar**; C++ yalnızca ham değerleri yazar.

```
x,y,r,g,b,depth,nx,ny,nz,object_id
0,0,0.123456,0.234567,0.345678,4.250000,0.000000,1.000000,0.000000,3
1,0,1.000000,1.000000,1.000000,-1.000000,0.000000,0.000000,0.000000,-1
```

| Sütun | Anlamı |
|---|---|
| `r,g,b` | Tek ışının rengi (gölge ve yansıma dahil) |
| `depth` | Kameradan ilk çarpma noktasına uzaklık. Çarpma yoksa `-1` |
| `nx,ny,nz` | İlk çarpmadaki birim normal. Çarpma yoksa `0,0,0` |
| `object_id` | Çarpılan küre. Çarpma yoksa `-1` |

## 3. Görüntü — `ref_256.csv`, `spp_*.csv`, `final_*.csv`

```
x,y,r,g,b,samples
0,0,0.120000,0.230000,0.350000,8
```

`samples`: bu piksel için toplam kamera örneği (ilk geçiş dahil).
MSE her zaman bu dosyalardaki kırpılmamış float değerlerle hesaplanır.

## 4. Skor haritası — `score_*.csv`

Üç yöntem **aynı bütçe dağıtıcısını** kullanır; yalnızca skor haritası değişir.
Böylece bütçe eşitliği tek bir fonksiyonla garanti edilir.

```
x,y,score
0,0,0.000000
1,0,0.731200
```

- `score ≥ 0`. Daha büyük skor = daha fazla ek örnek.
- **Sabit** yöntem dosya okumaz; tüm skorlar eşit kabul edilir.
- **Kurallı** yöntem: komşu renk / `object_id` farkından hesaplanan skor.
- **ML** yöntemi: modelin tahmin ettiği hata azalması.

**Dağıtım kuralı (C++):** Toplam bütçe `B = W · H · ortalama_örnek`. İlk geçiş piksel başına 1 örnek
harcar; kalan `B − W·H` örnek skorlarla orantılı dağıtılır, tam sayıya yuvarlanır ve yuvarlama
farkı en yüksek skorlu piksellere birer birer verilir. Toplam her zaman tam olarak `B`'dir.

## 5. Ölçümler — `runs.csv`

Her render çalıştırması bir satır **ekler**.

```
scene_id,method,width,height,avg_spp,camera_rays,shadow_rays,reflection_rays,t_first_ms,t_alloc_ms,t_predict_ms,t_render_ms,t_total_ms
7,ml,128,128,8,131072,262144,40312,12.4,0.8,35.1,410.2,458.5
```

| Sütun | Anlamı |
|---|---|
| `method` | `uniform`, `rule`, `ml`, `ref`, `spp4`, `spp16` |
| `*_rays` | O çalıştırmada izlenen ışın sayıları |
| `t_predict_ms` | ML tahmin süresi (Python ölçer ve C++'a argümanla verir; diğer yöntemlerde `0`) |
| `t_total_ms` | İlk geçiş + dağıtım + tahmin + son render |

## Açık kararlar (ilk toplantıda kapatılacak)

- [ ] Alt piksel konumları: düzenli ızgara mı, jitter mı? (Üç yöntemde aynısı.)
- [ ] Rastgelelik varsa sabit `seed` değeri.
- [ ] Yansıma derinliği (öneri: `3`).
- [ ] Kurallı yöntemin tam skor formülü ve eşiği.
- [ ] Eğitim / doğrulama / test sahne numara aralıkları.
