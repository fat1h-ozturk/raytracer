# Sonuçlar

Test sahneleri 51–60. Oran: sahne başına MSE(yöntem) / MSE(sabit), sahneler üzerinden geometrik ortalama (1'in altı sabitten iyi).

| Bütçe | MSE Sabit | MSE Kurallı | MSE ML | Oran kurallı | Oran ML | ML < kurallı |
|---|---|---|---|---|---|---|
| 4 | 1.027e-04 | 2.761e-05 | 1.529e-05 | 0.258 | 0.142 | 10/10 |
| 8 | 7.575e-05 | 7.572e-06 | 4.598e-06 | 0.098 | 0.059 | 10/10 |
| 16 | 1.324e-05 | 3.067e-06 | 2.224e-06 | 0.231 | 0.168 | 10/10 |

Ortalama süre (ms), bütçe 16:

| Yöntem | İlk geçiş | Skor | Render | Toplam |
|---|---|---|---|---|
| Sabit | 0.0 | 0.0 | 19.8 | 19.8 |
| Kurallı | 1.2 | 30.8 | 19.5 | 51.5 |
| ML | 1.2 | 64.2 | 23.3 | 88.8 |
