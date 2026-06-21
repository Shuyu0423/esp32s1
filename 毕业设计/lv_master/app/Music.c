#include "lvgl.h"
#include <stdio.h>

#include "lvgl_user.h"


#define scr_act_width lv_obj_get_width(lv_scr_act())
#define scr_act_height lv_obj_get_height(lv_scr_act())

/*进度条的软件定时器触发为1s触发一次*/
#define PERIOD_BAR_TIME (1000)

/*音乐界面结点父节点*/
static lv_obj_t *Music_root;

/*返回主界面的图标节点*/
static lv_obj_t *Return_Root_Node;
static lv_obj_t *Prt_Music_Node;
static lv_obj_t *Next_Music_Node;
static lv_obj_t *Ctrl_Music_Node;

/*音乐播放器的图标*/
static lv_obj_t *Music_return_label;
static lv_obj_t *Music_Info_label;
/*控制歌曲*/
static lv_obj_t *Music_Prt_label;
static lv_obj_t *Music_Next_label;
static lv_obj_t *Music_Ctrl_label;


static lv_obj_t *time_label_left;
static lv_obj_t *time_label_right;

/*音乐播放器的进度条*/
static lv_obj_t *lv_bar;

/*音乐播放进度条的软件定时器*/
static lv_timer_t *Music_Bar_Time;
static uint32_t Music_Bar_Time_num = 0;

/*初始化音乐播放为暂停状态*/
static uint8_t Music_State = MUSIC_PLAY;
static uint8_t Music_State_buf[2] = {MUSIC_PAUSE, MUSIC_PLAY};

/* 旋转图标相关 */
static lv_obj_t *Music_Spin_Icon;    // 旋转图标对象
static lv_anim_t spin_anim;          // 旋转动画控制
static int32_t current_angle = 0;    // 记录当前旋转角度（用于恢复）
static bool is_anim_running = false; // 记录动画是否正在运行

/******************************************************************************/

/* 旋转动画的回调函数：更新图标角度 */
static void set_angle(void *img, int32_t angle)
{
    lv_img_set_angle(img, angle); // 设置旋转角度（限制在0-359度）
    current_angle = angle;        // 记录当前角度
}

uint8_t get_music_state(void) {
    return Music_State;
}

void change_music_state(uint8_t state) {
    Music_State = state;
}

/*创建进度条*/
static void create_bar(void)
{
    lv_bar = lv_bar_create(Music_root);
    lv_obj_set_style_bg_color(lv_bar, lv_color_black(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(lv_bar, lv_palette_main(LV_PALETTE_YELLOW), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_size(lv_bar, 300, 5);
    lv_obj_align(lv_bar, LV_ALIGN_CENTER, 100, 0);
}

/*根据不同的状态创建不同的图标*/
static void Choice_Music_State(uint8_t music_state)
{
    switch (music_state)
    {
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
/*擦除之前的状态*/
static void Update_Music_State(uint8_t music_state)
{
    lv_obj_del(Music_Ctrl_label);
    Choice_Music_State(music_state);
}

/*擦除之前的进度条*/
static void Clean_Music_Bar(uint32_t Bar_value)
{
    lv_obj_del(lv_bar);
    create_bar();
    lv_bar_set_value(lv_bar, Bar_value, LV_ANIM_OFF);
}

/*软件定时器回调函数，每1s计数器添加1 */
static void timer_cb(lv_timer_t *e)
{

    Music_Bar_Time_num++;
}

/*关闭定时器后擦除定时器的值*/
static void Clean_Bar_Time_num(void)
{
    lv_timer_pause(Music_Bar_Time);
    Music_Bar_Time_num = 0;
}

/*获取当前的进度条的计时值 */
static uint32_t Get_Bar_Time_num(void)
{
    return Music_Bar_Time_num;
}

static void obj_event_cb(lv_event_t *e)
{
    static uint32_t temp_bar_value;
    lv_obj_t *target = lv_event_get_target(e);
    if (target == Return_Root_Node)
    {
        lv_obj_del(Music_root);
        printf("Check view,return Root_Node\r\n");
        lv_timer_del(Music_Bar_Time);
        // 删除动画并重置状态
        if (is_anim_running)
        {
            lv_anim_del(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
            is_anim_running = false;
        }
        current_angle = 0;
        Root_Interfaces();
    }
    else if (target == Prt_Music_Node)
    {
        if (Music_State == MUSIC_PAUSE)
        {
            Music_State = MUSIC_PLAY;
            Update_Music_State(Music_State_buf[Music_State]);
        }
        if (is_anim_running)
        {
            lv_anim_del(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
            is_anim_running = false;
        }
        printf("Check Music,Chose Prt Music\r\n");
        Clean_Bar_Time_num();
        Clean_Music_Bar(0);
    }
    else if (target == Next_Music_Node)
    {
        if (Music_State == MUSIC_PAUSE)
        {
            Music_State = MUSIC_PLAY;
            Update_Music_State(Music_State_buf[Music_State]);
        }
        if (is_anim_running)
        {
            lv_anim_del(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
            is_anim_running = false;
        }
        printf("Check Music,Chose Next Music\r\n");
        Clean_Bar_Time_num();
        Clean_Music_Bar(0);
    }
    else if (target == Ctrl_Music_Node)
    {
        printf("Ctrl Music\r\n");
        Music_State = !Music_State;
        Update_Music_State(Music_State_buf[Music_State]);
        if (Music_State == MUSIC_PAUSE)
        {
            lv_timer_resume(Music_Bar_Time);
            lv_obj_set_style_anim_time(lv_bar, 100000, LV_STATE_DEFAULT);
            lv_bar_set_value(lv_bar, 100, LV_ANIM_ON);

            // 启动或恢复旋转动画
            if (!is_anim_running)
            {
                lv_anim_set_values(&spin_anim, current_angle, current_angle + 3600);
                lv_anim_start(&spin_anim);
                is_anim_running = true;
            }
        }
        else if (Music_State == MUSIC_PLAY)
        {
            lv_timer_pause(Music_Bar_Time);
            temp_bar_value = Get_Bar_Time_num(); // 获取当前的值
            printf("The Bar Value :%d\r\n", temp_bar_value);
            Clean_Music_Bar(temp_bar_value);

            // 停止旋转动画
            if (is_anim_running)
            {
                lv_anim_del(Music_Spin_Icon, (lv_anim_exec_xcb_t)set_angle);
                is_anim_running = false;
            }
        }
    }
}

/**
 * 创建进度条的软件定时器
 * @note：创建后先暂停定时器，等待按下播放键后开启定时器
 * TODO：后续需要修改到其他位置，在点击播放之后开启定时器，定时器回调的周期数值就是（100 / 音乐时常）
 * */
static void Muisc_Bar_Time_Create()
{
    Music_Bar_Time = lv_timer_create(timer_cb, PERIOD_BAR_TIME, NULL);
    lv_timer_pause(Music_Bar_Time);
}

void Music_Interfaces_Child(void)
{
    Muisc_Bar_Time_Create();
    Music_root = lv_obj_create(lv_scr_act());
    lv_obj_set_size(Music_root, scr_act_width, scr_act_height);

    /*添加返回主页面图标*/
    Return_Root_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Return_Root_Node, 50, 50);
    lv_obj_set_style_border_opa(Return_Root_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align(Return_Root_Node, LV_ALIGN_TOP_LEFT, -15, -15);
    Music_return_label = lv_label_create(Return_Root_Node);
    lv_label_set_text(Music_return_label, LV_SYMBOL_HOME);
    lv_obj_align(Music_return_label, LV_ALIGN_TOP_LEFT, -15, -15);
    lv_obj_add_event_cb(Return_Root_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /*添加音乐界面中心信息显示*/
    Music_Info_label = lv_label_create(Music_root);
    lv_label_set_text(Music_Info_label, LV_SYMBOL_AUDIO "Music");
    lv_obj_align(Music_Info_label, LV_ALIGN_TOP_MID, 0, 0);

    create_bar(); // 创建进度条不开启

    /*上一首音乐控件*/
    Prt_Music_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Prt_Music_Node, 65, 65);
    lv_obj_set_style_border_opa(Prt_Music_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(Prt_Music_Node, lv_bar, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 0);
    Music_Prt_label = lv_label_create(Prt_Music_Node);
    lv_label_set_text(Music_Prt_label, LV_SYMBOL_PREV);
    lv_obj_set_size(Music_Prt_label, 20, 20);
    lv_obj_align_to(Prt_Music_Node, Music_Prt_label, LV_ALIGN_TOP_LEFT, -20, -20);
    lv_obj_add_event_cb(Prt_Music_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /*下一首音乐控件*/
    Next_Music_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Next_Music_Node, 65, 65);
    lv_obj_set_style_border_opa(Next_Music_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(Next_Music_Node, lv_bar, LV_ALIGN_OUT_BOTTOM_RIGHT, 0, 0);
    Music_Next_label = lv_label_create(Next_Music_Node);
    lv_label_set_text(Music_Next_label, LV_SYMBOL_NEXT);
    lv_obj_set_size(Music_Next_label, 20, 20);
    lv_obj_align_to(Next_Music_Node, Music_Next_label, LV_ALIGN_TOP_RIGHT, 20, -20);
    lv_obj_add_event_cb(Next_Music_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /*控制音乐播放控件*/
    Ctrl_Music_Node = lv_obj_create(Music_root);
    lv_obj_set_size(Ctrl_Music_Node, 65, 65);
    lv_obj_set_style_border_opa(Ctrl_Music_Node, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(Ctrl_Music_Node, lv_bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    Choice_Music_State(Music_State);
    lv_obj_align_to(Ctrl_Music_Node, Music_Ctrl_label, LV_ALIGN_CENTER, 0, -20);
    lv_obj_add_event_cb(Ctrl_Music_Node, obj_event_cb, LV_EVENT_CLICKED, NULL);


    // 创建时间显示
    time_label_left = lv_label_create(Music_root);
    lv_obj_align_to(time_label_left, lv_bar, LV_ALIGN_TOP_LEFT, 0, -20);
    lv_label_set_text(time_label_left, "00:00");

    // 创建时间显示
    time_label_right = lv_label_create(Music_root);
    lv_obj_align_to(time_label_right, lv_bar, LV_ALIGN_TOP_RIGHT, 0, -20);
    lv_label_set_text(time_label_right, "00:00");


    /* 创建旋转图标 */
    Music_Spin_Icon = lv_img_create(Music_root);
    lv_img_set_src(Music_Spin_Icon, "S:PICTURE/PNG/hngxy.png"); // 替换为你的图标变量名
    lv_obj_align(Music_Spin_Icon, LV_ALIGN_CENTER, -200, 0);    // 调整位置

    /* 初始化旋转动画配置（默认不启动） */
    lv_anim_init(&spin_anim);
    lv_anim_set_var(&spin_anim, Music_Spin_Icon);
    lv_anim_set_exec_cb(&spin_anim, (lv_anim_exec_xcb_t)set_angle);
    lv_anim_set_values(&spin_anim, 0, 3600);                       // 旋转10圈（360*10）
    lv_anim_set_time(&spin_anim, 5000);                            // 动画周期5秒
    lv_anim_set_repeat_count(&spin_anim, LV_ANIM_REPEAT_INFINITE); // 无限循环
}
