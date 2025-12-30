# LVGL on Windows Example

This guide shows you how to run LVGL on Windows using the SDL2 simulator.

## **Windows Development Architecture**

```mermaid
graph TB
    subgraph "Development Environment"
        A[Visual Studio<br/>or MinGW-w64]
        B[Git]
        C[CMake]
    end

    subgraph "LVGL Components"
        D[LVGL Library<br/>github.com/lvgl/lvgl]
        E[Windows Port<br/>lv_port_win_visual_studio]
        F[SDL2 Driver<br/>lv_drivers/sdl]
    end

    subgraph "Build Process"
        G[Clone Repositories]
        H[Configure lv_conf.h]
        I[Build Solution]
        J[Link SDL2.dll]
    end

    subgraph "Runtime"
        K[Your Application<br/>main.c]
        L[LVGL Core]
        M[SDL2 Window]
        N[Display Output]
    end

    A --> G
    B --> G
    C --> I
    D --> G
    E --> G
    F --> G

    G --> H
    H --> I
    I --> J
    J --> K

    K --> L
    L --> M
    M --> N

    style A fill:#e1f5ff
    style K fill:#fff4e1
    style N fill:#e8f5e9
```

---

## **Prerequisites**

1. **Visual Studio** (2019 or later) or **MinGW-w64**
2. **Git** for cloning repositories
3. **CMake** (optional, for build automation)

---

## **Method 1: Using Visual Studio with SDL2**

### **Step 1: Clone LVGL and Windows Simulator**

```bash
# Create project directory
mkdir lvgl_windows_project
cd lvgl_windows_project

# Clone LVGL library
git clone https://github.com/lvgl/lvgl.git

# Clone LVGL Windows simulator (uses SDL2)
git clone https://github.com/lvgl/lv_port_win_visual_studio.git
```

### **Step 2: Open the Project**

1. Navigate to `lv_port_win_visual_studio`
2. Open `LVGL.Simulator.sln` with Visual Studio
3. Build the solution (F7 or Build → Build Solution)
4. Run the project (F5 or Debug → Start Debugging)

You should see a window with LVGL demo widgets!

---

## **Method 2: Creating Your Own Project from Scratch**

### **Project Structure**

```
my_lvgl_project/
├── lvgl/                    # LVGL library (submodule)
├── lv_drivers/              # Display/input drivers
├── lv_conf.h               # LVGL configuration
├── main.c                  # Your application
└── CMakeLists.txt          # Build configuration
```

#### **Component Dependencies**

```mermaid
graph LR
    A[main.c] --> B[lvgl/]
    A --> C[lv_drivers/]
    B --> D[lv_conf.h]
    C --> E[lv_drv_conf.h]
    C --> F[SDL2.dll]

    subgraph "Configuration"
        D
        E
    end

    subgraph "External Dependencies"
        F
    end

    subgraph "Build System"
        G[CMakeLists.txt]
    end

    G --> A
    G --> B
    G --> C

    style A fill:#e1f5ff
    style D fill:#fff4e1
    style E fill:#fff4e1
    style F fill:#ffe4e1
```

### **Step 1: Setup Project Files**

**CMakeLists.txt:**

```cmake
cmake_minimum_required(VERSION 3.12)
project(LVGL_Windows)

# SDL2 configuration
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

# LVGL configuration
add_definitions(-DLV_CONF_INCLUDE_SIMPLE)

# Source files
file(GLOB_RECURSE LVGL_SOURCES
    lvgl/src/*.c
    lv_drivers/sdl/*.c
)

add_executable(lvgl_app
    main.c
    ${LVGL_SOURCES}
)

target_include_directories(lvgl_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    lvgl
    lv_drivers
)

target_link_libraries(lvgl_app ${SDL2_LIBRARIES})
```

### **Step 2: Configuration File (lv_conf.h)**

```c
#ifndef LV_CONF_H
#define LV_CONF_H

/* Color settings */
#define LV_COLOR_DEPTH          32
#define LV_COLOR_16_SWAP        0

/* Memory settings */
#define LV_MEM_SIZE             (128U * 1024U)

/* Display settings */
#define LV_DISP_DEF_REFR_PERIOD 30      // ms
#define LV_DPI_DEF              100

/* Feature usage */
#define LV_USE_LOG              1
#define LV_USE_PERF_MONITOR     1

/* Fonts - enable what you need */
#define LV_FONT_MONTSERRAT_12   1
#define LV_FONT_MONTSERRAT_14   1
#define LV_FONT_MONTSERRAT_16   1
#define LV_FONT_MONTSERRAT_20   1

/* Widgets - enable what you need */
#define LV_USE_BTN              1
#define LV_USE_LABEL            1
#define LV_USE_IMG              1
#define LV_USE_SLIDER           1
#define LV_USE_DROPDOWN         1
#define LV_USE_CHART            1
#define LV_USE_TEXTAREA         1

#endif /* LV_CONF_H */
```

### **Step 3: Main Application (main.c)**

```c
#include "lvgl/lvgl.h"
#include "lv_drivers/sdl/sdl.h"
#include <stdio.h>

/* Screen resolution */
#define HOR_RES 800
#define VER_RES 480

/* Forward declarations */
static void create_demo_ui(void);
static void btn_event_cb(lv_event_t *e);
static void slider_event_cb(lv_event_t *e);

/* Global label for displaying slider value */
static lv_obj_t *value_label;

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    /* Initialize LVGL */
    lv_init();

    /* Initialize SDL display driver */
    sdl_init();

    /* Create a display */
    lv_display_t *disp = lv_sdl_window_create(HOR_RES, VER_RES);

    /* Create an input device (mouse/touchpad) */
    lv_indev_t *mouse = lv_sdl_mouse_create();
    lv_indev_set_display(mouse, disp);
    lv_indev_set_group(mouse, lv_group_get_default());

    /* Create keyboard input */
    lv_indev_t *kb = lv_sdl_keyboard_create();
    lv_indev_set_display(kb, disp);
    lv_indev_set_group(kb, lv_group_get_default());

    /* Create the UI */
    create_demo_ui();

    /* Main loop */
    while(1) {
        uint32_t delay = lv_timer_handler();
        SDL_Delay(delay);
    }

    return 0;
}

/* Create demo user interface */
static void create_demo_ui(void) {
    /* Set background color */
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x003a57), 0);

    /* Create main container */
    lv_obj_t *cont = lv_obj_create(scr);
    lv_obj_set_size(cont, 500, 350);
    lv_obj_center(cont);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_border_width(cont, 2, 0);
    lv_obj_set_style_border_color(cont, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_radius(cont, 10, 0);

    /* Title */
    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "LVGL on Windows Demo");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2196F3), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    /* Button 1 */
    lv_obj_t *btn1 = lv_btn_create(cont);
    lv_obj_set_size(btn1, 140, 50);
    lv_obj_align(btn1, LV_ALIGN_CENTER, -80, -40);
    lv_obj_set_style_bg_color(btn1, lv_color_hex(0x4CAF50), 0);
    lv_obj_add_event_cb(btn1, btn_event_cb, LV_EVENT_CLICKED, "Button 1");

    lv_obj_t *label1 = lv_label_create(btn1);
    lv_label_set_text(label1, "Click Me!");
    lv_obj_center(label1);

    /* Button 2 */
    lv_obj_t *btn2 = lv_btn_create(cont);
    lv_obj_set_size(btn2, 140, 50);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 80, -40);
    lv_obj_set_style_bg_color(btn2, lv_color_hex(0xFF9800), 0);
    lv_obj_add_event_cb(btn2, btn_event_cb, LV_EVENT_CLICKED, "Button 2");

    lv_obj_t *label2 = lv_label_create(btn2);
    lv_label_set_text(label2, "Press Here");
    lv_obj_center(label2);

    /* Slider */
    lv_obj_t *slider = lv_slider_create(cont);
    lv_obj_set_width(slider, 300);
    lv_obj_align(slider, LV_ALIGN_CENTER, 0, 50);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, 50, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x2196F3), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x2196F3), LV_PART_KNOB);
    lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* Slider label */
    lv_obj_t *slider_label = lv_label_create(cont);
    lv_label_set_text(slider_label, "Adjust Value:");
    lv_obj_align(slider_label, LV_ALIGN_CENTER, 0, 20);

    /* Value display */
    value_label = lv_label_create(cont);
    lv_label_set_text(value_label, "Value: 50");
    lv_obj_set_style_text_font(value_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(value_label, lv_color_hex(0x2196F3), 0);
    lv_obj_align(value_label, LV_ALIGN_CENTER, 0, 100);

    /* Checkbox */
    lv_obj_t *cb = lv_checkbox_create(cont);
    lv_checkbox_set_text(cb, "Enable Feature");
    lv_obj_align(cb, LV_ALIGN_BOTTOM_LEFT, 20, -20);

    /* Info label */
    lv_obj_t *info = lv_label_create(cont);
    lv_label_set_text(info, "Running on Windows with SDL2");
    lv_obj_set_style_text_color(info, lv_color_hex(0x666666), 0);
    lv_obj_align(info, LV_ALIGN_BOTTOM_MID, 0, -20);
}

/* Button click event handler */
static void btn_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    const char *btn_name = (const char *)lv_event_get_user_data(e);

    if(code == LV_EVENT_CLICKED) {
        printf("%s was clicked!\n", btn_name);

        /* Create a message box */
        lv_obj_t *mbox = lv_msgbox_create(NULL, "Notification",
                                          btn_name, NULL, true);
        lv_obj_center(mbox);
    }
}

/* Slider change event handler */
static void slider_event_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);

    /* Update label */
    lv_label_set_text_fmt(value_label, "Value: %d", (int)value);

    printf("Slider value changed to: %d\n", (int)value);
}
```

---

## **Method 3: Quick Start with Pre-built Simulator**

### **Using LVGL Simulator**

1. **Download**: https://github.com/lvgl/lv_sim_visual_studio
2. **Extract** the archive
3. **Open** `LVGL.Simulator.sln` in Visual Studio
4. **Build** and **Run** (F5)

### **Modify the Demo**

Edit `lv_demo.c` or create your own UI in the `main()` function:

```c
void lv_demo_widgets(void) {
    // Your custom UI code here
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "Hello from Windows!");
    lv_obj_center(label);
}
```

---

## **Build and Run**

### **Using Visual Studio:**

1. Open the `.sln` file
2. Press F7 to build
3. Press F5 to run

### **Using CMake:**

```bash
mkdir build
cd build
cmake ..
cmake --build .
.\lvgl_app.exe
```

### **Using MinGW:**

```bash
gcc -o lvgl_app.exe main.c lvgl/src/**/*.c lv_drivers/sdl/*.c \
    -I. -Ilvgl -Ilv_drivers \
    -lSDL2 -lSDL2main -DLV_CONF_INCLUDE_SIMPLE
```

---

## **Troubleshooting**

### **SDL2 not found:**

- Download SDL2 from https://www.libsdl.org/download-2.0.php
- Extract to `C:\SDL2`
- Add to system PATH or specify in CMake

### **Compilation errors:**

- Ensure `lv_conf.h` is in the include path
- Check that all LVGL source files are compiled
- Verify SDL2 library is linked

### **Window doesn't appear:**

- Check console for error messages
- Ensure SDL2.dll is in the same directory as executable
- Try running as administrator

---

## **Next Steps**

1. **Modify the UI** - Change colors, add widgets, create animations
2. **Add Images** - Use LVGL's image converter tool
3. **Create Multiple Screens** - Implement navigation between screens
4. **Add Touch Support** - Test with touchscreen displays
5. **Optimize Performance** - Monitor FPS and memory usage

---

## **Resources**

- SDL2 Setup: https://lazyfoo.net/tutorials/SDL/
- LVGL Simulator: https://github.com/lvgl/lv_port_win_visual_studio
- LVGL Docs: https://docs.lvgl.io/master/get-started/platforms/pc-simulator.html
