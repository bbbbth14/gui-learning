/**
 * @file common.c
 * Global variables definitions
 */

#include "common.h"

/* Global objects */
lv_obj_t *time_label = NULL;
lv_obj_t *rec_indicator = NULL;
lv_obj_t *bootup_screen = NULL;
lv_obj_t *progress_bar = NULL;
lv_obj_t *bootup_label = NULL;

/* State variables */
bootup_state_t current_bootup_state = BOOTUP_FIRST_TIME;
first_boot_stage_t first_boot_stage = FIRST_BOOT_NOTIFICATION;
subsequent_boot_stage_t subsequent_boot_stage = SUBSEQUENT_BOOT_NOTIFICATION;
setup_guide_stage_t setup_stage = SETUP_GUIDE_MAIN;

/* Progress counters */
int bootup_progress = 0;
int stage_delay_count = 0;
int reboot_countdown = 5;

/* Setup configuration values */
const char *vehicle_type = "Not Set";
const char *camera_lr = "Not Set";
const char *camera_position = "Not Set";
const char *level_adjust = "Not Set";
const char *detection_range = "Not Set";

/* System update flag - only true for subsequent boot */
bool has_system_update = false;

/* Boot type flag - true for first boot, false for subsequent */
bool boot_is_first_time = false;
