#ifndef LV_USER_H__
#define LV_USER_H__

#include "my_Gui.h"
#include "set.h"
#include "Music.h"
#include "note.h"

/* Screen resolution macros */
#define scr_act_width  lv_obj_get_width(lv_scr_act())
#define scr_act_height lv_obj_get_height(lv_scr_act())

/* Enable MCU (ESP32) mode */
#define MCU_ENABLE   1

/* Music player state */
typedef enum
{
    MUSIC_PAUSE = 0,
    MUSIC_PLAY,
    MUSIC_STOP,
    MUSIC_NO,
} MUSIC_STATE;

/* LVGL image info structure */
typedef struct
{
    char *img_path;
    char *label_text;
} img_info_t;

/* Function declarations */
void Root_Interfaces(void);        /* Root/main interface */
void Music_Interfaces_Child(void); /* Music player interface */

#endif
