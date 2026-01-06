/**
 * @file bootup.h
 * First-time bootup screens and logic
 */

#ifndef BOOTUP_H
#define BOOTUP_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl/lvgl.h"
#include "common.h"

    /* Bootup Manager */
    void bootup_manager_init(void);
    bool is_first_boot(void);
    void start_bootup_sequence(void);

    /* First-time boot screens */
    void create_booting_notification_screen(void);
    void create_safety_confirmation_screen(void);
    void create_vehicle_setup_screen(void);

    /* Timers */
    void first_boot_stage_timer(lv_timer_t *timer);
    void bootup_progress_timer(lv_timer_t *timer);
    void transition_to_main_screen(lv_timer_t *timer);

    /* Legacy */
    void create_normal_bootup_screen(void);

#ifdef __cplusplus
}
#endif

#endif /* BOOTUP_H */
