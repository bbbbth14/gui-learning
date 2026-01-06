/**
 * @file setup_guide.h
 * Setup guide screens (BIEN-04-01-xx)
 */

#ifndef SETUP_GUIDE_H
#define SETUP_GUIDE_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl/lvgl.h"
#include "common.h"

    /* Fleet mode tracking (shared between setup and subsequent boot) */
    extern bool is_fleet_mode;

    /* Setup guide screens */
    void create_setup_guide_screen(void);
    void create_vehicle_type_screen(void);
    void create_camera_lr_screen(void);
    void create_camera_position_screen(void);
    void create_level_adjust_screen(void);
    void create_detection_range_screen(void);
    void create_setup_confirmation_screen(void);
    void create_first_boot_contract_info_screen(void);
    void create_first_boot_nf_f_switching_screen(void);
    void create_nf_f_switching_screen(void);
    void create_reboot_countdown_screen(void);
    void create_fleet_mode_reboot_notification(void);
    void create_fleet_mode_match_screen(void);

    /* Timers */
    void nf_f_reboot_timer(lv_timer_t *timer);
    void reboot_countdown_timer(lv_timer_t *timer);

#ifdef __cplusplus
}
#endif

#endif /* SETUP_GUIDE_H */
