# SNAKE di RV32I (Basys 3)

Proyek Akhir Sistem Tertanam, Kelompok 2 Kelas D.
Game SNAKE berwarna dengan fitur tembus tembok (wrap-around), berjalan di prosesor RV32I pada FPGA Basys 3 dan juga di laptop (lewat `hal.h`).

## Anggota Kelompok
- Miftahul
- Haidar
- Danis
- Melisa

## Fitur Game
- Menu utama: Mulai Main, pilih Level (Mudah / Sedang / Sulit), Cara Main
- Ular berwarna pelangi, kepala kuning dengan mata yang mengikuti arah
- Tembus tembok: keluar kiri muncul di kanan, keluar atas muncul di bawah
- Makan apel membuat ular tumbuh dan skor bertambah
- Level naik tiap 4 apel (maksimal 8 level), ular makin cepat
- Jeda dengan tombol P
- Layar Game Over dengan skor dan rekor
- Skor tampil di 7-segment, level tampil di bar LED

## Kontrol
| Layar | Tombol | Fungsi |
|---|---|---|
| Menu | W/S atau panah atas/bawah | Pilih menu |
| Menu | A/D atau panah kiri/kanan | Ubah level kesulitan |
| Menu | Enter (atau btnC) | OK |
| Main | Panah atau WASD | Belok (tidak bisa balik 180 derajat) |
| Main | P | Jeda |
| Game Over | Enter | Main lagi |
| Game Over | Spasi | Kembali ke menu utama |

## Spesifikasi Teknis
- Layar 160x120 piksel, 1 sel = 4x4 piksel
- Arena 40 kolom x 26 baris sel, HUD 4 baris sel di atas
- Tidak memakai `*`, `/`, `%` dengan variabel (RV32I tidak punya instruksi kali/bagi). Indeks grid dihitung dengan geser: `y*40 = (y<<5)+(y<<3)`
- Tanpa `printf`/`malloc`, hanya array statis
- Tidak memakai `fb_clear()` tiap frame, hanya sel yang berubah yang digambar ulang
- Kecepatan awal: Mudah 10, Sedang 8, Sulit 6 frame per langkah

## Struktur Repository
```
hw/periph/      periferal VHDL (cycle_timer)
hw/tb/          testbench
hw/top/         top level SoC
sw/             program C (game, timertest)
release/        bitstream dan laporan sintesis
docs/           pengamatan, lintas ISA, pengukuran, foto
```

## Dokumentasi
- [Tabel pengamatan](docs/pengamatan.md)
- [Perbandingan lintas ISA](docs/lintas-isa.md)
- [Pengukuran](docs/pengukuran.md)
- Foto hasil: folder [docs/foto](docs/foto)
