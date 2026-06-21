#include "lvgl.h"
#include <stdio.h>
#include <string.h>

#include "lvgl_user.h"

#define scr_act_width  lv_obj_get_width(lv_scr_act())
#define scr_act_height lv_obj_get_height(lv_scr_act())

#define PERIOD_BAR_TIME (1000)

/* Music interface parent node */
static lv_obj_t *Music_root;

/* Control button nodes */
static lv_obj_t *Return_Root_Node;
static lv_obj_t *Prt_Music_Node;
static lv_obj_t *Next_Music_Node;
static lv_obj_t *Ctrl_Music_Node;

/* Labels */
static lv_obj_t *Music_return_label;
static lv_obj_t *Music_Info_label;
static lv_obj_t *Music_Prt_label;
static lv_obj_t *Music_Next_label;
static lv_obj_t *Music_Ctrl_label;

static lv_obj_t *time_label_left;
static lv_obj_t *time_label_right;

/* Progress bar */
static lv_obj_t *lv_bar;

/* Timer */
static lv_timer_t *Music_Bar_Time;
static uint32_t Music_Bar_Time_num = 0;

/* Music state */
static uint8_t Music_State = MUSIC_PLAY;
static uint8_t Music_State_buf[2] = {MUSIC_PAUSE, MUSIC_PLAY};

/* Spin animation for album art */
static lv_obj_t *Music_Spin_Icon;
static lv_anim_t spin_anim;
static int32_t current_angle = 0;
static bool is_anim_running = false;

/* Canvas buffer for spinning album art */
#define SPIN_CANVAS_SIZE 120
static lv_color_t spin_canvas_buf[SPIN_CANVAS_SIZE * SPIN_CANVAS_SIZE];

/* Rotation callback */
static void set_angle(void *img, int32_t angle)
{
    lv_image_set_rotation(img, angle);
    current_angle = angle;
}

uint8_t get_music_state(void)
{
    return Music_State;
}

void change_music_state(uint8_t state)
{
    Music_State = state;
}

/* Create progress bar */
static void create_bar(void)
{
    lv_bar = lv_bar_create(Music_root);
    lv_obj_set_style_bg_color(lv_bar, lv_color_black(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(lv_bar, lv_palette_main(LV_PALETTE_YELLOW), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_size(lv_bar, 300, 5);
    lv_obj_align(lv_bar, LV_ALIGN_CENTER, 100, 0);
}

/* Update play/pause icon */
static void Choice_Music_State(uint8_t music_state)
{
    switch (music_state) {
    case MUSIC_PAUSE:
        Music_Ctrl_label = lv_label_create(Ctrl_Music_Node);
        lv_label_set_text(Music_Ctrl_label, LV_SYMBOL_PAUSE);
        lv_obj_set_size(Music_Ctrl_label, 20, 20);
        break;
    case MUSIC_PLAY:
        Music_Ctrl_label = lv_label_create(Ctrl_Music_Node);
        lv_label_set_text(Music_Ctrl_label, LV_SYMBOL_PLAY);
        lv_obj_set_size(Music_Ctrl_label, 20, 20);
        break;
    default:
        break;
    }
}

static void Update_Music_State(uint8_t music_state)
{
    lv_obj_delete(Music_Ctrl_label);
    Choice_Music_State(music_state);
}

static void Clean_Music_Bar(uint32_t Bar_value)
{
    lv_obj_delete(lv_bar);
    create_bar();
    lv_bar_set_value(lv_bar, Bar_value, LV_ANIM_OFF);
}

static void timer_cb(lv_timer_t *e)
{
    Music_Bar_Time_num++;
}

static void Clean_Bar_Time_num(void)
{
    lv_timer_pause(Music_Bar_Time);
    Music_Bar_Time_num = 0;
}

static uint32_t Get_Bar_Time_num(void)
{
    return Music_Bar_Time_num;
}

/* Event callback */
static void obj_event_cb(lv_event_t *e)
{
    static uint32_t temp_bar_value;
    lv_obj_t *target = lv_event_get_target(e);

    if (target == Return_Root_Node) {
        lv_obj_delete(Music_root);
        lv_timer_delete(Music_Bar_Time);
        if (is_anim_running) {
            lv_anim_delete(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
            is_anim_running = false;
        }
        current_angle = 0;
        Root_Interfaces();
    } else if (target == Prt_Music_Node) {
        if (Music_State == MUSIC_PAUSE) {
            Music_State = MUSIC_PLAY;
            Update_Music_State(Music_State_buf[Music_State]);
        }
        if (is_anim_running) {
            lv_anim_delete(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
            is_anim_running = false;
        }
        Clean_Bar_Time_num();
        Clean_Music_Bar(0);
    } else if (target == Next_Music_Node) {
        if (Music_State == MUSIC_PAUSE) {
            Music_State = MUSIC_PLAY;
            Update_Music_State(Music_State_buf[Music_State]);
        }
        if (is_anim_running) {
            lv_anim_delete(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
            is_anim_running = false;
        }
        Clean_Bar_Time_num();
        Clean_Music_Bar(0);
    } else if (target == Ctrl_Music_Node) {
        Music_State = !Music_State;
        Update_Music_State(Music_State_buf[Music_State]);
        if (Music_State == MUSIC_PAUSE) {
            lv_timer_resume(Music_Bar_Time);
            lv_obj_set_style_anim_time(lv_bar, 100000, LV_STATE_DEFAULT);
            lv_bar_set_value(lv_bar, 100, LV_ANIM_ON);

            if (!is_anim_running) {
                lv_anim_set_values(&spin_anim, current_angle, current_angle + 3600);
                lv_anim_start(&spin_anim);
                is_anim_running = true;
            }
        } else if (Music_State == MUSIC_PLAY) {
            lv_timer_pause(Music_Bar_Time);
            temp_bar_value = Get_Bar_Time_num();
            Clean_Music_Bar(temp_bar_value);

            if (is_anim_running) {
                lv_anim_delete(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
                is_anim_running = false;
            }
        }
    }
}

static void Muisc_Bar_Time_Create(void)
{
    Music_Bar_Time = lv_timer_create(timer_cb, PERIOD_BAR_TIME, NULL);
    lv_timer_pause(Music_Bar_Time);
}

/* Draw a simple album art using canvas (replaces PNG file loading) */
static void create_album_art(lv_obj_t *parent)
{
    Music_Spin_Icon = lv_canvas_create(parent);
    lv_canvas_set_buffer(Music_Spin_Icon, spin_canvas_buf,
                         SPIN_CANVAS_SIZE, SPIN_CANVAS_SIZE, LV_COLOR_FORMAT_ARGB8888);

    /* Draw a colorful album art placeholder */
    lv_canvas_fill_bg(Music_Spin_Icon, lv_color_hex(0x333333), LV_OPA_COVER);

    /* Draw concentric circles */
    lv_layer_t layer;
    lv_canvas_init_layer(Music_Spin_Icon, &layer);

    lv_draw_arc_dsc_t arc_dsc;
    lv_draw_arc_dsc_init(&arc_dsc);
    arc_dsc.center.x = SPIN_CANVAS_SIZE / 2;
    arc_dsc.center.y = SPIN_CANVAS_SIZE / 2;
    arc_dsc.width = 8;
    arc_dsc.start_angle = 0;
    arc_dsc.end_angle = 360;

    /* Outer ring */
    arc_dsc.color = lv_palette_main(LV_PALETTE_ORANGE);
    arc_dsc.radius = SPIN_CANVAS_SIZE / 2 - 4;
    lv_draw_arc(&layer, &arc_dsc);

    /* Inner ring */
    arc_dsc.color = lv_palette_main(LV_PALETTE_DEEP_PURPLE);
    arc_dsc.radius = SPIN_CANVAS_SIZE / 2 - 20;
    lv_draw_arc(&layer, &arc_dsc);

    /* Center dot */
    lv_draw_rect_dsc_t rect_dsc;
    lv_draw_rect_dsc_init(&rect_dsc);
    rect_dsc.bg_color = lv_palette_main(LV_PALETTE_GREY);
    rect_dsc.radius = LV_RADIUS_CIRCLE;
    lv_area_t coords = {
        .x1 = SPIN_CANVAS_SIZE / 2 - 10,
        .y1 = SPIN_CANVAS_SIZE / 2 - 10,
        .x2 = SPIN_CANVAS_SIZE / 2 + 10,
        .y2 = SPIN_CANVAS_SIZE / 2 + 10
    };
    lv_draw_rect(&layer, &rect_dsc, &coords);

    lv_canvas_finish_layer(Music_Spin_Icon, &layer);

    lv_obj_align(Music_Spin_Icon, LV_ALIGN_CENTER, -200, 0);

    /* Setup rotation animation (not started yet) */
    lv_anim_init(&spin_anim);
    lv_anim_set_var(&spin_anim, Music_Spin_Icon);
    lv_anim_set_exec_cb(&spin_anim, (lv_anim_exec_xcb_t)set_angle);
    lv_anim_set_values(&spin_anim, 0, 3600);
    lv_anim_set_time(&spin_anim, 5000);
    lv_anim_set_repeat_count(&spin_anim, LV_ANIM_REPEAT_INFINITE);
}

void Music_Interfaces_Child(void)
{
    Muisc_Bar_Time_Create();
    Music_root = lv_obj_create(lv_scr_act());
    lv_obj_set_size(Music_root, scr_act_width, scr_act_height);

    /* Return button */
    Return_Root_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Return_Root_Node, 50, 50);
    lv_obj_set_style_border_opa(Return_Root_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align(Return_Root_Node, LV_ALIGN_TOP_LEFT, -15, -15);
    Music_return_label = lv_label_create(Return_Root_Node);
    lv_label_set_text(Music_return_label, LV_SYMBOL_HOME);
    lv_obj_align(Music_return_label, LV_ALIGN_TOP_LEFT, -15, -15);
    lv_obj_add_event_cb(Return_Root_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /* Music info label */
    Music_Info_label = lv_label_create(Music_root);
    lv_label_set_text(Music_Info_label, LV_SYMBOL_AUDIO " Music");
    lv_obj_align(Music_Info_label, LV_ALIGN_TOP_MID, 0, 0);

    create_bar();

    /* Previous track button */
    Prt_Music_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Prt_Music_Node, 65, 65);
    lv_obj_set_style_border_opa(Prt_Music_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(Prt_Music_Node, lv_bar, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);
    Music_Prt_label = lv_label_create(Prt_Music_Node);
    lv_label_set_text(Music_Prt_label, LV_SYMBOL_PREV);
    lv_obj_set_size(Music_Prt_label, 20, 20);
    lv_obj_align_to(Prt_Music_Node, Music_Prt_label, LV_ALIGN_TOP_LEFT, -20, -20);
    lv_obj_add_event_cb(Prt_Music_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /* Next track button */
    Next_Music_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Next_Music_Node, 65, 65);
    lv_obj_set_style_border_opa(Next_Music_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(Next_Music_Node, lv_bar, LV_ALIGN_OUT_BOTTOM_RIGHT, 0, 0);
    Music_Next_label = lv_label_create(Next_Music_Node);
    lv_label_set_text(Music_Next_label, LV_SYMBOL_NEXT);
    lv_obj_set_size(Music_Next_label, 20, 20);
    lv_obj_align_to(Next_Music_Node, Music_Next_label, LV_ALIGN_TOP_RIGHT, 20, -20);
    lv_obj_add_event_cb(Next_Music_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /* Play/Pause button */
    Ctrl_Music_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Ctrl_Music_Node, 65, 65);
    lv_obj_set_style_border_opa(Ctrl_Music_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(Ctrl_Music_Node, lv_bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    Choice_Music_State(Music_State);
    lv_obj_align_to(Ctrl_Music_Node, Music_Ctrl_label, LV_ALIGN_CENTER, 0, -20);
    lv_obj_add_event_cb(Ctrl_Music_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /* Time labels */
    time_label_left = lv_label_create(Music_root);
    lv_obj_align_to(time_label_left, lv_bar, LV_ALIGN_TOP_LEFT, 0, -20);
    lv_label_set_text(time_label_left, "00:00");

    time_label_right = lv_label_create(Music_root);
    lv_obj_align_to(time_label_right, lv_bar, LV_ALIGN_TOP_RIGHT, 0, -20);
    lv_label_set_text(time_label_right, "00:00");

    /* Album art with rotation animation */
    create_album_art(Music_root);
}
