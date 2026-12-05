/*
 * game.c -- GAME SNAKE (RV32 Game Kit - Kelompok 2)
 *
 * Kontrol:
 *   - Panah (ATAS/BAWAH/KIRI/KANAN) atau W/A/S/D : Gerakkan ular
 *   - SPASI / ENTER                             : Mulai / Main lagi
 *   - ESC                                       : Kembali ke menu saat Game Over
 */
#include "hal.h"

/* Grid arena permainan: masing-masing sel 4x4 piksel */
/* Area bermain: x = 4..155 (38 kolom), y = 14..113 (25 baris) */
#define CELL_SHIFT 2
#define CELL_SIZE  (1 << CELL_SHIFT)
#define ARENA_X    4
#define ARENA_Y    14
#define GRID_W     38
#define GRID_H     25

#define MAX_SNAKE  160

typedef enum {
    ST_MENU,
    ST_PLAY,
    ST_OVER
} GameState;

typedef struct {
    int8_t x;
    int8_t y;
} Point;

static Point snake[MAX_SNAKE];
static int snake_len;
static int8_t dir_x, dir_y;
static int8_t next_dir_x, next_dir_y;
static Point food;
static int score;
static int high_score = 0;
static GameState state = ST_MENU;

static void draw_cell(int8_t gx, int8_t gy, uint8_t color)
{
    int px = ARENA_X + ((int)gx << CELL_SHIFT);
    int py = ARENA_Y + ((int)gy << CELL_SHIFT);
    fb_rect(px, py, CELL_SIZE, CELL_SIZE, color);
}

static int is_on_snake(int8_t gx, int8_t gy)
{
    for (int i = 0; i < snake_len; i++) {
        if (snake[i].x == gx && snake[i].y == gy) {
            return 1;
        }
    }
    return 0;
}

static void spawn_food(void)
{
    int8_t fx, fy;
    int tries = 0;

    do {
        uint16_t r = rand16();
        fx = (int8_t)((r & 0xFF) % GRID_W);
        fy = (int8_t)((r >> 8) % GRID_H);
        tries++;
    } while (is_on_snake(fx, fy) && tries < 256);

    food.x = fx;
    food.y = fy;
    draw_cell(food.x, food.y, COLOR_RED);
}

static void update_hud(void)
{
    fb_rect(26, 4, 24, 6, COLOR_BLACK);
    fb_number(26, 4, score, COLOR_YELLOW);

    fb_rect(128, 4, 24, 6, COLOR_BLACK);
    fb_number(128, 4, high_score, COLOR_CYAN);

    int disp_s = (score > 99) ? 99 : score;
    int disp_h = (high_score > 99) ? 99 : high_score;
    score_show(disp_s, disp_h);
}

static void draw_menu(void)
{
    fb_clear(COLOR_BLACK);
    fb_frame(2, 2, SCREEN_W - 4, SCREEN_H - 4, COLOR_GRAY);

    int w_title = fb_text_width("SNAKE RV32", 2);
    fb_text_big((SCREEN_W - w_title) >> 1, 24, "SNAKE RV32", COLOR_GREEN, 2);

    int w_sub = fb_text_width("KELOMPOK 2 - BASYS 3", 1);
    fb_text((SCREEN_W - w_sub) >> 1, 48, "KELOMPOK 2 - BASYS 3", COLOR_YELLOW);

    int w_ctrl = fb_text_width("GERAK: PANAH / WASD", 1);
    fb_text((SCREEN_W - w_ctrl) >> 1, 68, "GERAK: PANAH / WASD", COLOR_WHITE);

    int w_start = fb_text_width("TEKAN SPASI / ENTER", 1);
    fb_text((SCREEN_W - w_start) >> 1, 88, "TEKAN SPASI / ENTER", COLOR_CYAN);

    led_set(0x0000);
    score_show(0, (high_score > 99) ? 99 : high_score);
}

static void start_game(void)
{
    fb_clear(COLOR_BLACK);

    /* Header HUD atas */
    fb_text(4, 4, "SKOR:", COLOR_WHITE);
    fb_text(108, 4, "HI:", COLOR_WHITE);

    /* Bingkai arena permainan */
    fb_frame(ARENA_X - 1, ARENA_Y - 1,
             (GRID_W << CELL_SHIFT) + 2,
             (GRID_H << CELL_SHIFT) + 2,
             COLOR_GRAY);

    snake_len = 4;
    int8_t sx = GRID_W >> 1;
    int8_t sy = GRID_H >> 1;

    for (int i = 0; i < snake_len; i++) {
        snake[i].x = sx - i;
        snake[i].y = sy;
        draw_cell(snake[i].x, snake[i].y, (i == 0) ? COLOR_YELLOW : COLOR_GREEN);
    }

    dir_x = 1;
    dir_y = 0;
    next_dir_x = 1;
    next_dir_y = 0;
    score = 0;

    led_set(0x0001);
    update_hud();
    spawn_food();
    state = ST_PLAY;
}

static void draw_game_over(void)
{
    fb_rect(26, 44, 108, 42, COLOR_BLACK);
    fb_frame(26, 44, 108, 42, COLOR_RED);

    int w_over = fb_text_width("GAME OVER", 1);
    fb_text((SCREEN_W - w_over) >> 1, 51, "GAME OVER", COLOR_RED);

    int w_rst = fb_text_width("SPASI: MAIN LAGI", 1);
    fb_text((SCREEN_W - w_rst) >> 1, 64, "SPASI: MAIN LAGI", COLOR_WHITE);

    int w_mnu = fb_text_width("ESC: KE MENU", 1);
    fb_text((SCREEN_W - w_mnu) >> 1, 74, "ESC: KE MENU", COLOR_GRAY);

    led_set(0x7FFF);
}

static void read_play_input(void)
{
    if ((key_down(KEY_UP) || key_down(KEY_W)) && dir_y != 1) {
        next_dir_x = 0;
        next_dir_y = -1;
    } else if ((key_down(KEY_DOWN) || key_down(KEY_S)) && dir_y != -1) {
        next_dir_x = 0;
        next_dir_y = 1;
    } else if ((key_down(KEY_LEFT) || key_down(KEY_A)) && dir_x != 1) {
        next_dir_x = -1;
        next_dir_y = 0;
    } else if ((key_down(KEY_RIGHT) || key_down(KEY_D)) && dir_x != -1) {
        next_dir_x = 1;
        next_dir_y = 0;
    }
}

static void step_snake(void)
{
    dir_x = next_dir_x;
    dir_y = next_dir_y;

    int8_t nx = snake[0].x + dir_x;
    int8_t ny = snake[0].y + dir_y;

    /* Cek tabrakan dinding */
    if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) {
        state = ST_OVER;
        draw_game_over();
        return;
    }

    /* Cek tabrakan tubuh ular sendiri */
    for (int i = 0; i < snake_len - 1; i++) {
        if (snake[i].x == nx && snake[i].y == ny) {
            state = ST_OVER;
            draw_game_over();
            return;
        }
    }

    int ate = (nx == food.x && ny == food.y);

    if (ate) {
        if (snake_len < MAX_SNAKE) {
            snake_len++;
        }
        score++;
        if (score > high_score) {
            high_score = score;
        }
        update_hud();

        /* Nyalakan bar LED sesuai panjang ular */
        int bars = snake_len - 3;
        if (bars > 15) bars = 15;
        led_set((uint16_t)((1u << bars) - 1u));
    } else {
        /* Hapus segmen ekor paling belakang agar layar tidak berkedip */
        Point tail = snake[snake_len - 1];
        draw_cell(tail.x, tail.y, COLOR_BLACK);
    }

    /* Ubah warna kepala lama menjadi warna tubuh */
    draw_cell(snake[0].x, snake[0].y, COLOR_GREEN);

    /* Geser koordinat segmen tubuh */
    for (int i = snake_len - 1; i > 0; i--) {
        snake[i] = snake[i - 1];
    }
    snake[0].x = nx;
    snake[0].y = ny;

    /* Gambar kepala baru */
    draw_cell(nx, ny, COLOR_YELLOW);

    if (ate) {
        spawn_food();
    }
}

int main(void)
{
    hal_init();
    draw_menu();

    uint32_t tick = 0;

    for (;;) {
        wait_vsync();

        if (state == ST_MENU) {
            if (key_pressed(KEY_SPACE) || key_pressed(KEY_ENTER) ||
                key_pressed(KEY_UP) || key_pressed(KEY_W)) {
                start_game();
                tick = 0;
            }
        } else if (state == ST_PLAY) {
            read_play_input();

            /* Kecepatan meningkat perlahan seiring bertambahnya skor */
            uint32_t speed = 8;
            if (score >= 15) speed = 4;
            else if (score >= 8) speed = 5;
            else if (score >= 4) speed = 6;

            tick++;
            if (tick >= speed) {
                tick = 0;
                step_snake();
            }
        } else if (state == ST_OVER) {
            if (key_pressed(KEY_SPACE) || key_pressed(KEY_ENTER)) {
                start_game();
                tick = 0;
            } else if (key_pressed(KEY_ESC)) {
                state = ST_MENU;
                draw_menu();
            }
        }
    }

    return 0;
}
