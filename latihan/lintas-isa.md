# Perbandingan Lintas ISA: SNAKE

Kode `game.c` hanya memakai fungsi di `hal.h`, sehingga program yang sama bisa dijalankan di laptop dan di prosesor RV32I pada FPGA Basys 3. Dokumen ini membandingkan keduanya.

## 1. Perbandingan Platform

| Aspek | Laptop | Basys 3 (RV32I) |
|---|---|---|
| ISA | [ISI, mis. x86-64 atau ARM64] | RV32I (32-bit, integer dasar) |
| Instruksi kali/bagi | Ada | Tidak ada |
| Pustaka grafis/input | Implementasi `hal.h` versi laptop | Implementasi `hal.h` versi kit (VGA, 7-segment, LED) |
| Keluaran skor | Layar | 7-segment dan bar LED |

## 2. Dampak RV32I terhadap Kode

RV32I dasar tidak punya instruksi `mul`, `div`, dan `rem`. Kalau kompilator menemui `*`, `/`, atau `%` dengan variabel, ia memanggil rutin perangkat lunak yang lambat. Karena itu `game.c` menghindarinya:

| Kebutuhan | Cara biasa | Cara di `game.c` |
|---|---|---|
| Indeks grid `y*40 + x` | `y * 40 + x` | `((y)<<5) + ((y)<<3) + (x)` |
| Posisi piksel sel | `cx * 4` | `cx << 2` |
| Tengah layar | `(160 - w) / 2` | `(160 - w) >> 1` |
| Angka acak 0..39 | `rand() % 40` | `rand16() & 63`, tolak jika >= 40 |
| Genap/ganjil papan catur | `(cx + cy) % 2` | `(cx + cy) & 1` |

Pembuktian: `y*40 = y*32 + y*8 = (y<<5) + (y<<3)`.

## 3. Hasil Uji di Dua Platform

| Pengujian | Laptop | Basys 3 | Sama? |
|---|---|---|---|
| Menu dan navigasi | [ISI] | [ISI] | [ISI] |
| Gerak dan belok ular | [ISI] | [ISI] | [ISI] |
| Tembus tembok | [ISI] | [ISI] | [ISI] |
| Skor dan level | [ISI] | [ISI] | [ISI] |
| Kecepatan permainan | [ISI] | [ISI] | [ISI] |

## 4. Ukuran Program (opsional)

| Platform | Ukuran kode (byte) | Cara mengukur |
|---|---|---|
| Laptop | [ISI] | `size game` |
| RV32I | [ISI] | `riscv32-unknown-elf-size game.elf` (sesuaikan nama toolchain) |

## 5. Kesimpulan
[ISI: mis. apakah perilaku sama, dan apa pengaruh tidak adanya instruksi kali/bagi]
