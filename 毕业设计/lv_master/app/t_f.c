
#if 1
#include "lvgl/lvgl.h"

#define GAME_WIDTH  300
#define GAME_HEIGHT 200
#define GRID_SIZE   10
#define BTN_SIZE    40

typedef struct {
    lv_obj_t* container;
    lv_obj_t* food;
    lv_obj_t* snake[100];
    int snake_length;
    int dir;
    int next_dir;
    int score;
    lv_obj_t* score_label;
    lv_obj_t* btn_up;
    lv_obj_t* btn_down;
    lv_obj_t* btn_left;
    lv_obj_t* btn_right;
} game_t;

game_t game;
lv_timer_t* game_timer;

// 创建控制按钮
void create_control_buttons() {
    // 上方向按钮
    game.btn_up = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_up, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_up, LV_ALIGN_RIGHT_MID, -BTN_SIZE-10, -BTN_SIZE*2);
    lv_obj_t* label_up = lv_label_create(game.btn_up);
    lv_label_set_text(label_up, LV_SYMBOL_UP);

    // 下方向按钮
    game.btn_down = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_down, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_down, LV_ALIGN_RIGHT_MID, -BTN_SIZE-10, BTN_SIZE*2);
    lv_obj_t* label_down = lv_label_create(game.btn_down);
    lv_label_set_text(label_down, LV_SYMBOL_DOWN);

    // 左方向按钮
    game.btn_left = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_left, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_left, LV_ALIGN_RIGHT_MID, -BTN_SIZE*2-15, 0);
    lv_obj_t* label_left = lv_label_create(game.btn_left);
    lv_label_set_text(label_left, LV_SYMBOL_LEFT);

    // 右方向按钮
    game.btn_right = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_right, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_right, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_t* label_right = lv_label_create(game.btn_right);
    lv_label_set_text(label_right, LV_SYMBOL_RIGHT);

    // 设置按钮样式
    lv_obj_set_style_bg_color(game.btn_up, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_down, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_left, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_right, lv_color_hex(0x0099ff), 0);
}

// 按钮事件回调
void button_event_handler(lv_event_t * e) {
    lv_obj_t* target = lv_event_get_target(e);

    if(target == game.btn_up && game.dir != 2) {
        game.next_dir = 0;
    }
    else if(target == game.btn_down && game.dir != 0) {
        game.next_dir = 2;
    }
    else if(target == game.btn_left && game.dir != 1) {
        game.next_dir = 3;
    }
    else if(target == game.btn_right && game.dir != 3) {
        game.next_dir = 1;
    }
}




// 生成随机位置的食物
void create_food() {
 if(game.food) {
        lv_obj_del(game.food);
        game.food = NULL;
    }

    // 移除+1偏移，确保坐标对齐
    lv_coord_t x = lv_rand(0, (GAME_WIDTH/GRID_SIZE)-1) * GRID_SIZE;
    lv_coord_t y = lv_rand(0, (GAME_HEIGHT/GRID_SIZE)-1) * GRID_SIZE;

    game.food = lv_obj_create(game.container);
    lv_obj_set_size(game.food, GRID_SIZE-2, GRID_SIZE-2);
    lv_obj_set_style_bg_color(game.food, lv_color_hex(0xff0000), 0);
    lv_obj_set_pos(game.food, x, y); // 现在坐标完全对齐网格
}

void game_init() {
    // 初始化游戏容器（同之前代码）
    game.container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(game.container, GAME_WIDTH, GAME_HEIGHT);
    lv_obj_align(game.container, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_set_style_border_width(game.container, 0, 0);
    lv_obj_set_style_bg_color(game.container, lv_color_hex(0x000000), 0);


    // 创建返回按键


    // 初始化蛇（同之前代码）
    game.snake_length = 3;
    game.dir = 1;
    game.next_dir = 1;

    for(int i=0; i<game.snake_length; i++) {
        game.snake[i] = lv_obj_create(game.container);
        lv_obj_set_size(game.snake[i], GRID_SIZE-2, GRID_SIZE-2);
        lv_obj_set_style_bg_color(game.snake[i], lv_color_hex(0x00ff00), 0);
        lv_obj_set_pos(game.snake[i], 50 - i*GRID_SIZE, 100);
    }

    // 创建控制按钮
    create_control_buttons();

    // 为按钮添加事件
    lv_obj_add_event_cb(game.btn_up, button_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(game.btn_down, button_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(game.btn_left, button_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(game.btn_right, button_event_handler, LV_EVENT_CLICKED, NULL);

    // 得分标签（同之前代码）
    game.score_label = lv_label_create(lv_scr_act());
    lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
    lv_obj_align(game.score_label, LV_ALIGN_TOP_RIGHT, -10, 10);

    create_food();
}

// 处理方向键输入
void handle_input(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_get_act());

        switch(key) {
            case LV_KEY_UP:    if(game.dir != 2) game.next_dir = 0; break;
            case LV_KEY_RIGHT: if(game.dir != 3) game.next_dir = 1; break;
            case LV_KEY_DOWN:  if(game.dir != 0) game.next_dir = 2; break;
            case LV_KEY_LEFT:  if(game.dir != 1) game.next_dir = 3; break;
        }
    }
}

// 碰撞检测
int check_collision() {
   lv_coord_t head_x = lv_obj_get_x(game.snake[0]);
    lv_coord_t head_y = lv_obj_get_y(game.snake[0]);

    // 使用范围检测替代精确坐标匹配
    lv_coord_t food_x = lv_obj_get_x(game.food);
    lv_coord_t food_y = lv_obj_get_y(game.food);

    // 检测区域重叠（3像素容差）
    if(abs(head_x - food_x) <= 3 &&
       abs(head_y - food_y) <= 3) {
        game.score += 10;
        lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
        create_food();
        return 2;
    }

    // 食物碰撞检测
    food_x = lv_obj_get_x(game.food);
    food_y = lv_obj_get_y(game.food);
    if(head_x == food_x && head_y == food_y) {
        game.score += 10;
        lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
        create_food();
        return 2;
    }

    return 0;
}

// 游戏主循环
void game_update(lv_timer_t * timer) {
    game.dir = game.next_dir;

    // 移动蛇身体（从尾部向前更新位置）
    for(int i=game.snake_length-1; i>0; i--) {
        lv_coord_t x = lv_obj_get_x(game.snake[i-1]);
        lv_coord_t y = lv_obj_get_y(game.snake[i-1]);
        lv_obj_set_pos(game.snake[i], x, y);
    }

    // 移动蛇头
    lv_coord_t head_x = lv_obj_get_x(game.snake[0]);
    lv_coord_t head_y = lv_obj_get_y(game.snake[0]);

    switch(game.dir) {
        case 0: head_y -= GRID_SIZE; break; // 上
        case 1: head_x += GRID_SIZE; break; // 右
        case 2: head_y += GRID_SIZE; break; // 下
        case 3: head_x -= GRID_SIZE; break; // 左
    }
    lv_obj_set_pos(game.snake[0], head_x, head_y);

    int collision = check_collision();
    if(collision == 2) {
        // 正确获取最后一个身体块的位置
        lv_coord_t last_x = lv_obj_get_x(game.snake[game.snake_length-1]);
        lv_coord_t last_y = lv_obj_get_y(game.snake[game.snake_length-1]);

        // 创建新身体块
        game.snake[game.snake_length] = lv_obj_create(game.container);
        lv_obj_set_size(game.snake[game.snake_length], GRID_SIZE-2, GRID_SIZE-2);
        lv_obj_set_style_bg_color(game.snake[game.snake_length], lv_color_hex(0x00ff00), 0);
        lv_obj_set_pos(game.snake[game.snake_length], last_x, last_y);
        game.snake_length++;
    }
}

void snake_game() {
    game_init();

    // 创建游戏定时器（每200ms更新）
    game_timer = lv_timer_create(game_update, 200, NULL);

}
#else
#include "lvgl/lvgl.h"

#define GAME_WIDTH  300
#define GAME_HEIGHT 200
#define GRID_SIZE   10
#define BTN_SIZE    40

typedef struct {
    lv_obj_t* container;
    lv_obj_t* food;
    lv_obj_t* snake[100];
    int snake_length;
    int dir;
    int next_dir;
    int score;
    lv_obj_t* score_label;
    lv_obj_t* btn_up;
    lv_obj_t* btn_down;
    lv_obj_t* btn_left;
    lv_obj_t* btn_right;
    bool game_over;
} game_t;

game_t game;
lv_timer_t* game_timer;


static void msgbox_event_handler(lv_event_t * e);


// 创建控制按钮
void create_control_buttons() {
    // 上方向按钮
    game.btn_up = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_up, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_up, LV_ALIGN_RIGHT_MID, -BTN_SIZE-10, -BTN_SIZE*2);
    lv_obj_t* label_up = lv_label_create(game.btn_up);
    lv_label_set_text(label_up, LV_SYMBOL_UP);

    // 下方向按钮
    game.btn_down = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_down, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_down, LV_ALIGN_RIGHT_MID, -BTN_SIZE-10, BTN_SIZE*2);
    lv_obj_t* label_down = lv_label_create(game.btn_down);
    lv_label_set_text(label_down, LV_SYMBOL_DOWN);

    // 左方向按钮
    game.btn_left = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_left, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_left, LV_ALIGN_RIGHT_MID, -BTN_SIZE*2-15, 0);
    lv_obj_t* label_left = lv_label_create(game.btn_left);
    lv_label_set_text(label_left, LV_SYMBOL_LEFT);

    // 右方向按钮
    game.btn_right = lv_btn_create(lv_scr_act());
    lv_obj_set_size(game.btn_right, BTN_SIZE, BTN_SIZE);
    lv_obj_align(game.btn_right, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_t* label_right = lv_label_create(game.btn_right);
    lv_label_set_text(label_right, LV_SYMBOL_RIGHT);

    // 设置按钮样式
    lv_obj_set_style_bg_color(game.btn_up, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_down, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_left, lv_color_hex(0x0099ff), 0);
    lv_obj_set_style_bg_color(game.btn_right, lv_color_hex(0x0099ff), 0);
}

void button_event_handler(lv_event_t * e) {
    if(game.game_over) return;

    lv_obj_t* target = lv_event_get_target(e);

    if(target == game.btn_up && game.dir != 2) {
        game.next_dir = 0;
    }
    else if(target == game.btn_down && game.dir != 0) {
        game.next_dir = 2;
    }
    else if(target == game.btn_left && game.dir != 1) {
        game.next_dir = 3;
    }
    else if(target == game.btn_right && game.dir != 3) {
        game.next_dir = 1;
    }
}

void create_food() {
    if(game.food) {
        lv_obj_del(game.food);
        game.food = NULL;
    }

    lv_coord_t x = lv_rand(0, (GAME_WIDTH/GRID_SIZE)-1) * GRID_SIZE;
    lv_coord_t y = lv_rand(0, (GAME_HEIGHT/GRID_SIZE)-1) * GRID_SIZE;

    game.food = lv_obj_create(game.container);
    lv_obj_set_size(game.food, GRID_SIZE-2, GRID_SIZE-2);
    lv_obj_set_style_bg_color(game.food, lv_color_hex(0xff0000), 0);
    lv_obj_set_pos(game.food, x, y);
}


// 碰撞检测
int check_collision() {
   lv_coord_t head_x = lv_obj_get_x(game.snake[0]);
    lv_coord_t head_y = lv_obj_get_y(game.snake[0]);

    // 使用范围检测替代精确坐标匹配
    lv_coord_t food_x = lv_obj_get_x(game.food);
    lv_coord_t food_y = lv_obj_get_y(game.food);

    // 检测区域重叠（3像素容差）
    if(abs(head_x - food_x) <= 3 &&
       abs(head_y - food_y) <= 3) {
        game.score += 10;
        lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
        create_food();
        return 2;
    }

    // 食物碰撞检测
    food_x = lv_obj_get_x(game.food);
    food_y = lv_obj_get_y(game.food);
    if(head_x == food_x && head_y == food_y) {
        game.score += 10;
        lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
        create_food();
        return 2;
    }

    return 0;
}

void game_update(lv_timer_t * timer) {
    if(game.game_over) return;

    game.dir = game.next_dir;

    // 移动蛇身体
    for(int i=game.snake_length-1; i>0; i--) {
        lv_coord_t x = lv_obj_get_x(game.snake[i-1]);
        lv_coord_t y = lv_obj_get_y(game.snake[i-1]);
        lv_obj_set_pos(game.snake[i], x, y);
    }

    // 移动蛇头
    lv_coord_t head_x = lv_obj_get_x(game.snake[0]);
    lv_coord_t head_y = lv_obj_get_y(game.snake[0]);

    switch(game.dir) {
        case 0: head_y -= GRID_SIZE; break;
        case 1: head_x += GRID_SIZE; break;
        case 2: head_y += GRID_SIZE; break;
        case 3: head_x -= GRID_SIZE; break;
    }

    // 边界检测
    if(head_x < 0 || head_x >= GAME_WIDTH || head_y < 0 || head_y >= GAME_HEIGHT) {
        game_over();
        return;
    }

    lv_obj_set_pos(game.snake[0], head_x, head_y);

    int collision = check_collision();
    if(collision == 2) {
        lv_coord_t last_x = lv_obj_get_x(game.snake[game.snake_length-1]);
        lv_coord_t last_y = lv_obj_get_y(game.snake[game.snake_length-1]);

        game.snake[game.snake_length] = lv_obj_create(game.container);
        lv_obj_set_size(game.snake[game.snake_length], GRID_SIZE-2, GRID_SIZE-2);
        lv_obj_set_style_bg_color(game.snake[game.snake_length], lv_color_hex(0x00ff00), 0);
        lv_obj_set_pos(game.snake[game.snake_length], last_x, last_y);
        game.snake_length++;
    }
}


void game_reset() {
    // 删除旧对象
    if(game.container) lv_obj_del(game.container);
    if(game.btn_up) lv_obj_del(game.btn_up);
    if(game.btn_down) lv_obj_del(game.btn_down);
    if(game.btn_left) lv_obj_del(game.btn_left);
    if(game.btn_right) lv_obj_del(game.btn_right);
    if(game.score_label) lv_obj_del(game.score_label);

    // 重置游戏状态
    game.container = NULL;
    game.food = NULL;
    game.snake_length = 0;
    game.dir = 1;
    game.next_dir = 1;
    game.score = 0;
    game.game_over = false;

    // 重新初始化
    game.container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(game.container, GAME_WIDTH, GAME_HEIGHT);
    lv_obj_align(game.container, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_set_style_border_width(game.container, 0, 0);
    lv_obj_set_style_bg_color(game.container, lv_color_hex(0x000000), 0);

    // 初始化蛇
    game.snake_length = 3;
    for(int i=0; i<game.snake_length; i++) {
        game.snake[i] = lv_obj_create(game.container);
        lv_obj_set_size(game.snake[i], GRID_SIZE-2, GRID_SIZE-2);
        lv_obj_set_style_bg_color(game.snake[i], lv_color_hex(0x00ff00), 0);
        lv_obj_set_pos(game.snake[i], 50 - i*GRID_SIZE, 100);
    }

    create_control_buttons();
    game.score_label = lv_label_create(lv_scr_act());
    lv_label_set_text_fmt(game.score_label, "Score: %d", game.score);
    lv_obj_align(game.score_label, LV_ALIGN_TOP_RIGHT, -10, 10);
    create_food();

    // 重新创建定时器
    if(game_timer) lv_timer_del(game_timer);
    game_timer = lv_timer_create(game_update, 200, NULL);
}

void game_over() {
    game.game_over = true;
    lv_timer_pause(game_timer);


    // 创建游戏结束对话框
    lv_obj_t * mbox = lv_msgbox_create(lv_scr_act(), "Game Over", "Hit the wall! Play again?", NULL, true);
    // lv_msgbox_add_btns(mbox, "Restart", "Exit", NULL);
    lv_obj_add_event_cb(mbox, msgbox_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_center(mbox);

}

// 消息框事件处理函数（静态函数）
static void msgbox_event_handler(lv_event_t * e) {
    lv_obj_t * mbox = lv_event_get_current_target(e);

    if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        uint16_t btn_id = lv_msgbox_get_active_btn(mbox);
        if(btn_id == 0) { // Restart
            game_reset();
        } else { // Exit
            // 清理游戏对象
            if(game.container) lv_obj_del(game.container);
            if(game.btn_up) lv_obj_del(game.btn_up);
            if(game.btn_down) lv_obj_del(game.btn_down);
            if(game.btn_left) lv_obj_del(game.btn_left);
            if(game.btn_right) lv_obj_del(game.btn_right);
            if(game.score_label) lv_obj_del(game.score_label);

            // 删除定时器
            if(game_timer) {
                lv_timer_del(game_timer);
                game_timer = NULL;
            }

            // 重置游戏状态
            memset(&game, 0, sizeof(game_t));
        }
        lv_obj_del(mbox); // 删除消息框
    }
}



void snake_game() {
    game_reset(); // 使用reset代替init来确保清理旧状态
}


#endif
