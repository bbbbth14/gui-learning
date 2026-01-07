/**
 * @file display.cpp
 * Multi-window setup for LVGL GUI with separate SDL windows
 * Creates 3 separate SDL windows: Main (center), Right (buttons), and Bottom (action buttons)
 */

#include "lvgl/lvgl.h"
#include "main_ui.h"
#include <SDL.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Forward declarations */
    void button_event_cb(lv_event_t *e);

/* Display dimensions and window definitions */
#define MAIN_DISP_WIDTH 480
#define MAIN_DISP_HEIGHT 320
#define RIGHT_DISP_WIDTH 120
#define RIGHT_DISP_HEIGHT 320
#define BOTTOM_DISP_WIDTH 480
#define BOTTOM_DISP_HEIGHT 80

    /* SDL Window and Renderer structures */
    typedef struct
    {
        SDL_Window *window;
        SDL_Renderer *renderer;
        SDL_Texture *texture;
        uint32_t *fb; /* Frame buffer */
    } sdl_window_t;

    /* Global window objects */
    static sdl_window_t main_window = {0};
    static sdl_window_t right_window = {0};
    static sdl_window_t bottom_window = {0};

    /* Mouse position and state */
    static int mouse_x = 0;
    static int mouse_y = 0;
    static bool mouse_button_pressed = false;
    static int last_window_id = 0;           /* Track which window has focus */
    static lv_disp_t *active_display = NULL; /* Track which display has mouse focus */
    static bool quit_requested = false;      /* Application quit flag */

    /* LVGL input device (mouse) and its driver.
     * NOTE: LVGL stores only a pointer to lv_indev_drv_t, so we can update
     *       mouse_indev_drv.disp at runtime to route input to another display.
     */
    static lv_indev_t *mouse_indev = NULL;
    static lv_indev_drv_t mouse_indev_drv;

    /* Display objects */
    static lv_disp_t *main_display = NULL;
    static lv_disp_t *right_display = NULL;
    static lv_disp_t *bottom_display = NULL;

    /* Display buffers */
    static lv_disp_draw_buf_t main_disp_buf;
    static lv_color_t main_buf1[MAIN_DISP_WIDTH * 100];
    static lv_color_t main_buf2[MAIN_DISP_WIDTH * 100];

    static lv_disp_draw_buf_t right_disp_buf;
    static lv_color_t right_buf1[RIGHT_DISP_WIDTH * 100];
    static lv_color_t right_buf2[RIGHT_DISP_WIDTH * 100];

    static lv_disp_draw_buf_t bottom_disp_buf;
    static lv_color_t bottom_buf1[BOTTOM_DISP_WIDTH * 50];
    static lv_color_t bottom_buf2[BOTTOM_DISP_WIDTH * 50];

    /**
     * Mouse read callback for input devices
     */
    static void mouse_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
    {
        if (!active_display)
        {
            data->state = LV_INDEV_STATE_RELEASED;
            return;
        }

        data->point.x = mouse_x;
        data->point.y = mouse_y;
        data->state = mouse_button_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;

        /* Debug: Log mouse input */
        static bool last_state = false;
        if (mouse_button_pressed != last_state)
        {
            printf("[MOUSE_READ] pos=(%d,%d) state=%s display=%p\n",
                   mouse_x, mouse_y,
                   mouse_button_pressed ? "PRESSED" : "RELEASED",
                   (void *)active_display);
            last_state = mouse_button_pressed;
        }
    }

    /**
     * Handle SDL events and update mouse state
     */
    void handle_sdl_events(void)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
            case SDL_QUIT:
                quit_requested = true;
                printf("Quit requested\n");
                break;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                {
                    quit_requested = true;
                    printf("Window close requested\n");
                }
                break;

            case SDL_MOUSEMOTION:
            {
                SDL_Window *focus = SDL_GetMouseFocus();
                if (!focus)
                {
                    break;
                }

                int win_id = SDL_GetWindowID(focus);
                mouse_x = event.motion.x;
                mouse_y = event.motion.y;
                last_window_id = win_id;

                /* Track which display has focus */
                if (main_window.window && SDL_GetWindowID(main_window.window) == win_id)
                {
                    active_display = main_display;
                }
                else if (right_window.window && SDL_GetWindowID(right_window.window) == win_id)
                {
                    active_display = right_display;
                }
                else if (bottom_window.window && SDL_GetWindowID(bottom_window.window) == win_id)
                {
                    active_display = bottom_display;
                }

                /* Route input to focused display without changing default display */
                if (active_display)
                {
                    mouse_indev_drv.disp = active_display;
                }
            }
            break;

            case SDL_MOUSEBUTTONDOWN:
            {
                SDL_Window *focus = SDL_GetMouseFocus();
                if (!focus)
                {
                    break;
                }

                int win_id = SDL_GetWindowID(focus);
                mouse_x = event.button.x;
                mouse_y = event.button.y;
                mouse_button_pressed = true;
                last_window_id = win_id;
                printf("[SDL] Mouse DOWN at (%d, %d) in window ID %d\n", mouse_x, mouse_y, win_id);

                /* Track which display has focus */
                if (main_window.window && SDL_GetWindowID(main_window.window) == win_id)
                {
                    active_display = main_display;
                    printf("[SDL] Active display set to MAIN\n");
                }
                else if (right_window.window && SDL_GetWindowID(right_window.window) == win_id)
                {
                    active_display = right_display;
                    printf("[SDL] Active display set to RIGHT\n");
                }
                else if (bottom_window.window && SDL_GetWindowID(bottom_window.window) == win_id)
                {
                    active_display = bottom_display;
                    printf("[SDL] Active display set to BOTTOM\n");
                }

                /* Route input to focused display without changing default display */
                if (active_display)
                {
                    mouse_indev_drv.disp = active_display;
                }
                /* Button pressed - event will be handled by button_event_cb */
            }
            break;

            case SDL_MOUSEBUTTONUP:
                mouse_button_pressed = false;
                /* Button released - event will be handled by button_event_cb */
                break;

            default:
                break;
            }
        }
    }

    /**
     * Flush callback for Main display
     */
    static void main_display_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
    {
        if (!main_window.renderer)
        {
            lv_disp_flush_ready(disp_drv);
            return;
        }

        int32_t w = (area->x2 - area->x1 + 1);
        int32_t h = (area->y2 - area->y1 + 1);

        SDL_Rect rect = {
            .x = area->x1,
            .y = area->y1,
            .w = w,
            .h = h};

        /* Update texture with new pixel data */
        SDL_UpdateTexture(main_window.texture, &rect, color_p, w * sizeof(lv_color_t));

        /* Render to window */
        SDL_RenderClear(main_window.renderer);
        SDL_RenderCopy(main_window.renderer, main_window.texture, NULL, NULL);
        SDL_RenderPresent(main_window.renderer);

        lv_disp_flush_ready(disp_drv);
    }

    /**
     * Flush callback for Right display
     */
    static void right_display_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
    {
        if (!right_window.renderer)
        {
            lv_disp_flush_ready(disp_drv);
            return;
        }

        int32_t w = (area->x2 - area->x1 + 1);
        int32_t h = (area->y2 - area->y1 + 1);

        SDL_Rect rect = {
            .x = area->x1,
            .y = area->y1,
            .w = w,
            .h = h};

        SDL_UpdateTexture(right_window.texture, &rect, color_p, w * sizeof(lv_color_t));
        SDL_RenderClear(right_window.renderer);
        SDL_RenderCopy(right_window.renderer, right_window.texture, NULL, NULL);
        SDL_RenderPresent(right_window.renderer);

        lv_disp_flush_ready(disp_drv);
    }

    /**
     * Flush callback for Bottom display
     */
    static void bottom_display_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
    {
        if (!bottom_window.renderer)
        {
            lv_disp_flush_ready(disp_drv);
            return;
        }

        int32_t w = (area->x2 - area->x1 + 1);
        int32_t h = (area->y2 - area->y1 + 1);

        SDL_Rect rect = {
            .x = area->x1,
            .y = area->y1,
            .w = w,
            .h = h};

        SDL_UpdateTexture(bottom_window.texture, &rect, color_p, w * sizeof(lv_color_t));
        SDL_RenderClear(bottom_window.renderer);
        SDL_RenderCopy(bottom_window.renderer, bottom_window.texture, NULL, NULL);
        SDL_RenderPresent(bottom_window.renderer);

        lv_disp_flush_ready(disp_drv);
    }

    /**
     * Initialize multi-window display system
     */
    void init_multi_display(void)
    {
        printf("Initializing multi-window display system...\n");

        /* Initialize SDL if not already done */
        if (SDL_WasInit(SDL_INIT_VIDEO) == 0)
        {
            SDL_Init(SDL_INIT_VIDEO);
            printf("SDL Video subsystem initialized\n");
        }

        /* ======== CREATE MAIN WINDOW ======== */
        main_window.window = SDL_CreateWindow(
            "Main Display - Camera",
            100,
            100,
            MAIN_DISP_WIDTH,
            MAIN_DISP_HEIGHT,
            SDL_WINDOW_SHOWN);

        if (!main_window.window)
        {
            printf("Error: Failed to create main window: %s\n", SDL_GetError());
            return;
        }

        main_window.renderer = SDL_CreateRenderer(main_window.window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        main_window.texture = SDL_CreateTexture(main_window.renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, MAIN_DISP_WIDTH, MAIN_DISP_HEIGHT);
        printf("Main window created: %dx%d\n", MAIN_DISP_WIDTH, MAIN_DISP_HEIGHT);

        /* Setup Main display driver */
        lv_disp_draw_buf_init(&main_disp_buf, main_buf1, main_buf2, MAIN_DISP_WIDTH * 100);
        static lv_disp_drv_t main_disp_drv;
        lv_disp_drv_init(&main_disp_drv);
        main_disp_drv.draw_buf = &main_disp_buf;
        main_disp_drv.flush_cb = main_display_flush;
        main_disp_drv.hor_res = MAIN_DISP_WIDTH;
        main_disp_drv.ver_res = MAIN_DISP_HEIGHT;
        main_display = lv_disp_drv_register(&main_disp_drv);
        lv_disp_set_default(main_display);

        /* ======== CREATE RIGHT WINDOW ======== */
        right_window.window = SDL_CreateWindow(
            "Right Display - Buttons",
            600,
            100,
            RIGHT_DISP_WIDTH,
            RIGHT_DISP_HEIGHT,
            SDL_WINDOW_SHOWN);

        if (!right_window.window)
        {
            printf("Error: Failed to create right window: %s\n", SDL_GetError());
            return;
        }

        right_window.renderer = SDL_CreateRenderer(right_window.window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        right_window.texture = SDL_CreateTexture(right_window.renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, RIGHT_DISP_WIDTH, RIGHT_DISP_HEIGHT);
        printf("Right window created: %dx%d\n", RIGHT_DISP_WIDTH, RIGHT_DISP_HEIGHT);

        /* Setup Right display driver */
        lv_disp_draw_buf_init(&right_disp_buf, right_buf1, right_buf2, RIGHT_DISP_WIDTH * 100);
        static lv_disp_drv_t right_disp_drv;
        lv_disp_drv_init(&right_disp_drv);
        right_disp_drv.draw_buf = &right_disp_buf;
        right_disp_drv.flush_cb = right_display_flush;
        right_disp_drv.hor_res = RIGHT_DISP_WIDTH;
        right_disp_drv.ver_res = RIGHT_DISP_HEIGHT;
        right_display = lv_disp_drv_register(&right_disp_drv);

        /* ======== CREATE BOTTOM WINDOW ======== */
        bottom_window.window = SDL_CreateWindow(
            "Bottom Display - Action Buttons",
            100,
            450,
            BOTTOM_DISP_WIDTH,
            BOTTOM_DISP_HEIGHT,
            SDL_WINDOW_SHOWN);

        if (!bottom_window.window)
        {
            printf("Error: Failed to create bottom window: %s\n", SDL_GetError());
            return;
        }

        bottom_window.renderer = SDL_CreateRenderer(bottom_window.window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        bottom_window.texture = SDL_CreateTexture(bottom_window.renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, BOTTOM_DISP_WIDTH, BOTTOM_DISP_HEIGHT);
        printf("Bottom window created: %dx%d\n", BOTTOM_DISP_WIDTH, BOTTOM_DISP_HEIGHT);

        /* Setup Bottom display driver */
        lv_disp_draw_buf_init(&bottom_disp_buf, bottom_buf1, bottom_buf2, BOTTOM_DISP_WIDTH * 50);
        static lv_disp_drv_t bottom_disp_drv;
        lv_disp_drv_init(&bottom_disp_drv);
        bottom_disp_drv.draw_buf = &bottom_disp_buf;
        bottom_disp_drv.flush_cb = bottom_display_flush;
        bottom_disp_drv.hor_res = BOTTOM_DISP_WIDTH;
        bottom_disp_drv.ver_res = BOTTOM_DISP_HEIGHT;
        bottom_display = lv_disp_drv_register(&bottom_disp_drv);

        printf("All displays initialized successfully!\n");

        /* Register input device for all displays */
        lv_indev_drv_init(&mouse_indev_drv);
        mouse_indev_drv.type = LV_INDEV_TYPE_POINTER;
        mouse_indev_drv.read_cb = mouse_read;
        mouse_indev_drv.disp = main_display;
        mouse_indev = lv_indev_drv_register(&mouse_indev_drv);

        /* Keep default display on main; route pointer via mouse_indev_drv.disp */
        active_display = main_display;

        printf("Input device registered\n");

        /* Main display will be used by bootup/home screen - no test content needed */
    }

    /**
     * Get main display object
     */
    lv_disp_t *get_main_display(void)
    {
        return main_display;
    }

    /**
     * Get right display object
     */
    lv_disp_t *get_right_display(void)
    {
        return right_display;
    }

    /**
     * Get bottom display object
     */
    lv_disp_t *get_bottom_display(void)
    {
        return bottom_display;
    }

    /**
     * Check if application quit is requested
     */
    bool is_quit_requested(void)
    {
        return quit_requested;
    }

    /** * Button event handler - controls menus and performs actions
     */
    void button_event_cb(lv_event_t *e)
    {
        lv_event_code_t code = lv_event_get_code(e);
        lv_obj_t *btn = lv_event_get_target(e);

        printf("[DEBUG] button_event_cb CALLED! Event code: %d\n", code);

        if (code == LV_EVENT_CLICKED)
        {
            const char *btn_name = (const char *)lv_event_get_user_data(e);
            printf("=== BUTTON EVENT: %s ===\n", btn_name ? btn_name : "NULL");

            /* Route button to appropriate handler */
            if (strcmp(btn_name, "UP") == 0)
            {
                menu_navigate_up();
            }
            else if (strcmp(btn_name, "DOWN") == 0)
            {
                menu_navigate_down();
            }
            else if (strcmp(btn_name, "MENU/CK") == 0)
            {
                menu_select_item();
            }
            else if (strcmp(btn_name, "EMERGENCY_CALL") == 0)
            {
                menu_emergency_call();
            }
            else if (strcmp(btn_name, "MIC_ON_OFF") == 0)
            {
                menu_mic_toggle();
            }
        }
    }

    /** * Create UI on Right Display (Control Buttons)
     */
    void create_right_display_ui(void)
    {
        printf("Creating Right Display UI...\n");

        /* Set right display as active */
        lv_disp_set_default(right_display);

        /* Get screen on right display */
        lv_obj_t *scr = lv_disp_get_scr_act(right_display);
        lv_obj_set_style_bg_color(scr, lv_color_hex(0x1a1a2e), LV_PART_MAIN);

        /* Button style */
        static lv_style_t style_btn;
        lv_style_init(&style_btn);
        lv_style_set_radius(&style_btn, 8);
        lv_style_set_bg_color(&style_btn, lv_color_hex(0x0066ff));
        lv_style_set_text_color(&style_btn, lv_color_white());
        lv_style_set_border_width(&style_btn, 2);
        lv_style_set_border_color(&style_btn, lv_color_hex(0x0044cc));

        static lv_style_t style_btn_pressed;
        lv_style_init(&style_btn_pressed);
        lv_style_set_radius(&style_btn_pressed, 8);
        lv_style_set_bg_color(&style_btn_pressed, lv_color_hex(0x00ccff));
        lv_style_set_text_color(&style_btn_pressed, lv_color_hex(0x001a4d));
        lv_style_set_border_width(&style_btn_pressed, 2);
        lv_style_set_border_color(&style_btn_pressed, lv_color_hex(0x0088ff));

        int btn_w = 100;
        int btn_h = 50;
        int x_pos = 10;

        /* UP Button */
        lv_obj_t *btn_up = lv_btn_create(scr);
        lv_obj_add_style(btn_up, &style_btn, 0);
        lv_obj_add_style(btn_up, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_set_size(btn_up, btn_w, btn_h);
        lv_obj_set_pos(btn_up, x_pos, 10);
        lv_obj_t *label_up = lv_label_create(btn_up);
        lv_label_set_text(label_up, "UP");
        lv_obj_center(label_up);
        lv_obj_add_event_cb(btn_up, button_event_cb, LV_EVENT_CLICKED, (void *)"UP");

        /* MENU/CK Button */
        lv_obj_t *btn_menu = lv_btn_create(scr);
        lv_obj_add_style(btn_menu, &style_btn, 0);
        lv_obj_set_size(btn_menu, btn_w, btn_h);
        lv_obj_set_pos(btn_menu, x_pos, 70);
        lv_obj_t *label_menu = lv_label_create(btn_menu);
        lv_label_set_text(label_menu, "MENU/CK");
        lv_obj_set_style_text_font(label_menu, &lv_font_montserrat_14, 0);
        lv_obj_center(label_menu);
        lv_obj_add_event_cb(btn_menu, button_event_cb, LV_EVENT_CLICKED, (void *)"MENU/CK");

        /* DOWN Button */
        lv_obj_t *btn_down = lv_btn_create(scr);
        lv_obj_add_style(btn_down, &style_btn, 0);
        lv_obj_set_size(btn_down, btn_w, btn_h);
        lv_obj_set_pos(btn_down, x_pos, 130);
        lv_obj_t *label_down = lv_label_create(btn_down);
        lv_label_set_text(label_down, "DOWN");
        lv_obj_center(label_down);
        lv_obj_add_event_cb(btn_down, button_event_cb, LV_EVENT_CLICKED, (void *)"DOWN");

        /* Motion Detected Button */
        lv_obj_t *btn_motion = lv_btn_create(scr);
        lv_obj_add_style(btn_motion, &style_btn, 0);
        lv_obj_set_size(btn_motion, btn_w, btn_h);
        lv_obj_set_pos(btn_motion, x_pos, 190);
        lv_obj_t *label_motion = lv_label_create(btn_motion);
        lv_label_set_text(label_motion, "Motion");
        lv_obj_set_style_text_font(label_motion, &lv_font_montserrat_14, 0);
        lv_obj_center(label_motion);
        lv_obj_add_event_cb(btn_motion, button_event_cb, LV_EVENT_CLICKED, (void *)"MOTION_DETECTED");

        /* Shock Detected Button */
        lv_obj_t *btn_shock = lv_btn_create(scr);
        lv_obj_add_style(btn_shock, &style_btn, 0);
        lv_obj_set_size(btn_shock, btn_w, btn_h);
        lv_obj_set_pos(btn_shock, x_pos, 250);
        lv_obj_t *label_shock = lv_label_create(btn_shock);
        lv_label_set_text(label_shock, "Shock");
        lv_obj_center(label_shock);
        lv_obj_add_event_cb(btn_shock, button_event_cb, LV_EVENT_CLICKED, (void *)"SHOCK_DETECTED");

        printf("Right Display UI created\n");

        /* Restore main display as default */
        lv_disp_set_default(main_display);
    }

    /**
     * Create UI on Bottom Display (Action Buttons)
     */
    void create_bottom_display_ui(void)
    {
        printf("Creating Bottom Display UI...\n");

        /* Set bottom display as active */
        lv_disp_set_default(bottom_display);

        /* Get screen on bottom display */
        lv_obj_t *scr = lv_disp_get_scr_act(bottom_display);
        lv_obj_set_style_bg_color(scr, lv_color_hex(0x1a1a2e), LV_PART_MAIN);

        /* Button style - Blue for normal, Red for Emergency */
        static lv_style_t style_btn;
        lv_style_init(&style_btn);
        lv_style_set_radius(&style_btn, 8);
        lv_style_set_bg_color(&style_btn, lv_color_hex(0x0066ff));
        lv_style_set_text_color(&style_btn, lv_color_white());
        lv_style_set_border_width(&style_btn, 2);
        lv_style_set_border_color(&style_btn, lv_color_hex(0x0044cc));

        static lv_style_t style_btn_red;
        lv_style_init(&style_btn_red);
        lv_style_set_radius(&style_btn_red, 8);
        lv_style_set_bg_color(&style_btn_red, lv_color_hex(0xff3333));
        lv_style_set_text_color(&style_btn_red, lv_color_white());
        lv_style_set_border_width(&style_btn_red, 2);
        lv_style_set_border_color(&style_btn_red, lv_color_hex(0xcc0000));

        int btn_w = 200;
        int btn_h = 50;

        /* Emergency Call Button (Red) */
        lv_obj_t *btn_emergency = lv_btn_create(scr);
        lv_obj_add_style(btn_emergency, &style_btn_red, 0);
        lv_obj_set_size(btn_emergency, btn_w, btn_h);
        lv_obj_set_pos(btn_emergency, 10, 10);
        lv_obj_t *label_emergency = lv_label_create(btn_emergency);
        lv_label_set_text(label_emergency, "EMERGENCY CALL");
        lv_obj_set_style_text_font(label_emergency, &lv_font_montserrat_14, 0);
        lv_obj_center(label_emergency);
        lv_obj_add_event_cb(btn_emergency, button_event_cb, LV_EVENT_CLICKED, (void *)"EMERGENCY_CALL");

        /* MIC ON/OFF Button (Blue) */
        lv_obj_t *btn_mic = lv_btn_create(scr);
        lv_obj_add_style(btn_mic, &style_btn, 0);
        lv_obj_set_size(btn_mic, btn_w, btn_h);
        lv_obj_set_pos(btn_mic, 270, 10);
        lv_obj_t *label_mic = lv_label_create(btn_mic);
        lv_label_set_text(label_mic, "MIC ON/OFF");
        lv_obj_set_style_text_font(label_mic, &lv_font_montserrat_14, 0);
        lv_obj_center(label_mic);
        lv_obj_add_event_cb(btn_mic, button_event_cb, LV_EVENT_CLICKED, (void *)"MIC_ON_OFF");

        printf("Bottom Display UI created\n");

        /* Restore main display as default */
        lv_disp_set_default(main_display);
    }

#ifdef __cplusplus
} /* extern "C" */
#endif
