#ifndef LV_USER_H__
#define LV_USER_H__

#include "my_Gui.h"

#include "t_f.h"
#include "note.h"
#include "set.h"
#include "search.h"

/* 屏幕分辨率 */
#define scr_act_width lv_obj_get_width(lv_scr_act())
#define scr_act_height lv_obj_get_height(lv_scr_act())



#define MCU_ENABLE   0



/*音乐播放节点的状态*/
typedef enum
{
    MUSIC_PAUSE = 0,
    MUSIC_PLAY,
    MUSIC_STOP,
    MUSIC_NO,
} MUSIC_STATE;

/**
 * lvgl图片结构体
 */
typedef struct
{
    char *img_path;
    char *label_text;
} img_info_t;



void Root_Interfaces(void);        /* 根节点界面 */
void Music_Interfaces_Child(void); /* 音乐结点界面 */
void Game_Interfaces_Child(void);  /* 游戏界面界面 */
void Setting_Interface_Chiled(void);
void init_game(void);
#endif
