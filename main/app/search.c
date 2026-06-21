#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>

static lv_obj_t *bg_parent;
static lv_obj_t *tabview;
static lv_obj_t *chart;
static lv_chart_series_t *ser_temp;
static lv_chart_series_t *ser_humi;
static lv_obj_t *gps_label;
static lv_obj_t *time_chart;

/* Simulated data update timer */
static void timer_cb(lv_timer_t *timer)
{
    static uint32_t counter = 0;
    lv_chart_set_next_value(chart, ser_temp, lv_rand(20, 50));
    lv_chart_set_next_value(chart, ser_humi, lv_rand(40, 70));

    if (counter++ % 5 == 0) {
        static float lat = 31.2304, lon = 121.4737;
        lat += (lv_rand(0, 100) - 50) * 0.0001;
        lon += (lv_rand(0, 100) - 50) * 0.0001;
        char gps_buf[128];
        snprintf(gps_buf, sizeof(gps_buf),
                 "GPS Status: Active\n"
                 "Latitude: %.4f\n"
                 "Longitude: %.4f\n"
                 "Speed: %lu km/h",
                 lat, lon, (unsigned long)lv_rand(0, 100));
        lv_label_set_text(gps_label, gps_buf);
    }
}

/* Temperature & Humidity chart tab */
static void create_temperature_tab(lv_obj_t *parent)
{
    chart = lv_chart_create(parent);
    lv_obj_set_size(chart, 300, 200);
    lv_obj_align(chart, LV_ALIGN_CENTER, 0, 0);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart, 20);

    /* Set axis range (lv_chart_set_axis_tick removed in LVGL v9) */
    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);

    ser_temp = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_PRIMARY_Y);
    ser_humi = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y);

    lv_obj_t *title = lv_label_create(parent);
    lv_label_set_text(title, "Temperature & Humidity");
    lv_obj_align_to(title, chart, LV_ALIGN_OUT_TOP_MID, 0, -10);
}

/* GPS info tab */
static void create_gps_tab(lv_obj_t *parent)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, 300, 200);
    lv_obj_align(cont, LV_ALIGN_CENTER, 0, 0);

    gps_label = lv_label_create(cont);
    lv_label_set_text(gps_label, "GPS Status: Initializing...");
    lv_obj_set_width(gps_label, 280);
    lv_label_set_long_mode(gps_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(gps_label, LV_ALIGN_TOP_LEFT, 5, 5);
}

/* Reading time statistics tab */
static void create_reading_time_tab(lv_obj_t *parent)
{
    time_chart = lv_chart_create(parent);
    lv_obj_set_size(time_chart, 300, 200);
    lv_obj_align(time_chart, LV_ALIGN_CENTER, 0, 0);
    lv_chart_set_type(time_chart, LV_CHART_TYPE_BAR);
    lv_chart_set_range(time_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 120);

    lv_chart_series_t *ser = lv_chart_add_series(time_chart, lv_palette_main(LV_PALETTE_GREEN), LV_CHART_AXIS_PRIMARY_Y);
    for (int i = 0; i < 7; i++) {
        lv_chart_set_next_value(time_chart, ser, lv_rand(30, 90));
    }

    static const char *days[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

    lv_obj_t *x_axis_labels = lv_obj_create(parent);
    lv_obj_set_size(x_axis_labels, 300, 20);
    lv_obj_align_to(x_axis_labels, time_chart, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    lv_obj_set_flex_flow(x_axis_labels, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(x_axis_labels, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_border_width(x_axis_labels, 0, 0);
    lv_obj_set_style_bg_opa(x_axis_labels, LV_OPA_TRANSP, 0);

    for (int i = 0; i < 7; i++) {
        lv_obj_t *label = lv_label_create(x_axis_labels);
        lv_label_set_text(label, days[i]);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    }
}

/* Main entry: create tabview with 3 tabs */
void create_tabview_example(void)
{
    bg_parent = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg_parent, 800, 400);
    lv_obj_set_align(bg_parent, LV_ALIGN_CENTER);

    /* LVGL v9: lv_tabview_create only takes parent */
    tabview = lv_tabview_create(bg_parent);

    lv_obj_t *tab1 = lv_tabview_add_tab(tabview, "Environment");
    lv_obj_t *tab2 = lv_tabview_add_tab(tabview, "GPS");
    lv_obj_t *tab3 = lv_tabview_add_tab(tabview, "Reading");

    create_temperature_tab(tab1);
    create_gps_tab(tab2);
    create_reading_time_tab(tab3);

    lv_timer_create(timer_cb, 10000, NULL);
}
