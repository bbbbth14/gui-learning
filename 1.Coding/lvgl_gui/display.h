/**
 * @file display.h
 * Multi-display setup header for LVGL GUI
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl/lvgl.h"

    /* Initialize all three displays (Main, Right, Bottom) */
    void init_multi_display(void);

    /* Get display objects */
    lv_disp_t *get_main_display(void);
    lv_disp_t *get_right_display(void);
    lv_disp_t *get_bottom_display(void);

    /* Create UI on Right and Bottom displays */
    void create_right_display_ui(void);
    void create_bottom_display_ui(void);

    /* Handle SDL events for input */
    void handle_sdl_events(void);

    /* Check if quit is requested */
    bool is_quit_requested(void);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_H */
