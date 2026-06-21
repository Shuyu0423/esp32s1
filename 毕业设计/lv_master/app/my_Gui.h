
#ifndef __MY_GUI_H
#define __MY_GUI_H

#include "lvgl.h"


/*当前屏幕结构体*/
struct Ptr_Node{
    uint8_t indx;           //序列号
    lv_obj_t *now_obj_ptr;      //当前所指向的指针
    struct Ptr_Node* font_ptr;   //上一个对象
    struct Ptr_Node* next_ptr;   // 下一个对象
}PTR_NODE;

typedef enum {
    note = 0,
    music,
    gps,
    setting,
    info,
    weather,
    game
}NODE_ENUM;




#endif
