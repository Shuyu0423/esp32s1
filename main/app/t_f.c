#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_WIDTH  300
#define GAME_HEIGHT 200
#define GRID_SIZE   10
#define BTN_SIZE    40

typedef struct {
    lv_obj_t *container;
    lv_obj_t *food;
    lv_obj_t *snake[100];
    int snake_length;
    int dir;
    int next_dir;
    int score;
    lv_obj_t *score_label;
    lv_obj_t *btn_up;
    lv_obj_t *btn_down;
    lv_obj_t *btn_left;
    lv_obj_t *btn_right;
    bool game_over;
} game_t;

static game_t game;
static lv_timer_t *game_timer;

static void game_over(void);
static void game_reset(void);

/* Create direction control buttons */
static void create_control_buttons(void)
{
    game.btn_up = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_up, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_up, LV_ALIGN_RIGHT_MID, -BTN_SIZE - 10, -BTN_SIZE * 2);
    lv_obj_t *label_up = lv_label_create(game.btn_up);
    lv_label_set_text(label_up, LV_SYMBOL_UP);

    game.btn_down = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_down, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_down, LV_ALIGN_RIGHT_MID, -BTN_SIZE - 10, BTN_SIZE * 2);
    lv_obj_t *label_down = lv_label_create(game.btn_down);
    lv_label_set_text(label_down, LV_SYMBOL_DOWN);

    game.btn_left = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_left, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_left, LV_ALIGN_RIGHT_MID, -BTN_SIZE * 2 - 15, 0);
    lv_obj_t *label_left = lv_label_create(game.btn_left);
    lv_label_set_text(label_left, LV_SYMBOL_LEFT);

    game.btn_right = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_right, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_right, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_t *label_right = lv_label_create(game.btn_right);
    lv_label_set_text(label_right, LV_SYMBOL_RIGHT);

    lv_obj_set_style_bg_color(game.btn_up, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_down, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_left, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_right, lv_color_hex(0x0099ff), 0);
}

static void button_event_handler(lv_event_t *e)
{
    if (game.game_over) return;

    lv_obj_t *target = lv_event_get_target(e);

    if (target == game.btn_up && game.dir != 2) {
        game.next_dir = 0;
    } else if (target == game.btn_down && game.dir != 0) {
        game.next_dir = 2;
    } else if (target == game.btn_left && game.dir != 1) {
        game.next_dir = 3;
    } else if (target == game.btn_right && game.dir != 3) {
        game.next_dir = 1;
    }
}

static void create_food(void)
{
    if (game.food) {
        lv_obj_delete(game.food);
        game.food = NULL;
    }

    lv_coord_t x = lv_rand(0, (GAME_WIDTH / GRID_SIZE) - 1) * GRID_SIZE;
    lv_coord_t y = lv_rand(0, (GAME_HEIGHT / GRID_SIZE) - 1) * GRID_SIZE;

    game.food = lv_obj_create(game.container);
    lv_obj_set_size(game.food, GRID_SIZE - 2, GRID_SIZE - 2);
    lv_obj_set_style_bg_color(game.food, lv_color_hex(0xff0000), 0);
    lv_obj_set_pos(game.food, x, y);
}

static void init_game_objects(void)
{
    game.container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(game.container, GAME_WIDTH, GAME_HEIGHT);
    lv_obj_align(game.container, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_set_style_border_width(game.container, 0, 0);
    lv_obj_set_style_bg_color(game.container, lv_color_hex(0x000000), 0);

    game.snake_length = 3;
    game.dir = 1;
    game.next_dir = 1;

    for (int i = 0; i < game.snake_length; i++) {
        game.snake[i] = lv_obj_create(game.container);
        lv_obj_set_size(game.snake[i], GRID_SIZE - 2, GRID_SIZE - 2);
        lv_obj_set_style_bg_color(game.snake[i], lv_color_hex(0x00ff00), 0);
        lv_obj_set_pos(game.snake[i], 50 - i * GRID_SIZE, 100);
    }

    create_control_buttons();
    lv_obj_add_event_cb(game.btn_up, button_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(game.btn_down, button_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(game.btn_left, button_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(game.btn_right, button_event_handler, LV_EVENT_CLICKED, NULL);

    game.score_label = lv_label_create(lv_scr_act());
    lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
    lv_obj_align(game.score_label, LV_ALIGN_TOP_RIGHT, -10, 10);

    create_food();
}

static int check_collision(void)
{
    lv_coord_t head_x = lv_obj_get_x(game.snake[0]);
    lv_coord_t head_y = lv_obj_get_y(game.snake[0]);

    lv_coord_t food_x = lv_obj_get_x(game.food);
    lv_coord_t food_y = lv_obj_get_y(game.food);

    if (abs(head_x - food_x) <= 3 && abs(head_y - food_y) <= 3) {
        game.score += 10;
        lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
        create_food();
        return 2;
    }

    return 0;
}

static void game_update(lv_timer_t *timer)
{
    if (game.game_over) return;

    game.dir = game.next_dir;

    /* Move body (from tail towards head) */
    for (int i = game.snake_length - 1; i > 0; i--) {
        lv_coord_t x = lv_obj_get_x(game.snake[i - 1]);
        lv_coord_t y = lv_obj_get_y(game.snake[i - 1]);
        lv_obj_set_pos(game.snake[i], x, y);
    }

    /* Move head */
    lv_coord_t head_x = lv_obj_get_x(game.snake[0]);
    lv_coord_t head_y = lv_obj_get_y(game.snake[0]);

    switch (game.dir) {
    case 0: head_y -= GRID_SIZE; break;
    case 1: head_x += GRID_SIZE; break;
    case 2: head_y += GRID_SIZE; break;
    case 3: head_x -= GRID_SIZE; break;
    }

    /* Wall collision check */
    if (head_x < 0 || head_x >= GAME_WIDTH || head_y < 0 || head_y >= GAME_HEIGHT) {
        game_over();
        return;
    }

    lv_obj_set_pos(game.snake[0], head_x, head_y);

    int collision = check_collision();
    if (collision == 2) {
        lv_coord_t last_x = lv_obj_get_x(game.snake[game.snake_length - 1]);
        lv_coord_t last_y = lv_obj_get_y(game.snake[game.snake_length - 1]);

        game.snake[game.snake_length] = lv_obj_create(game.container);
        lv_obj_set_size(game.snake[game.snake_length], GRID_SIZE - 2, GRID_SIZE - 2);
        lv_obj_set_style_bg_color(game.snake[game.snake_length], lv_color_hex(0x00ff00), 0);
        lv_obj_set_pos(game.snake[game.snake_length], last_x, last_y);
        game.snake_length++;
    }
}

static void game_reset(void)
{
    if (game.container) lv_obj_delete(game.container);
    if (game.btn_up) lv_obj_delete(game.btn_up);
    if (game.btn_down) lv_obj_delete(game.btn_down);
    if (game.btn_left) lv_obj_delete(game.btn_left);
    if (game.btn_right) lv_obj_delete(game.btn_right);
    if (game.score_label) lv_obj_delete(game.score_label);

    game.container = NULL;
    game.food = NULL;
    game.snake_length = 0;
    game.dir = 1;
    game.next_dir = 1;
    game.score = 0;
    game.game_over = false;

    init_game_objects();

    if (game_timer) lv_timer_delete(game_timer);
    game_timer = lv_timer_create(game_update, 200, NULL);
}

/* Restart button callback */
static void restart_btn_cb(lv_event_t *e)
{
    lv_obj_t *mbox = lv_event_get_user_data(e);
    lv_msgbox_close(mbox);
    game_reset();
}

/* Close button callback - just close and clean up */
static void close_btn_cb(lv_event_t *e)
{
    lv_obj_t *mbox = lv_event_get_user_data(e);
    lv_msgbox_close(mbox);

    if (game.container) lv_obj_delete(game.container);
    if (game.btn_up) lv_obj_delete(game.btn_up);
    if (game.btn_down) lv_obj_delete(game.btn_down);
    if (game.btn_left) lv_obj_delete(game.btn_left);
    if (game.btn_right) lv_obj_delete(game.btn_right);
    if (game.score_label) lv_obj_delete(game.score_label);

    if (game_timer) {
        lv_timer_delete(game_timer);
        game_timer = NULL;
    }

    memset(&game, 0, sizeof(game_t));
}

static void game_over(void)
{
    game.game_over = true;
    lv_timer_pause(game_timer);

    lv_obj_t *mbox = lv_msgbox_create(NULL);
    lv_msgbox_add_title(mbox, "Game Over");
    lv_msgbox_add_text(mbox, "Hit the wall! Play again?");
    lv_obj_t *btn_restart = lv_msgbox_add_footer_button(mbox, "Restart");
    lv_obj_t *btn_close = lv_msgbox_add_footer_button(mbox, "Exit");
    lv_obj_center(mbox);

    lv_obj_add_event_cb(btn_restart, restart_btn_cb, LV_EVENT_CLICKED, mbox);
    lv_obj_add_event_cb(btn_close, close_btn_cb, LV_EVENT_CLICKED, mbox);
}

void snake_game(void)
{
    memset(&game, 0, sizeof(game_t));
    game_reset();
}
