/**
 * @file main_ui.c
 * Main user interface implementation
 */

#include "lvgl/lvgl.h"
#include "main_ui.h"
#include "common.h"
#include "subsequent_boot.h"
#include <stdio.h>
#include <time.h>

/******************************************************************************
 * MAIN UI IMPLEMENTATION
 ******************************************************************************/

/* System update notification */
static lv_obj_t *update_notification = NULL;
static int update_notification_countdown = 0;

/* Menu system state */
static lv_obj_t *menu_panel = NULL;
static lv_obj_t *menu_items[5];
static int current_menu_index = 0;
static bool menu_visible = false;
const char *menu_labels[] = {"Settings", "Display", "Camera", "System Info", "Exit Menu"};

/* Button event handlers */
void emergency_btn_event(lv_event_t *e)
{
    printf("Emergency Call button pressed!\n");
}

void mic_btn_event(lv_event_t *e)
{
    if (menu_visible)
    {
        /* Close menu */
        lv_obj_add_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
        menu_visible = false;
        printf("Menu closed (BACK pressed)\n");
    }
    else
    {
        printf("BACK button pressed (no menu to close)\n");
    }
}

void highlight_menu_item(int index)
{
    for (int i = 0; i < 5; i++)
    {
        if (i == index)
        {
            lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x4CAF50), LV_PART_MAIN);
            lv_obj_set_style_text_color(lv_obj_get_child(menu_items[i], 0), lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        }
        else
        {
            lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x3a3a3a), LV_PART_MAIN);
            lv_obj_set_style_text_color(lv_obj_get_child(menu_items[i], 0), lv_color_hex(0xCCCCCC), LV_PART_MAIN);
        }
    }
}

void navigation_btn_event(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *label = lv_obj_get_child(btn, 0);
    const char *text = lv_label_get_text(label);

    if (strcmp(text, "UP") == 0)
    {
        if (menu_visible)
        {
            current_menu_index = (current_menu_index - 1 + 5) % 5;
            highlight_menu_item(current_menu_index);
            printf("Menu UP: %s\n", menu_labels[current_menu_index]);
        }
        else
        {
            printf("Navigation button pressed: UP\n");
        }
    }
    else if (strcmp(text, "DOWN") == 0)
    {
        if (menu_visible)
        {
            current_menu_index = (current_menu_index + 1) % 5;
            highlight_menu_item(current_menu_index);
            printf("Menu DOWN: %s\n", menu_labels[current_menu_index]);
        }
        else
        {
            printf("Navigation button pressed: DOWN\n");
        }
    }
    else if (strcmp(text, "MENU/OK") == 0)
    {
        if (menu_visible)
        {
            printf("Menu item selected: %s\n", menu_labels[current_menu_index]);
            if (current_menu_index == 4) /* Exit Menu */
            {
                lv_obj_add_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
                menu_visible = false;
            }
        }
        else
        {
            lv_obj_clear_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
            menu_visible = true;
            current_menu_index = 0;
            highlight_menu_item(current_menu_index);
            printf("Menu opened\n");
        }
    }
    else
    {
        printf("Navigation button pressed: %s\n", text);
    }
}

void function_btn_event(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *label = lv_obj_get_child(btn, 0);
    const char *text = lv_label_get_text(label);

    if (strcmp(text, "DOWN") == 0)
    {
        if (menu_visible)
        {
            current_menu_index = (current_menu_index + 1) % 5;
            highlight_menu_item(current_menu_index);
            printf("Menu DOWN: %s\n", menu_labels[current_menu_index]);
        }
        else
        {
            printf("Function button pressed: DOWN\n");
        }
    }
    else
    {
        printf("Function button pressed: %s\n", text);
    }
}

/* Update notification timer */
void update_notification_timer(lv_timer_t *timer)
{
    update_notification_countdown--;

    if (update_notification_countdown <= 0)
    {
        /* Close notification */
        if (update_notification != NULL)
        {
            lv_obj_del(update_notification);
            update_notification = NULL;
            printf("Update notification closed\n");
        }
        lv_timer_del(timer);
    }
    else
    {
        /* Update countdown label */
        lv_obj_t *countdown_label = lv_obj_get_child(update_notification, 3);
        if (countdown_label != NULL)
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "Closing in %d seconds...", update_notification_countdown);
            lv_label_set_text(countdown_label, buf);
        }
    }
}

/* Show system update notification dialog */
void show_update_notification(void)
{
    /* Create modal notification window */
    update_notification = lv_obj_create(lv_scr_act());
    lv_obj_set_size(update_notification, 350, 220);
    lv_obj_center(update_notification);
    lv_obj_set_style_bg_color(update_notification, lv_color_hex(0x1a4d2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(update_notification, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(update_notification, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_set_style_radius(update_notification, 15, LV_PART_MAIN);
    lv_obj_clear_flag(update_notification, LV_OBJ_FLAG_SCROLLABLE);

    /* Icon */
    lv_obj_t *icon = lv_label_create(update_notification);
    lv_label_set_text(icon, LV_SYMBOL_REFRESH);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 15);

    /* Title */
    lv_obj_t *title = lv_label_create(update_notification);
    lv_label_set_text(title, "SYSTEM UPDATE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 50);

    /* Message */
    lv_obj_t *message = lv_label_create(update_notification);
    lv_label_set_text(message,
                      "System has been updated!\n\n"
                      "Version: 2.5.1\n"
                      "Release: 2026-01-03");
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(message, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 10);

    /* Countdown label */
    lv_obj_t *countdown = lv_label_create(update_notification);
    lv_label_set_text(countdown, "Closing in 5 seconds...");
    lv_obj_set_style_text_color(countdown, lv_color_hex(0xaaaaaa), LV_PART_MAIN);
    lv_obj_set_style_text_font(countdown, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(countdown, LV_ALIGN_BOTTOM_MID, 0, -15);

    /* Start countdown timer (1 second interval) */
    update_notification_countdown = 5;
    lv_timer_create(update_notification_timer, 1000, NULL);

    printf("Update notification displayed\n");
}

/* Driving advice notification timer */
void driving_advice_timer(lv_timer_t *timer)
{
    update_notification_countdown--;

    if (update_notification_countdown <= 0)
    {
        /* Close notification */
        if (update_notification != NULL)
        {
            lv_obj_del(update_notification);
            update_notification = NULL;
            printf("Driving advice notification closed\n");
        }
        lv_timer_del(timer);
    }
    else
    {
        /* Update countdown label */
        lv_obj_t *countdown_label = lv_obj_get_child(update_notification, 3);
        if (countdown_label != NULL)
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "Closing in %d seconds...", update_notification_countdown);
            lv_label_set_text(countdown_label, buf);
        }
    }
}

/* Show driving advice notification dialog (for first boot) */
void show_driving_advice(void)
{
    /* Create modal notification window */
    update_notification = lv_obj_create(lv_scr_act());
    lv_obj_set_size(update_notification, 350, 220);
    lv_obj_center(update_notification);
    lv_obj_set_style_bg_color(update_notification, lv_color_hex(0x1a3a5c), LV_PART_MAIN);
    lv_obj_set_style_border_width(update_notification, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(update_notification, lv_color_hex(0x42a5f5), LV_PART_MAIN);
    lv_obj_set_style_radius(update_notification, 15, LV_PART_MAIN);
    lv_obj_clear_flag(update_notification, LV_OBJ_FLAG_SCROLLABLE);

    /* Icon */
    lv_obj_t *icon = lv_label_create(update_notification);
    lv_label_set_text(icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x42a5f5), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 15);

    /* Title */
    lv_obj_t *title = lv_label_create(update_notification);
    lv_label_set_text(title, "DRIVING ADVICE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x42a5f5), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 50);

    /* Message */
    lv_obj_t *message = lv_label_create(update_notification);
    lv_label_set_text(message,
                      "Drive safely!\n\n"
                      "Keep eyes on road\n"
                      "Maintain safe speed");
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(message, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 10);

    /* Countdown label */
    lv_obj_t *countdown = lv_label_create(update_notification);
    lv_label_set_text(countdown, "Closing in 5 seconds...");
    lv_obj_set_style_text_color(countdown, lv_color_hex(0xaaaaaa), LV_PART_MAIN);
    lv_obj_set_style_text_font(countdown, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(countdown, LV_ALIGN_BOTTOM_MID, 0, -15);

    /* Start countdown timer (1 second interval) */
    update_notification_countdown = 5;
    lv_timer_create(driving_advice_timer, 1000, NULL);

    printf("Driving advice notification displayed\n");
}

/* Create main screen layout */
void create_main_screen(void)
{
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), LV_PART_MAIN);

    /* Create main container with 3 sections */
    lv_obj_t *main_cont = lv_obj_create(scr);
    lv_obj_set_size(main_cont, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(main_cont, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_width(main_cont, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(main_cont, 0, LV_PART_MAIN);

    /* Status bar at top */
    lv_obj_t *status_bar = lv_obj_create(main_cont);
    lv_obj_set_size(status_bar, LV_HOR_RES, 40);
    lv_obj_align(status_bar, LV_ALIGN_TOP_MID, 0, 0);
    create_status_bar(status_bar);

    /* Main display area */
    lv_obj_t *main_display = lv_obj_create(main_cont);
    lv_obj_set_size(main_display, LV_HOR_RES - 240, LV_VER_RES - 180);
    lv_obj_align(main_display, LV_ALIGN_TOP_LEFT, 5, 45);
    create_main_display(main_display);

    /* Bottom panel */
    lv_obj_t *bottom_panel = lv_obj_create(main_cont);
    lv_obj_set_size(bottom_panel, LV_HOR_RES - 240, 130);
    lv_obj_align(bottom_panel, LV_ALIGN_BOTTOM_LEFT, 5, -5);
    create_bottom_panel(bottom_panel);

    /* Right panel */
    lv_obj_t *right_panel = lv_obj_create(main_cont);
    lv_obj_set_size(right_panel, 230, LV_VER_RES - 45);
    lv_obj_align(right_panel, LV_ALIGN_TOP_RIGHT, -5, 45);
    create_right_panel(right_panel);

    /* Create menu panel (initially hidden) */
    menu_panel = lv_obj_create(scr);
    lv_obj_set_size(menu_panel, 220, 280);
    lv_obj_align(menu_panel, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_set_style_bg_color(menu_panel, lv_color_hex(0x2a2a2a), LV_PART_MAIN);
    lv_obj_set_style_border_width(menu_panel, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(menu_panel, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_set_style_radius(menu_panel, 15, LV_PART_MAIN);
    lv_obj_clear_flag(menu_panel, LV_OBJ_FLAG_SCROLLABLE);

    /* Menu title */
    lv_obj_t *menu_title = lv_label_create(menu_panel);
    lv_label_set_text(menu_title, "MENU");
    lv_obj_set_style_text_font(menu_title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(menu_title, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_align(menu_title, LV_ALIGN_TOP_MID, 0, 10);

    /* Create menu items */
    for (int i = 0; i < 5; i++)
    {
        menu_items[i] = lv_obj_create(menu_panel);
        lv_obj_set_size(menu_items[i], 190, 40);
        lv_obj_align(menu_items[i], LV_ALIGN_TOP_MID, 0, 45 + i * 45);
        lv_obj_set_style_bg_color(menu_items[i], lv_color_hex(0x3a3a3a), LV_PART_MAIN);
        lv_obj_set_style_border_width(menu_items[i], 1, LV_PART_MAIN);
        lv_obj_set_style_border_color(menu_items[i], lv_color_hex(0x555555), LV_PART_MAIN);
        lv_obj_set_style_radius(menu_items[i], 8, LV_PART_MAIN);
        lv_obj_clear_flag(menu_items[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(menu_items[i], LV_OBJ_FLAG_CLICKABLE);

        lv_obj_t *item_label = lv_label_create(menu_items[i]);
        lv_label_set_text(item_label, menu_labels[i]);
        lv_obj_set_style_text_color(item_label, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
        lv_obj_set_style_text_font(item_label, &lv_font_montserrat_14, LV_PART_MAIN);
        lv_obj_center(item_label);
    }

    /* Hide menu initially */
    lv_obj_add_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
    menu_visible = false;
}

/* Create status bar with REC indicator and signal icons */
void create_status_bar(lv_obj_t *parent)
{
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x1a1a1a), LV_PART_MAIN);
    lv_obj_set_style_border_width(parent, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(parent, 5, LV_PART_MAIN);

    /* REC indicator */
    rec_indicator = lv_obj_create(parent);
    lv_obj_set_size(rec_indicator, 80, 28);
    lv_obj_align(rec_indicator, LV_ALIGN_LEFT_MID, 5, 0);
    lv_obj_set_style_bg_color(rec_indicator, lv_color_hex(0xFF0000), LV_PART_MAIN);
    lv_obj_set_style_radius(rec_indicator, 5, LV_PART_MAIN);

    lv_obj_t *rec_label = lv_label_create(rec_indicator);
    lv_label_set_text(rec_label, LV_SYMBOL_PAUSE " REC");
    lv_obj_set_style_text_color(rec_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(rec_label);

    /* Status indicators */
    lv_obj_t *status_label = lv_label_create(parent);
    lv_label_set_text(status_label, "1 2 3 4 5 6 7 8 9 0 1  " LV_SYMBOL_WIFI " " LV_SYMBOL_BATTERY_FULL " 4G");
    lv_obj_set_style_text_color(status_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(status_label, LV_ALIGN_RIGHT_MID, -5, 0);
}

/* Create main display with icon and time */
void create_main_display(lv_obj_t *parent)
{
    lv_obj_set_style_bg_color(parent, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(parent, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(parent, lv_color_hex(0x666666), LV_PART_MAIN);

    /* Center icon (using a symbol) */
    lv_obj_t *icon = lv_label_create(parent);
    lv_label_set_text(icon, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xFF6B35), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -20);

    /* Time display at bottom */
    time_label = lv_label_create(parent);
    lv_label_set_text(time_label, "00:00");
    lv_obj_set_style_text_font(time_label, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(time_label, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_align(time_label, LV_ALIGN_BOTTOM_LEFT, 10, -10);
}

/* Create bottom panel with two buttons */
void create_bottom_panel(lv_obj_t *parent)
{
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x2a2a2a), LV_PART_MAIN);
    lv_obj_set_style_border_width(parent, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(parent, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_set_style_pad_all(parent, 10, LV_PART_MAIN);

    lv_obj_t *title = lv_label_create(parent);
    lv_label_set_text(title, "Bottom Display");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    /* Emergency Call button */
    lv_obj_t *btn1 = lv_btn_create(parent);
    lv_obj_set_size(btn1, 120, 60);
    lv_obj_align(btn1, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    lv_obj_set_style_bg_color(btn1, lv_color_hex(0x2196F3), LV_PART_MAIN);
    lv_obj_set_style_radius(btn1, 10, LV_PART_MAIN);
    lv_obj_add_event_cb(btn1, emergency_btn_event, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label1 = lv_label_create(btn1);
    lv_label_set_text(label1, "Emergency\nCall");
    lv_obj_set_style_text_align(label1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(label1);

    /* BACK button (was MIC ON/OFF) */
    lv_obj_t *btn2 = lv_btn_create(parent);
    lv_obj_set_size(btn2, 120, 60);
    lv_obj_align(btn2, LV_ALIGN_BOTTOM_RIGHT, -10, -10);
    lv_obj_set_style_bg_color(btn2, lv_color_hex(0x757575), LV_PART_MAIN);
    lv_obj_set_style_radius(btn2, 10, LV_PART_MAIN);
    lv_obj_add_event_cb(btn2, mic_btn_event, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label2 = lv_label_create(btn2);
    lv_label_set_text(label2, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(label2, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(label2);
}

/* Create right panel with navigation and function buttons */
void create_right_panel(lv_obj_t *parent)
{
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x2a2a2a), LV_PART_MAIN);
    lv_obj_set_style_border_width(parent, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(parent, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_set_style_pad_all(parent, 10, LV_PART_MAIN);

    lv_obj_t *title = lv_label_create(parent);
    lv_label_set_text(title, "Right Display");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    /* Navigation buttons - top row */
    const char *nav_texts[] = {"UP", "Motion\nDetected"};
    for (int i = 0; i < 2; i++)
    {
        lv_obj_t *btn = lv_btn_create(parent);
        lv_obj_set_size(btn, 95, 50);
        lv_obj_align(btn, LV_ALIGN_TOP_LEFT, i * 105, 30);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x2196F3), LV_PART_MAIN);
        lv_obj_set_style_radius(btn, 10, LV_PART_MAIN);
        lv_obj_add_event_cb(btn, navigation_btn_event, LV_EVENT_CLICKED, NULL);

        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, nav_texts[i]);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_center(label);
    }

    /* Middle row */
    const char *mid_texts[] = {"MENU/OK", "Shock\nDetected"};
    for (int i = 0; i < 2; i++)
    {
        lv_obj_t *btn = lv_btn_create(parent);
        lv_obj_set_size(btn, 95, 50);
        lv_obj_align(btn, LV_ALIGN_TOP_LEFT, i * 105, 90);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x2196F3), LV_PART_MAIN);
        lv_obj_set_style_radius(btn, 10, LV_PART_MAIN);
        lv_obj_add_event_cb(btn, navigation_btn_event, LV_EVENT_CLICKED, NULL);

        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, mid_texts[i]);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_center(label);
    }

    /* Bottom row */
    const char *bottom_texts[] = {"DOWN", "R3"};
    for (int i = 0; i < 2; i++)
    {
        lv_obj_t *btn = lv_btn_create(parent);
        lv_obj_set_size(btn, 95, 50);
        lv_obj_align(btn, LV_ALIGN_TOP_LEFT, i * 105, 150);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x2196F3), LV_PART_MAIN);
        lv_obj_set_style_radius(btn, 10, LV_PART_MAIN);
        lv_obj_add_event_cb(btn, function_btn_event, LV_EVENT_CLICKED, NULL);

        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, bottom_texts[i]);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_center(label);
    }
}

/* Update time display every second */
void update_time(lv_timer_t *timer)
{
    (void)timer;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    static char time_str[16];
    snprintf(time_str, sizeof(time_str), "%02d:%02d", t->tm_hour, t->tm_min);
    lv_label_set_text(time_label, time_str);
}

/* Start the clock update timer */
void start_clock_timer(void)
{
    /* Update time immediately */
    update_time(NULL);

    /* Create timer to update every second */
    lv_timer_create(update_time, 1000, NULL);

    /* Check if notification should be shown */
    printf("Checking notification flags: has_system_update = %d, boot_is_first_time = %d\n",
           has_system_update, boot_is_first_time);
    if (has_system_update)
    {
        if (boot_is_first_time)
        {
            printf("First boot detected! Showing driving advice...\n");
            show_driving_advice();
        }
        else
        {
            printf("Subsequent boot detected! Showing system update notification...\n");
            show_update_notification();
        }
        has_system_update = false; /* Clear flag after showing once */
    }
    else
    {
        printf("No notification to display\n");
    }
}
