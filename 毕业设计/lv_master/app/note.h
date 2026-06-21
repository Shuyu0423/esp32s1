#ifndef NOTE_H__
#define NOTE_H__

#include "lvgl.h"
#include "string.h"

/* 书籍数据示例 */
typedef struct {
    const char title[100];      // 标题
    const char page_img_addr[30];       // 图片的地址
    const char note_addr[30];          //  小说文件的地址
    uint32_t progress;      // 文件大小
} BookInfo;


typedef struct {
    lv_obj_t *book_tetle;
    lv_obj_t *book_img;
}One_Book_Obj;



void  Note_entry(void);

#endif // NOTE_H__
