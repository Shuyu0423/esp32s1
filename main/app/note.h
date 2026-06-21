#ifndef NOTE_H__
#define NOTE_H__

#include "lvgl.h"
#include <string.h>

/* Book info structure */
typedef struct {
    char title[100];
    char page_img_addr[64];
    char note_addr[64];
    uint32_t progress;
} BookInfo;

typedef struct {
    lv_obj_t *book_tetle;
    lv_obj_t *book_img;
} One_Book_Obj;

void Note_entry(void);

#endif
