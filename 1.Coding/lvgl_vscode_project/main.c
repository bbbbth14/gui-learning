/**
 * @file main.c
 * LVGL v8 Demo for VS Code with SDL2
 */

#include "lvgl/lvgl.h"
#include "lv_drivers/sdl/sdl.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdbool.h>

/* Forward declarations */
static void create_demo_ui(void);
static void btn_event_cb(lv_event_t *e);
static void slider_event_cb(lv_event_t *e);

/* Global widgets */
static lv_obj_t *value_label;
static lv_obj_t *counter_label;
static int click_counter = 0;

int main(int argc, char **argv)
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

    /* Create UI */
    create_demo_ui();

    printf("LVGL Demo Started!\n");
    printf("Window: %dx%d\n", SDL_HOR_RES, SDL_VER_RES);
    printf("Click buttons and interact!\n\n");

    /* Main loop */
    uint32_t last_tick = SDL_GetTicks();

    while (1)
    {
        /* Update LVGL's tick - CRITICAL for timers to work! */
        uint32_t current_tick = SDL_GetTicks();
        uint32_t elapsed = current_tick - last_tick;
        lv_tick_inc(elapsed);
        last_tick = current_tick;

        /* Handle LVGL tasks (this calls SDL event handler timer) */
        lv_timer_handler();

        /* Small delay to prevent 100% CPU usage */
        SDL_Delay(5);
    }

    return 0;
}

/**
 * Create the demo user interface
 */
static void create_demo_ui(void)
{
    /* Set background color */
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x003a57), 0);

    /* Create main container */
    lv_obj_t *cont = lv_obj_create(scr);
    lv_obj_set_size(cont, 600, 400);
    lv_obj_center(cont);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_border_width(cont, 3, 0);
    lv_obj_set_style_border_color(cont, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_radius(cont, 15, 0);
    lv_obj_set_style_shadow_width(cont, 20, 0);
    lv_obj_set_style_shadow_color(cont, lv_color_hex(0x000000), 0);

    /* Title */
    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "LVGL in VS Code");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2196F3), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);

    /* Subtitle */
    lv_obj_t *subtitle = lv_label_create(cont);
    lv_label_set_text(subtitle, "Interactive Demo with SDL2");
    lv_obj_set_style_text_color(subtitle, lv_color_hex(0x666666), 0);
    lv_obj_align(subtitle, LV_ALIGN_TOP_MID, 0, 45);

    /* Green Button */
    lv_obj_t *btn1 = lv_btn_create(cont);
    lv_obj_set_size(btn1, 150, 60);
    lv_obj_align(btn1, LV_ALIGN_CENTER, -90, -50);
    lv_obj_set_style_bg_color(btn1, lv_color_hex(0x4CAF50), 0);
    lv_obj_set_style_bg_color(btn1, lv_color_hex(0x388E3C), LV_STATE_PRESSED);
    lv_obj_set_style_radius(btn1, 10, 0);
    lv_obj_add_event_cb(btn1, btn_event_cb, LV_EVENT_CLICKED, "Green");

    lv_obj_t *label1 = lv_label_create(btn1);
    lv_label_set_text(label1, "Click Me!");
    lv_obj_set_style_text_font(label1, &lv_font_montserrat_16, 0);
    lv_obj_center(label1);

    /* Orange Button */
    lv_obj_t *btn2 = lv_btn_create(cont);
    lv_obj_set_size(btn2, 150, 60);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 90, -50);
    lv_obj_set_style_bg_color(btn2, lv_color_hex(0xFF9800), 0);
    lv_obj_set_style_bg_color(btn2, lv_color_hex(0xF57C00), LV_STATE_PRESSED);
    lv_obj_set_style_radius(btn2, 10, 0);
    lv_obj_add_event_cb(btn2, btn_event_cb, LV_EVENT_CLICKED, "Orange");

    lv_obj_t *label2 = lv_label_create(btn2);
    lv_label_set_text(label2, "Press Here");
    lv_obj_set_style_text_font(label2, &lv_font_montserrat_16, 0);
    lv_obj_center(label2);

    /* Click counter label */
    counter_label = lv_label_create(cont);
    lv_label_set_text(counter_label, "Button clicks: 0");
    lv_obj_set_style_text_color(counter_label, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_text_font(counter_label, &lv_font_montserrat_16, 0);
    lv_obj_align(counter_label, LV_ALIGN_CENTER, 0, 20);

    /* Slider label */
    lv_obj_t *slider_label = lv_label_create(cont);
    lv_label_set_text(slider_label, "Adjust Value:");
    lv_obj_align(slider_label, LV_ALIGN_CENTER, 0, 60);

    /* Slider */
    lv_obj_t *slider = lv_slider_create(cont);
    lv_obj_set_width(slider, 400);
    lv_obj_align(slider, LV_ALIGN_CENTER, 0, 95);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, 50, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0xE0E0E0), LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x2196F3), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x1976D2), LV_PART_KNOB);
    lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* Value display */
    value_label = lv_label_create(cont);
    lv_label_set_text(value_label, "Value: 50");
    lv_obj_set_style_text_font(value_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(value_label, lv_color_hex(0x2196F3), 0);
    lv_obj_align(value_label, LV_ALIGN_CENTER, 0, 140);

    /* Checkbox */
    lv_obj_t *cb = lv_checkbox_create(cont);
    lv_checkbox_set_text(cb, "Enable Advanced Mode");
    lv_obj_align(cb, LV_ALIGN_BOTTOM_LEFT, 30, -25);

    /* Info label */
    lv_obj_t *info = lv_label_create(cont);
    lv_label_set_text(info, "Running in VS Code with CMake + SDL2");
    lv_obj_set_style_text_color(info, lv_color_hex(0x999999), 0);
    lv_obj_align(info, LV_ALIGN_BOTTOM_MID, 0, -5);
}

/**
 * Button click event handler
 */
static void btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    const char *btn_name = (const char *)lv_event_get_user_data(e);

    printf("[DEBUG] Event received! Code: %d\n", code);

    if (code == LV_EVENT_CLICKED)
    {
        click_counter++;

        /* Update counter label */
        lv_label_set_text_fmt(counter_label, "Button clicks: %d", click_counter);

        /* Print to console */
        printf("[Button Event] %s button clicked! (Total clicks: %d)\n",
               btn_name, click_counter);

        /* Create a temporary message box (LVGL v8 API) */
        char msg[64];
        snprintf(msg, sizeof(msg), "%s button clicked!\nClicks: %d",
                 btn_name, click_counter);

        static const char *btns[] = {"OK", ""};
        lv_obj_t *mbox = lv_msgbox_create(lv_scr_act(), "Button Event", msg, btns, true);
        lv_obj_center(mbox);
    }
}

/**
 * Slider value changed event handler
 */
static void slider_event_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);

    /* Update label with current value */
    lv_label_set_text_fmt(value_label, "Value: %d", (int)value);

    /* Print to console */
    printf("[Slider Event] Value changed to: %d\n", (int)value);
}
