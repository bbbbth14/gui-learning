/**
 * @file main.c
 *
 */

/*********************
 *      INCLUDES
 *********************/

#include <stdlib.h>
#include <stdio.h>
#include <SDL.h>
#ifdef _MSC_VER
#include <Windows.h>
#else
#include <unistd.h>
#endif
#include "lvgl/lvgl.h"
#include "display.h"
#include "common.h"
#include "bootup.h"
#include "setup_guide.h"
#include "subsequent_boot.h"
#include "main_ui.h"
/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

// #if LV_USE_OS != LV_OS_FREERTOS

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /*Initialize LVGL*/
    lv_init();
    printf("LVGL initialized\n");

    /* Initialize multi-window display system (creates 3 SDL windows) */
    init_multi_display();
    printf("Multi-window display system initialized\n");

    /* Create UI on Right and Bottom displays */
    create_right_display_ui();
    create_bottom_display_ui();

    /* Set main display back as default for bootup */
    lv_disp_set_default(get_main_display());

    /* Initialize bootup manager */
    printf("Initializing bootup sequence...\n");
    bootup_manager_init();

    printf("Application ready, entering main loop\n");

    /* Main event loop */
    uint32_t last_tick = SDL_GetTicks();

    while (!is_quit_requested())
    {
        /* Update LVGL tick */
        uint32_t current_tick = SDL_GetTicks();
        uint32_t elapsed = current_tick - last_tick;
        lv_tick_inc(elapsed);
        last_tick = current_tick;

        /* Handle SDL events (mouse clicks, window events) */
        handle_sdl_events();

        /* Handle LVGL tasks */
        lv_timer_handler();

        /* Small delay to prevent 100% CPU usage */
        SDL_Delay(5);
    }

    printf("Exiting application...\n");
    return 0;
}

// #endif

/**********************
 *   STATIC FUNCTIONS
 **********************/