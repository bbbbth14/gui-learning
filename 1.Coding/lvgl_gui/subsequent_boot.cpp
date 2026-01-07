/**
 * @file subsequent_boot.c
 * Subsequent boot sequence implementation - BIEN-08-02-xx screens
 */

#include "lvgl/lvgl.h"
#include "subsequent_boot.h"
#include "common.h"
#include "main_ui.h"
#include "setup_guide.h"
#include <stdio.h>
#include <string.h>
#include <cstdlib>

/******************************************************************************
 * SUBSEQUENT LAUNCH IMPLEMENTATION (BIEN-08-02-xx)
 ******************************************************************************/

/* Fleet mode tracking (shared with setup_guide) */
extern bool is_fleet_mode;

/* Check if fleet mode changed between boot_config and server_info */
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

    printf("Subsequent boot - Boot config: %s, Server: %s\n",
           boot_config_fleet_mode ? "FLEET" : "NON-FLEET",
           server_fleet_mode ? "FLEET" : "NON-FLEET");

    /* Return true if they differ */
    return (boot_config_fleet_mode != server_fleet_mode);
}

/* Timer for mode change reboot in subsequent boot - restart from subsequent boot beginning */
static void subsequent_mode_change_reboot_timer(lv_timer_t *timer)
{
    printf("Subsequent boot mode change reboot complete, restarting subsequent boot sequence...\n");

    lv_obj_del(bootup_screen);
    lv_timer_del(timer);

    /* Restart subsequent boot sequence from beginning */
    current_bootup_state = BOOTUP_NORMAL;
    subsequent_boot_stage = SUBSEQUENT_BOOT_NOTIFICATION;
    stage_delay_count = 0;
    create_subsequent_boot_notification_screen();
    printf("Subsequent boot sequence restarted - BIEN-08-02-01\n");

    lv_timer_create(subsequent_boot_stage_timer, 100, NULL);
}

/* Mode change reboot countdown timer for subsequent boot */
static void subsequent_mode_change_reboot_countdown_timer(lv_timer_t *timer)
{
    extern int reboot_countdown;
    extern lv_obj_t *bootup_label;

    reboot_countdown--;

    static char countdown_text[64];
    snprintf(countdown_text, sizeof(countdown_text),
             "Operating mode updated to:\n\n%s MODE\n\nSystem will reboot...\n\nRebooting in %d seconds",
             is_fleet_mode ? "FLEET" : "NON-FLEET",
             reboot_countdown);
    lv_label_set_text(bootup_label, countdown_text);

    if (reboot_countdown <= 0)
    {
        lv_timer_del(timer);
        /* Start actual reboot after short delay */
        lv_timer_t *reboot_timer = lv_timer_create(subsequent_mode_change_reboot_timer, 500, NULL);
        lv_timer_set_repeat_count(reboot_timer, 1);
    }
}

/* Read fleet mode from JSON config */
void load_fleet_mode_from_json(void)
{
    const char *config_file = "../boot_config.json";
    FILE *fp = fopen(config_file, "r");

    if (fp != NULL)
    {
        char buffer[256];
        size_t len = fread(buffer, 1, sizeof(buffer) - 1, fp);
        buffer[len] = '\0';
        fclose(fp);

        /* Simple JSON parsing - look for "fleet_mode": true or false */
        is_fleet_mode = (strstr(buffer, "\"fleet_mode\": true") != NULL);
        printf("Loaded fleet mode from JSON: %s\n", is_fleet_mode ? "FLEET" : "NON-FLEET");
    }
    else
    {
        printf("Warning: Could not read boot_config.json, defaulting to NON-FLEET\n");
        is_fleet_mode = false;
    }
}

/* Update fleet mode in JSON config */
void save_fleet_mode_to_json(void)
{
    const char *config_file = "../boot_config.json";

    /* Update boot_config.json to match server value (is_fleet_mode) */
    /* Keep first_boot_complete as false when mode changed */
    FILE *fp = fopen(config_file, "w");
    if (fp != NULL)
    {
        fprintf(fp, "{\n");
        fprintf(fp, "  \"first_boot_complete\": false,\n");
        fprintf(fp, "  \"boot_count\": 1,\n");
        fprintf(fp, "  \"last_boot_time\": \"2026-01-05T00:00:00Z\",\n");
        fprintf(fp, "  \"fleet_mode\": %s\n", is_fleet_mode ? "true" : "false");
        fprintf(fp, "}\n");
        fclose(fp);
        printf("Updated boot_config.json to match server: fleet_mode = %s, first_boot_complete = false\n",
               is_fleet_mode ? "true" : "false");
    }
    else
    {
        printf("Error: Could not write to boot_config.json\n");
    }
}

/* Contract status (simulated - in real system would check server) */
bool is_contract_expired = false; /* Set to true to simulate expired contract */

/* BIEN-08-02-01: Display Booting-up Notifications */
void create_subsequent_boot_notification_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(bootup_screen, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_POWER);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SYSTEM BOOTING UP");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -30);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label, "Initializing system...\nPlease wait");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);

    /* Spinner */
    lv_obj_t *spinner = lv_spinner_create(bootup_screen, 1000, 60);
    lv_obj_set_size(spinner, 50, 50);
    lv_obj_set_style_text_color(spinner, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 90);

    /* Popup fade-in animation */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, bootup_screen);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_time(&a, 300);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

/* BIEN-08-02-02: Display Safety Confirmation */
void create_subsequent_safety_confirmation_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(bootup_screen, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Warning icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SAFETY CONFIRMATION");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Safety message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "SAFETY REMINDER\n\n"
                      "- Always stay alert\n"
                      "- System assists only");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);

    /* Popup fade-in animation */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, bootup_screen);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_time(&a, 300);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

/* BIEN-08-02-03: Check fleet mode and display status */
void create_subsequent_nf_f_switching_screen(void)
{
    /* Check if fleet mode changed from server */
    bool mode_changed = check_fleet_mode_changed();

    if (mode_changed)
    {
        /* Mode different from server - update and notify reboot */
        printf("Subsequent boot: Fleet mode CHANGED - showing reboot notification\n");
        save_fleet_mode_to_json();

        /* Show mode changed notification and reboot (using subsequent boot timer) */
        extern int reboot_countdown;
        reboot_countdown = 5;

        /* Create reboot notification screen */
        bootup_screen = lv_obj_create(lv_scr_act());
        lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
        lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x000000), LV_PART_MAIN);
        lv_obj_set_style_border_width(bootup_screen, 2, LV_PART_MAIN);
        lv_obj_set_style_border_color(bootup_screen, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_center(bootup_screen);

        lv_obj_t *icon = lv_label_create(bootup_screen);
        lv_label_set_text(icon, LV_SYMBOL_WARNING);
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
        lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(icon, LV_ALIGN_CENTER, 0, -100);

        lv_obj_t *title = lv_label_create(bootup_screen);
        lv_label_set_text(title, "MODE CHANGED");
        lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
        lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_align(title, LV_ALIGN_CENTER, 0, -60);

        bootup_label = lv_label_create(bootup_screen);
        static char msg[128];
        snprintf(msg, sizeof(msg),
                 "Operating mode updated to:\n\n%s MODE\n\nSystem will reboot...\n\nRebooting in %d seconds",
                 is_fleet_mode ? "FLEET" : "NON-FLEET",
                 reboot_countdown);
        lv_label_set_text(bootup_label, msg);
        lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);

        /* Popup fade-in animation */
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, bootup_screen);
        lv_anim_set_values(&a, 0, 256);
        lv_anim_set_time(&a, 300);
        lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);

        /* Start mode change reboot countdown (2s delay then 5s countdown) */
        lv_timer_create(subsequent_mode_change_reboot_countdown_timer, 1000, NULL);
    }
    else
    {
        /* Mode matches server - display and continue */
        printf("Subsequent boot: Fleet mode UNCHANGED - displaying current mode\n");
        extern void create_fleet_mode_match_screen(void);
        create_fleet_mode_match_screen();
    }
}

/* BIEN-08-02-04: Retrieved Contract Information */
void create_subsequent_contract_info_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(bootup_screen, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, is_contract_expired ? LV_SYMBOL_WARNING : LV_SYMBOL_FILE);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "CONTRACT INFORMATION");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message - Different based on contract status */
    bootup_label = lv_label_create(bootup_screen);
    if (is_contract_expired)
    {
        lv_label_set_text(bootup_label,
                          "CONTRACT EXPIRED\n\n"
                          "Your contract has expired.\n"
                          "Please contact support.\n\n"
                          "System cannot proceed.");
        lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    }
    else
    {
        lv_label_set_text(bootup_label,
                          "Pre-contract notice\n\n"
                          "Contract: ACTIVE\n"
                          "Valid until: 2027-12-31\n"
                          "Retrieved from server");
        lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    }
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);

    /* Popup fade-in animation */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, bootup_screen);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_time(&a, 300);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

/* BIEN-08-02-05: Data Deployment Notification */
void create_subsequent_data_deployment_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_DOWNLOAD);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "DATA DEPLOYMENT");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "System update deployed\n\n"
                      "Data has been updated");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* BIEN-08-02-06: Display Server Information */
void create_subsequent_server_info_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "SERVER INFORMATION");
    lv_obj_set_style_text_color(title, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "Server announcements:\n\n"
                      "- Driving report ready\n"
                      "- Speed instructions\n"
                      "- Monthly operation report");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* BIEN-08-02-07: Display Impact Detection Dialog */
void create_subsequent_impact_detection_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "IMPACT DETECTED");
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "Shock detection event\n\n"
                      "MIC On/Off available\n"
                      "Auto-close in 5 seconds");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* BIEN-08-02-08: Display Event Other Than Impact Detection Dialog */
void create_subsequent_event_detection_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_BELL);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "EVENT NOTIFICATION");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d9ff), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "Event detected\n\n"
                      "MIC On/Off: Available\n"
                      "Volume: UP/DOWN\n"
                      "Auto-close in 5 seconds");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* BIEN-08-02-09: Display Unauthorized Installations */
void create_subsequent_unauthorized_install_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_color(icon, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "UNAUTHORIZED INSTALLATION");
    lv_obj_set_style_text_color(title, lv_color_hex(0xffaa00), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "Installation failure detected\n\n"
                      "Unauthorized installation\n"
                      "Press MENU/OK to dismiss");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* BIEN-08-02-10: Transition From Server Information Screen */
void create_subsequent_server_transition_screen(void)
{
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, lv_color_hex(0x0f3460), LV_PART_MAIN);
    lv_obj_set_style_border_width(bootup_screen, 0, LV_PART_MAIN);
    lv_obj_center(bootup_screen);

    /* Icon */
    lv_obj_t *icon = lv_label_create(bootup_screen);
    lv_label_set_text(icon, LV_SYMBOL_HOME);
    lv_obj_set_style_text_color(icon, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    /* Title */
    lv_obj_t *title = lv_label_create(bootup_screen);
    lv_label_set_text(title, "TRANSITIONING");
    lv_obj_set_style_text_color(title, lv_color_hex(0x16c79a), LV_PART_MAIN);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    /* Message */
    bootup_label = lv_label_create(bootup_screen);
    lv_label_set_text(bootup_label,
                      "Leaving server info screen\n\n"
                      "MIC On/Off: Available\n"
                      "Volume: UP/DOWN\n"
                      "Auto-transition in 5 seconds");
    lv_obj_set_style_text_color(bootup_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_align(bootup_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_font(bootup_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_align(bootup_label, LV_ALIGN_CENTER, 0, 30);
}

/* Subsequent boot stage timer - advances through stages with delays */
void subsequent_boot_stage_timer(lv_timer_t *timer)
{
    stage_delay_count++;

    switch (subsequent_boot_stage)
    {
    case SUBSEQUENT_BOOT_NOTIFICATION:
        /* Wait 4 seconds (40 x 100ms) */
        if (stage_delay_count >= 40)
        {
            printf("Stage BIEN-08-02-01 complete, moving to BIEN-08-02-02\n");
            lv_obj_del(bootup_screen);
            create_subsequent_safety_confirmation_screen();
            subsequent_boot_stage = SUBSEQUENT_SAFETY_CONFIRM;
            stage_delay_count = 0;
        }
        break;

    case SUBSEQUENT_SAFETY_CONFIRM:
        /* Wait 4 seconds (40 x 100ms) */
        if (stage_delay_count >= 40)
        {
            printf("Stage BIEN-08-02-02 complete, moving to BIEN-08-02-03\n");
            lv_obj_del(bootup_screen);
            create_subsequent_nf_f_switching_screen();
            subsequent_boot_stage = SUBSEQUENT_NF_F_SWITCHING;
            stage_delay_count = 0;
        }
        break;

    case SUBSEQUENT_NF_F_SWITCHING:
        /* Fleet mode checking is automatic - screens have their own timers */
        /* This case should not be actively waited on */
        /* The fleet mode screens (match/reboot) handle their own transitions */
        if (stage_delay_count >= 1000) /* Prevent infinite wait */
        {
            lv_timer_del(timer);
        }
        break;

    case SUBSEQUENT_CONTRACT_INFO:
        /* Check if contract is expired */
        if (is_contract_expired)
        {
            /* Contract expired - timer in contract screen will shut down after 5s */
            printf("ERROR: Contract expired. System will shut down.\\n");
            /* Keep timer running to allow shutdown timer to execute */
        }
        else
        {
            /* Contract valid - Wait 4 seconds (40 x 100ms) then go to Home */
            if (stage_delay_count >= 40)
            {
                printf("Stage BIEN-08-02-04 complete, transitioning to Home screen\n");
                lv_obj_del(bootup_screen);
                lv_timer_del(timer);
                /* Set flags for notification */
                boot_is_first_time = false;
                has_system_update = true;
                create_main_screen();
                start_clock_timer();
                current_bootup_state = BOOTUP_COMPLETE;
                subsequent_boot_stage = SUBSEQUENT_COMPLETE;
            }
        }
        break;

    case SUBSEQUENT_DATA_DEPLOYMENT:
        /* Wait 5 seconds (50 x 100ms) for update notification */
        if (stage_delay_count >= 50)
        {
            printf("Stage BIEN-08-02-05 (System Update) complete, transitioning to Home screen\n");
            lv_obj_del(bootup_screen);
            lv_timer_del(timer);
            /* Set flags for notification */
            boot_is_first_time = false;
            has_system_update = true;
            create_main_screen();
        }
        break;

    case SUBSEQUENT_SERVER_INFO:
        /* Wait 4 seconds (40 x 100ms) */
        if (stage_delay_count >= 40)
        {
            printf("Stage BIEN-08-02-06 complete, moving to BIEN-08-02-07\n");
            lv_obj_del(bootup_screen);
            create_subsequent_impact_detection_screen();
            subsequent_boot_stage = SUBSEQUENT_IMPACT_DETECTION;
            stage_delay_count = 0;
        }
        break;

    case SUBSEQUENT_IMPACT_DETECTION:
        /* Wait 5 seconds (50 x 100ms) */
        if (stage_delay_count >= 50)
        {
            printf("Stage BIEN-08-02-07 complete, moving to BIEN-08-02-08\n");
            lv_obj_del(bootup_screen);
            create_subsequent_event_detection_screen();
            subsequent_boot_stage = SUBSEQUENT_EVENT_DETECTION;
            stage_delay_count = 0;
        }
        break;

    case SUBSEQUENT_EVENT_DETECTION:
        /* Wait 5 seconds (50 x 100ms) */
        if (stage_delay_count >= 50)
        {
            printf("Stage BIEN-08-02-08 complete, moving to BIEN-08-02-09\n");
            lv_obj_del(bootup_screen);
            create_subsequent_unauthorized_install_screen();
            subsequent_boot_stage = SUBSEQUENT_UNAUTHORIZED_INSTALL;
            stage_delay_count = 0;
        }
        break;

    case SUBSEQUENT_UNAUTHORIZED_INSTALL:
        /* Wait 4 seconds (40 x 100ms) */
        if (stage_delay_count >= 40)
        {
            printf("Stage BIEN-08-02-09 complete, moving to BIEN-08-02-10\n");
            lv_obj_del(bootup_screen);
            create_subsequent_server_transition_screen();
            subsequent_boot_stage = SUBSEQUENT_SERVER_TRANSITION;
            stage_delay_count = 0;
        }
        break;

    case SUBSEQUENT_SERVER_TRANSITION:
        /* Wait 5 seconds (50 x 100ms) */
        if (stage_delay_count >= 50)
        {
            printf("Stage BIEN-08-02-10 complete, transitioning to home screen\n");
            lv_obj_del(bootup_screen);
            /* Set flags for notification */
            boot_is_first_time = false;
            has_system_update = true;
            create_main_screen();
            start_clock_timer();
            current_bootup_state = BOOTUP_COMPLETE;
            subsequent_boot_stage = SUBSEQUENT_COMPLETE;
            lv_timer_del(timer);
            printf("Subsequent launch complete\n");
        }
        break;

    case SUBSEQUENT_COMPLETE:
        /* Should not reach here */
        lv_timer_del(timer);
        break;
    }
}
