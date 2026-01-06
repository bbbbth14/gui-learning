/**
 * @file subsequent_boot.h
 * Subsequent launch boot screens (BIEN-08-02-xx)
 */

#ifndef SUBSEQUENT_BOOT_H
#define SUBSEQUENT_BOOT_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl/lvgl.h"
#include "common.h"

    /* Subsequent boot screens */
    void create_subsequent_boot_notification_screen(void);
    void create_subsequent_safety_confirmation_screen(void);
    void create_subsequent_nf_f_switching_screen(void);
    void create_subsequent_contract_info_screen(void);
    void create_subsequent_data_deployment_screen(void);
    void create_subsequent_server_info_screen(void);
    void create_subsequent_impact_detection_screen(void);
    void create_subsequent_event_detection_screen(void);
    void create_subsequent_unauthorized_install_screen(void);
    void create_subsequent_server_transition_screen(void);

    /* Timer */
    void subsequent_boot_stage_timer(lv_timer_t *timer);

    /* System update status (shared with main_ui) */
    extern bool has_system_update;

    /* Contract status (shared across modules) */
    extern bool is_contract_expired;

    /* Fleet mode JSON functions */
    void load_fleet_mode_from_json(void);
    void save_fleet_mode_to_json(void);

#ifdef __cplusplus
}
#endif

#endif /* SUBSEQUENT_BOOT_H */
