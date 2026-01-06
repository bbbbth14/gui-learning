/**
 * @file common.h
 * Common definitions, enums, and global variables
 */

#ifndef COMMON_H
#define COMMON_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl/lvgl.h"
#include <stdbool.h>

    /* Bootup states */
    typedef enum
    {
        BOOTUP_FIRST_TIME,
        BOOTUP_NORMAL,
        BOOTUP_COMPLETE
    } bootup_state_t;

    /* First-time bootup stages */
    typedef enum
    {
        FIRST_BOOT_NOTIFICATION,   // BIEN-06-01-01: Display booting-up notification
        FIRST_BOOT_SAFETY_CONFIRM, // BIEN-06-01-02: Display safety confirmation
        FIRST_BOOT_VEHICLE_SETUP,  // BIEN-06-01-03: Display initial vehicle setup
        FIRST_BOOT_DONE
    } first_boot_stage_t;

    /* Setup guide stages (BIEN-04-01-xx) */
    typedef enum
    {
        SETUP_GUIDE_MAIN,      // BIEN-04-01-08: Display setup guide information
        SETUP_VEHICLE_TYPE,    // BIEN-04-01-01: Vehicle Type Setting
        SETUP_CAMERA_LR,       // BIEN-04-01-02: Driver's L/R Camera Setting
        SETUP_CAMERA_POSITION, // BIEN-04-01-03: Camera Installation Position Setting
        SETUP_LEVEL_ADJUST,    // BIEN-04-01-04: Level Adjust Setting
        SETUP_DETECTION_RANGE, // BIEN-04-01-05: Detection Range Setting
        SETUP_CONFIRMATION,    // BIEN-04-01-06: Display Setup Confirmation of Completion
        SETUP_NF_F_SWITCHING,  // BIEN-04-01-07: Display NF/F Switching
        SETUP_COMPLETE
    } setup_guide_stage_t;

    /* Subsequent launch stages (BIEN-08-02-xx) */
    typedef enum
    {
        SUBSEQUENT_BOOT_NOTIFICATION,    // BIEN-08-02-01: Display Booting-up Notifications
        SUBSEQUENT_SAFETY_CONFIRM,       // BIEN-08-02-02: Display Safety Confirmation
        SUBSEQUENT_NF_F_SWITCHING,       // BIEN-08-02-03: Display NF/F Switching Notification
        SUBSEQUENT_CONTRACT_INFO,        // BIEN-08-02-04: Retrieved Contract Information
        SUBSEQUENT_DATA_DEPLOYMENT,      // BIEN-08-02-05: Data Deployment Notification
        SUBSEQUENT_SERVER_INFO,          // BIEN-08-02-06: Display Server Information
        SUBSEQUENT_IMPACT_DETECTION,     // BIEN-08-02-07: Display Impact Detection Dialog
        SUBSEQUENT_EVENT_DETECTION,      // BIEN-08-02-08: Display Event Other Than Impact Detection
        SUBSEQUENT_UNAUTHORIZED_INSTALL, // BIEN-08-02-09: Display Unauthorized Installations
        SUBSEQUENT_SERVER_TRANSITION,    // BIEN-08-02-10: Transition From Server Information Screen
        SUBSEQUENT_COMPLETE
    } subsequent_boot_stage_t;

    /* Global variables - declared as extern, defined in common.c */
    extern lv_obj_t *time_label;
    extern lv_obj_t *rec_indicator;
    extern lv_obj_t *bootup_screen;
    extern lv_obj_t *progress_bar;
    extern lv_obj_t *bootup_label;
    extern bootup_state_t current_bootup_state;
    extern first_boot_stage_t first_boot_stage;
    extern subsequent_boot_stage_t subsequent_boot_stage;
    extern setup_guide_stage_t setup_stage;
    extern int bootup_progress;
    extern int stage_delay_count;
    extern int reboot_countdown;

    /* Setup configuration values */
    extern const char *vehicle_type;
    extern const char *camera_lr;
    extern const char *camera_position;
    extern const char *level_adjust;
    extern const char *detection_range;

    /* System update flag - only true for subsequent boot */
    extern bool has_system_update;

    /* Boot type flag - true for first boot, false for subsequent */
    extern bool boot_is_first_time;

#ifdef __cplusplus
}
#endif

#endif /* COMMON_H */
