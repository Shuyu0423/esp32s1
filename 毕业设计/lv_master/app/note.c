
#include "note.h"
#include "stdio.h"

#include "lvgl_user.h"

#if 1




/************************************************ OBJ *********************************************************/
lv_obj_t* label;
lv_obj_t* User_obj;
lv_obj_t* Book_obj;

lv_timer_t* read_time;
lv_obj_t* time_up;

const char* user_name_str = "湖南工学院";
static char show_time_buf[100];

static uint32_t set_time = 10;  // 10s 测试案例


// TODO:暂时不支持边界查询，后期添加

// 定义阅读器状态结构
typedef struct {
    lv_fs_file_t file;       // 文件句柄
    uint32_t read_offset;    // 当前读取偏移
    char buffer[601];        // 600字节+终止符
    lv_obj_t * display;       // 文本显示区域
} NovelReader;

static NovelReader reader;    // 阅读器实例

static uint8_t read_flag = 0;



// back
lv_obj_t *back_obj;

// change
lv_obj_t *left_obj;          // 左边的按键
lv_obj_t *right_obj;        // 右边的按键

lv_obj_t *hid_left;
lv_obj_t *hid_right;

// note
lv_obj_t *note_obj;

// disp_note
lv_obj_t *disp_note;

/**************************************************************************************************************/


const char * p_path = "S:note";
#define MAX_SUP_FILE   (10)
uint8_t book_num = 0;           //计算小说的多少
static uint8_t book_num_ptr = 1;    // 当前小说的索引
static BookInfo books[MAX_SUP_FILE];


static One_Book_Obj disp_book;


/***************************************************    function   *********************************************/
static void update_book(lv_obj_t* parent, const BookInfo* book);
static void create_note(const char * note_path);


/* 动画回调 */
static void anim_y_cb(void* var, int32_t v)
{
    lv_obj_set_y((lv_obj_t*)var, v);
}


 // 点击事件的回调
static void obj_event_cb(lv_event_t *e) {
    lv_obj_t *target = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    printf("book_num :%d\r\n",book_num);
    // 返回
    if(target == back_obj) {
        lv_obj_del(User_obj);
        if(read_flag & 1){
            lv_obj_del(reader.display);
        }else {
            lv_obj_del(Book_obj);
        }
        lv_timer_del(read_time);
        book_num = 0;
        Root_Interfaces();
    }else {
          if(target == hid_left) {
            book_num_ptr--;
            if(book_num_ptr == 0) {
                book_num_ptr = book_num - 1;
            }
        }

        if(target == hid_right) {
            book_num_ptr++;
            if(book_num_ptr == book_num) {
                book_num_ptr = 1;
            }
        }
        if(code == LV_EVENT_CLICKED) {
            // 删除中间的图片，替换新的图片
            update_book(Book_obj,&books[book_num_ptr]);
            printf("book_num_ptr :%d\r\n",book_num_ptr);

        }

    }

}

// 用来拷贝字符串判断.截止
void c_copy(char* dest, const char* src)
{
    if (dest == NULL || src == NULL)
    {
        return dest; // 处理空指针，直接返回（根据需求可调整）
    }

    // 逐字符拷贝，直到遇到 '\0' 或 '.'
    while (*src != '\0' && *src != '.')
    {
        *dest++ = *src++;
    }

    *dest = '\0'; // 添加字符串结束符
}


// 传入名称进行中文转换
static void number_to_chinese(const char *name,uint8_t num)
{
    if(strcmp(name,"quanqiu") == 0) {
        memset(books[num].title,0,100);
        strcpy(books[num].title,"全球通史");


        memset(books[num].page_img_addr,0,30);
        strcpy(books[num].page_img_addr,"S:/PICTURE/BOOK/quanqiu.png");

        memset(books[num].note_addr,0,30);
        strcpy(books[num].note_addr,"S:/note/quanqiu.txt");

    } else if(strcmp(name,"xuezhong") == 0) {
        memset(books[num].title,0,100);
        strcpy(books[num].title,"雪中悍刀行");

        memset(books[num].page_img_addr,0,30);
        strcpy(books[num].page_img_addr,"S:/PICTURE/BOOK/xuezhong.png");

        memset(books[num].note_addr,0,30);
        strcpy(books[num].note_addr,"S:/note/xuezhong.txt");
    } else if(strcmp(name,"wanmei") == 0) {
        memset(books[num].title,0,100);
        strcpy(books[num].title,"完美世界");


        memset(books[num].page_img_addr,0,30);
        strcpy(books[num].page_img_addr,"S:/PICTURE/BOOK/wanmei.png");

        memset(books[num].note_addr,0,30);
        strcpy(books[num].note_addr,"S:/note/wanmei.txt");

    } else if(strcmp(name,"pingfan") == 0) {
        memset(books[num].title,0,100);
        strcpy(books[num].title,"平凡的世界");


        memset(books[num].page_img_addr,0,30);
        strcpy(books[num].page_img_addr,"S:/PICTURE/BOOK/pingfan.png");

        memset(books[num].note_addr,0,30);
        strcpy(books[num].note_addr,"S:/note/pingfan.txt");
    } else return ;
}

// 遍历文件夹的目录函数，将目录名字保存下来
lv_fs_res_t scan_file_function(const char * path)
{
    lv_fs_res_t  res;
    lv_fs_dir_t file_top_pack;
    char* file_name;
    uint32_t file_name_len = 255;
    file_name = lv_mem_alloc(file_name_len);

    res = lv_fs_dir_open(&file_top_pack,path);   // 打开此目录

    if(res == LV_FS_RES_OK)
    {

        while(1)
        {
            res = lv_fs_dir_read(&file_top_pack,file_name);

            if( (res!= LV_FS_RES_OK) || (file_name[0] == 0)) break;
            // 记录当前文件名
            c_copy(books[book_num].title,file_name);
            number_to_chinese(books[book_num].title,book_num);
            book_num++;
        }
    }

    lv_mem_free(file_name);
    return res;
}




static void img_clink(lv_event_t *e) {
    printf("img clinked\r\n");
    lv_obj_t * target = lv_event_get_target(e);
    const char * note_addr = lv_event_get_user_data(e);

    // 删除book层中的所有东西
    lv_obj_del(Book_obj);
    // 清0，为下次扫描
    book_num = 0;

    // 创建小说界面
    create_note(note_addr);


}


/* 创建书籍信息 */
static void create_book_item(lv_obj_t* parent, const BookInfo* book)
{
    // 书名
    disp_book.book_tetle = lv_label_create(parent);
    lv_obj_set_align(disp_book.book_tetle, LV_ALIGN_BOTTOM_MID);
    lv_label_set_text(disp_book.book_tetle, book->title);
    lv_obj_set_style_text_color(disp_book.book_tetle, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(disp_book.book_tetle, &MYFont10, LV_STATE_DEFAULT);

    // 图片
    disp_book.book_img = lv_img_create(parent);
    lv_img_set_src(disp_book.book_img,book->page_img_addr);
    lv_obj_set_align(disp_book.book_img, LV_ALIGN_CENTER);



    printf("create_book_item : %s\r\n",book->note_addr);
    // 影藏在img图层下的按键
    lv_obj_t* clink_hid_button = lv_obj_create(parent);
    lv_obj_set_align(clink_hid_button,LV_ALIGN_CENTER);
    lv_obj_set_style_opa(clink_hid_button,LV_OPA_0,LV_STATE_DEFAULT);
    lv_obj_add_event_cb(clink_hid_button,img_clink,LV_EVENT_CLICKED,book->note_addr);

}

/* 删除信息之后再创建,更新图片信息 */
static void update_book(lv_obj_t* parent, const BookInfo* book) {
    lv_obj_del(disp_book.book_tetle);
    lv_obj_del(disp_book.book_img);

    // 创建
    create_book_item(parent,book);
}

static void up_time(lv_timer_t *e) {


    static uint8_t Hour,Min,Sec;

    if(++Sec == 60) {
        Sec = 0;
        if(++Min == 60){
            Hour++;
        }
    }
    sprintf(show_time_buf,"Hour:%2d  Min:%2d  Sec:%2d",Hour,Min,Sec);
    lv_label_set_text(time_up,show_time_buf);

    // TODO:添加防沉迷模式，如果时间到达之后进行弹窗
    uint32_t cmp_time = Hour * 60 * 60 + Min * 60 + Sec;
    if(cmp_time == set_time){
        lv_obj_t* lv_msgbox = lv_msgbox_create(lv_scr_act(),"timeout","The reading time has been reached", NULL,true);
        lv_obj_center(lv_msgbox);
    }

}


// 创建小说阅读背景
static void create_note_bg(char *disp_buf) {

    // 创建一个右边的界面
    Book_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(Book_obj,500,470);
    lv_obj_set_align(Book_obj,LV_ALIGN_RIGHT_MID);
    lv_obj_set_style_border_opa(Book_obj,LV_OPA_10,LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(Book_obj,lv_color_hex(0xbfaf92),LV_STATE_DEFAULT);

    // 创建一页
    disp_note = lv_textarea_create(Book_obj);
    lv_obj_set_size(disp_note,300,300);
    lv_textarea_add_text(disp_note, disp_buf);
    lv_obj_set_style_text_font(disp_note, &MYFont10, LV_STATE_DEFAULT);
    lv_obj_center(disp_note);


}

// 加载指定位置内容
static void load_content(uint32_t new_offset) {
    // 边界检查
    if ((int32_t)new_offset < 0) new_offset = 0;

    // 定位文件指针
    lv_fs_seek(&reader.file, new_offset, LV_FS_SEEK_SET);

    // 读取数据
    uint32_t bytes_read;
    lv_fs_read(&reader.file, reader.buffer, 600, &bytes_read);

    // 添加终止符
    reader.buffer[bytes_read] = '\0';

    // 更新显示
    lv_textarea_set_text(reader.display, reader.buffer);
    lv_obj_set_style_text_font(reader.display, &MYFont10, LV_STATE_DEFAULT);

    // 记录新偏移量
    reader.read_offset = new_offset;
}



// 左翻页回调
static void prev_page_cb(lv_event_t * e) {
    // 向前600字节（不低于0）
    uint32_t new_offset = (reader.read_offset > 600) ?
                         (reader.read_offset - 600) : 0;
    load_content(new_offset);
}

// 右翻页回调
static void next_page_cb(lv_event_t * e) {
    // 向后600字节（不超过文件末尾）
    uint32_t new_offset = reader.read_offset + 600;
    load_content(new_offset);
}

// 通用按钮容器创建函数
static lv_obj_t * lv_create_btn_container() {
    lv_obj_t * cont = lv_obj_create(reader.display);
    lv_obj_set_size(cont, LV_PCT(80), 60);
    lv_obj_align(cont, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_set_scrollbar_mode(cont,LV_SCROLLBAR_MODE_OFF);      // 关闭滑动条

    return cont;
}

// 创建箭头按钮函数
static lv_obj_t * lv_create_arrow_button(lv_obj_t * parent, const char * symbol) {
    lv_obj_t * btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 80, 40);
    lv_obj_set_style_bg_color(btn,lv_color_hex(0xbfaf92),LV_STATE_DEFAULT);
    lv_obj_center(label);
    return btn;
}




static void create_note(const char * note_path) {
#if 0
    lv_fs_res_t res;
    lv_fs_file_t file;
    uint32_t bytes_read;
    char *buffer = NULL;
    uint32_t file_size = 600;



    res = lv_fs_open(&file, note_path, LV_FS_MODE_RD);
    if (res != LV_FS_RES_OK) {
        printf("Failed to open file");
        return;
    }



    buffer = (char *)lv_mem_alloc(file_size + 1);
    if (!buffer) {
        printf("Memory allocation failed");
        lv_fs_close(&file);
        return;
    }

    // 读取文件内容
    res = lv_fs_read(&file, buffer, file_size, &bytes_read);
    if (res != LV_FS_RES_OK) {
        printf("File read error");
        lv_fs_close(&file);
        lv_mem_free(buffer);
        return;
    }

    // 添加字符串终止符
    buffer[bytes_read] = '\0';
    create_note_bg(buffer);

    // 关闭文件和释放内存
    lv_fs_close(&file);
    lv_mem_free(buffer);

#else
    // 初始化阅读器
    memset(&reader, 0, sizeof(reader));

    // 打开文件
    lv_fs_res_t res = lv_fs_open(&reader.file, note_path, LV_FS_MODE_RD);
    if (res != LV_FS_RES_OK) {
        printf("File open failed");
        return;
    }

    read_flag = 1;

    // 创建显示区域
    reader.display = lv_textarea_create(lv_scr_act());
    lv_obj_set_size(reader.display,500,470);
    lv_obj_set_align(reader.display,LV_ALIGN_RIGHT_MID);
    lv_obj_set_style_border_opa(reader.display,LV_OPA_10,LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(reader.display,lv_color_hex(0xbfaf92),LV_STATE_DEFAULT);

    // 创建控制按钮
    lv_obj_t * btn_cont = lv_create_btn_container();
    lv_obj_set_style_border_opa(btn_cont,LV_OPA_0,LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(btn_cont,lv_color_hex(0xbfaf92),LV_STATE_DEFAULT);

    // 左翻页按钮
    lv_obj_t * btn_prev = lv_create_arrow_button(btn_cont, LV_SYMBOL_LEFT);
    lv_obj_add_event_cb(btn_prev, prev_page_cb, LV_EVENT_CLICKED, NULL);

    // 右翻页按钮
    lv_obj_t * btn_next = lv_create_arrow_button(btn_cont, LV_SYMBOL_RIGHT);
    lv_obj_add_event_cb(btn_next, next_page_cb, LV_EVENT_CLICKED, NULL);

    // 加载初始内容
    load_content(0);
#endif
}

// Left
static void create_user(void) {
    // Create User pack
    User_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(User_obj,300,470);
    lv_obj_set_align(User_obj,LV_ALIGN_LEFT_MID);
    lv_obj_set_style_border_opa(User_obj,LV_OPA_10,LV_STATE_DEFAULT);
    lv_obj_set_scrollbar_mode(User_obj,LV_SCROLLBAR_MODE_OFF);


    // 返回
    back_obj = lv_obj_create(User_obj);
    lv_obj_set_size(back_obj, 50, 50);
    lv_obj_set_style_border_opa(back_obj, LV_OPA_0, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(back_obj,lv_color_hex(0xffffff),LV_STATE_DEFAULT);
    lv_obj_align(back_obj, LV_ALIGN_TOP_LEFT, -15, -15);
    lv_obj_t *return_label = lv_label_create(back_obj);
    lv_label_set_text(return_label, LV_SYMBOL_HOME);
    lv_obj_align(return_label, LV_ALIGN_TOP_LEFT, -15, -15);
    lv_obj_add_event_cb(back_obj, obj_event_cb, LV_EVENT_CLICKED, NULL);


    // 创建线条
    static lv_point_t line_points1[] = {{-10,100},{270,100}};
    lv_obj_t* line1 = lv_line_create(User_obj);
    lv_line_set_points(line1, line_points1, 2);


    // Userinfo
    // TODO： Fix Path
    lv_obj_t* user_img = lv_img_create(User_obj);
    lv_img_set_src(user_img,"S:/PICTURE/PNG/hngxy.png");
    lv_obj_set_align(user_img,LV_ALIGN_TOP_MID);

    // Username
    lv_obj_t* user_name = lv_label_create(User_obj);
    lv_label_set_text(user_name,user_name_str);
    lv_obj_set_style_text_font(user_name, &MYFont10, 0);
    lv_obj_align_to(user_name,user_img,LV_ALIGN_OUT_BOTTOM_MID,0,50);

    // 创建线条
    static lv_point_t line_points2[] = {{-10,150},{270,150}};
    lv_obj_t* line2 = lv_line_create(User_obj);
    lv_line_set_points(line2, line_points2, 2);


    lv_obj_t* user_info = lv_label_create(User_obj);
    lv_label_set_text(user_info,"Info");
    lv_obj_align_to(user_info,user_name,LV_ALIGN_OUT_BOTTOM_MID,0,50);

    // 创建线条
    static lv_point_t line_points3[] = {{-10,210},{270,210}};
    lv_obj_t* line3 = lv_line_create(User_obj);
    lv_line_set_points(line3, line_points3, 2);


    // time
    lv_obj_t* user_time = lv_label_create(User_obj);
    lv_label_set_text(user_time,"Read Time");
    lv_obj_align_to(user_time,user_info,LV_ALIGN_OUT_BOTTOM_MID,0,50);

    // read_time
    read_time = lv_timer_create(up_time,1000,NULL);

    time_up = lv_label_create(User_obj);
    lv_label_set_text(time_up,"Hour:0  Min:0  Sec:0");
    lv_obj_align_to(time_up,user_time,LV_ALIGN_OUT_BOTTOM_MID,0,50);
}

// Right

static void create_book(void) {

    Book_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(Book_obj,500,470);
    lv_obj_set_align(Book_obj,LV_ALIGN_RIGHT_MID);
    lv_obj_set_style_border_opa(Book_obj,LV_OPA_10,LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(Book_obj,lv_color_hex(0xbfaf92),LV_STATE_DEFAULT);

    // img
#if 1
    hid_left = lv_obj_create(Book_obj);
    lv_obj_set_size(hid_left,100,100);
    lv_obj_align_to(hid_left,Book_obj,LV_ALIGN_LEFT_MID,0,0);
    lv_obj_set_style_opa(hid_left,LV_OPA_0,LV_STATE_DEFAULT);
    lv_obj_add_event_cb(hid_left, obj_event_cb, LV_EVENT_CLICKED, NULL);

    hid_right = lv_obj_create(lv_scr_act());
    lv_obj_set_size(hid_right,100,100);
    lv_obj_set_style_opa(hid_right,LV_OPA_0,LV_STATE_DEFAULT);
    lv_obj_align_to(hid_right,Book_obj,LV_ALIGN_RIGHT_MID,0,0);
    lv_obj_add_event_cb(hid_right, obj_event_cb, LV_EVENT_CLICKED, NULL);


    // 创建左边的按钮
    left_obj = lv_img_create(Book_obj);
    lv_img_set_src(left_obj,"S:/PICTURE/PNG/left.png");
    lv_obj_set_size(left_obj,50,60);
    lv_obj_align_to(left_obj,Book_obj,LV_ALIGN_LEFT_MID,0,0);


    // 创建右边的按钮
    right_obj = lv_img_create(Book_obj);
    lv_img_set_src(right_obj,"S:/PICTURE/PNG/right.png");
    lv_obj_set_size(right_obj,50,60);
    lv_obj_align_to(right_obj,Book_obj,LV_ALIGN_RIGHT_MID,0,0);


    scan_file_function(p_path);          // 获取文件信息

    create_book_item(Book_obj,&books[book_num_ptr]);

#endif
}



// TODO:需要优化.书架的样子需要修改
/* 创建书架界面 */
static void create_bookshelf(void)
{
    create_user();                  // 左边部分
    create_book();                  // 右边部分
}

static void anim_ready_cb(lv_anim_t* a)
{
    lv_obj_del((lv_obj_t*)a->var); // 动画完成后删除标签
    lv_obj_del(label);              // 删除“爱上阅读"标签

    create_bookshelf();            // 创建书架界面

}

/* 创建启动动画 */
static void create_start_animation(void)
{

    label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "爱上阅读");
    lv_obj_set_style_text_font(label, &MYFont10, 0);
    lv_obj_set_align(label,LV_ALIGN_TOP_MID);


    // TODO:修改path
    lv_obj_t *img = lv_img_create(lv_scr_act());
    lv_img_set_src(img, "S:/PICTURE/PNG/note.png");

    lv_obj_align_to(img, NULL, LV_ALIGN_CENTER, 0, -200);

    /* 下落动画 */
    lv_anim_t a1;
    lv_anim_init(&a1);
    lv_anim_set_var(&a1, img);
    lv_anim_set_values(&a1, -200, (LV_VER_RES - lv_obj_get_height(img)) / 2);
    lv_anim_set_time(&a1, 2000);
    lv_anim_set_exec_cb(&a1, anim_y_cb);
    lv_anim_set_path_cb(&a1, lv_anim_path_overshoot); // 回弹路径
    lv_anim_set_ready_cb(&a1, anim_ready_cb);
    lv_anim_start(&a1);

    /* 缩放动画增强效果 */
    lv_anim_t a2;
    lv_anim_init(&a2);
    lv_anim_set_var(&a2, img);
    lv_anim_set_values(&a2, LV_IMG_ZOOM_NONE, LV_IMG_ZOOM_NONE + 512);
    lv_anim_set_time(&a2, 100);
    lv_anim_set_exec_cb(&a2, (lv_anim_exec_xcb_t)lv_img_set_zoom);
    lv_anim_set_playback_time(&a2, 300);
    lv_anim_set_playback_delay(&a2, 400);
    lv_anim_start(&a2);
}


void  Note_entry(void)
{
    read_flag = 0;
    create_start_animation();       // 创建动画

}

#endif

