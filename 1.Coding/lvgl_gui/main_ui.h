/**
 * @file main_ui.h
 * Main user interface screen
 */

#ifndef MAIN_UI_H
#define MAIN_UI_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl/lvgl.h"
#include "common.h"
#include <stdbool.h>

    /* Main screen creation */
    void create_main_screen(void);

    /* Panel creation functions */
    void create_bottom_panel(lv_obj_t *parent);
    void create_right_panel(lv_obj_t *parent);
    void create_status_bar(lv_obj_t *parent);
    void create_main_display(lv_obj_t *parent);

    /* Timer functions */
    void update_time(lv_timer_t *timer);
    void start_clock_timer(void);

    /* Notification functions */
    void show_update_notification(void); /* System update for subsequent boot */
    void show_driving_advice(void);      /* Driving advice for first boot */

    /* Menu control functions - called by button handlers */
    void menu_navigate_up(void);
    void menu_navigate_down(void);
    void menu_select_item(void);
    void menu_emergency_call(void);
    void menu_mic_toggle(void);

    /* Getter functions for menu state */
    bool is_menu_visible(void);
    lv_obj_t *get_menu_panel(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_UI_H */
