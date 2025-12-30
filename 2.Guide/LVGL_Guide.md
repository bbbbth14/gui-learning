# LVGL GUI Development Guide

## **LVGL Architecture Overview**

```mermaid
graph TB
    subgraph "Your Application"
        A[main.c]
        A --> B[Create Widgets]
        A --> C[Set Styles]
        A --> D[Handle Events]
    end

    subgraph "LVGL Core"
        B --> E[Widget Layer<br/>Button, Label, Slider]
        C --> F[Style Engine<br/>Colors, Fonts, Effects]
        D --> G[Event System<br/>Callbacks]
        E --> H[Drawing Engine]
        F --> H
        G --> H
        H --> I[Display Buffer]
    end

    subgraph "Hardware Abstraction"
        I --> J[Display Driver<br/>flush_cb]
        K[Input Driver<br/>read_cb] --> G
        L[Tick Timer<br/>lv_tick_inc] --> M[Timer Handler<br/>lv_timer_handler]
        M --> E
    end

    J --> N[Physical Display<br/>LCD/Monitor]
    K --> O[Input Device<br/>Touch/Mouse/Keyboard]

    style A fill:#e1f5ff
    style E fill:#fff4e1
    style H fill:#f0e1ff
    style N fill:#e8f5e9
    style O fill:#e8f5e9
```

---

## **1. LVGL Basics**

LVGL is a free, open-source embedded graphics library for creating beautiful UIs with minimal resources. It's designed for microcontrollers and embedded systems.

**Key Features:**

- Rich widgets (buttons, charts, lists, sliders, etc.)
- Advanced graphics (animations, anti-aliasing, opacity)
- Multi-language support
- Small memory footprint
- Portable (works with any display and input device)

---

## **2. Project Structure**

```
project/
├── lvgl/                 # LVGL library source
├── lv_conf.h            # LVGL configuration file
├── lv_drivers/          # Display and input drivers
└── main.c               # Your application code
```

---

## **3. Basic Setup**

### **Step 1: Configure LVGL (lv_conf.h)**

```c
#define LV_COLOR_DEPTH 16        // Color depth (1/8/16/32)
#define LV_HOR_RES_MAX 800       // Horizontal resolution
#define LV_VER_RES_MAX 480       // Vertical resolution
#define LV_USE_LOG 1             // Enable logging
#define LV_FONT_MONTSERRAT_14 1  // Enable fonts
```

### **Step 2: Initialize LVGL**

```c
#include "lvgl/lvgl.h"

int main(void) {
    lv_init();

    // Initialize your display driver
    lv_display_t *display = lv_display_create(800, 480);

    // Set display callbacks
    lv_display_set_flush_cb(display, my_flush_cb);

    // Initialize input device (touchscreen/mouse)
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_input_read);

    // Create your UI
    create_ui();

    // Main loop
    while(1) {
        lv_timer_handler();  // Handle LVGL tasks
        delay_ms(5);
    }
}
```

---

## **4. Creating Widgets**

### **Button Example:**

```c
void create_button_example(void) {
    // Create a button on the screen
    lv_obj_t *btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);

    // Add label to button
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, "Click Me");
    lv_obj_center(label);
}

// Event handler
static void btn_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
        LV_LOG_USER("Button clicked");
    }
}
```

### **Label Example:**

```c
lv_obj_t *label = lv_label_create(lv_scr_act());
lv_label_set_text(label, "Hello LVGL!");
lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 20);
```

### **Slider Example:**

```c
lv_obj_t *slider = lv_slider_create(lv_scr_act());
lv_obj_set_width(slider, 200);
lv_obj_align(slider, LV_ALIGN_CENTER, 0, 0);
lv_slider_set_range(slider, 0, 100);
lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

static void slider_event_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    printf("Slider value: %d\n", value);
}
```

---

## **5. Styling**

```c
// Create a style
static lv_style_t style_btn;
lv_style_init(&style_btn);
lv_style_set_bg_color(&style_btn, lv_color_hex(0x2196F3));
lv_style_set_border_width(&style_btn, 2);
lv_style_set_border_color(&style_btn, lv_color_hex(0x1976D2));
lv_style_set_radius(&style_btn, 10);

// Apply style to button
lv_obj_t *btn = lv_btn_create(lv_scr_act());
lv_obj_add_style(btn, &style_btn, 0);
```

---

## **6. Common Widgets**

| Widget                 | Function  | Use Case           |
| ---------------------- | --------- | ------------------ |
| `lv_btn_create()`      | Button    | Clickable actions  |
| `lv_label_create()`    | Label     | Display text       |
| `lv_slider_create()`   | Slider    | Adjust values      |
| `lv_dropdown_create()` | Dropdown  | Select from list   |
| `lv_chart_create()`    | Chart     | Data visualization |
| `lv_table_create()`    | Table     | Tabular data       |
| `lv_textarea_create()` | Text Area | Text input         |
| `lv_checkbox_create()` | Checkbox  | Boolean selection  |
| `lv_arc_create()`      | Arc       | Circular progress  |
| `lv_img_create()`      | Image     | Display images     |

---

## **7. Layouts**

### **Flex Layout:**

```c
lv_obj_t *cont = lv_obj_create(lv_scr_act());
lv_obj_set_size(cont, 300, 200);
lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY,
                           LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);

// Add items that will be arranged by flex
for(int i = 0; i < 3; i++) {
    lv_obj_t *btn = lv_btn_create(cont);
    lv_obj_set_size(btn, 70, 50);
}
```

### **Grid Layout:**

```c
static lv_coord_t col_dsc[] = {100, 100, 100, LV_GRID_TEMPLATE_LAST};
static lv_coord_t row_dsc[] = {50, 50, 50, LV_GRID_TEMPLATE_LAST};

lv_obj_t *cont = lv_obj_create(lv_scr_act());
lv_obj_set_grid_dsc_array(cont, col_dsc, row_dsc);

// Place items in grid
lv_obj_t *obj = lv_obj_create(cont);
lv_obj_set_grid_cell(obj, LV_GRID_ALIGN_STRETCH, 0, 1,
                          LV_GRID_ALIGN_STRETCH, 0, 1);
```

---

## **8. Screens & Navigation**

```c
// Create multiple screens
lv_obj_t *screen1 = lv_obj_create(NULL);
lv_obj_t *screen2 = lv_obj_create(NULL);

// Add content to screen1
lv_obj_t *btn = lv_btn_create(screen1);
lv_obj_add_event_cb(btn, switch_screen_cb, LV_EVENT_CLICKED, screen2);

// Switch screens
static void switch_screen_cb(lv_event_t *e) {
    lv_obj_t *target_screen = lv_event_get_user_data(e);
    lv_scr_load_anim(target_screen, LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
}
```

---

## **9. Animations**

```c
lv_anim_t anim;
lv_anim_init(&anim);
lv_anim_set_var(&anim, obj);
lv_anim_set_values(&anim, 0, 200);
lv_anim_set_time(&anim, 1000);
lv_anim_set_exec_cb(&anim, (lv_anim_exec_xcb_t)lv_obj_set_x);
lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
lv_anim_start(&anim);
```

---

## **10. Best Practices**

1. **Memory Management**: Use `lv_obj_del()` to delete objects when not needed
2. **Optimize Refresh**: Use `lv_obj_invalidate()` instead of full screen refresh
3. **Use Themes**: Apply consistent styling with `lv_theme_default_init()`
4. **Event Handling**: Use event callbacks efficiently
5. **Font Management**: Only enable fonts you need in lv_conf.h
6. **Buffer Size**: Adjust display buffer size for performance vs memory tradeoff

---

## **11. Complete Example**

```c
#include "lvgl/lvgl.h"

static void create_demo_ui(void) {
    // Create a container
    lv_obj_t *cont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(cont, 400, 300);
    lv_obj_center(cont);

    // Title label
    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "LVGL Demo");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // Button
    lv_obj_t *btn = lv_btn_create(cont);
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, -30);

    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Press");
    lv_obj_center(btn_label);

    // Slider
    lv_obj_t *slider = lv_slider_create(cont);
    lv_obj_set_width(slider, 200);
    lv_obj_align(slider, LV_ALIGN_CENTER, 0, 40);

    // Value label
    lv_obj_t *value_label = lv_label_create(cont);
    lv_label_set_text(value_label, "Value: 0");
    lv_obj_align(value_label, LV_ALIGN_CENTER, 0, 80);
}
```

---

## **12. LVGL v8 API Reference**

### **12.1 Core Initialization**

#### Functions

- `lv_init()` - Initialize LVGL
- `lv_tick_inc(uint32_t ms)` - Feed elapsed time to timer system (CRITICAL!)
- `lv_timer_handler()` - Handle LVGL tasks, must be called periodically

---

### **12.2 Display & Buffers**

#### Structures

- `lv_disp_draw_buf_t` - Display draw buffer
- `lv_disp_drv_t` - Display driver
- `lv_disp_t` - Display object

#### Functions

- `lv_disp_draw_buf_init()` - Initialize draw buffer
- `lv_disp_drv_init()` - Initialize display driver
- `lv_disp_drv_register()` - Register display driver
- `lv_disp_get_scr_act()` - Get active screen
- `lv_scr_act()` - Get active screen (shorthand)
- `lv_scr_load()` - Load a screen
- `lv_scr_load_anim()` - Load screen with animation

---

### **12.3 Input Devices**

#### Structures

- `lv_indev_drv_t` - Input device driver
- `lv_indev_data_t` - Input device data
- `lv_indev_t` - Input device object

#### Enums

- `lv_indev_type_t` - Input device types:
  - `LV_INDEV_TYPE_POINTER` - Mouse/touchscreen
  - `LV_INDEV_TYPE_KEYPAD` - Keyboard
  - `LV_INDEV_TYPE_BUTTON` - External buttons
  - `LV_INDEV_TYPE_ENCODER` - Rotary encoder

#### Functions

- `lv_indev_drv_init()` - Initialize input driver
- `lv_indev_drv_register()` - Register input driver
- `lv_indev_get_act()` - Get currently processed input device

---

### **12.4 Objects (Widgets) - Base Functions**

#### Creation & Deletion

- `lv_obj_create(parent)` - Create base object/container
- `lv_obj_del(obj)` - Delete object
- `lv_obj_clean(obj)` - Delete all children
- `lv_obj_set_parent(obj, parent)` - Change parent

#### Size & Position

- `lv_obj_set_size(obj, w, h)` - Set width and height
- `lv_obj_set_width(obj, w)` - Set width only
- `lv_obj_set_height(obj, h)` - Set height only
- `lv_obj_set_pos(obj, x, y)` - Set position
- `lv_obj_set_x(obj, x)` - Set X coordinate
- `lv_obj_set_y(obj, y)` - Set Y coordinate
- `lv_obj_align(obj, align, x_ofs, y_ofs)` - Align object
- `lv_obj_center(obj)` - Center object
- `lv_obj_get_width(obj)` - Get width
- `lv_obj_get_height(obj)` - Get height

#### Alignment Constants

- `LV_ALIGN_CENTER` - Center
- `LV_ALIGN_TOP_LEFT`, `LV_ALIGN_TOP_MID`, `LV_ALIGN_TOP_RIGHT` - Top row
- `LV_ALIGN_BOTTOM_LEFT`, `LV_ALIGN_BOTTOM_MID`, `LV_ALIGN_BOTTOM_RIGHT` - Bottom row
- `LV_ALIGN_LEFT_MID`, `LV_ALIGN_RIGHT_MID` - Middle sides

#### Visibility & State

- `lv_obj_add_flag(obj, flag)` - Add flag
- `lv_obj_clear_flag(obj, flag)` - Clear flag
- `lv_obj_has_flag(obj, flag)` - Check if flag is set
- `lv_obj_add_state(obj, state)` - Add state
- `lv_obj_clear_state(obj, state)` - Clear state

#### Common Flags

- `LV_OBJ_FLAG_HIDDEN` - Object is hidden
- `LV_OBJ_FLAG_CLICKABLE` - Object is clickable
- `LV_OBJ_FLAG_SCROLLABLE` - Object is scrollable
- `LV_OBJ_FLAG_CHECKABLE` - Object is checkable

#### Common States

- `LV_STATE_DEFAULT` - Normal state
- `LV_STATE_CHECKED` - Toggled/checked state
- `LV_STATE_FOCUSED` - Focused via keypad/encoder
- `LV_STATE_PRESSED` - Being pressed
- `LV_STATE_DISABLED` - Disabled state
- `LV_STATE_EDITED` - Edit by encoder

---

### **12.5 Styling**

#### Style Structure

- `lv_style_t` - Style object

#### Style Functions

- `lv_style_init(style)` - Initialize style
- `lv_style_reset(style)` - Reset style to default
- `lv_obj_add_style(obj, style, selector)` - Add style to object
- `lv_obj_remove_style(obj, style, selector)` - Remove style from object

#### Direct Style Setters (Inline Styles)

- `lv_obj_set_style_bg_color(obj, color, selector)` - Background color
- `lv_obj_set_style_bg_opa(obj, opa, selector)` - Background opacity (0-255)
- `lv_obj_set_style_border_color(obj, color, selector)` - Border color
- `lv_obj_set_style_border_width(obj, width, selector)` - Border width
- `lv_obj_set_style_radius(obj, radius, selector)` - Corner radius
- `lv_obj_set_style_shadow_width(obj, width, selector)` - Shadow width
- `lv_obj_set_style_shadow_color(obj, color, selector)` - Shadow color
- `lv_obj_set_style_text_color(obj, color, selector)` - Text color
- `lv_obj_set_style_text_font(obj, font, selector)` - Text font
- `lv_obj_set_style_pad_all(obj, pad, selector)` - Padding all sides
- `lv_obj_set_style_pad_top(obj, pad, selector)` - Top padding
- `lv_obj_set_style_pad_bottom(obj, pad, selector)` - Bottom padding
- `lv_obj_set_style_pad_left(obj, pad, selector)` - Left padding
- `lv_obj_set_style_pad_right(obj, pad, selector)` - Right padding

#### Style Parts (Selectors)

- `LV_PART_MAIN` - Main part of the object
- `LV_PART_SCROLLBAR` - Scrollbar
- `LV_PART_INDICATOR` - Indicator (slider, bar, switch, etc.)
- `LV_PART_KNOB` - Knob (slider, arc, etc.)
- `LV_PART_SELECTED` - Selected part
- `LV_PART_ITEMS` - Items (list, dropdown, roller)
- `LV_PART_TICKS` - Ticks (scale, chart)
- `LV_PART_CURSOR` - Cursor (textarea)

---

### **12.6 Colors & Fonts**

#### Color Functions

- `lv_color_hex(uint32_t hex)` - Create color from hex value (e.g., 0xFF0000 for red)
- `lv_color_make(r, g, b)` - Create color from RGB values
- `lv_color_white()` - White color
- `lv_color_black()` - Black color
- `lv_palette_main(palette)` - Get main palette color
- `lv_palette_lighten(palette, level)` - Get lightened palette color

#### Color Palettes

- `LV_PALETTE_RED`, `LV_PALETTE_PINK`, `LV_PALETTE_PURPLE`
- `LV_PALETTE_DEEP_PURPLE`, `LV_PALETTE_INDIGO`, `LV_PALETTE_BLUE`
- `LV_PALETTE_LIGHT_BLUE`, `LV_PALETTE_CYAN`, `LV_PALETTE_TEAL`
- `LV_PALETTE_GREEN`, `LV_PALETTE_LIGHT_GREEN`, `LV_PALETTE_LIME`
- `LV_PALETTE_YELLOW`, `LV_PALETTE_AMBER`, `LV_PALETTE_ORANGE`
- `LV_PALETTE_DEEP_ORANGE`, `LV_PALETTE_BROWN`, `LV_PALETTE_BLUE_GREY`, `LV_PALETTE_GREY`

#### Built-in Fonts (Montserrat)

- `lv_font_montserrat_8`, `lv_font_montserrat_10`, `lv_font_montserrat_12`
- `lv_font_montserrat_14`, `lv_font_montserrat_16`, `lv_font_montserrat_18`
- `lv_font_montserrat_20`, `lv_font_montserrat_22`, `lv_font_montserrat_24`
- `lv_font_montserrat_26`, `lv_font_montserrat_28`, `lv_font_montserrat_30`
- `lv_font_montserrat_32`, `lv_font_montserrat_34`, `lv_font_montserrat_36`

_Note: Fonts must be enabled in lv_conf.h before use_

---

### **12.7 Events**

#### Event Structure

- `lv_event_t` - Event object (passed to event callbacks)

#### Common Event Codes

- `LV_EVENT_PRESSED` - Object has been pressed
- `LV_EVENT_RELEASED` - Object has been released
- `LV_EVENT_CLICKED` - Object has been clicked
- `LV_EVENT_VALUE_CHANGED` - Object's value changed (slider, checkbox, etc.)
- `LV_EVENT_READY` - Process has finished
- `LV_EVENT_FOCUSED` - Object gained focus
- `LV_EVENT_DEFOCUSED` - Object lost focus
- `LV_EVENT_DELETE` - Object is being deleted
- `LV_EVENT_DRAW_MAIN` - Drawing the main part
- `LV_EVENT_DRAW_POST` - Drawing post event
- `LV_EVENT_ALL` - Special value for all events

#### Event Functions

- `lv_obj_add_event_cb(obj, cb, filter, user_data)` - Add event callback
- `lv_obj_remove_event_cb(obj, cb)` - Remove event callback
- `lv_event_get_code(e)` - Get event code
- `lv_event_get_target(e)` - Get target object
- `lv_event_get_user_data(e)` - Get user data passed to callback
- `lv_event_send(obj, code, param)` - Send event manually

---

### **12.8 Common Widgets**

#### Label

- `lv_label_create(parent)` - Create label
- `lv_label_set_text(label, text)` - Set static text
- `lv_label_set_text_fmt(label, fmt, ...)` - Set formatted text (like printf)
- `lv_label_get_text(label)` - Get text content

#### Button

- `lv_btn_create(parent)` - Create button (container that can be pressed)

#### Slider

- `lv_slider_create(parent)` - Create slider
- `lv_slider_set_value(slider, value, anim)` - Set value (LV_ANIM_ON/OFF)
- `lv_slider_get_value(slider)` - Get current value
- `lv_slider_set_range(slider, min, max)` - Set min/max range

#### Bar (Progress Bar)

- `lv_bar_create(parent)` - Create bar
- `lv_bar_set_value(bar, value, anim)` - Set value
- `lv_bar_set_range(bar, min, max)` - Set range

#### Checkbox

- `lv_checkbox_create(parent)` - Create checkbox
- `lv_checkbox_set_text(cb, text)` - Set label text
- `lv_obj_add_state(cb, LV_STATE_CHECKED)` - Check the checkbox
- `lv_obj_clear_state(cb, LV_STATE_CHECKED)` - Uncheck the checkbox

#### Dropdown

- `lv_dropdown_create(parent)` - Create dropdown
- `lv_dropdown_set_options(dd, options)` - Set options ("Opt1\nOpt2\nOpt3")
- `lv_dropdown_get_selected(dd)` - Get selected index
- `lv_dropdown_set_selected(dd, idx)` - Set selected by index

#### Text Area

- `lv_textarea_create(parent)` - Create text area
- `lv_textarea_set_text(ta, text)` - Set text
- `lv_textarea_get_text(ta)` - Get text
- `lv_textarea_set_placeholder_text(ta, text)` - Set placeholder
- `lv_textarea_add_char(ta, c)` - Add character
- `lv_textarea_del_char(ta)` - Delete character

#### Arc (Circular Progress/Selector)

- `lv_arc_create(parent)` - Create arc
- `lv_arc_set_value(arc, value)` - Set value
- `lv_arc_get_value(arc)` - Get value
- `lv_arc_set_range(arc, min, max)` - Set range
- `lv_arc_set_angles(arc, start, end)` - Set start/end angles

#### Switch

- `lv_switch_create(parent)` - Create switch (toggle)

#### Image

- `lv_img_create(parent)` - Create image
- `lv_img_set_src(img, src)` - Set image source

#### Canvas

- `lv_canvas_create(parent)` - Create canvas
- `lv_canvas_set_buffer(canvas, buf, w, h, cf)` - Set buffer
- `lv_canvas_set_px(canvas, x, y, color)` - Set pixel color

#### Chart

- `lv_chart_create(parent)` - Create chart
- `lv_chart_set_type(chart, type)` - Set chart type
- `lv_chart_add_series(chart, color, axis)` - Add data series
- `lv_chart_set_next_value(chart, series, value)` - Add next value

#### Message Box

- `lv_msgbox_create(parent, title, txt, btns, close_btn)` - Create message box
  - `btns` - Array of button texts, e.g., `{"OK", "Cancel", ""}`

#### Table

- `lv_table_create(parent)` - Create table
- `lv_table_set_cell_value(table, row, col, txt)` - Set cell text
- `lv_table_set_row_cnt(table, cnt)` - Set row count
- `lv_table_set_col_cnt(table, cnt)` - Set column count

#### Spinner (Loading Indicator)

- `lv_spinner_create(parent, speed, arc_len)` - Create spinner

#### Roller (Scroll Selector)

- `lv_roller_create(parent)` - Create roller
- `lv_roller_set_options(roller, options, mode)` - Set options

---

### **12.9 Layouts**

#### Flex Layout

- `lv_obj_set_layout(obj, LV_LAYOUT_FLEX)` - Enable flex layout
- `lv_obj_set_flex_flow(obj, flow)` - Set flex direction
- `lv_obj_set_flex_align(obj, main, cross, track)` - Set alignment

#### Flex Flow Types

- `LV_FLEX_FLOW_ROW` - Horizontal left to right
- `LV_FLEX_FLOW_COLUMN` - Vertical top to bottom
- `LV_FLEX_FLOW_ROW_WRAP` - Row with wrapping
- `LV_FLEX_FLOW_COLUMN_WRAP` - Column with wrapping
- `LV_FLEX_FLOW_ROW_REVERSE` - Right to left
- `LV_FLEX_FLOW_COLUMN_REVERSE` - Bottom to top

#### Flex Align Types

- `LV_FLEX_ALIGN_START` - Align to start
- `LV_FLEX_ALIGN_END` - Align to end
- `LV_FLEX_ALIGN_CENTER` - Center align
- `LV_FLEX_ALIGN_SPACE_EVENLY` - Equal space around items
- `LV_FLEX_ALIGN_SPACE_AROUND` - Space around each item
- `LV_FLEX_ALIGN_SPACE_BETWEEN` - Space between items

#### Grid Layout

- `lv_obj_set_layout(obj, LV_LAYOUT_GRID)` - Enable grid layout
- `lv_obj_set_grid_dsc_array(obj, col_dsc, row_dsc)` - Set column/row templates
- `lv_obj_set_grid_cell(obj, col_align, col_pos, col_span, row_align, row_pos, row_span)` - Position in grid

---

### **12.10 Animations**

#### Animation Structure

- `lv_anim_t` - Animation descriptor

#### Animation Functions

- `lv_anim_init(anim)` - Initialize animation
- `lv_anim_set_var(anim, var)` - Set animated object
- `lv_anim_set_exec_cb(anim, cb)` - Set execution callback
- `lv_anim_set_time(anim, duration)` - Set duration in ms
- `lv_anim_set_values(anim, start, end)` - Set start/end values
- `lv_anim_set_path_cb(anim, path)` - Set easing function
- `lv_anim_set_ready_cb(anim, cb)` - Set ready callback
- `lv_anim_set_repeat_count(anim, cnt)` - Set repeat count
- `lv_anim_start(anim)` - Start animation
- `lv_anim_del(var, exec_cb)` - Delete animation

#### Animation Paths (Easing)

- `lv_anim_path_linear` - Linear motion
- `lv_anim_path_ease_in` - Slow start
- `lv_anim_path_ease_out` - Slow end
- `lv_anim_path_ease_in_out` - Slow start and end
- `lv_anim_path_overshoot` - Overshoot target
- `lv_anim_path_bounce` - Bounce effect

#### Animation Constants

- `LV_ANIM_OFF` - No animation
- `LV_ANIM_ON` - With animation
- `LV_ANIM_REPEAT_INFINITE` - Infinite repeat

---

### **12.11 Timers**

#### Timer Structure

- `lv_timer_t` - Timer object

#### Timer Functions

- `lv_timer_create(cb, period, user_data)` - Create timer (period in ms)
- `lv_timer_del(timer)` - Delete timer
- `lv_timer_pause(timer)` - Pause timer
- `lv_timer_resume(timer)` - Resume timer
- `lv_timer_set_period(timer, period)` - Change period
- `lv_timer_ready(timer)` - Make timer run on next lv_timer_handler()
- `lv_timer_reset(timer)` - Reset timer countdown

---

### **12.12 Groups (Keyboard Navigation)**

#### Functions

- `lv_group_create()` - Create group
- `lv_group_add_obj(group, obj)` - Add object to group
- `lv_group_remove_obj(obj)` - Remove object from group
- `lv_group_focus_next(group)` - Focus next object
- `lv_group_focus_prev(group)` - Focus previous object
- `lv_group_focus_obj(obj)` - Focus specific object
- `lv_indev_set_group(indev, group)` - Assign group to input device

---

### **12.13 Utility Functions**

#### String Formatting

- `lv_snprintf(buf, len, fmt, ...)` - Safe snprintf

#### Memory

- `lv_mem_alloc(size)` - Allocate memory from LVGL's pool
- `lv_mem_free(ptr)` - Free memory
- `lv_mem_realloc(ptr, size)` - Reallocate memory
- `lv_memcpy(dst, src, len)` - Copy memory
- `lv_memset(dst, val, len)` - Set memory

#### Math Macros

- `LV_MIN(a, b)` - Minimum of two values
- `LV_MAX(a, b)` - Maximum of two values
- `LV_CLAMP(min, val, max)` - Clamp value between min and max
- `LV_ABS(x)` - Absolute value

---

### **12.14 Quick Reference Example**

```c
// Complete widget creation pattern
void create_styled_button(void) {
    // 1. Create widget
    lv_obj_t *btn = lv_btn_create(lv_scr_act());

    // 2. Set size and position
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 0);

    // 3. Style the widget
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x1976D2), LV_STATE_PRESSED);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_shadow_width(btn, 10, 0);

    // 4. Add event handler
    lv_obj_add_event_cb(btn, btn_click_handler, LV_EVENT_CLICKED, NULL);

    // 5. Add child widgets (label)
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, "Click Me");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_center(label);
}

// Event handler
static void btn_click_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        printf("Button clicked!\n");
    }
}
```

---

## **Resources**

- **Official Docs**: https://docs.lvgl.io
- **API Documentation**: https://docs.lvgl.io/8.3/
- **Examples**: https://github.com/lvgl/lvgl/tree/master/examples
- **Simulator**: Test on PC before deploying to hardware
- **SquareLine Studio**: GUI designer tool for LVGL
- **Forum**: https://forum.lvgl.io/
