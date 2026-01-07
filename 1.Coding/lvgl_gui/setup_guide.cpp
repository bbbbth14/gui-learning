/**
 * @file setup_guide.c
 * Setup guide implementation - BIEN-04-01-xx screens
 */

#include "lvgl/lvgl.h"
#include "setup_guide.h"
#include "common.h"
#include "main_ui.h"
#include "subsequent_boot.h"
#include "bootup.h"
#include <stdio.h>
#include <cstdlib>

/******************************************************************************
 * SETUP GUIDE IMPLEMENTATION (BIEN-04-01-xx)
 ******************************************************************************/

/* Fleet mode tracking (shared between setup and subsequent boot) */
bool is_fleet_mode = false; /* false = NON-FLEET, true = FLEET */

/* Flag to track if we just rebooted due to mode change */
static bool just_rebooted_from_mode_change = false;

/* Check if fleet mode changed - compare boot_config.json with server_info.json */
static bool check_fleet_mode_changed(void)
{
    const char *boot_config_file = "../boot_config.json";
    const char *server_info_file = "../server_info.json";

    bool boot_config_fleet_mode = false;
    bool server_fleet_mode = false;

    /* Read boot_config.json */
    FILE *fp = fopen(boot_config_file, "r");
    if (fp != NULL)
    {
        char buffer[256];
        size_t len = fread(buffer, 1, sizeof(buffer) - 1, fp);
        buffer[len] = '\0';
        fclose(fp);
        boot_config_fleet_mode = (strstr(buffer, "\"fleet_mode\": true") != NULL);
    }

    /* Read server_info.json */
    fp = fopen(server_info_file, "r");
    if (fp != NULL)
    {
        char buffer[256];
        size_t len = fread(buffer, 1, sizeof(buffer) - 1, fp);
        buffer[len] = '\0';
        fclose(fp);
        server_fleet_mode = (strstr(buffer, "\"fleet_mode\": true") != NULL);
    }

    /* Update is_fleet_mode from server */
    is_fleet_mode = server_fleet_mode;

    printf("Boot config: %s, Server: %s\n",
           boot_config_fleet_mode ? "FLEET" : "NON-FLEET",
           server_fleet_mode ? "FLEET" : "NON-FLEET");

    /* Return true if they differ */
    return (boot_config_fleet_mode != server_fleet_mode);
}

/* NF/F Switching button handlers */
static void switch_mode_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        /* Toggle mode */
        is_fleet_mode = !is_fleet_mode;
        printf("Mode switched to: %s\n", is_fleet_mode ? "FLEET" : "NON-FLEET");

        /* Update JSON config with new mode */
        extern void save_fleet_mode_to_json(void);
        save_fleet_mode_to_json();

        /* Trigger reboot */
        lv_obj_del(bootup_screen);
        setup_stage = SETUP_NF_F_SWITCHING;
        reboot_countdown = 5;
        create_reboot_countdown_screen();
        lv_timer_create(reboot_countdown_timer, 1000, NULL);
    }
}

static void select_fleet_mode_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        is_fleet_mode = true;
        printf("FLEET mode selected\n");

        /* Check if mode changed from JSON config */
        bool mode_changed = check_fleet_mode_changed();

        lv_obj_del(bootup_screen);
        setup_stage = SETUP_NF_F_SWITCHING;

        if (mode_changed)
        {
            /* Mode changed - update JSON and trigger reboot */
            printf("Fleet mode changed, updating JSON and rebooting...\n");
            extern void save_fleet_mode_to_json(void);
            save_fleet_mode_to_json();

            reboot_countdown = 5;
            create_reboot_countdown_screen();
            lv_timer_create(reboot_countdown_timer, 1000, NULL);
        }
        else
        {
            /* Mode unchanged - continue to contract info */
            printf("Fleet mode unchanged, continuing to contract info\n");
            create_first_boot_contract_info_screen();
        }
    }
}

static void select_non_fleet_mode_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        is_fleet_mode = false;
        printf("NON-FLEET mode selected\n");

        /* Check if mode changed from JSON config */
        bool mode_changed = check_fleet_mode_changed();

        lv_obj_del(bootup_screen);
        setup_stage = SETUP_NF_F_SWITCHING;

        if (mode_changed)
        {
            /* Mode changed - update JSON and trigger reboot */
            printf("Fleet mode changed, updating JSON and rebooting...\n");
            extern void save_fleet_mode_to_json(void);
            save_fleet_mode_to_json();

            reboot_countdown = 5;
            create_reboot_countdown_screen();
            lv_timer_create(reboot_countdown_timer, 1000, NULL);
        }
        else
        {
            /* Mode unchanged - continue to contract info */
            printf("Fleet mode unchanged, continuing to contract info\n");
            create_first_boot_contract_info_screen();
        }
    }
}

static void continue_without_switch_btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        printf("Continuing without mode switch\n");
        lv_obj_del(bootup_screen);

        /* Subsequent boot - continue to next boot stage */
        create_subsequent_contract_info_screen();
        subsequent_boot_stage = SUBSEQUENT_CONTRACT_INFO;
        stage_delay_count = 0;
    }
}

/* Forward declarations */
void create_fleet_mode_match_screen(void);
void create_fleet_mode_reboot_notification(void);
static void mode_change_reboot_timer(lv_timer_t *timer);
static void mode_change_reboot_countdown_timer(lv_timer_t *timer);

/* Mark first boot as complete */
static void mark_first_boot_complete(void)
{
    const char *config_file = "../boot_config.json";
    FILE *fp = fopen(config_file, "w");
    if (fp != NULL)
    {
        fprintf(fp, "{\n");
        fprintf(fp, "  \"first_boot_complete\": true,\n");
        fprintf(fp, "  \"boot_count\": 1,\n");
        fprintf(fp, "  \"last_boot_time\": \"2026-01-05T00:00:00Z\",\n");
        fprintf(fp, "  \"fleet_mode\": %s\n", is_fleet_mode ? "true" : "false");
        fprintf(fp, "}\n");
        fclose(fp);
        printf("First boot complete - boot_config updated: first_boot_complete = true\n");
    }
}

/* Event handlers for setup guide navigation */
static void next_setup_stage_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        lv_obj_del(bootup_screen);

        switch (setup_stage)
        {
        case SETUP_GUIDE_MAIN:
            setup_stage = SETUP_VEHICLE_TYPE;
            create_vehicle_type_screen();
            break;
        case SETUP_VEHICLE_TYPE:
            setup_stage = SETUP_CAMERA_LR;
            create_camera_lr_screen();
            break;
        case SETUP_CAMERA_LR:
            setup_stage = SETUP_CAMERA_POSITION;
            create_camera_position_screen();
            break;
        case SETUP_CAMERA_POSITION:
            setup_stage = SETUP_LEVEL_ADJUST;
            create_level_adjust_screen();
            break;
        case SETUP_LEVEL_ADJUST:
            setup_stage = SETUP_DETECTION_RANGE;
            create_detection_range_screen();
            break;
        case SETUP_DETECTION_RANGE:
            setup_stage = SETUP_CONFIRMATION;
            create_setup_confirmation_screen();
            break;
        case SETUP_CONFIRMATION:
        {
            printf("Setup confirmation complete - BIEN-04-01-06\n");
            setup_stage = SETUP_NF_F_SWITCHING;

            /* Automatically check fleet mode from JSON */
            printf("Checking fleet mode from server_info.json...\n");
            bool mode_changed = check_fleet_mode_changed();

            if (mode_changed)
            {
                /* Mode different from JSON - notify and reboot */
                printf("Fleet mode CHANGED - showing reboot notification\n");
                extern void save_fleet_mode_to_json(void);
                save_fleet_mode_to_json();

                create_fleet_mode_reboot_notification();
            }
            else
            {
                /* Mode matches JSON - display mode and continue */
                printf("Fleet mode UNCHANGED - displaying current mode\n");
                create_fleet_mode_match_screen();
            }
            break;
        }
        case SETUP_NF_F_SWITCHING:
            printf("NF/F mode selected - BIEN-04-01-07\n");
            printf("System will reboot in 5 seconds...\n");
            /* Show reboot countdown screen */
            reboot_countdown = 5;
            create_reboot_countdown_screen();
            /* Start countdown timer (1 second interval) */
            lv_timer_create(reboot_countdown_timer, 1000, NULL);
            break;
        default:
            break;
        }
    }
}

static void prev_setup_stage_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        lv_obj_del(bootup_screen);

        switch (setup_stage)
        {
        case SETUP_VEHICLE_TYPE:
            setup_stage = SETUP_GUIDE_MAIN;
            create_setup_guide_screen();
            break;
        case SETUP_CAMERA_LR:
            setup_stage = SETUP_VEHICLE_TYPE;
            create_vehicle_type_screen();
            break;
        case SETUP_CAMERA_POSITION:
            setup_stage = SETUP_CAMERA_LR;
            create_camera_lr_screen();
            break;
        case SETUP_LEVEL_ADJUST:
            setup_stage = SETUP_CAMERA_POSITION;
            create_camera_position_screen();
            break;
        case SETUP_DETECTION_RANGE:
            setup_stage = SETUP_LEVEL_ADJUST;
            create_level_adjust_screen();
            break;
        case SETUP_CONFIRMATION:
            setup_stage = SETUP_DETECTION_RANGE;
            create_detection_range_screen();
            break;
        case SETUP_NF_F_SWITCHING:
            setup_stage = SETUP_CONFIRMATION;
            create_setup_confirmation_screen();
            break;
        default:
            break;
        }
    }
}

/* BIEN-04-01-09: Return to Previous Setup Guide Screen (via MIC On/Off) */
static void return_to_prev_setup_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED)
    {
        printf("BIEN-04-01-09: Returning to previous setup screen via MIC On/Off\n");
        prev_setup_stage_event_cb(e);
    }
}

/* BIEN-04-01-08: Display Setup Guide */
void create_setup_guide_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SETUP GUIDE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info,
                      "1. Vehicle Type Setting\n"
                      "2. Driver's L/R Camera Setting\n"
                      "3. Camera Installation Position\n"
                      "4. Level Adjust Setting\n"
                      "5. Detection Range Setting");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_font(info, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -20);

    lv_obj_t *next_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(next_btn, 160, 45);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(next_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_label = lv_label_create(next_btn);
    lv_label_set_text(btn_label, "START");
    lv_obj_center(btn_label);
}

/* BIEN-04-01-01: Vehicle Type Setting */
void create_vehicle_type_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "1. VEHICLE TYPE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info, "Select your vehicle type:\n\n[ Sedan / SUV / Truck ]");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -20);

    vehicle_type = "Sedan (Default)";

    /* MIC ON/OFF button for BIEN-04-01-09 */
    lv_obj_t *mic_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(mic_btn, 100, 35);
    lv_obj_align(mic_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_set_style_bg_color(mic_btn, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_add_event_cb(mic_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *mic_label = lv_label_create(mic_btn);
    lv_label_set_text(mic_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(mic_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(mic_label);

    /* Navigation buttons */
    lv_obj_t *prev_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(prev_btn, 100, 45);
    lv_obj_align(prev_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(prev_btn, prev_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *prev_label = lv_label_create(prev_btn);
    lv_label_set_text(prev_label, "BACK");
    lv_obj_center(prev_label);

    lv_obj_t *next_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(next_btn, 100, 45);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(next_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "NEXT");
    lv_obj_center(next_label);
}

/* BIEN-04-01-02: Driver's L/R Camera Setting */
void create_camera_lr_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "2. CAMERA L/R");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info, "Driver position:\n\n[ Left / Right ]");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -20);

    camera_lr = "Left (Default)";

    /* MIC ON/OFF button for BIEN-04-01-09 */
    lv_obj_t *mic_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(mic_btn, 100, 35);
    lv_obj_align(mic_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_set_style_bg_color(mic_btn, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_add_event_cb(mic_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *mic_label = lv_label_create(mic_btn);
    lv_label_set_text(mic_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(mic_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(mic_label);

    /* Navigation buttons */
    lv_obj_t *prev_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(prev_btn, 100, 45);
    lv_obj_align(prev_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(prev_btn, prev_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *prev_label = lv_label_create(prev_btn);
    lv_label_set_text(prev_label, "BACK");
    lv_obj_center(prev_label);

    lv_obj_t *next_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(next_btn, 100, 45);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(next_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "NEXT");
    lv_obj_center(next_label);
}

/* BIEN-04-01-03: Camera Installation Position Setting */
void create_camera_position_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "3. CAMERA POSITION");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info, "Camera installation:\n\n[ Front / Rear / Side ]");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -20);

    camera_position = "Front (Default)";

    /* MIC ON/OFF button for BIEN-04-01-09 */
    lv_obj_t *mic_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(mic_btn, 100, 35);
    lv_obj_align(mic_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_set_style_bg_color(mic_btn, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_add_event_cb(mic_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *mic_label = lv_label_create(mic_btn);
    lv_label_set_text(mic_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(mic_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(mic_label);

    /* Navigation buttons */
    lv_obj_t *prev_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(prev_btn, 100, 45);
    lv_obj_align(prev_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(prev_btn, prev_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *prev_label = lv_label_create(prev_btn);
    lv_label_set_text(prev_label, "BACK");
    lv_obj_center(prev_label);

    lv_obj_t *next_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(next_btn, 100, 45);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(next_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "NEXT");
    lv_obj_center(next_label);
}

/* BIEN-04-01-04: Level Adjust Setting */
void create_level_adjust_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "4. LEVEL ADJUST");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info, "Adjust level:\n\n[ Low / Medium / High ]");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -20);

    level_adjust = "Medium (Default)";

    /* MIC ON/OFF button for BIEN-04-01-09 */
    lv_obj_t *mic_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(mic_btn, 100, 35);
    lv_obj_align(mic_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_set_style_bg_color(mic_btn, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_add_event_cb(mic_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *mic_label = lv_label_create(mic_btn);
    lv_label_set_text(mic_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(mic_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(mic_label);

    /* Navigation buttons */
    lv_obj_t *prev_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(prev_btn, 100, 45);
    lv_obj_align(prev_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(prev_btn, prev_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *prev_label = lv_label_create(prev_btn);
    lv_label_set_text(prev_label, "BACK");
    lv_obj_center(prev_label);

    lv_obj_t *next_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(next_btn, 100, 45);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(next_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "NEXT");
    lv_obj_center(next_label);
}

/* BIEN-04-01-05: Detection Range Setting */
void create_detection_range_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "5. DETECTION RANGE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info, "Detection range:\n\n[ Short / Medium / Long ]");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -20);

    detection_range = "Medium (Default)";

    /* MIC ON/OFF button for BIEN-04-01-09 */
    lv_obj_t *mic_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(mic_btn, 100, 35);
    lv_obj_align(mic_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_set_style_bg_color(mic_btn, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_add_event_cb(mic_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *mic_label = lv_label_create(mic_btn);
    lv_label_set_text(mic_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(mic_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(mic_label);

    /* Navigation buttons */
    lv_obj_t *prev_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(prev_btn, 100, 45);
    lv_obj_align(prev_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(prev_btn, prev_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *prev_label = lv_label_create(prev_btn);
    lv_label_set_text(prev_label, "BACK");
    lv_obj_center(prev_label);

    lv_obj_t *next_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(next_btn, 100, 45);
    lv_obj_align(next_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(next_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "NEXT");
    lv_obj_center(next_label);
}
/* Fleet mode match screen - display current mode */
void create_fleet_mode_match_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(bootup_screen, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_OK);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "OPERATING MODE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Current mode display */
    bootup_label = lv_label_create(bootup_screen);
    static char mode_text[64];
    snprintf(mode_text, sizeof(mode_text),
             "Current Mode:\n\n%s MODE",
             is_fleet_mode ? "FLEET" : "NON-FLEET");
    lv_label_set_text(bootup_label, mode_text);
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 20);

    /* Popup fade-in animation */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, bootup_screen);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_time(&a, 300);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);

    /* Auto-advance after 3 seconds */
    lv_timer_t *timer = lv_timer_create([](lv_timer_t *t)
                                        {
        lv_obj_del(bootup_screen);
        
        /* After mode displayed, proceed to contract info */
        printf("Mode display complete, proceeding to contract info\n");
        just_rebooted_from_mode_change = false;  /* Reset flag */
        
        /* Call appropriate contract screen based on boot state */
        if (current_bootup_state == BOOTUP_FIRST_TIME)
        {
            create_first_boot_contract_info_screen();
        }
        else
        {
            extern void create_subsequent_contract_info_screen(void);
            create_subsequent_contract_info_screen();
            
            /* Start/continue the subsequent boot timer if needed */
            extern void subsequent_boot_stage_timer(lv_timer_t *timer);
            subsequent_boot_stage = SUBSEQUENT_CONTRACT_INFO;
            stage_delay_count = 0;
        }
        
        lv_timer_del(t); }, 3000, NULL);
    lv_timer_set_repeat_count(timer, 1);
}

/* Fleet mode changed - reboot notification */
void create_fleet_mode_reboot_notification(void)
{
    printf("Creating fleet mode reboot notification screen...\n");

    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "MODE CHANGED");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    static char reboot_text[128];
    snprintf(reboot_text, sizeof(reboot_text),
             "Operating mode updated to:\n\n%s MODE\n\nSystem will reboot...",
             is_fleet_mode ? "FLEET" : "NON-FLEET");
    lv_label_set_text(bootup_label, reboot_text);
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);

    printf("Mode changed notification displayed: %s MODE\n", is_fleet_mode ? "FLEET" : "NON-FLEET");

    /* Start mode change reboot countdown after 2 seconds */
    lv_timer_t *timer = lv_timer_create([](lv_timer_t *t)
                                        {
        printf("Starting mode change reboot countdown...\n");
        lv_obj_del(bootup_screen);
        reboot_countdown = 5;
        create_reboot_countdown_screen();
        lv_timer_create(mode_change_reboot_countdown_timer, 1000, NULL);
        lv_timer_del(t); }, 2000, NULL);
    lv_timer_set_repeat_count(timer, 1);
}
/* BIEN-04-01-06: Display Setup Confirmation of Completion */
void create_setup_confirmation_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, LV_SYMBOL_OK " SETUP COMPLETE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    static char config_summary[256];
    snprintf(config_summary, sizeof(config_summary),
             "Configuration Summary:\n\n"
             "Vehicle Type: %s\n"
             "Camera L/R: %s\n"
             "Camera Position: %s\n"
             "Level Adjust: %s\n"
             "Detection Range: %s",
             vehicle_type, camera_lr, camera_position,
             level_adjust, detection_range);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info, config_summary);
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_font(info, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -10);

    /* Confirm button */
    lv_obj_t *confirm_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(confirm_btn, 160, 50);
    lv_obj_align(confirm_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(confirm_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_add_event_cb(confirm_btn, next_setup_stage_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_label = lv_label_create(confirm_btn);
    lv_label_set_text(btn_label, "CONTINUE");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(btn_label);
}

/* Contract Information Check Screen (same as subsequent boot) */
void create_first_boot_contract_info_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, is_contract_expired ? lv_color_hex(0x4a0000) : lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, is_contract_expired ? LV_SYMBOL_WARNING : LV_SYMBOL_FILE);
    lv_obj_set_style_text_color(icon, is_contract_expired ? lv_color_hex(0xFF5722) : lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "CONTRACT INFORMATION");
    lv_obj_set_style_text_color(title, is_contract_expired ? lv_color_hex(0xFF5722) : lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message - Different based on contract status */
    lv_obj_t *message = lv_label_create(bootup_screen);
    if (is_contract_expired)
    {
        lv_label_set_text(message,
                          "CONTRACT EXPIRED\n\n"
                          "Your contract has expired.\n"
                          "Please contact support.\n\n"
                          "System cannot proceed.");
        lv_obj_set_style_text_color(message, lv_color_hex(0xFF5722), LV_PART_MAIN);
    }
    else
    {
        lv_label_set_text(message,
                          "Pre-contract notice\n\n"
                          "Contract: ACTIVE\n"
                          "Valid until: 2027-12-31\n"
                          "Retrieved from server");
        lv_obj_set_style_text_color(message, lv_color_hex(0xffffff), LV_PART_MAIN);
    }
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(message, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 30);

    /* If contract is valid, auto-advance after 4 seconds */
    if (!is_contract_expired)
    {
        lv_timer_t *timer = lv_timer_create([](lv_timer_t *t)
                                            {
            lv_obj_del(bootup_screen);
            
            /* Mark first boot as complete */
            mark_first_boot_complete();
            
            /* Contract valid - go directly to home screen */
            printf("Contract valid, going directly to home screen\n");
            just_rebooted_from_mode_change = false;
            
            /* Set flags for notification */
            boot_is_first_time = true;
            has_system_update = true;
            
            create_main_screen();
            start_clock_timer();
            current_bootup_state = BOOTUP_COMPLETE;
            
            lv_timer_del(t); }, 4000, NULL);
        lv_timer_set_repeat_count(timer, 1);
    }
    else
    {
        /* Contract expired - shut down after 5 seconds */
        lv_timer_t *timer = lv_timer_create([](lv_timer_t *t)
                                            {
            printf("Contract expired - shutting down system\n");
            exit(0);  /* Turn off system */
            lv_timer_del(t); }, 5000, NULL);
        lv_timer_set_repeat_count(timer, 1);
    }
}

/* BIEN-04-01-07: Display NF/F Switching (First Boot - Simple Selection) */
void create_first_boot_nf_f_switching_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "FLEET / NON-FLEET MODE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *info = lv_label_create(bootup_screen);
    lv_label_set_text(info,
                      "Select Operating Mode:\n\n"
                      "System will reboot after selection");
    lv_obj_set_style_text_color(info, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(info, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, -40);

    /* NON-FLEET button */
    lv_obj_t *nf_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(nf_btn, 160, 50);
    lv_obj_align(nf_btn, LV_ALIGN_CENTER, -90, 50);
    lv_obj_set_style_bg_color(nf_btn, lv_color_hex(0x2196F3), LV_PART_MAIN);
    lv_obj_add_event_cb(nf_btn, select_non_fleet_mode_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *nf_label = lv_label_create(nf_btn);
    lv_label_set_text(nf_label, "NON-FLEET");
    lv_obj_set_style_text_font(nf_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(nf_label);

    /* FLEET button */
    lv_obj_t *f_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(f_btn, 160, 50);
    lv_obj_align(f_btn, LV_ALIGN_CENTER, 90, 50);
    lv_obj_set_style_bg_color(f_btn, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_add_event_cb(f_btn, select_fleet_mode_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *f_label = lv_label_create(f_btn);
    lv_label_set_text(f_label, "FLEET");
    lv_obj_set_style_text_font(f_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(f_label);

    /* Back button for BIEN-04-01-09 */
    lv_obj_t *back_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(back_btn, 100, 35);
    lv_obj_align(back_btn, LV_ALIGN_TOP_LEFT, 10, 10);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(back_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(back_label);
}

/* BIEN-04-01-07: Display NF/F Switching (Subsequent Boot - Interactive Confirmation) */
void create_nf_f_switching_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "FLEET / NON-FLEET MODE");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    /* Display current mode */
    lv_obj_t *current_mode_label = lv_label_create(bootup_screen);
    lv_label_set_text(current_mode_label, "Current Mode:");
    lv_obj_set_style_text_color(current_mode_label, lv_color_hex(0xcccccc), LV_PART_MAIN);
    lv_obj_set_style_text_font(current_mode_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(current_mode_label, LV_ALIGN_CENTER, 0, -60);

    lv_obj_t *mode_display = lv_label_create(bootup_screen);
    lv_label_set_text(mode_display, is_fleet_mode ? "FLEET MODE" : "NON-FLEET MODE");
    lv_obj_set_style_text_color(mode_display, is_fleet_mode ? lv_color_hex(0x4CAF50) : lv_color_hex(0x2196F3), LV_PART_MAIN);
    lv_obj_set_style_text_font(mode_display, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(mode_display, LV_ALIGN_CENTER, 0, -30);

    /* Question */
    lv_obj_t *question = lv_label_create(bootup_screen);
    static char question_text[64];
    snprintf(question_text, sizeof(question_text),
             "Switch to %s MODE?",
             is_fleet_mode ? "NON-FLEET" : "FLEET");
    lv_label_set_text(question, question_text);
    lv_obj_set_style_text_color(question, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_font(question, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_align(question, LV_ALIGN_CENTER, 0, 20);

    lv_obj_t *note = lv_label_create(bootup_screen);
    lv_label_set_text(note, "(System will reboot if switched)");
    lv_obj_set_style_text_color(note, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_set_style_text_font(note, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(note, LV_ALIGN_CENTER, 0, 45);

    /* Switch button */
    lv_obj_t *switch_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(switch_btn, 160, 50);
    lv_obj_align(switch_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_style_bg_color(switch_btn, lv_color_hex(0xFF5722), LV_PART_MAIN);
    lv_obj_add_event_cb(switch_btn, switch_mode_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *switch_label = lv_label_create(switch_btn);
    lv_label_set_text(switch_label, "SWITCH & REBOOT");
    lv_obj_set_style_text_font(switch_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_center(switch_label);

    /* Continue button */
    lv_obj_t *continue_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(continue_btn, 160, 50);
    lv_obj_align(continue_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(continue_btn, lv_color_hex(0x4CAF50), LV_PART_MAIN);
    lv_obj_add_event_cb(continue_btn, continue_without_switch_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *continue_label = lv_label_create(continue_btn);
    lv_label_set_text(continue_label, "NO, CONTINUE");
    lv_obj_set_style_text_font(continue_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_center(continue_label);

    /* Back button for BIEN-04-01-09 */
    lv_obj_t *back_btn = lv_btn_create(bootup_screen);
    lv_obj_set_size(back_btn, 100, 35);
    lv_obj_align(back_btn, LV_ALIGN_TOP_LEFT, 10, 10);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x666666), LV_PART_MAIN);
    lv_obj_add_event_cb(back_btn, return_to_prev_setup_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_center(back_label);
}

/* Create reboot countdown screen */
void create_reboot_countdown_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_REFRESH);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SYSTEM REBOOTING");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Countdown label */
    bootup_label = lv_label_create(bootup_screen);
    static char countdown_text[64];
    snprintf(countdown_text, sizeof(countdown_text), "Reboot in %d seconds...", reboot_countdown);
    lv_label_set_text(bootup_label, countdown_text);
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 10);

    /* Progress bar */
    progress_bar = lv_bar_create(bootup_screen);
    lv_obj_set_size(progress_bar, 300, 20);
    lv_obj_align(progress_bar, LV_ALIGN_CENTER, 0, 60);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x444466), LV_PART_MAIN);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0xffaa00), LV_PART_INDICATOR);
    lv_bar_set_value(progress_bar, 100, LV_ANIM_OFF);

    /* Spinner */
    lv_obj_t *spinner = lv_spinner_create(bootup_screen, 1000, 60);
    lv_obj_set_size(spinner, 50, 50);
    lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 110);
}

/* Reboot countdown timer - updates every second */
void reboot_countdown_timer(lv_timer_t *timer)
{
    reboot_countdown--;

    /* Update countdown text */
    static char countdown_text[64];
    snprintf(countdown_text, sizeof(countdown_text), "Reboot in %d seconds...", reboot_countdown);
    lv_label_set_text(bootup_label, countdown_text);

    /* Update progress bar */
    int progress = ((5 - reboot_countdown) * 100) / 5;
    lv_bar_set_value(progress_bar, progress, LV_ANIM_ON);

    printf("Reboot countdown: %d seconds remaining\n", reboot_countdown);

    /* When countdown reaches 0, complete the reboot */
    if (reboot_countdown <= 0)
    {
        lv_timer_del(timer);
        lv_label_set_text(bootup_label, "Rebooting now...");

        /* Transition to main screen after short delay */
        lv_timer_t *reboot_timer = lv_timer_create(nf_f_reboot_timer, 500, NULL);
        lv_timer_set_repeat_count(reboot_timer, 1); /* One-shot timer */
    }
}

/* Timer for NF/F mode reboot simulation */
void nf_f_reboot_timer(lv_timer_t *timer)
{
    printf("Final reboot complete, transitioning to home screen...\n");

    lv_obj_del(bootup_screen);

    /* Set flags for notification */
    boot_is_first_time = true;
    has_system_update = true;

    /* Go to home screen - first boot is now complete */
    create_main_screen();
    start_clock_timer();
    current_bootup_state = BOOTUP_COMPLETE;
    printf("First-time bootup complete - home screen displayed\n");
}

/* Countdown timer for mode change reboot */
void mode_change_reboot_countdown_timer(lv_timer_t *timer)
{
    reboot_countdown--;

    /* Update countdown text */
    static char countdown_text[64];
    snprintf(countdown_text, sizeof(countdown_text), "Reboot in %d seconds...", reboot_countdown);
    lv_label_set_text(bootup_label, countdown_text);

    /* Update progress bar */
    int progress = ((5 - reboot_countdown) * 100) / 5;
    lv_bar_set_value(progress_bar, progress, LV_ANIM_ON);

    printf("Mode change reboot countdown: %d seconds remaining\n", reboot_countdown);

    /* When countdown reaches 0, restart from beginning */
    if (reboot_countdown <= 0)
    {
        lv_timer_del(timer);
        lv_label_set_text(bootup_label, "Rebooting now...");

        /* Restart boot sequence from beginning after short delay */
        lv_timer_t *reboot_timer = lv_timer_create(mode_change_reboot_timer, 500, NULL);
        lv_timer_set_repeat_count(reboot_timer, 1);
    }
}

/* Timer for mode change reboot - restart from beginning */
void mode_change_reboot_timer(lv_timer_t *timer)
{
    printf("Mode change reboot complete, restarting from first boot...\n");

    /* Set flag to indicate we just rebooted from mode change */
    just_rebooted_from_mode_change = true;

    lv_obj_del(bootup_screen);

    /* Restart the entire boot sequence from the beginning */
    start_bootup_sequence();
}
