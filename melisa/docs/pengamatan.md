# Tabel Pengamatan: SNAKE

Catatan: kolom bertanda **[ISI]** diisi dari hasil pengamatan nyata di kit/laptop. Jangan diisi dengan perkiraan.

## 1. Pengamatan Fungsional

| No | Fitur yang diuji | Cara uji | Hasil yang diharapkan | Hasil pengamatan | Status |
|---|---|---|---|---|---|
| 1 | Menu utama tampil | Jalankan program | Judul SNAKE dan 3 pilihan muncul | [ISI] | [ISI] |
| 2 | Pindah pilihan menu | Tekan W/S atau panah atas/bawah | Kursor segitiga berpindah | [ISI] | [ISI] |
| 3 | Ubah level | Pilih LEVEL, tekan A/D | Tulisan MUDAH/SEDANG/SULIT berganti | [ISI] | [ISI] |
| 4 | Layar Cara Main | Pilih CARA MAIN, Enter | Layar bantuan tampil, Enter kembali ke menu | [ISI] | [ISI] |
| 5 | Mulai permainan | Pilih MULAI MAIN, Enter | Ular 3 ruas di tengah, menghadap kanan | [ISI] | [ISI] |
| 6 | Belok | Tekan panah/WASD | Ular berbelok sesuai arah | [ISI] | [ISI] |
| 7 | Anti balik 180 derajat | Saat ke kanan, tekan kiri | Ular tidak berbalik | [ISI] | [ISI] |
| 8 | Makan apel | Arahkan ke apel | Ular memanjang, skor +1 | [ISI] | [ISI] |
| 9 | Tembus tembok kiri/kanan | Jalan keluar tepi kiri atau kanan | Muncul di sisi seberang | [ISI] | [ISI] |
| 10 | Tembus tembok atas/bawah | Jalan keluar tepi atas atau bawah | Muncul di sisi seberang | [ISI] | [ISI] |
| 11 | Tabrak badan sendiri | Arahkan kepala ke badan | Titik tabrakan merah, layar Game Over | [ISI] | [ISI] |
| 12 | Naik level | Makan 4 apel | Angka LV bertambah, ular lebih cepat | [ISI] | [ISI] |
| 13 | Jeda | Tekan P | Tulisan JEDA muncul, ular berhenti | [ISI] | [ISI] |
| 14 | Rekor | Main dua kali dengan skor berbeda | REKOR menyimpan skor tertinggi | [ISI] | [ISI] |
| 15 | Main lagi / menu | Di Game Over tekan Enter / Spasi | Main ulang / kembali ke menu | [ISI] | [ISI] |

## 2. Pengamatan Perangkat Keras (Basys 3)

| Keluaran | Yang diamati | Hasil pengamatan |
|---|---|---|
| 7-segment | Menampilkan skor dan rekor (maksimal 99 per nilai) | [ISI] |
| Bar LED | Jumlah LED menyala sesuai level | [ISI] |
| Layar VGA | Tampilan 160x120, tanpa kedip berlebihan | [ISI] |
| Apel berkedip | Warna berganti merah/oranye tiap beberapa frame | [ISI] |

## 3. Pengamatan Kecepatan per Level

Rumus dari kode: `delay = base - level`, minimal 2 frame per langkah. Base: Mudah 10, Sedang 8, Sulit 6.

| Tingkat | Base (frame/langkah) | Level 1 | Level 4 | Level 8 | Kecepatan terasa (catatan) |
|---|---|---|---|---|---|
| Mudah | 10 | 10 | 7 | 3 | [ISI] |
| Sedang | 8 | 8 | 5 | 2 | [ISI] |
| Sulit | 6 | 6 | 3 | 2 | [ISI] |

## 4. Penggunaan Memori Data Statis

Dihitung dari deklarasi di `game.c` (`MAXLEN` = 40 x 26 = 1040).

| Variabel | Tipe | Jumlah elemen | Ukuran (byte) |
|---|---|---|---|
| `sx` | uint8_t | 1040 | 1040 |
| `sy` | uint8_t | 1040 | 1040 |
| `sc` | uint8_t | 1040 | 1040 |
| `grid` | uint8_t | 1040 | 1040 |
| `palette` | uint8_t | 6 | 6 |
| **Total** | | | **4166** |

## 5. Masalah yang Ditemui

| No | Masalah | Penyebab | Solusi |
|---|---|---|---|
| 1 | [ISI] | [ISI] | [ISI] |

## 6. Kesimpulan Pengamatan
[ISI setelah semua pengujian selesai]
