/**
 * @file main_ui.c
 * Main user interface implementation
 */

#include "lvgl/lvgl.h"
#include "main_ui.h"
#include "common.h"
#include "display.h"
#include <stdio.h>
#include <time.h>

#ifdef __cplusplus
extern "C"
{
#endif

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

    /* Main display status icons */
    static lv_obj_t *mic_icon_label = NULL;
    static lv_obj_t *emergency_icon_label = NULL;
    static bool mic_enabled = true;

    static void update_mic_icon(void)
    {
        if (!mic_icon_label)
        {
            return;
        }

        lv_label_set_text(mic_icon_label, mic_enabled ? LV_SYMBOL_AUDIO : LV_SYMBOL_MUTE);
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

    /* Public menu control functions - called from button handlers */
    void menu_navigate_up(void)
    {
        printf("[DEBUG] menu_navigate_up() CALLED!\n");
        if (!menu_panel)
        {
            printf("[UP] Menu not yet initialized\n");
            return;
        }

        /* Save current display and switch to main display for menu operations */
        extern lv_disp_t *get_main_display(void);
        lv_disp_t *prev_disp = lv_disp_get_default();
        lv_disp_set_default(get_main_display());

        if (menu_visible)
        {
            current_menu_index = (current_menu_index - 1 + 5) % 5;
            highlight_menu_item(current_menu_index);
            printf("[UP] Menu navigate: %s\n", menu_labels[current_menu_index]);
        }
        else
        {
            /* Open menu on first UP press */
            lv_obj_clear_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
            menu_visible = true;
            current_menu_index = 0;
            highlight_menu_item(current_menu_index);
            printf("[UP] Menu OPENED -> %s\n", menu_labels[current_menu_index]);
        }

        /* Restore previous display */
        lv_disp_set_default(prev_disp);
    }

    void menu_navigate_down(void)
    {
        printf("[DEBUG] menu_navigate_down() CALLED!\n");
        if (!menu_panel)
        {
            printf("[DOWN] Menu not yet initialized\n");
            return;
        }

        /* Save current display and switch to main display for menu operations */
        extern lv_disp_t *get_main_display(void);
        lv_disp_t *prev_disp = lv_disp_get_default();
        lv_disp_set_default(get_main_display());

        if (menu_visible)
        {
            current_menu_index = (current_menu_index + 1) % 5;
            highlight_menu_item(current_menu_index);
            printf("[DOWN] Menu navigate: %s\n", menu_labels[current_menu_index]);
        }
        else
        {
            printf("[DOWN] Menu is closed\n");
        }

        /* Restore previous display */
        lv_disp_set_default(prev_disp);
    }

    void menu_select_item(void)
    {
        printf("[DEBUG] menu_select_item() CALLED!\n");
        if (!menu_panel)
        {
            printf("[MENU/CK] Menu not yet initialized\n");
            return;
        }

        /* Save current display and switch to main display for menu operations */
        extern lv_disp_t *get_main_display(void);
        lv_disp_t *prev_disp = lv_disp_get_default();
        lv_disp_set_default(get_main_display());

        if (menu_visible)
        {
            printf("[MENU/CK] Item SELECTED: %s\n", menu_labels[current_menu_index]);
            if (current_menu_index == 4) /* Exit Menu */
            {
                lv_obj_add_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
                menu_visible = false;
                printf("[MENU/CK] Menu CLOSED\n");
            }
        }
        else
        {
            /* Open menu on first MENU/OK press */
            lv_obj_clear_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
            menu_visible = true;
            current_menu_index = 0;
            highlight_menu_item(current_menu_index);
            printf("[MENU/CK] Menu OPENED -> %s\n", menu_labels[current_menu_index]);
        }

        /* Restore previous display */
        lv_disp_set_default(prev_disp);
    }

    void menu_emergency_call(void)
    {
        printf("[EMERGENCY CALL] Button pressed - Initiating emergency call\n");
    }

    void menu_mic_toggle(void)
    {
        if (!menu_panel)
        {
            printf("[MIC ON/OFF] Menu not yet initialized\n");
            return;
        }

        /* Save current display and switch to main display for menu operations */
        extern lv_disp_t *get_main_display(void);
        lv_disp_t *prev_disp = lv_disp_get_default();
        lv_disp_set_default(get_main_display());

        if (menu_visible)
        {
            /* Close menu */
            lv_obj_add_flag(menu_panel, LV_OBJ_FLAG_HIDDEN);
            menu_visible = false;
            printf("[MIC ON/OFF] Menu CLOSED\n");
        }
        else
        {
            mic_enabled = !mic_enabled;
            update_mic_icon();
            printf("[MIC ON/OFF] Microphone %s\n", mic_enabled ? "ON" : "OFF");
        }

        /* Restore previous display */
        lv_disp_set_default(prev_disp);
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
        lv_obj_t *scr = lv_disp_get_scr_act(get_main_display());
        update_notification = lv_obj_create(scr);
        lv_obj_set_size(update_notification, 350, 220);
        lv_obj_center(update_notification);
        lv_obj_set_style_bg_color(update_notification, lv_color_hex(0x000000), LV_PART_MAIN);
        lv_obj_set_style_border_width(update_notification, 2, LV_PART_MAIN);
        lv_obj_set_style_border_color(update_notification, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_set_style_radius(update_notification, 15, LV_PART_MAIN);
        lv_obj_clear_flag(update_notification, LV_OBJ_FLAG_SCROLLABLE);

        /* Add popup animation */
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, update_notification);
        lv_anim_set_values(&a, 0, 256);
        lv_anim_set_time(&a, 300);
        lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);

        /* Icon */
        lv_obj_t *icon = lv_label_create(update_notification);
        lv_label_set_text(icon, LV_SYMBOL_REFRESH);
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
        lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 15);

        /* Title */
        lv_obj_t *title = lv_label_create(update_notification);
        lv_label_set_text(title, "SYSTEM UPDATE");
        lv_obj_set_style_text_font(title, &lv_font_montserrat_16, LV_PART_MAIN);
        lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 50);

        /* Message */
        lv_obj_t *message = lv_label_create(update_notification);
        lv_label_set_text(message,
                          "System has been updated!\n\n"
                          "Version: 2.5.1\n"
                          "Release: 2026-01-03");
        lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_style_text_color(message, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(message, LV_ALIGN_CENTER, 0, 10);

        /* Countdown label */
        lv_obj_t *countdown = lv_label_create(update_notification);
        lv_label_set_text(countdown, "Closing in 5 seconds...");
        lv_obj_set_style_text_color(countdown, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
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
        lv_obj_t *scr = lv_disp_get_scr_act(get_main_display());
        update_notification = lv_obj_create(scr);
        lv_obj_set_size(update_notification, 350, 220);
        lv_obj_center(update_notification);
        lv_obj_set_style_bg_color(update_notification, lv_color_hex(0x000000), LV_PART_MAIN);
        lv_obj_set_style_border_width(update_notification, 2, LV_PART_MAIN);
        lv_obj_set_style_border_color(update_notification, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_set_style_radius(update_notification, 15, LV_PART_MAIN);
        lv_obj_clear_flag(update_notification, LV_OBJ_FLAG_SCROLLABLE);

        /* Add popup animation */
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, update_notification);
        lv_anim_set_values(&a, 0, 256);
        lv_anim_set_time(&a, 300);
        lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);

        /* Icon */
        lv_obj_t *icon = lv_label_create(update_notification);
        lv_label_set_text(icon, LV_SYMBOL_WARNING);
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
        lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 15);

        /* Title */
        lv_obj_t *title = lv_label_create(update_notification);
        lv_label_set_text(title, "DRIVING ADVICE");
        lv_obj_set_style_text_font(title, &lv_font_montserrat_16, LV_PART_MAIN);
        lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 50);

        /* Message */
        lv_obj_t *message = lv_label_create(update_notification);
        lv_label_set_text(message,
                          "Drive safely!\n\n"
                          "Keep eyes on road\n"
                          "Maintain safe speed");
        lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_style_text_color(message, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(message, LV_ALIGN_CENTER, 0, 10);

        /* Countdown label */
        lv_obj_t *countdown = lv_label_create(update_notification);
        lv_label_set_text(countdown, "Closing in 5 seconds...");
        lv_obj_set_style_text_color(countdown, lv_color_hex(0xCCCCCC), LV_PART_MAIN);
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
        /* Get screen specifically from main display */
        lv_disp_t *main_disp = get_main_display();
        lv_obj_t *scr = lv_disp_get_scr_act(main_disp);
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

        /* Main display area - only show menu content, not duplicate button panels */
        lv_obj_t *main_display = lv_obj_create(main_cont);
        lv_obj_set_size(main_display, LV_HOR_RES, LV_VER_RES - 40);
        lv_obj_align(main_display, LV_ALIGN_TOP_MID, 0, 40);
        create_main_display(main_display);

        /* NOTE: Right and Bottom panels are handled by separate external displays
         * via create_right_display_ui() and create_bottom_display_ui() in display.cpp
         * Do not create duplicate panels here */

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

        /* Emergency + MIC icons on main display (bottom-right) */
        emergency_icon_label = lv_label_create(parent);
        lv_label_set_text(emergency_icon_label, LV_SYMBOL_CALL);
        lv_obj_set_style_text_font(emergency_icon_label, &lv_font_montserrat_24, LV_PART_MAIN);
        lv_obj_set_style_text_color(emergency_icon_label, lv_color_hex(0xFF3333), LV_PART_MAIN);
        lv_obj_align(emergency_icon_label, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

        mic_icon_label = lv_label_create(parent);
        lv_obj_set_style_text_font(mic_icon_label, &lv_font_montserrat_24, LV_PART_MAIN);
        lv_obj_set_style_text_color(mic_icon_label, lv_color_hex(0x000000), LV_PART_MAIN);
        update_mic_icon();
        lv_obj_align(mic_icon_label, LV_ALIGN_BOTTOM_RIGHT, -50, -10);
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

    /* Getter functions for button handlers */
    bool is_menu_visible(void)
    {
        return menu_visible;
    }

    lv_obj_t *get_menu_panel(void)
    {
        return menu_panel;
    }

#ifdef __cplusplus
} /* extern "C" */
#endif
