#include "note.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>

#include "esp_log.h"

static const char *TAG = "note";

/************************************************ OBJ *********************************************************/
static lv_obj_t *label;
static lv_obj_t *User_obj;
static lv_obj_t *Book_obj;

static lv_timer_t *read_time;
static lv_obj_t *time_up;

static const char *user_name_str = "HGIS";
static char show_time_buf[100];

static uint32_t set_time = 3600;  /* 1 hour default */

/* Novel reader state */
typedef struct {
    lv_fs_file_t file;
    uint32_t read_offset;
    char buffer[601];
    lv_obj_t *display;
} NovelReader;

static NovelReader reader;
static uint8_t read_flag = 0;

/* Back button */
static lv_obj_t *back_obj;

/* Navigation buttons */
static lv_obj_t *left_obj;
static lv_obj_t *right_obj;
static lv_obj_t *hid_left;
static lv_obj_t *hid_right;

/* Book info */
#define MAX_SUP_FILE   (10)
static uint8_t book_num = 0;
static uint8_t book_num_ptr = 1;
static BookInfo books[MAX_SUP_FILE];

static One_Book_Obj disp_book;

/*************************************************** function *********************************************/
static void update_book(lv_obj_t *parent, const BookInfo *book);
static void create_note(const char *note_path);

/* Animation callback */
static void anim_y_cb(void *var, int32_t v)
{
    lv_obj_set_y((lv_obj_t *)var, v);
}

/* Back button event */
static void obj_event_cb(lv_event_t *e)
{
    lv_obj_t *target = lv_event_get_target(e);

    if (target == back_obj) {
        lv_obj_delete(User_obj);
        if (read_flag & 1) {
            lv_obj_delete(reader.display);
        } else {
            lv_obj_delete(Book_obj);
        }
        lv_timer_delete(read_time);
        book_num = 0;
        /* Return to root interface */
        extern void Root_Interfaces(void);
        Root_Interfaces();
    } else {
        if (target == hid_left) {
            book_num_ptr--;
            if (book_num_ptr == 0) book_num_ptr = book_num - 1;
        }
        if (target == hid_right) {
            book_num_ptr++;
            if (book_num_ptr == book_num) book_num_ptr = 1;
        }
        lv_event_code_t code = lv_event_get_code(e);
        if (code == LV_EVENT_CLICKED) {
            update_book(Book_obj, &books[book_num_ptr]);
        }
    }
}

/* Copy string until '.' or '\0' */
static void c_copy(char *dest, const char *src)
{
    if (!dest || !src) return;
    while (*src != '\0' && *src != '.') {
        *dest++ = *src++;
    }
    *dest = '\0';
}

/* Map filename to Chinese title and paths */
static void number_to_chinese(const char *name, uint8_t num)
{
    typedef struct { const char *key; const char *title; const char *img; const char *txt; } mapping_t;
    static const mapping_t map[] = {
        {"quanqiu", "quanqiu", "S:PICTURE/BOOK/quanqiu.png", "S:note/quanqiu.txt"},
        {"xuezhong","xuezhong","S:PICTURE/BOOK/xuezhong.png","S:note/xuezhong.txt"},
        {"wanmei",  "wanmei",  "S:PICTURE/BOOK/wanmei.png",  "S:note/wanmei.txt"},
        {"pingfan", "pingfan", "S:PICTURE/BOOK/pingfan.png", "S:note/pingfan.txt"},
    };

    for (int i = 0; i < sizeof(map)/sizeof(map[0]); i++) {
        if (strcmp(name, map[i].key) == 0) {
            strncpy(books[num].title, map[i].title, sizeof(books[num].title) - 1);
            strncpy(books[num].page_img_addr, map[i].img, sizeof(books[num].page_img_addr) - 1);
            strncpy(books[num].note_addr, map[i].txt, sizeof(books[num].note_addr) - 1);
            return;
        }
    }
}

/* Scan directory for books */
static void scan_file_function(const char *path)
{
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "/sdcard/%s", path);

    DIR *d = opendir(full_path);
    if (!d) {
        ESP_LOGE(TAG, "Failed to open dir: %s", full_path);
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        char name_buf[64];
        strncpy(name_buf, entry->d_name, sizeof(name_buf) - 1);
        name_buf[sizeof(name_buf) - 1] = '\0';

        /* Remove extension */
        char *dot = strrchr(name_buf, '.');
        if (dot) *dot = '\0';

        strncpy(books[book_num].title, name_buf, sizeof(books[book_num].title) - 1);
        number_to_chinese(books[book_num].title, book_num);
        book_num++;
        if (book_num >= MAX_SUP_FILE) break;
    }
    closedir(d);
}

/* Book image click handler */
static void img_clink(lv_event_t *e)
{
    const char *note_addr = lv_event_get_user_data(e);
    lv_obj_delete(Book_obj);
    book_num = 0;
    create_note(note_addr);
}

/* Create book item display */
static void create_book_item(lv_obj_t *parent, const BookInfo *book)
{
    disp_book.book_tetle = lv_label_create(parent);
    lv_obj_set_align(disp_book.book_tetle, LV_ALIGN_BOTTOM_MID);
    lv_label_set_text(disp_book.book_tetle, book->title);
    lv_obj_set_style_text_color(disp_book.book_tetle, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(disp_book.book_tetle, &lv_font_montserrat_16, LV_STATE_DEFAULT);

    disp_book.book_img = lv_image_create(parent);
    lv_image_set_src(disp_book.book_img, book->page_img_addr);
    lv_obj_set_align(disp_book.book_img, LV_ALIGN_CENTER);

    /* Hidden click button over image */
    lv_obj_t *clink_hid_button = lv_obj_create(parent);
    lv_obj_set_align(clink_hid_button, LV_ALIGN_CENTER);
    lv_obj_set_style_opa(clink_hid_button, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_add_event_cb(clink_hid_button, img_clink, LV_EVENT_CLICKED, (void *)book->note_addr);
}

/* Update book display */
static void update_book(lv_obj_t *parent, const BookInfo *book)
{
    lv_obj_delete(disp_book.book_tetle);
    lv_obj_delete(disp_book.book_img);
    create_book_item(parent, book);
}

/* Reading time timer callback */
static void up_time(lv_timer_t *e)
{
    static uint8_t Hour, Min, Sec;
    if (++Sec == 60) {
        Sec = 0;
        if (++Min == 60) Hour++;
    }
    snprintf(show_time_buf, sizeof(show_time_buf), "Hour:%2d  Min:%2d  Sec:%2d", Hour, Min, Sec);
    lv_label_set_text(time_up, show_time_buf);

    uint32_t cmp_time = Hour * 3600 + Min * 60 + Sec;
    if (cmp_time >= set_time) {
        lv_obj_t *mbox = lv_msgbox_create(NULL);
        lv_msgbox_add_title(mbox, "Timeout");
        lv_msgbox_add_text(mbox, "Reading time reached!");
        lv_msgbox_add_close_button(mbox);
        lv_obj_center(mbox);
    }
}

/* Load content at offset */
static void load_content(uint32_t new_offset)
{
    if ((int32_t)new_offset < 0) new_offset = 0;
    lv_fs_seek(&reader.file, new_offset, LV_FS_SEEK_SET);

    uint32_t bytes_read;
    lv_fs_read(&reader.file, reader.buffer, 600, &bytes_read);
    reader.buffer[bytes_read] = '\0';

    lv_textarea_set_text(reader.display, reader.buffer);
    lv_obj_set_style_text_font(reader.display, &lv_font_montserrat_16, LV_STATE_DEFAULT);
    reader.read_offset = new_offset;
}

/* Page navigation callbacks */
static void prev_page_cb(lv_event_t *e)
{
    uint32_t new_offset = (reader.read_offset > 600) ? (reader.read_offset - 600) : 0;
    load_content(new_offset);
}

static void next_page_cb(lv_event_t *e)
{
    load_content(reader.read_offset + 600);
}

/* Create button container */
static lv_obj_t *lv_create_btn_container(lv_obj_t *parent)
{
    lv_obj_t *cont = lv_obj_create(parent);
    lv_obj_set_size(cont, LV_PCT(80), 60);
    lv_obj_align(cont, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollbar_mode(cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_border_opa(cont, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0xbfaf92), LV_STATE_DEFAULT);
    return cont;
}

/* Create reader view */
static void create_note(const char *note_path)
{
    memset(&reader, 0, sizeof(reader));

    lv_fs_res_t res = lv_fs_open(&reader.file, note_path, LV_FS_MODE_RD);
    if (res != LV_FS_RES_OK) {
        ESP_LOGE(TAG, "File open failed: %s", note_path);
        return;
    }

    read_flag = 1;

    reader.display = lv_textarea_create(lv_scr_act());
    lv_obj_set_size(reader.display, 500, 470);
    lv_obj_set_align(reader.display, LV_ALIGN_RIGHT_MID);
    lv_obj_set_style_border_opa(reader.display, LV_OPA_10, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(reader.display, lv_color_hex(0xbfaf92), LV_STATE_DEFAULT);

    lv_obj_t *btn_cont = lv_create_btn_container(reader.display);

    lv_obj_t *btn_prev = lv_btn_create(btn_cont);
    lv_obj_set_size(btn_prev, 80, 40);
    lv_obj_set_style_bg_color(btn_prev, lv_color_hex(0xbfaf92), LV_STATE_DEFAULT);
    lv_obj_t *lbl_prev = lv_label_create(btn_prev);
    lv_label_set_text(lbl_prev, LV_SYMBOL_LEFT);
    lv_obj_center(lbl_prev);
    lv_obj_add_event_cb(btn_prev, prev_page_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_next = lv_btn_create(btn_cont);
    lv_obj_set_size(btn_next, 80, 40);
    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0xbfaf92), LV_STATE_DEFAULT);
    lv_obj_t *lbl_next = lv_label_create(btn_next);
    lv_label_set_text(lbl_next, LV_SYMBOL_RIGHT);
    lv_obj_center(lbl_next);
    lv_obj_add_event_cb(btn_next, next_page_cb, LV_EVENT_CLICKED, NULL);

    load_content(0);
}

/* Left panel: user info */
static void create_user(void)
{
    User_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(User_obj, 300, 470);
    lv_obj_set_align(User_obj, LV_ALIGN_LEFT_MID);
    lv_obj_set_style_border_opa(User_obj, LV_OPA_10, LV_STATE_DEFAULT);
    lv_obj_set_scrollbar_mode(User_obj, LV_SCROLLBAR_MODE_OFF);

    /* Back button */
    back_obj = lv_obj_create(User_obj);
    lv_obj_set_size(back_obj, 50, 50);
    lv_obj_set_style_border_opa(back_obj, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(back_obj, lv_color_hex(0xffffff), LV_STATE_DEFAULT);
    lv_obj_align(back_obj, LV_ALIGN_TOP_LEFT, -15, -15);
    lv_obj_t *return_label = lv_label_create(back_obj);
    lv_label_set_text(return_label, LV_SYMBOL_HOME);
    lv_obj_align(return_label, LV_ALIGN_TOP_LEFT, -15, -15);
    lv_obj_add_event_cb(back_obj, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /* Separator line */
    static lv_point_precise_t line_points1[] = {{-10, 100}, {270, 100}};
    lv_obj_t *line1 = lv_line_create(User_obj);
    lv_line_set_points(line1, line_points1, 2);

    /* User image */
    lv_obj_t *user_img = lv_image_create(User_obj);
    lv_image_set_src(user_img, "S:PICTURE/PNG/hngxy.png");
    lv_obj_set_align(user_img, LV_ALIGN_TOP_MID);

    /* Username */
    lv_obj_t *user_name = lv_label_create(User_obj);
    lv_label_set_text(user_name, user_name_str);
    lv_obj_set_style_text_font(user_name, &lv_font_montserrat_16, 0);
    lv_obj_align_to(user_name, user_img, LV_ALIGN_OUT_BOTTOM_MID, 0, 50);

    /* Separator line */
    static lv_point_precise_t line_points2[] = {{-10, 150}, {270, 150}};
    lv_obj_t *line2 = lv_line_create(User_obj);
    lv_line_set_points(line2, line_points2, 2);

    lv_obj_t *user_info = lv_label_create(User_obj);
    lv_label_set_text(user_info, "Info");
    lv_obj_align_to(user_info, user_name, LV_ALIGN_OUT_BOTTOM_MID, 0, 50);

    /* Separator line */
    static lv_point_precise_t line_points3[] = {{-10, 210}, {270, 210}};
    lv_obj_t *line3 = lv_line_create(User_obj);
    lv_line_set_points(line3, line_points3, 2);

    /* Reading time */
    lv_obj_t *user_time = lv_label_create(User_obj);
    lv_label_set_text(user_time, "Read Time");
    lv_obj_align_to(user_time, user_info, LV_ALIGN_OUT_BOTTOM_MID, 0, 50);

    read_time = lv_timer_create(up_time, 1000, NULL);

    time_up = lv_label_create(User_obj);
    lv_label_set_text(time_up, "Hour:0  Min:0  Sec:0");
    lv_obj_align_to(time_up, user_time, LV_ALIGN_OUT_BOTTOM_MID, 0, 50);
}

/* Right panel: book shelf */
static void create_book(void)
{
    Book_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(Book_obj, 500, 470);
    lv_obj_set_align(Book_obj, LV_ALIGN_RIGHT_MID);
    lv_obj_set_style_border_opa(Book_obj, LV_OPA_10, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(Book_obj, lv_color_hex(0xbfaf92), LV_STATE_DEFAULT);

    /* Hidden left/right click areas */
    hid_left = lv_obj_create(Book_obj);
    lv_obj_set_size(hid_left, 100, 100);
    lv_obj_align_to(hid_left, Book_obj, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_opa(hid_left, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_add_event_cb(hid_left, obj_event_cb, LV_EVENT_CLICKED, NULL);

    hid_right = lv_obj_create(lv_scr_act());
    lv_obj_set_size(hid_right, 100, 100);
    lv_obj_set_style_opa(hid_right, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_align_to(hid_right, Book_obj, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_event_cb(hid_right, obj_event_cb, LV_EVENT_CLICKED, NULL);

    /* Left arrow */
    left_obj = lv_image_create(Book_obj);
    lv_image_set_src(left_obj, "S:PICTURE/PNG/left.png");
    lv_obj_set_size(left_obj, 50, 60);
    lv_obj_align_to(left_obj, Book_obj, LV_ALIGN_LEFT_MID, 0, 0);

    /* Right arrow */
    right_obj = lv_image_create(Book_obj);
    lv_image_set_src(right_obj, "S:PICTURE/PNG/right.png");
    lv_obj_set_size(right_obj, 50, 60);
    lv_obj_align_to(right_obj, Book_obj, LV_ALIGN_RIGHT_MID, 0, 0);

    /* Scan and display books */
    scan_file_function("note");
    if (book_num > 0) {
        create_book_item(Book_obj, &books[book_num_ptr]);
    }
}

/* Create bookshelf */
static void create_bookshelf(void)
{
    create_user();
    create_book();
}

/* Start animation callback */
static void anim_ready_cb(lv_anim_t *a)
{
    lv_obj_delete((lv_obj_t *)a->var);
    lv_obj_delete(label);
    create_bookshelf();
}

/* Create start animation */
static void create_start_animation(void)
{
    label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "Reading");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_22, 0);
    lv_obj_set_align(label, LV_ALIGN_TOP_MID);

    lv_obj_t *img = lv_image_create(lv_scr_act());
    lv_image_set_src(img, "S:PICTURE/PNG/note.png");
    lv_obj_align_to(img, NULL, LV_ALIGN_CENTER, 0, -200);

    /* Drop animation */
    lv_anim_t a1;
    lv_anim_init(&a1);
    lv_anim_set_var(&a1, img);
    lv_anim_set_values(&a1, -200, (480 - lv_obj_get_height(img)) / 2);
    lv_anim_set_time(&a1, 2000);
    lv_anim_set_exec_cb(&a1, anim_y_cb);
    lv_anim_set_path_cb(&a1, lv_anim_path_overshoot);
    lv_anim_set_completed_cb(&a1, anim_ready_cb);
    lv_anim_start(&a1);

    /* Zoom animation */
    lv_anim_t a2;
    lv_anim_init(&a2);
    lv_anim_set_var(&a2, img);
    lv_anim_set_values(&a2, LV_SCALE_NONE, LV_SCALE_NONE + 512);
    lv_anim_set_time(&a2, 100);
    lv_anim_set_exec_cb(&a2, (lv_anim_exec_xcb_t)lv_image_set_scale);
    lv_anim_set_playback_time(&a2, 300);
    lv_anim_set_playback_delay(&a2, 400);
    lv_anim_start(&a2);
}

/* Entry point */
void Note_entry(void)
{
    read_flag = 0;
    create_start_animation();
}
