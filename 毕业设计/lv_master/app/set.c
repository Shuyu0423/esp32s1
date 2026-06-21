#include "lvgl.h"
#include <string.h>
#include <stdlib.h>

static lv_obj_t *cont;      // base

static lv_obj_t *save_btn;   // 保存按键
static lv_obj_t *kb;         // 键盘
static lv_obj_t *ta;         // 文本输入框
static lv_obj_t *dropdown;   // 下拉列表
static lv_obj_t *add_btn;    // 添加按钮
static lv_obj_t *del_btn;    // 删除按钮


static lv_obj_t *settings_panel;       // 设置面板
static lv_obj_t *font_dropdown;        // 字体大小下拉框
static lv_obj_t *time_roller[3];       // 时分秒滚轮
static lv_style_t text_style;          // 文本样式
static uint8_t current_font_size = 16; // 当前字体大小

static struct {
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;
} reading_time = {0, 30, 0}; // 默认阅读时间30分钟

static void generate_number_options(char *buf, size_t buf_size, int start, int end) {
    char *p = buf;
    for(int i = start; i <= end; i++) {
        p += snprintf(p, buf_size - (p - buf), "%d\n", i);
    }
    if(p > buf) *(p-1) = '\0'; // 移除最后一个换行
}

// 字体大小改变回调
static void font_size_changed(lv_event_t *e) {
    lv_obj_t *dropdown = lv_event_get_target(e);
    uint16_t selected = lv_dropdown_get_selected(dropdown);

    // 设置字体大小（示例使用Montserrat字体，需确保已加载）
    const lv_font_t *fonts[] = {
        &lv_font_montserrat_12,
        &lv_font_montserrat_16,
        &lv_font_montserrat_18
    };
    current_font_size = (selected == 0) ? 12 : (selected == 1) ? 16 : 20;

    // 更新文本样式
    lv_style_set_text_font(&text_style, fonts[selected]);
    lv_style_set_text_line_space(&text_style, current_font_size + 4);

    // 应用新样式到核心组件
    lv_obj_add_style(dropdown, &text_style, 0);
    lv_obj_add_style(lv_scr_act(), &text_style, 0);
}

// 时间滚轮改变回调
static void time_changed(lv_event_t *e) {
    lv_obj_t *roller = lv_event_get_target(e);

    // 获取滚轮类型（0=时，1=分，2=秒）
    int roller_type = (roller == time_roller[0]) ? 0 :
                     (roller == time_roller[1]) ? 1 : 2;

    char buf[8];
    lv_roller_get_selected_str(roller, buf, sizeof(buf));

    // 更新对应时间值
    switch(roller_type) {
    case 0: reading_time.hours = atoi(buf); break;
    case 1: reading_time.minutes = atoi(buf); break;
    case 2: reading_time.seconds = atoi(buf); break;
    }
}

// 创建设置面板
static void create_settings_panel(void) {
    // 创建样式（初始化时调用）
    lv_style_init(&text_style);
    lv_style_set_text_font(&text_style, &lv_font_montserrat_16);

    // 设置面板容器
    settings_panel = lv_obj_create(lv_scr_act());
    lv_obj_set_size(settings_panel, 480, 300);
    lv_obj_align(settings_panel, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_flex_flow(settings_panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(settings_panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_set_scrollbar_mode(settings_panel,LV_SCROLLBAR_MODE_OFF);

    // 字体大小选择
    lv_obj_t *font_cont = lv_obj_create(settings_panel);
    lv_obj_set_size(font_cont, LV_PCT(100), 60);
    lv_obj_set_style_pad_all(font_cont, 5, 0);

    lv_obj_t *font_label = lv_label_create(font_cont);
    lv_label_set_text(font_label, "字体大小:");
    lv_obj_align(font_label, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_set_style_text_font(font_label, &MYFont10, LV_STATE_DEFAULT);

    font_dropdown = lv_dropdown_create(font_cont);
    lv_dropdown_set_options(font_dropdown, "small\nnormal\nbig");
    lv_dropdown_set_selected(font_dropdown, 1); // 默认选中"中"
    lv_obj_align(font_dropdown, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_add_event_cb(font_dropdown, font_size_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_set_style_text_font(font_dropdown, &MYFont10, LV_STATE_DEFAULT);

    // 时间设置
    lv_obj_t *time_cont = lv_obj_create(settings_panel);
    lv_obj_set_size(time_cont, LV_PCT(100), 200);
    lv_obj_set_flex_flow(time_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_all(time_cont, 5, 0);

    lv_obj_set_scrollbar_mode(time_cont,LV_SCROLLBAR_MODE_OFF);

    // 生成选项字符串
    char hour_options[50], min_sec_options[80];
    generate_number_options(hour_options, sizeof(hour_options), 0, 23);
    generate_number_options(min_sec_options, sizeof(min_sec_options), 0, 59);

    // 创建时分秒滚轮
    const char *labels[] = {"时", "分", "秒"};
    for(int i = 0; i < 3; i++) {
        lv_obj_t *roller_cont = lv_obj_create(time_cont);
        lv_obj_set_flex_flow(roller_cont, LV_FLEX_FLOW_COLUMN);

        lv_obj_t *label = lv_label_create(roller_cont);
        lv_label_set_text(label, labels[i]);
        lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 5);
        lv_obj_set_style_text_font(label, &MYFont10, LV_STATE_DEFAULT);

        time_roller[i] = lv_roller_create(roller_cont);
        lv_roller_set_options(time_roller[i],
            (i == 0) ? hour_options : min_sec_options,
            LV_ROLLER_MODE_NORMAL);
        lv_roller_set_visible_row_count(time_roller[i], 3);
        lv_obj_set_width(time_roller[i], 70);
        lv_obj_add_event_cb(time_roller[i], time_changed, LV_EVENT_VALUE_CHANGED, NULL);

        // 设置初始值
        if(i == 0) lv_roller_set_selected(time_roller[i], 0, LV_ANIM_OFF);
        if(i == 1) lv_roller_set_selected(time_roller[i], 30, LV_ANIM_OFF);
        if(i == 2) lv_roller_set_selected(time_roller[i], 0, LV_ANIM_OFF);
    }


    lv_obj_clear_flag(settings_panel, LV_OBJ_FLAG_HIDDEN);
}

// 自定义函数：获取下拉列表选项数量
static uint16_t get_dropdown_option_count(lv_obj_t *dropdown) {
    const char *options = lv_dropdown_get_options(dropdown);
    if (options == NULL || strlen(options) == 0) return 0;

    uint16_t count = 1;
    for (const char *p = options; *p != '\0'; p++) {
        if (*p == '\n') count++;
    }
    return count;
}

// 自定义函数：删除下拉列表指定索引的选项
static void remove_dropdown_option(lv_obj_t *dropdown, uint16_t index) {
    const char *old_options = lv_dropdown_get_options(dropdown);
    if (old_options == NULL || strlen(old_options) == 0) return;

    // 解析选项到动态数组
    char *options_copy = strdup(old_options); // 复制原字符串
    char **option_array = NULL;
    uint16_t count = 0;

    char *token = strtok(options_copy, "\n");
    while (token != NULL) {
        option_array = realloc(option_array, (count + 1) * sizeof(char *));
        option_array[count] = strdup(token);
        count++;
        token = strtok(NULL, "\n");
    }

    // 检查索引有效性
    if (index >= count) {
        free(options_copy);
        for (uint16_t i = 0; i < count; i++) free(option_array[i]);
        free(option_array);
        return;
    }

    // 构建新选项字符串（跳过要删除的索引）
    char new_options[1024] = "";
    for (uint16_t i = 0; i < count; i++) {
        if (i == index) continue;
        strcat(new_options, option_array[i]);
        if (i != count - 1) strcat(new_options, "\n");
    }

    // 更新下拉列表
    lv_dropdown_set_options(dropdown, new_options);

    // 释放内存
    free(options_copy);
    for (uint16_t i = 0; i < count; i++) free(option_array[i]);
    free(option_array);
}




static void keyboard_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag(ta, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);

        // 恢复设置面板显示
        lv_obj_clear_flag(settings_panel, LV_OBJ_FLAG_HIDDEN);

        if (code == LV_EVENT_READY) {
            const char *new_user = lv_textarea_get_text(ta);
            if (strlen(new_user)) {
                // 添加新选项
                const char *old_options = lv_dropdown_get_options(dropdown);
                char new_options[1024] = "";
                if (old_options && strlen(old_options) > 0) {
                    snprintf(new_options, sizeof(new_options), "%s\n%s", old_options, new_user);
                } else {
                    snprintf(new_options, sizeof(new_options), "%s", new_user);
                }
                lv_dropdown_set_options(dropdown, new_options);
            }
        }
        lv_textarea_set_text(ta, "");
    }
}



// "+" 按钮回调（显示输入框）
static void add_btn_handler(lv_event_t *e) {
    lv_obj_clear_flag(ta, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);

    // 隐藏设置面板
    lv_obj_add_flag(settings_panel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_set_size(ta, 200, 50);
    lv_obj_align_to(ta, add_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_keyboard_set_textarea(kb, ta);
}

// "-" 按钮回调（删除选中项）
static void del_btn_handler(lv_event_t *e) {
    uint16_t count = get_dropdown_option_count(dropdown);
    if (count == 0) return;

    uint16_t selected_idx = lv_dropdown_get_selected(dropdown);
    if (selected_idx >= count) selected_idx = 0; // 防止越界

    remove_dropdown_option(dropdown, selected_idx);
}


static void save_callback(lv_event_cb_t *e) {
    lv_obj_t* target = lv_event_get_target(e);

    if(target == save_btn) {
        printf("info save\r\n");
    }
}


/**
 * @breif:  user_info_save_btn
 */
static void create_save_btn(void) {
    save_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(save_btn,80,55);
    lv_obj_align_to(save_btn,cont,LV_ALIGN_OUT_RIGHT_BOTTOM,20,-30);
    lv_obj_add_event_cb(save_btn,save_callback,LV_EVENT_CLICKED,NULL);

    lv_obj_t* save_label = lv_label_create(save_btn);
    lv_label_set_text(save_label,"保存");
    lv_obj_align(save_label,LV_ALIGN_CENTER,0,0);
    lv_obj_set_style_text_color(save_label, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(save_label, &MYFont10, LV_STATE_DEFAULT);

}

void create_dropdown_with_buttons(void) {
    // 创建容器（Flex布局）
    cont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(cont, 300, 80);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(cont, LV_ALIGN_TOP_MID, 0, 20);


     lv_obj_set_scrollbar_mode(cont,LV_SCROLLBAR_MODE_OFF);

    // 创建下拉列表
    dropdown = lv_dropdown_create(cont);
    lv_dropdown_set_options(dropdown, "Admin"); // 初始选项
    lv_obj_set_width(dropdown, 150);

    // 创建 "+" 按钮
    add_btn = lv_btn_create(cont);
    lv_obj_t *add_label = lv_label_create(add_btn);
    lv_label_set_text(add_label, LV_SYMBOL_PLUS);
    lv_obj_add_event_cb(add_btn, add_btn_handler, LV_EVENT_CLICKED, NULL);

    // 创建 "-" 按钮
    del_btn = lv_btn_create(cont);
    lv_obj_t *del_label = lv_label_create(del_btn);
    lv_label_set_text(del_label, LV_SYMBOL_MINUS);
    lv_obj_add_event_cb(del_btn, del_btn_handler, LV_EVENT_CLICKED, NULL);

    // 隐藏的输入框和键盘
    ta = lv_textarea_create(lv_scr_act());
    lv_textarea_set_one_line(ta, true);
    lv_obj_add_flag(ta, LV_OBJ_FLAG_HIDDEN);

    kb = lv_keyboard_create(lv_scr_act());
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(kb, keyboard_event_cb, LV_EVENT_ALL, NULL);

    create_save_btn();
    create_settings_panel();


    lv_obj_add_flag(settings_panel, LV_OBJ_FLAG_FLOATING);  // 添加浮动标志
}
