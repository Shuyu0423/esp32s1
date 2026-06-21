
#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>

// 定义全局变量
static lv_obj_t *bg_parent;
static lv_obj_t *tabview;          // 选项卡视图
static lv_obj_t *chart;            // 温湿度折线图
static lv_chart_series_t *ser_temp; // 温度数据系列
static lv_chart_series_t *ser_humi; // 湿度数据系列
static lv_obj_t *gps_label;        // GPS 信息标签
static lv_obj_t *time_chart;       // 阅读时间柱状图

// 模拟数据更新定时器回调
static void timer_cb(lv_timer_t *timer) {
    // 更新温湿度数据（模拟随机值）
    static uint32_t counter = 0;
    lv_chart_set_next_value(chart, ser_temp, rand() % 30 + 20); // 20-50°C
    lv_chart_set_next_value(chart, ser_humi, rand() % 30 + 40); // 40-70%

    // 每5次更新刷新一次GPS信息
    if(counter++ % 5 == 0) {
        // 模拟GPS数据（经纬度动态变化）
        static float lat = 31.2304, lon = 121.4737; // 上海坐标
        lat += (rand() % 100 - 50) * 0.0001;        // 微小偏移
        lon += (rand() % 100 - 50) * 0.0001;
        char gps_buf[128];
        snprintf(gps_buf, sizeof(gps_buf),
                 "GPS Status: Active\n"
                 "Latitude: %.4f\n"
                 "Longitude: %.4f\n"
                 "Speed: %d km/h",
                 lat, lon, rand() % 100);
        lv_label_set_text(gps_label, gps_buf);
    }
}

// 创建温湿度折线图页面
static void create_temperature_tab(lv_obj_t *parent) {
    // 创建图表对象
    chart = lv_chart_create(parent);
    lv_obj_set_size(chart, 300, 200);
    lv_obj_align(chart, LV_ALIGN_CENTER, 0, 0);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 20); // 显示20个数据点

    // 设置坐标轴
    lv_chart_set_axis_tick(chart, LV_CHART_AXIS_PRIMARY_X, 5, 0, 5, 2, true, 40); // X轴刻度
    lv_chart_set_axis_tick(chart, LV_CHART_AXIS_PRIMARY_Y, 10, 0, 5, 2, true, 40); // Y轴刻度

    // 添加数据系列
    ser_temp = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_PRIMARY_Y);
    ser_humi = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y);

    // 设置图表标题
    lv_obj_t *title = lv_label_create(parent);
    lv_label_set_text(title, "Temperature & Humidity");
    lv_obj_align_to(title, chart, LV_ALIGN_OUT_TOP_MID, 0, -10);
}

// 创建GPS信息页面
static void create_gps_tab(lv_obj_t *parent) {
    // 创建滚动容器
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, 300, 200);
    lv_obj_align(cont, LV_ALIGN_CENTER, 0, 0);

    // 创建信息标签
    gps_label = lv_label_create(cont);
    lv_label_set_text(gps_label, "GPS Status: Initializing...");
    lv_obj_set_width(gps_label, 280);
    lv_label_set_long_mode(gps_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(gps_label, LV_ALIGN_TOP_LEFT, 5, 5);
}

// 创建阅读时间统计页面
static void create_reading_time_tab(lv_obj_t *parent) {
    // 创建柱状图
    time_chart = lv_chart_create(parent);
    lv_obj_set_size(time_chart, 300, 200);
    lv_obj_align(time_chart, LV_ALIGN_CENTER, 0, 0);
    lv_chart_set_type(time_chart, LV_CHART_TYPE_BAR);
    lv_chart_set_range(time_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 120);

    // 添加数据系列（模拟最近7天数据）
    lv_chart_series_t *ser = lv_chart_add_series(time_chart, lv_palette_main(LV_PALETTE_GREEN), LV_CHART_AXIS_PRIMARY_Y);
    for(int i = 0; i < 7; i++) {
        lv_chart_set_next_value(time_chart, ser, rand() % 60 + 30);
    }

    // 定义星期标签数组
    static const char *days[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

    // 创建 X 轴标签容器
    lv_obj_t *x_axis_labels = lv_obj_create(parent);
    lv_obj_set_size(x_axis_labels, 300, 20);
    lv_obj_align_to(x_axis_labels, time_chart, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    lv_obj_set_flex_flow(x_axis_labels, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(x_axis_labels, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // 添加标签到容器
    for(int i = 0; i < 7; i++) {
        lv_obj_t *label = lv_label_create(x_axis_labels);
        lv_label_set_text(label, days[i]);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    }
}

// 创建选项卡视图
void create_tabview_example(void) {

    bg_parent = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg_parent,800,400);
    lv_obj_set_align(bg_parent,LV_ALIGN_CENTER);
    // 创建选项卡容器
    tabview = lv_tabview_create(bg_parent, LV_DIR_TOP, 30);

    // 添加三个选项卡
    lv_obj_t *tab1 = lv_tabview_add_tab(tabview, "Environment");
    lv_obj_t *tab2 = lv_tabview_add_tab(tabview, "GPS");
    lv_obj_t *tab3 = lv_tabview_add_tab(tabview, "Reading");

    // 创建各页面内容
    create_temperature_tab(tab1);
    create_gps_tab(tab2);
    create_reading_time_tab(tab3);

    // 创建数据更新定时器（500ms间隔）
    lv_timer_create(timer_cb, 10000, NULL);
}
