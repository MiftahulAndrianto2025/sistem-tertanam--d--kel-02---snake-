/*
 * timertest.c - program uji periferal timer (cycle_timer) di Basys 3
 * Kelompok 2 - Kelas D
 *
 * HANYA untuk board (make rv APP=timertest). Jangan dijalankan lewat make pc,
 * karena alamat MMIO timer tidak ada di laptop.
 *
 * Tampilan 7-segment (heksa, 16 bit bawah dari hasil):
 *   SW0 = 0, SW1 = 0 : selisih dua pembacaan timer berturut-turut (biaya baca timer)
 *   SW0 = 1          : 100 iterasi loop kosong
 *   SW1 = 1 (SW0=0)  : satu frame penuh (dari wait_vsync ke wait_vsync berikutnya)
 *   SW2 = 1          : tampilkan 16 bit ATAS, bukan 16 bit bawah
 * Nilai lengkap = (atas << 16) + bawah. Catat keduanya, ubah ke desimal.
 */

#include "hal.h"

#define TIMER (*(volatile uint32_t *)0x20000020u)

static uint32_t t_base, t_loop, t_frame;

int main(void)
{
    uint32_t a, b;
    volatile int i;

    hal_init();

    /* 1) biaya membaca timer: dua pembacaan berurutan */
    TIMER = 0u;
    a = TIMER;
    b = TIMER;
    t_base = b - a;

    /* 2) loop kosong 100 iterasi */
    TIMER = 0u;
    for (i = 0; i < 100; i++) { }
    t_loop = TIMER;

    /* 3) satu frame penuh */
    wait_vsync();
    TIMER = 0u;
    wait_vsync();
    t_frame = TIMER;

    for (;;) {
        uint32_t s = sw_read();
        uint32_t v;

        if (s & 1u)      v = t_loop;
        else if (s & 2u) v = t_frame;
        else             v = t_base;

        if (s & 4u) v >>= 16;

        seg7_hex(v & 0xFFFFu);
        led_set(s & 7u);
        wait_vsync();
    }
}
