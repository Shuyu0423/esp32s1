idf_component_register(
    SRCS "app_main.c"
         "app/my_Gui.c"
         "app/Music.c"
         "app/set.c"
         "app/note.c"
         "app/lv_port_fs.c"
    INCLUDE_DIRS "." "app"
    REQUIRES esp32_s31_korvo_1 lvgl
)
