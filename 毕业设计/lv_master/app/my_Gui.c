#include "lvgl/lvgl.h"
#include <stdlib.h>


#if MCU_ENABLE
#include "lvgl_user.h"
#endif


#define LV_HOR_RES       800
#define LV_VER_RES       480

// 对象尺寸定义
#define OBJ_WIDTH_LARGE  300    // 放大的高度
#define OBJ_WIDTH_SMALL  150     // 正常的高度
#define OBJ_HEIGHT_LARGE 300    // 放大的宽度
#define OBJ_HEIGHT_SAMLL 150     // 正常的宽度


#define SMALL_TO_BIG_SPACE      70         // 组件之间相隔150
#define SPACING                 30          // 距离边界还有20

// 坐标计算
#define CENTER_X         (LV_HOR_RES / 2 - OBJ_HEIGHT_LARGE / 2)
#define CENTER_Y         (LV_VER_RES / 2 - OBJ_WIDTH_LARGE / 2)

#define LEFT_X           (CENTER_X - SMALL_TO_BIG_SPACE - OBJ_HEIGHT_SAMLL)
#define LEFT_Y           (LV_VER_RES / 2 - OBJ_WIDTH_SMALL / 2)


#define RIGHT_X          (CENTER_X + SMALL_TO_BIG_SPACE + OBJ_HEIGHT_LARGE)
#define RIGHT_Y          (LEFT_Y)


// 主节点支持的基础对象分别为，游戏、音乐、小说、信息、设置
#define SUPORT_OBJ_NUM   (5)


#define info_name_len   (10)
#define info_addr_len   (40)
typedef struct
{
    const char info_name[info_name_len];
    const char info_addr[info_addr_len];
} INFO_BUF;

#if MCU_ENABLE
const INFO_BUF info_buf[SUPORT_OBJ_NUM] =
{
    {"game","0:PICTURE/PNG/game.png"},
    {"music","0:PICTURE/PNG/music.png"},
    {"note","0:PICTURE/PNG/note.png"},
    {"info","0:PICTURE/PNG/info.png"},
    {"set","0:PICTURE/PNG/set.png"},
};

#else
const INFO_BUF info_buf[SUPORT_OBJ_NUM] =
{
    {"game","S:PICTURE/PNG/game.png"},
    {"music","S:PICTURE/PNG/music.png"},
    {"note","S:PICTURE/PNG/note.png"},
    {"info","S:PICTURE/PNG/info.png"},
    {"set","S:PICTURE/PNG/set.png"},
};


#endif



// 双向链表节点结构
typedef struct node
{
    lv_obj_t *obj;
    lv_obj_t *img;
    lv_obj_t *file_name;

    int id;                                 //索引
    struct node *prev;
    struct node *next;
} node_t;


node_t *nodes[SUPORT_OBJ_NUM];

node_t *current = NULL; // 当前中间节点

lv_obj_t* bg_obj;
lv_obj_t *autor_info_self;
lv_obj_t *autor_info_school;



#if MCU_ENABLE

char timebuf[20];
char daybuf[20];

// RTC_INFO
static lv_timer_t *rtc_timer;
static lv_obj_t *DAY_Text;
static lv_obj_t *Time_Text;


static void get_rtc_info(void)
{

    RTC_TimeTypeDef RTC_TimeStruct;
    RTC_DateTypeDef RTC_DateStruct;

    // 获取时间
    RTC_GetTime(RTC_Format_BIN, &RTC_TimeStruct);
    // 获取日期
    RTC_GetDate(RTC_Format_BIN, &RTC_DateStruct);

    // 格式化时间
    sprintf(timebuf, "%d:%d:%d", RTC_TimeStruct.RTC_Hours,
            RTC_TimeStruct.RTC_Minutes,
            RTC_TimeStruct.RTC_Seconds);


    // 格式化日期
    sprintf(daybuf, "20%d/%d/%d", RTC_DateStruct.RTC_Year,
            RTC_DateStruct.RTC_Month,
            RTC_DateStruct.RTC_Date);

}

static void Time_Interfaces(void)
{
    get_rtc_info();
    DAY_Text = lv_label_create(lv_scr_act());
    lv_obj_align(DAY_Text, LV_ALIGN_TOP_MID, 0, 5);
    lv_obj_set_style_text_font(DAY_Text, &MYFont10, LV_STATE_DEFAULT);

    Time_Text = lv_label_create(lv_scr_act());
    lv_obj_align_to(Time_Text, DAY_Text, LV_ALIGN_OUT_BOTTOM_MID, -20, 0);
    lv_obj_set_style_text_font(Time_Text, &MYFont10, LV_STATE_DEFAULT);
}

// 更新时间
static void update_rtc_info(lv_timer_t *e)
{
    get_rtc_info();
    lv_label_set_text(DAY_Text, daybuf);
    lv_label_set_text(Time_Text, timebuf);
}


// 创建任务定时器
static void Create_Time_rtc()
{
    rtc_timer = lv_timer_create(update_rtc_info, 1000, NULL);
}
#endif



static void Autor_Info(void)
{

#if MCU_ENABLE
    autor_info_self = lv_label_create(lv_scr_act());
    lv_obj_align(autor_info_self, LV_ALIGN_BOTTOM_MID, -300, 0);
    lv_label_set_text(autor_info_self, "作者：舒宇");
    lv_obj_set_style_text_color(autor_info_self, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(autor_info_self, &MYFont12, LV_STATE_DEFAULT);

    autor_info_school = lv_label_create(lv_scr_act());
    lv_obj_align(autor_info_school, LV_ALIGN_BOTTOM_MID, 200, 0);
    lv_label_set_text(autor_info_school, "计算机科学与技术2105");
    lv_obj_set_style_text_color(autor_info_school, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(autor_info_school, &MYFont12, LV_STATE_DEFAULT);
#else
    autor_info_self = lv_label_create(lv_scr_act());
    lv_obj_align(autor_info_self, LV_ALIGN_BOTTOM_MID, -300, 0);
    lv_label_set_text(autor_info_self, "作者:舒宇");
    lv_obj_set_style_text_color(autor_info_self, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(autor_info_self, &MYFont10, LV_STATE_DEFAULT);

    autor_info_school = lv_label_create(lv_scr_act());
    lv_obj_align(autor_info_school, LV_ALIGN_BOTTOM_MID, 200, 0);
    lv_label_set_text(autor_info_school, "计算机科学与技术2105");
    lv_obj_set_style_text_color(autor_info_school, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(autor_info_school, &MYFont10, LV_STATE_DEFAULT);
#endif

}



// 动画标志位
static bool is_animating = false;


// 滑动动画完成回调
static void anim_ready_cb(lv_anim_t *a)
{
    is_animating = false; // 允许下一次操作
}


// 动画回调：调整宽度和高度lv_obj_update_layout
static void anim_width_cb(void *obj, int32_t v)
{
    lv_obj_set_width((lv_obj_t *)obj, v);
}


static void anim_height_cb(void *obj,int32_t v)
{
    lv_obj_set_height((lv_obj_t *)obj, v);
}


// 向左滑动逻辑
static void scroll_left()
{
    if (is_animating) return;
    is_animating = true;

    node_t *old_center = current;
    node_t *old_right = current->next;
    node_t *hidden_node = old_right->next; // 即将从右侧进入的节点

    // 旧左节点移出到左侧屏幕外
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_center->prev->obj);
    lv_anim_set_values(&a, LEFT_X, -OBJ_WIDTH_SMALL);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    // 旧中间节点移动到左侧并缩小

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


    // 旧右节点移动到中间并放大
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
    lv_anim_set_exec_cb(&a, anim_width_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_set_exec_cb(&a, anim_height_cb);
    lv_anim_set_ready_cb(&a, anim_ready_cb);
    lv_anim_start(&a);


    // 新节点从右侧进入
    lv_obj_set_x(hidden_node->obj, RIGHT_X); // 初始位置在右侧屏幕外
    lv_anim_init(&a);
    lv_anim_set_var(&a, hidden_node->obj);
    lv_anim_set_values(&a, RIGHT_X + LV_HOR_RES, RIGHT_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);


    // 更新当前中间节点
    current = old_right;

    // 重置旧左节点的位置到右侧屏幕外（循环逻辑）
    lv_obj_set_x(old_center->prev->obj, RIGHT_X * 2 + LV_HOR_RES);


}


// 向右滑动逻辑
static void scroll_right()
{
    if (is_animating) return;
    is_animating = true;

    node_t *old_center = current;
    node_t *old_left = current->prev;
    node_t *old_right = old_center->next;
    node_t *hidden_node = old_right->next->next; // 即将从右侧进入的节点


    // 旧右节点移出到右侧屏幕外
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, old_right->obj);
    lv_anim_set_values(&a, RIGHT_X, SMALL_TO_BIG_SPACE -  SPACING  + LV_HOR_RES);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);

    // 旧中间节点移动到右侧并缩小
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


    // 旧左节点移动到中间并放大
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
    lv_anim_set_exec_cb(&a, anim_width_cb);
    lv_anim_set_time(&a, 300);
    lv_anim_set_exec_cb(&a, anim_height_cb);
    lv_anim_set_ready_cb(&a, anim_ready_cb);
    lv_anim_start(&a);



    // 新节点从左侧进入
    lv_obj_set_x(hidden_node->obj, LEFT_X); // 初始位置在右侧屏幕外
    lv_anim_init(&a);
    lv_anim_set_var(&a, hidden_node->obj);
    lv_anim_set_values(&a,-OBJ_HEIGHT_SAMLL, LEFT_X);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
    lv_anim_set_time(&a, 300);
    lv_anim_start(&a);




    // 更新当前中间节点
    current = old_left;

    // 重置旧右节点的位置到右侧屏幕外（循环逻辑）
    lv_obj_set_x(old_right->obj, SMALL_TO_BIG_SPACE -  SPACING  + LV_HOR_RES);
    lv_obj_set_x(old_right->next->obj, SMALL_TO_BIG_SPACE -  SPACING  + LV_HOR_RES + SMALL_TO_BIG_SPACE + OBJ_HEIGHT_SAMLL);
    lv_obj_add_flag(old_right->obj, LV_OBJ_FLAG_HIDDEN);//隐藏对象
    lv_obj_add_flag(old_right->next->obj, LV_OBJ_FLAG_HIDDEN);//隐藏对象



}



static void switch_to(const char * file_name)
{


    if(strcmp(file_name,"game") == 0)
    {
        snake_game();
    }
    else if(strcmp(file_name,"music") == 0)
    {
        //lv_obj_del(nodes[i]->file_name);
        Music_Interfaces_Child();
    }
    else if(strcmp(file_name,"note") == 0)
    {
        Note_entry();
    }
    else if(strcmp(file_name,"info") == 0)
    {
        create_tabview_example();
    }
    else if(strcmp(file_name,"set") == 0)
    {
         create_dropdown_with_buttons();
    }
}


// 事件回调函数
static void event_handler(lv_event_t *e)
{

    if (is_animating) return;

    lv_event_code_t e_event = lv_event_get_code(e);
    lv_obj_t* target = lv_event_get_target(e);      // 获取目标节点
    node_t *node = (node_t *)lv_event_get_user_data(e);




    // 判断点击的是左/右节点
    if (node == current->prev  && e_event == LV_EVENT_SHORT_CLICKED)
    {
        lv_obj_clear_flag(current->next->next->obj,LV_OBJ_FLAG_HIDDEN);
        scroll_left();
        printf("now current index %d\r\n",current->id);
    }
    else if (node == current->next && e_event == LV_EVENT_SHORT_CLICKED)
    {
        lv_obj_clear_flag(current->next->next->next->obj,LV_OBJ_FLAG_HIDDEN);
        scroll_right();
        printf("now current index %d\r\n",current->id);
    }
    else if(e_event == LV_EVENT_SHORT_CLICKED && node == current)
    {
        printf("clink_obj_filename :%s\r\n",info_buf[(current->id - 1 + SUPORT_OBJ_NUM) % SUPORT_OBJ_NUM].info_name);
#if MCU_ENABLE
        lv_timer_del(rtc_timer);        // del timer
#endif
        for(uint8_t i = 0; i <SUPORT_OBJ_NUM; i++) {
            lv_obj_del(nodes[i]->obj);
        }
        lv_obj_del(autor_info_school);
        lv_obj_del(autor_info_self);

        switch_to(info_buf[(current->id - 1 + SUPORT_OBJ_NUM) % SUPORT_OBJ_NUM].info_name);

    }

}

static void create_label(lv_obj_t* label_text,const char* file_name)
{

    if(strcmp(file_name,"game") == 0)
    {

        lv_label_set_text(label_text,"游戏");
        lv_obj_set_style_text_color(label_text, lv_color_black(), LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(label_text, &MYFont10, LV_STATE_DEFAULT);
    }
    else if(strcmp(file_name,"music") == 0)
    {
        lv_label_set_text(label_text,"音乐");
        lv_obj_set_style_text_color(label_text, lv_color_black(), LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(label_text, &MYFont10, LV_STATE_DEFAULT);
    }
    else if(strcmp(file_name,"note") == 0)
    {
        lv_label_set_text(label_text,"小说");
        lv_obj_set_style_text_color(label_text, lv_color_black(), LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(label_text, &MYFont10, LV_STATE_DEFAULT);
    }
    else if(strcmp(file_name,"info") == 0)
    {
        lv_label_set_text(label_text,"信息");
        lv_obj_set_style_text_color(label_text, lv_color_black(), LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(label_text, &MYFont10, LV_STATE_DEFAULT);
    }
    else if(strcmp(file_name,"set") == 0)
    {
        lv_label_set_text(label_text,"设置");
        lv_obj_set_style_text_color(label_text, lv_color_black(), LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(label_text, &MYFont10, LV_STATE_DEFAULT);
    }

}


void create_slider_nodes()
{
    for (int i = 0; i < SUPORT_OBJ_NUM; i++)
    {

        nodes[i] = (node_t *)lv_mem_alloc(sizeof(node_t));
        nodes[i]->id = i + 1; // 标识为1,2,3,4，5
        nodes[i]->obj = lv_obj_create(lv_scr_act());
        lv_obj_set_scrollbar_mode(nodes[i]->obj,LV_SCROLLBAR_MODE_OFF);

        nodes[i]->file_name = lv_label_create(nodes[i]->obj);
        create_label(nodes[i]->file_name,info_buf[i].info_name);
        lv_obj_align(nodes[i]->file_name, LV_ALIGN_BOTTOM_MID, 0, 5);

        nodes[i]->img = lv_img_create(nodes[i]->obj);
        lv_img_set_src(nodes[i]->img,info_buf[i].info_addr);
        lv_obj_set_align(nodes[i]->img,LV_ALIGN_CENTER);

        lv_obj_set_style_border_color(nodes[i]->obj,lv_color_hex(0xffffff),LV_STATE_DEFAULT);

        // 设置基础样式
        lv_obj_set_style_bg_color(nodes[i]->obj, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_radius(nodes[i]->obj, 10, 0);
        lv_obj_add_event_cb(nodes[i]->obj, event_handler, LV_EVENT_ALL, nodes[i]);

    }

    // 链接双向链表
    for (int i = 0; i < SUPORT_OBJ_NUM; i++)
    {
        nodes[i]->prev = nodes[(i - 1 + SUPORT_OBJ_NUM) % SUPORT_OBJ_NUM];
        nodes[i]->next = nodes[(i + 1) % SUPORT_OBJ_NUM];
    }

    // 初始化位置
    current = nodes[1];

    lv_obj_set_scrollbar_mode(lv_scr_act(),LV_SCROLLBAR_MODE_OFF);

    // 左边的基础对象
    lv_obj_set_size(nodes[0]->obj, OBJ_WIDTH_SMALL, OBJ_HEIGHT_SAMLL);
    lv_obj_set_pos(nodes[0]->obj, LEFT_X, LEFT_Y);

    // 中间的基础对象
    lv_obj_set_size(nodes[1]->obj, OBJ_WIDTH_LARGE, OBJ_HEIGHT_LARGE);
    lv_obj_set_pos(nodes[1]->obj, CENTER_X, CENTER_Y);

    // 右边的基础对象
    lv_obj_set_size(nodes[2]->obj, OBJ_WIDTH_SMALL, OBJ_HEIGHT_SAMLL);
    lv_obj_set_pos(nodes[2]->obj, RIGHT_X, RIGHT_Y);

    // 第4个对象初始在右侧屏幕外
    lv_obj_set_size(nodes[3]->obj, OBJ_WIDTH_SMALL, OBJ_HEIGHT_SAMLL);
    lv_obj_set_pos(nodes[3]->obj,  SMALL_TO_BIG_SPACE -  SPACING  + LV_HOR_RES, RIGHT_Y);
    lv_obj_add_flag(nodes[3]->obj, LV_OBJ_FLAG_HIDDEN);//隐藏对象

    // 第5个对象初始在右侧屏幕外
    lv_obj_set_size(nodes[4]->obj, OBJ_WIDTH_SMALL, OBJ_HEIGHT_SAMLL);
    lv_obj_set_pos(nodes[4]->obj, SMALL_TO_BIG_SPACE -  SPACING  + LV_HOR_RES + SMALL_TO_BIG_SPACE + OBJ_HEIGHT_SAMLL, RIGHT_Y);
    lv_obj_add_flag(nodes[4]->obj, LV_OBJ_FLAG_HIDDEN);//隐藏对象
}



void Root_Interfaces(void)
{
#if MCU_ENABLE
    lv_png_init();
    Create_Time_rtc();          //start timer for rtc
    Time_Interfaces();
#endif // PC_ENABLE
    create_slider_nodes();
    Autor_Info();
}





