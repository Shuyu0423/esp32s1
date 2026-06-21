#ifndef __MY_GUI_H
#define __MY_GUI_H

#include "lvgl.h"

/* Node structure for screen carousel */
typedef struct Ptr_Node {
    uint8_t indx;
    lv_obj_t *now_obj_ptr;
    struct Ptr_Node *font_ptr;
    struct Ptr_Node *next_ptr;
} Ptr_Node_t;

typedef enum {
    node_note = 0,
    node_music,
    node_gps,
    node_setting,
    node_info,
    node_weather,
    node_game
} NODE_ENUM;

void Root_Interfaces(void);

#endif
