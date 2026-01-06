/**
 * @file bootup.cpp
 * Bootup manager implementation - First boot sequence
 */

#include "bootup.h"
#include "common.h"
#include "setup_guide.h"
#include "subsequent_boot.h"
#include "main_ui.h"
#include <stdio.h>
#include <string.h>

/******************************************************************************
 * BOOTUP MANAGER IMPLEMENTATION
 ******************************************************************************/

/* Check if this is the first boot */
bool is_first_boot(void)
{
    const char *config_file = "../boot_config.json";
    FILE *fp = fopen(config_file, "r");

    if (fp != NULL)
    {
        /* File exists - read and parse JSON */
        char buffer[256];
        size_t len = fread(buffer, 1, sizeof(buffer) - 1, fp);
        buffer[len] = '\0';
        fclose(fp);

        /* Simple JSON parsing - look for "first_boot_complete": true */
        if (strstr(buffer, "\"first_boot_complete\": true") != NULL)
        {
            return false; /* Not first boot */
        }
    }

    /* First boot - read fleet mode from server_info.json and create JSON config file */
    bool initial_fleet_mode = false;

    /* Read from server_info.json */
    FILE *server_fp = fopen("../server_info.json", "r");
    if (server_fp != NULL)
    {
        char buffer[256];
        size_t len = fread(buffer, 1, sizeof(buffer) - 1, server_fp);
        buffer[len] = '\0';
        fclose(server_fp);
        initial_fleet_mode = (strstr(buffer, "\"fleet_mode\": true") != NULL);
        printf("Read initial fleet mode from server: %s\n", initial_fleet_mode ? "FLEET" : "NON-FLEET");
    }

    /* Create boot_config.json with server's fleet mode */
    fp = fopen(config_file, "w");
    if (fp != NULL)
    {
        fprintf(fp, "{\n");
        fprintf(fp, "  \"first_boot_complete\": false,\n");
        fprintf(fp, "  \"boot_count\": 1,\n");
        fprintf(fp, "  \"last_boot_time\": \"2026-01-05T00:00:00Z\",\n");
        fprintf(fp, "  \"fleet_mode\": %s\n", initial_fleet_mode ? "true" : "false");
        fprintf(fp, "}\n");
        fclose(fp);
        printf("Created boot_config.json with fleet_mode: %s\n", initial_fleet_mode ? "true" : "false");
    }

    return true;
}

/* Start bootup sequence - used for reboots */
void start_bootup_sequence(void)
{
    if (is_first_boot())
    {
        current_bootup_state = BOOTUP_FIRST_TIME;
        first_boot_stage = FIRST_BOOT_NOTIFICATION;
        stage_delay_count = 0;
        create_booting_notification_screen();
        printf("First-time bootup sequence started - BIEN-06-01-01\n");

        lv_timer_create(first_boot_stage_timer, 100, NULL);
    }
    else
    {
        /* Load fleet mode from JSON before starting subsequent boot */
        extern void load_fleet_mode_from_json(void);
        load_fleet_mode_from_json();

        current_bootup_state = BOOTUP_NORMAL;
        subsequent_boot_stage = SUBSEQUENT_BOOT_NOTIFICATION;
        stage_delay_count = 0;
        create_subsequent_boot_notification_screen();
        printf("Subsequent launch sequence started - BIEN-08-02-01\n");

        lv_timer_create(subsequent_boot_stage_timer, 100, NULL);
    }
}

/* Initialize bootup manager */
void bootup_manager_init(void)
{
    start_bootup_sequence();
}

/* BIEN-06-01-01: Create booting notification screen (4 seconds) */
void create_booting_notification_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SYSTEM BOOTING UP");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -30);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label, "Please wait...\nInitializing system components");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);

    /* Spinner */
    lv_obj_t *spinner = lv_spinner_create(bootup_screen, 1000, 60);
    lv_obj_set_size(spinner, 50, 50);
    lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 90);
}

/* BIEN-06-01-02: Create safety confirmation screen (4 seconds) */
void create_safety_confirmation_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Warning icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SAFETY CONFIRMATION");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Safety message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "IMPORTANT SAFETY NOTICE\n\n"
                      "- Keep hands on steering wheel\n"
                      "- System is for assistance only");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* Button event handler for entering setup guide */
static void enter_setup_guide_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        printf("CONFIRM button clicked - entering setup (BIEN-04-01-01 Vehicle Type)\n");

        lv_obj_del(bootup_screen);

        extern void create_vehicle_type_screen(void);
        setup_stage = SETUP_VEHICLE_TYPE;
        create_vehicle_type_screen();
    }
}

/* BIEN-06-01-03: Create vehicle setup screen (entry point) */
void create_vehicle_setup_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "Do you want to enter the setup?");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);

    /* Setup items list */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "1. Vehicle Type Setting\n"
                      "2. Driver's L/R Camera Setting\n"
                      "3. Camera Installation Position\n"
                      "4. Level Adjust Setting\n"
                      "5. Detection Range Setting");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, -10);

    /* Confirm button */
    lv_obj_t *begin_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(begin_btn, 160, 45);
    lv_obj_align(begin_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(begin_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(begin_btn, enter_setup_guide_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_label = lv_label_create(begin_btn);
    lv_label_set_text(btn_label, "CONFIRM");
    lv_obj_set_style_text_color(btn_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_center(btn_label);
}

/* First boot stage timer - advances through 3 stages with delays */
void first_boot_stage_timer(lv_timer_t *timer)
{
    stage_delay_count++;

    switch (first_boot_stage)
    {
    case FIRST_BOOT_NOTIFICATION:
        if (stage_delay_count >= 40)
        {
            printf("Stage BIEN-06-01-01 complete, moving to BIEN-06-01-02\n");
            lv_obj_del(bootup_screen);
            create_safety_confirmation_screen();
            first_boot_stage = FIRST_BOOT_SAFETY_CONFIRM;
            stage_delay_count = 0;
        }
        break;

    case FIRST_BOOT_SAFETY_CONFIRM:
        if (stage_delay_count >= 40)
        {
            printf("Stage BIEN-06-01-02 complete, moving to BIEN-06-01-03\n");
            lv_obj_del(bootup_screen);
            create_vehicle_setup_screen();
            first_boot_stage = FIRST_BOOT_VEHICLE_SETUP;
            stage_delay_count = 0;
            lv_timer_del(timer);
        }
        break;

    case FIRST_BOOT_VEHICLE_SETUP:
        break;

    case FIRST_BOOT_DONE:
        lv_timer_del(timer);
        break;
    }
}

/* LEGACY: Create normal bootup screen (deprecated) */
void create_normal_bootup_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_POWER);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    lv_obj_t *message = lv_label_create(bootup_screen);
    lv_label_set_text(message, "System Starting...");
    lv_obj_set_style_text_font(message, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(message, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, -30);

    progress_bar = lv_bar_create(bootup_screen);
    lv_obj_set_size(progress_bar, 300, 20);
    lv_obj_align(progress_bar, LV_ALIGN_CENTER, 0, 20);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x1e5f74), LV_PART_MAIN);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x16c79a), LV_PART_INDICATOR);
    lv_bar_set_value(progress_bar, 0, LV_ANIM_OFF);

    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label, "Loading...");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xaaaaaa), LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 60);
}

/* Transition from bootup to main screen */
void transition_to_main_screen(lv_timer_t *timer)
{
    (void)timer;
    printf("Bootup complete, transitioning to main screen\n");

    lv_obj_del(bootup_screen);
    create_main_screen();
    start_clock_timer();

    current_bootup_state = BOOTUP_COMPLETE;
}

/* Bootup progress timer callback */
void bootup_progress_timer(lv_timer_t *timer)
{
    bootup_progress += 5;

    lv_bar_set_value(progress_bar, bootup_progress, LV_ANIM_ON);

    if (current_bootup_state == BOOTUP_FIRST_TIME)
    {
        if (bootup_progress < 20)
            lv_label_set_text(bootup_label, "Initializing hardware...");
        else if (bootup_progress < 40)
            lv_label_set_text(bootup_label, "Loading configurations...");
        else if (bootup_progress < 60)
            lv_label_set_text(bootup_label, "Setting up user interface...");
        else if (bootup_progress < 80)
            lv_label_set_text(bootup_label, "Preparing system services...");
        else if (bootup_progress < 100)
            lv_label_set_text(bootup_label, "Finalizing setup...");
    }
    else
    {
        if (bootup_progress < 30)
            lv_label_set_text(bootup_label, "Checking system status...");
        else if (bootup_progress < 60)
            lv_label_set_text(bootup_label, "Loading user data...");
        else if (bootup_progress < 90)
            lv_label_set_text(bootup_label, "Starting services...");
    }

    if (bootup_progress >= 100)
    {
        lv_label_set_text(bootup_label, "Ready!");
        lv_timer_del(timer);
        lv_timer_create(transition_to_main_screen, 800, NULL);
    }
}
