/**
 * @file main.c
 * Entry point for LVGL GUI application
 */

#include "lvgl/lvgl.h"
#include "lv_drivers/sdl/sdl.h"
#include <SDL2/SDL.h>
#include <stdio.h>

#include "common.h"
#include "bootup.h"
#include "setup_guide.h"
#include "subsequent_boot.h"
#include "main_ui.h"

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    /* Initialize LVGL */
    lv_init();

    /* Initialize SDL */
    sdl_init();

    /* Create display buffer */
    static lv_disp_draw_buf_t disp_buf;
    static lv_color_t buf1[SDL_HOR_RES * 100];
    static lv_color_t buf2[SDL_HOR_RES * 100];
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, SDL_HOR_RES * 100);

    /* Initialize display driver */
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = sdl_display_flush;
    disp_drv.hor_res = SDL_HOR_RES;
    disp_drv.ver_res = SDL_VER_RES;
    lv_disp_drv_register(&disp_drv);

    /* Initialize mouse input */
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = sdl_mouse_read;
    lv_indev_drv_register(&indev_drv);

    /* Initialize bootup manager */
    bootup_manager_init();

    printf("LVGL GUI Started!\n");

    /* Main loop */
    uint32_t last_tick = SDL_GetTicks();

    while (1)
    {
        /* Update LVGL's tick */
        uint32_t current_tick = SDL_GetTicks();
        uint32_t elapsed = current_tick - last_tick;
        lv_tick_inc(elapsed);
        last_tick = current_tick;

        /* Handle LVGL tasks */
        lv_timer_handler();

        /* Small delay */
        SDL_Delay(5);
    }

    return 0;
}
