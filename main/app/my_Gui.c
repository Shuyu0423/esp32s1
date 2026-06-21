#include "lvgl.h"
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"

#include "lvgl_user.h"

/* Screen resolution - use LVGL v9 runtime functions */
#define MY_HOR_RES       800
#define MY_VER_RES       480

/* Object size definitions */
#define OBJ_WIDTH_LARGE  300
#define OBJ_WIDTH_SMALL  150
#define OBJ_HEIGHT_LARGE 300
#define OBJ_HEIGHT_SAMLL 150

#define SMALL_TO_BIG_SPACE      70
#define SPACING                 30

/* Coordinate calculations */
#define CENTER_X         (MY_HOR_RES / 2 - OBJ_HEIGHT_LARGE / 2)
#define CENTER_Y         (MY_VER_RES / 2 - OBJ_WIDTH_LARGE / 2)

#define LEFT_X           (CENTER_X - SMALL_TO_BIG_SPACE - OBJ_HEIGHT_SAMLL)
#define LEFT_Y           (LV_VER_RES / 2 - OBJ_WIDTH_SMALL / 2)

#define RIGHT_X          (CENTER_X + SMALL_TO_BIG_SPACE + OBJ_HEIGHT_LARGE)
#define RIGHT_Y          (LEFT_Y)

/* Supported objects: music, note, set */
#define SUPORT_OBJ_NUM   (3)

#define info_name_len   (10)
#define info_addr_len   (40)

typedef struct
{
    const char info_name[info_name_len];
    const char info_addr[info_addr_len];
    const char *label_text;
    uint32_t color;
} INFO_BUF;

const INFO_BUF info_buf[SUPORT_OBJ_NUM] =
{
    {"music", "S:PICTURE/PNG/music.png", "Music",  0xFF6600},
    {"note",  "S:PICTURE/PNG/note.png",  "Note",   0x00CC66},
    {"set",   "S:PICTURE/PNG/set.png",   "Setting",0x9933FF},
};

/* Doubly linked list node */
typedef struct node
{
    lv_obj_t *obj;
    lv_obj_t *img;         /* icon container (colored square) */
    lv_obj_t *file_name;
    int id;
    struct node *prev;
    struct node *next;
} node_t;

node_t *nodes[SUPORT_OBJ_NUM];
node_t *current = NULL;

lv_obj_t *bg_obj;
lv_obj_t *autor_info_self;
lv_obj_t *autor_info_school;

/* RTC - disabled on ESP32 for now */
#if 0
/* RTC code placeholder - implement with ESP32 sntp/esp_timer later */
#endif

static void Autor_Info(void)
{
    autor_info_self = lv_label_create(lv_scr_act());
    lv_obj_align(autor_info_self, LV_ALIGN_BOTTOM_MID, -300, 0);
    lv_label_set_text(autor_info_self, "Author: ShuYu");
    lv_obj_set_style_text_color(autor_info_self, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(autor_info_self, &lv_font_montserrat_14, LV_STATE_DEFAULT);

    autor_info_school = lv_label_create(lv_scr_act());
    lv_obj_align(autor_info_school, LV_ALIGN_BOTTOM_MID, 200, 0);
    lv_label_set_text(autor_info_school, "CS&T 2105");
    lv_obj_set_style_text_color(autor_info_school, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(autor_info_school, &lv_font_montserrat_14, LV_STATE_DEFAULT);
}

/* Animation flag */
static bool is_animating = false;

static void anim_ready_cb(lv_anim_t *a)
{
    is_animating = false;
}

static void anim_width_cb(void *obj, int32_t v)
{
    lv_obj_set_width((lv_obj_t *)obj, v);
}

static void anim_height_cb(void *obj, int32_t v)
{
    lv_obj_set_height((lv_obj_t *)obj, v);
}

/* Scroll left: center->left, right->center, left->right */
static void scroll_left(void)
{
    if (is_animating) return;
    is_animating = true;

    node_t *old_left = current->prev;
    node_t *old_center = current;
    node_t *old_right = current->next;

    lv_anim_t a;

    /* Old center moves to left and shrinks */
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, CENTER_X, LEFT_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, CENTER_Y, LEFT_Y);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, OBJ_WIDTH_LARGE, OBJ_WIDTH_SMALL);
    lv_anim_set_exec_cb(&a, anim_width_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, OBJ_HEIGHT_LARGE, OBJ_HEIGHT_SAMLL);
    lv_anim_set_exec_cb(&a, anim_height_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    /* Old right moves to center and grows */
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, RIGHT_X, CENTER_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, RIGHT_Y, CENTER_Y);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, OBJ_WIDTH_SMALL, OBJ_WIDTH_LARGE);
    lv_anim_set_exec_cb(&a, anim_width_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, OBJ_HEIGHT_SAMLL, OBJ_HEIGHT_LARGE);
    lv_anim_set_exec_cb(&a, anim_height_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_set_ready_cb(&a, anim_ready_cb);
    lv_anim_start(&a);

    /* Old left moves to right */
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_left->obj);
    lv_anim_set_values(&a, LEFT_X, RIGHT_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_left->obj);
    lv_anim_set_values(&a, LEFT_Y, RIGHT_Y);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    current = old_right;
}

/* Scroll right: center->right, left->center, right->left */
static void scroll_right(void)
{
    if (is_animating) return;
    is_animating = true;

    node_t *old_left = current->prev;
    node_t *old_center = current;
    node_t *old_right = current->next;

    lv_anim_t a;

    /* Old center moves to right and shrinks */
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, CENTER_X, RIGHT_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, CENTER_Y, RIGHT_Y);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, OBJ_WIDTH_LARGE, OBJ_WIDTH_SMALL);
    lv_anim_set_exec_cb(&a, anim_width_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->obj);
    lv_anim_set_values(&a, OBJ_HEIGHT_LARGE, OBJ_HEIGHT_SAMLL);
    lv_anim_set_exec_cb(&a, anim_height_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    /* Old left moves to center and grows */
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_left->obj);
    lv_anim_set_values(&a, LEFT_X, CENTER_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_left->obj);
    lv_anim_set_values(&a, LEFT_Y, CENTER_Y);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_left->obj);
    lv_anim_set_values(&a, OBJ_WIDTH_SMALL, OBJ_WIDTH_LARGE);
    lv_anim_set_exec_cb(&a, anim_width_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_left->obj);
    lv_anim_set_values(&a, OBJ_HEIGHT_SAMLL, OBJ_HEIGHT_LARGE);
    lv_anim_set_exec_cb(&a, anim_height_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_set_ready_cb(&a, anim_ready_cb);
    lv_anim_start(&a);

    /* Old right moves to left */
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, RIGHT_X, LEFT_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, RIGHT_Y, LEFT_Y);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    current = old_left;
}

/* Forward declarations for sub-interfaces */
extern void Music_Interfaces_Child(void);
extern void Note_entry(void);
extern void create_dropdown_with_buttons(void);

static void switch_to(const char *file_name)
{
    if (strcmp(file_name, "music") == 0) {
        Music_Interfaces_Child();
    } else if (strcmp(file_name, "note") == 0) {
        Note_entry();
    } else if (strcmp(file_name, "set") == 0) {
        create_dropdown_with_buttons();
    }
}

/* Event callback */
static void event_handler(lv_event_t *e)
{
    lv_event_code_t e_event = lv_event_get_code(e);

    /* Debug: print ALL events to see if touch reaches us */
    if (e_event == LV_EVENT_PRESSED ||
        e_event == LV_EVENT_CLICKED ||
        e_event == LV_EVENT_SHORT_CLICKED ||
        e_event == LV_EVENT_RELEASED) {
        ESP_LOGI("GUI", "Event %d on node (animating=%d)", (int)e_event, is_animating);
    }

    if (is_animating) return;

    node_t *node = (node_t *)lv_event_get_user_data(e);

    if (node == current->prev && e_event == LV_EVENT_SHORT_CLICKED) {
        ESP_LOGI("GUI", "Scroll LEFT");
        scroll_left();
    } else if (node == current->next && e_event == LV_EVENT_SHORT_CLICKED) {
        ESP_LOGI("GUI", "Scroll RIGHT");
        scroll_right();
    } else if (e_event == LV_EVENT_SHORT_CLICKED && node == current) {
        int idx = (current->id - 1 + SUPORT_OBJ_NUM) % SUPORT_OBJ_NUM;
        ESP_LOGI("GUI", "Click CENTER - entering %s", info_buf[idx].info_name);
        for (uint8_t i = 0; i < SUPORT_OBJ_NUM; i++) {
            lv_obj_delete(nodes[i]->obj);
        }
        lv_obj_delete(autor_info_school);
        lv_obj_delete(autor_info_self);
        switch_to(info_buf[idx].info_name);
    }
}

static void create_label(lv_obj_t *label_text, const char *file_name)
{
    for (int i = 0; i < SUPORT_OBJ_NUM; i++) {
        if (strcmp(file_name, info_buf[i].info_name) == 0) {
            lv_label_set_text(label_text, info_buf[i].label_text);
            lv_obj_set_style_text_color(label_text, lv_color_black(), LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(label_text, &lv_font_montserrat_16, LV_STATE_DEFAULT);
            return;
        }
    }
}

/* Create icon from PNG file on SD card, fallback to colored square */
static lv_obj_t *create_icon(lv_obj_t *parent, const char *img_path, uint32_t fallback_color)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, img_path);
    lv_obj_set_align(img, LV_ALIGN_CENTER);
    return img;
}

void create_slider_nodes(void)
{
    for (int i = 0; i < SUPORT_OBJ_NUM; i++)
    {
        nodes[i] = (node_t *)lv_malloc(sizeof(node_t));
        nodes[i]->id = i + 1;
        nodes[i]->obj = lv_obj_create(lv_scr_act());
        lv_obj_set_scrollbar_mode(nodes[i]->obj, LV_SCROLLBAR_MODE_OFF);

        /* Label */
        nodes[i]->file_name = lv_label_create(nodes[i]->obj);
        create_label(nodes[i]->file_name, info_buf[i].info_name);
        lv_obj_align(nodes[i]->file_name, LV_ALIGN_BOTTOM_MID, 0, 5);

        /* Icon from SD card PNG */
        nodes[i]->img = create_icon(nodes[i]->obj,
                            info_buf[i].info_addr,
                            info_buf[i].color);

        /* Style */
        lv_obj_set_style_border_color(nodes[i]->obj, lv_color_hex(0xffffff), LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(nodes[i]->obj, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_radius(nodes[i]->obj, 10, 0);
        lv_obj_add_event_cb(nodes[i]->obj, event_handler, LV_EVENT_ALL, nodes[i]);
    }

    /* Link doubly linked list */
    for (int i = 0; i < SUPORT_OBJ_NUM; i++) {
        nodes[i]->prev = nodes[(i - 1 + SUPORT_OBJ_NUM) % SUPORT_OBJ_NUM];
        nodes[i]->next = nodes[(i + 1) % SUPORT_OBJ_NUM];
    }

    /* Initial position: all 3 nodes visible */
    current = nodes[1];
    lv_obj_set_scrollbar_mode(lv_scr_act(), LV_SCROLLBAR_MODE_OFF);

    /* Left object */
    lv_obj_set_size(nodes[0]->obj, OBJ_WIDTH_SMALL, OBJ_HEIGHT_SAMLL);
    lv_obj_set_pos(nodes[0]->obj, LEFT_X, LEFT_Y);

    /* Center object */
    lv_obj_set_size(nodes[1]->obj, OBJ_WIDTH_LARGE, OBJ_HEIGHT_LARGE);
    lv_obj_set_pos(nodes[1]->obj, CENTER_X, CENTER_Y);

    /* Right object */
    lv_obj_set_size(nodes[2]->obj, OBJ_WIDTH_SMALL, OBJ_HEIGHT_SAMLL);
    lv_obj_set_pos(nodes[2]->obj, RIGHT_X, RIGHT_Y);
}

void Root_Interfaces(void)
{
    ESP_LOGI("GUI", "Root_Interfaces start");
#if MCU_ENABLE
    /* TODO: Add PNG decoder init if images are needed later */
    /* TODO: Add RTC/time display with ESP32 sntp */
#endif
    create_slider_nodes();
    Autor_Info();
    ESP_LOGI("GUI", "Root_Interfaces done");
}
