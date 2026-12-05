/*
 * game.c - SNAKE berwarna, tembus tembok (wrap-around)
 * Proyek Akhir Sistem Tertanam: RV32I di Basys 3
 *
 * Aturan kit yang dipatuhi:
 *  - hanya memakai fungsi di hal.h (jalan di laptop dan di FPGA)
 *  - tidak ada printf/malloc, hanya array statis
 *  - TIDAK memakai *, /, % dengan variabel (RV32I tidak punya instruksi kali/bagi)
 *    -> indeks grid dihitung dengan geser: y*40 = (y<<5)+(y<<3)
 *  - tidak fb_clear() tiap frame; hanya hapus/gambar sel yang berubah
 *
 * Layar 160x120 piksel, 1 sel = 4x4 piksel:
 *   - HUD       : 4 baris sel teratas (y = 0..15 piksel)
 *   - Arena     : 40 kolom x 26 baris sel (y = 16..119 piksel)
 *
 * Kontrol : Panah / WASD = belok, P = jeda, Enter (atau btnC) = mulai / main lagi
 */

#include "hal.h"

#define COLS      40
#define ROWS      26
#define HUD_ROWS  4
#define MAXLEN    (COLS * ROWS)      /* konstanta, dihitung compiler (1040) */
#define IDX(x, y) (((y) << 5) + ((y) << 3) + (x))   /* y*40 + x tanpa perkalian */

#define HUD_BG    0x49   /* abu-abu gelap */
#define MENU_BG   0x01   /* biru sangat gelap */

typedef enum { ST_MENU, ST_PLAY, ST_GAMEOVER } state_t;

typedef struct {
    state_t state;
    int score, hi;
    int level, lvlc;          /* level kecepatan dan penghitung makanan per level */
    int len, head, tail;      /* ring buffer badan ular */
    int dx, dy;               /* arah gerak terakhir */
    int ndx, ndy;             /* arah berikutnya (dari input) */
    int tick, delay;          /* gerak ular tiap `delay` frame */
    int fx, fy;               /* posisi makanan (sel) */
    int paused;
    int colorcnt;             /* penunjuk warna badan berikutnya */
    int blink;                /* status kedip teks menu */
} game_t;

/* ---------- data statis ---------- */
static uint8_t sx[MAXLEN], sy[MAXLEN], sc[MAXLEN];  /* koordinat + warna tiap ruas */
static uint8_t grid[MAXLEN];                         /* 1 = sel ditempati ular */

/* palet pelangi (RGB332): hijau, cyan, biru muda, magenta, oranye, hijau muda */
static const uint8_t palette[6] = { 0x1C, 0x1F, 0x5F, 0xE3, 0xF0, 0x9C };

/* ---------- gambar dasar ---------- */
static void cell(int cx, int cy, uint8_t c)
{
    fb_rect(cx << 2, (cy + HUD_ROWS) << 2, 4, 4, c);
}

/* lantai papan catur hijau gelap, jadi sel yang dihapus harus dikembalikan */
static uint8_t bgcol(int cx, int cy)
{
    return ((cx + cy) & 1) ? 0x04 : 0x08;
}

static void cell_bg(int cx, int cy)
{
    cell(cx, cy, bgcol(cx, cy));
}

static void draw_arena(void)
{
    int x, y;
    for (y = 0; y < ROWS; y++)
        for (x = 0; x < COLS; x++)
            cell_bg(x, y);
}

static void ctext(int y, const char *s, uint8_t c)
{
    fb_text((160 - fb_text_width(s, 1)) >> 1, y, s, c);
}

static int c99(int v) { return v > 99 ? 99 : v; }

/* ---------- HUD ---------- */
static void hud_static(void)
{
    fb_rect(0, 0, 160, 14, HUD_BG);
    fb_rect(0, 14, 160, 2, 0xFC);          /* garis kuning = batas arena (bukan tembok!) */
    fb_text(2, 4, "SKOR", 0xFF);
    fb_text(44, 4, "LV", 0xFF);
    fb_text(76, 4, "REKOR", 0xFF);
}

static void hud_values(const game_t *g)
{
    fb_rect(20, 4, 20, 5, HUD_BG);   fb_number(20, 4, g->score, 0xFC);
    fb_rect(56, 4, 16, 5, HUD_BG);   fb_number(56, 4, g->level + 1, 0x1F);
    fb_rect(100, 4, 24, 5, HUD_BG);  fb_number(100, 4, g->hi, 0xE3);
    score_show(c99(g->score), c99(g->hi));              /* 7-segment */
    led_set((1u << (g->level + 2)) - 1u);               /* bar LED = level */
}

static void hud_pause(const game_t *g)
{
    if (g->paused) fb_text(130, 4, "JEDA", 0xE0);
    else           fb_rect(130, 4, 18, 5, HUD_BG);
}

/* ---------- ular ---------- */
static uint8_t next_color(game_t *g)
{
    uint8_t c = palette[g->colorcnt];
    g->colorcnt++;
    if (g->colorcnt >= 6) g->colorcnt = 0;
    return c;
}

/* kepala kuning dengan dua mata hitam yang mengikuti arah */
static void draw_head(const game_t *g, int x, int y)
{
    int px = x << 2;
    int py = (y + HUD_ROWS) << 2;
    fb_rect(px, py, 4, 4, 0xFC);
    if (g->dx != 0) {
        int ex = px + (g->dx > 0 ? 2 : 1);
        fb_pixel(ex, py, 0x00);
        fb_pixel(ex, py + 3, 0x00);
    } else {
        int ey = py + (g->dy > 0 ? 2 : 1);
        fb_pixel(px, ey, 0x00);
        fb_pixel(px + 3, ey, 0x00);
    }
}

/* apel berkedip merah-oranye dengan kilau putih */
static void draw_food(const game_t *g)
{
    uint8_t c = ((frame_count() >> 3) & 1) ? 0xE0 : 0xF0;
    cell(g->fx, g->fy, c);
    fb_pixel((g->fx << 2) + 1, ((g->fy + HUD_ROWS) << 2) + 1, 0xFF);
}

static void place_food(game_t *g)
{
    for (;;) {
        int x = rand16() & 63;       /* 0..63, tolak bila >= 40 (tanpa modulo) */
        int y = rand16() & 31;       /* 0..31, tolak bila >= 26 */
        if (x >= COLS || y >= ROWS) continue;
        if (grid[IDX(x, y)]) continue;           /* jangan di atas badan ular */
        g->fx = x;
        g->fy = y;
        return;
    }
}

/* ---------- layar ---------- */
static void draw_menu(game_t *g)
{
    static const char letter[5][2] = { "S", "N", "A", "K", "E" };
    static const uint8_t lcol[5]   = { 0x1C, 0x1F, 0xE3, 0xF0, 0xFC };
    int i, k = 0;

    fb_clear(MENU_BG);
    for (i = 0; i < 5; i++)
        fb_text_big(40 + (i << 4), 14, letter[i], lcol[i], 4);

    /* hiasan: ular pelangi menuju apel */
    for (i = 0; i < 12; i++) {
        fb_rect(16 + (i << 3), 46, 6, 6, palette[k]);
        k++; if (k >= 6) k = 0;
    }
    fb_rect(112, 46, 6, 6, 0xFC);
    fb_rect(132, 46, 6, 6, 0xE0);

    ctext(62, "PANAH / WASD = GERAK", 0xFF);
    ctext(72, "TEMBUS TEMBOK = MUNCUL DI SISI LAIN", 0x1F);
    ctext(82, "MAKAN APEL = ULAR TUMBUH", 0x1C);
    ctext(92, "P = JEDA", 0xE3);
    g->blink = 2;                          /* paksa gambar ulang teks kedip */
}

static void draw_gameover(const game_t *g)
{
    int w = fb_text_width("GAME OVER", 2);
    fb_rect(28, 40, 104, 44, 0x00);
    fb_frame(28, 40, 104, 44, 0xE0);
    fb_text_big((160 - w) >> 1, 46, "GAME OVER", 0xE0, 2);
    fb_text(36, 64, "SKOR", 0xFF);   fb_number(58, 64, g->score, 0xFC);
    fb_text(86, 64, "REKOR", 0xFF);  fb_number(110, 64, g->hi, 0xE3);
    ctext(74, "ENTER = MAIN LAGI", 0x1F);
}

static void play_start(game_t *g)
{
    int i;
    for (i = 0; i < MAXLEN; i++) grid[i] = 0;

    g->score = 0;  g->level = 0;  g->lvlc = 0;
    g->delay = 10; g->tick = 0;   g->paused = 0;
    g->dx = 1; g->dy = 0; g->ndx = 1; g->ndy = 0;
    g->colorcnt = 0;

    /* ular awal 3 ruas di tengah arena, menghadap kanan */
    g->len = 3; g->tail = 0; g->head = 2;
    for (i = 0; i < 3; i++) {
        sx[i] = (uint8_t)(18 + i);
        sy[i] = 13;
        sc[i] = next_color(g);
        grid[IDX(18 + i, 13)] = 1;
    }

    fb_clear(0x00);
    draw_arena();
    hud_static();
    place_food(g);
    cell(sx[0], sy[0], sc[0]);
    cell(sx[1], sy[1], sc[1]);
    draw_head(g, sx[2], sy[2]);
    hud_values(g);
    hud_pause(g);
    g->state = ST_PLAY;
}

static void die(game_t *g, int hx, int hy)
{
    cell(hx, hy, 0xE0);                     /* tandai titik tabrakan */
    g->state = ST_GAMEOVER;
    draw_gameover(g);
}

/* satu langkah ular: tembus tembok, makan, tumbuh, tabrak badan */
static void snake_step(game_t *g)
{
    int hx, hy, nx, ny, eat;

    g->dx = g->ndx;
    g->dy = g->ndy;

    hx = sx[g->head];
    hy = sy[g->head];
    nx = hx + g->dx;
    ny = hy + g->dy;

    /* wrap-around: keluar kiri -> muncul kanan, keluar atas -> muncul bawah */
    if (nx < 0) nx = COLS - 1; else if (nx >= COLS) nx = 0;
    if (ny < 0) ny = ROWS - 1; else if (ny >= ROWS) ny = 0;

    eat = (nx == g->fx && ny == g->fy);

    if (!eat) {                             /* tidak makan: ekor maju (panjang tetap) */
        int tx = sx[g->tail], ty = sy[g->tail];
        grid[IDX(tx, ty)] = 0;
        cell_bg(tx, ty);
        g->tail++;
        if (g->tail >= MAXLEN) g->tail = 0;
    }

    if (grid[IDX(nx, ny)]) {                /* menabrak badan sendiri */
        die(g, nx, ny);
        return;
    }

    cell(hx, hy, sc[g->head]);              /* kepala lama jadi badan berwarna */
    g->head++;
    if (g->head >= MAXLEN) g->head = 0;
    sx[g->head] = (uint8_t)nx;
    sy[g->head] = (uint8_t)ny;
    sc[g->head] = next_color(g);
    grid[IDX(nx, ny)] = 1;
    draw_head(g, nx, ny);

    if (eat) {                              /* ular tumbuh panjang */
        g->len++;
        g->score++;
        if (g->score > g->hi) g->hi = g->score;
        g->lvlc++;
        if (g->lvlc >= 4) {                 /* tiap 4 apel: naik level, makin cepat */
            g->lvlc = 0;
            if (g->level < 7) {
                g->level++;
                g->delay = 10 - g->level;
            }
        }
        if (g->len >= MAXLEN - 1) {         /* arena penuh = menang, anggap selesai */
            die(g, nx, ny);
            return;
        }
        place_food(g);
        hud_values(g);
    }
}

/* ---------- empat fungsi kerangka jobsheet ---------- */
static void game_init(game_t *g)
{
    g->hi = 0;
    g->state = ST_MENU;
    draw_menu(g);
}

static void game_input(game_t *g)
{
    if (g->state == ST_MENU || g->state == ST_GAMEOVER) {
        if (key_pressed(KEY_ENTER)) play_start(g);
        return;
    }

    /* tidak boleh langsung berbalik arah 180 derajat */
    if ((key_down(KEY_UP) || key_down(KEY_W)) && g->dy == 0) {
        g->ndx = 0;  g->ndy = -1;
    } else if ((key_down(KEY_DOWN) || key_down(KEY_S)) && g->dy == 0) {
        g->ndx = 0;  g->ndy = 1;
    } else if ((key_down(KEY_LEFT) || key_down(KEY_A)) && g->dx == 0) {
        g->ndx = -1; g->ndy = 0;
    } else if ((key_down(KEY_RIGHT) || key_down(KEY_D)) && g->dx == 0) {
        g->ndx = 1;  g->ndy = 0;
    }

    if (key_pressed(KEY_P)) {
        g->paused = !g->paused;
        hud_pause(g);
    }
}

static void game_update(game_t *g)
{
    if (g->state != ST_PLAY || g->paused) return;
    g->tick++;
    if (g->tick >= g->delay) {
        g->tick = 0;
        snake_step(g);
    }
}

static void game_draw(game_t *g)
{
    if (g->state == ST_PLAY) {
        draw_food(g);                       /* apel berkedip, hanya 1 sel per frame */
    } else if (g->state == ST_MENU) {
        int b = (int)((frame_count() >> 5) & 1);
        if (b != g->blink) {
            g->blink = b;
            fb_rect(0, 104, 160, 9, MENU_BG);
            if (b) ctext(106, "TEKAN ENTER UNTUK MULAI", 0xFC);
        }
    }
}

int main(void)
{
    game_t g;
    hal_init();
    game_init(&g);
    for (;;) {
        wait_vsync();
        game_input(&g);
        game_update(&g);
        game_draw(&g);
    }
}
