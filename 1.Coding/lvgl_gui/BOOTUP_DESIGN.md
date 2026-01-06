# Bootup System - Detailed Design Specification

## Document Information

- **Version**: 3.0
- **Date**: December 31, 2025
- **Status**: C++ Implementation Complete
- **Language**: C++11 with C library compatibility
- **Architecture**: Modular Multi-File Design with OOP Support

## Table of Contents

1. [System Overview](#system-overview)
2. [Architecture](#architecture)
3. [C++ Implementation Details](#c-implementation-details)
4. [Boot Sequences](#boot-sequences)
5. [Module Specifications](#module-specifications)
6. [API Reference](#api-reference)
7. [Data Flow](#data-flow)
8. [Screen Specifications](#screen-specifications)
9. [State Machines](#state-machines)
10. [Timing & Performance](#timing--performance)
11. [Testing & Validation](#testing--validation)

---

## System Overview

The bootup system implements **three distinct sequences** in modern C++:

- **First-Time Boot** (BIEN-06-01-xx): 3-stage initialization with setup guide entry
- **Subsequent Boot** (BIEN-08-02-xx): 10-stage returning user sequence
- **Legacy Normal Boot**: Deprecated simple progress bar (kept for reference)

### Design Goals

1. **Clear User Guidance**: Distinct visual feedback for first-time vs. returning users
2. **Progressive Disclosure**: Information presented when needed, not overwhelming
3. **Safety First**: Critical safety information mandatory for first-time users
4. **Persistent State**: Boot status maintained across application restarts
5. **Modular Design**: Clean separation of concerns across multiple source files
6. **C++ Best Practices**: Modern C++11 with RAII, singleton pattern, and proper encapsulation
7. **C Library Compatibility**: Seamless integration with LVGL (C library) via extern "C"
8. **Extensibility**: Easy to add new boot stages or modify existing ones

### Key Features

- ✅ **C++11 Implementation**: Modern C++ with backward C compatibility
- ✅ **AppConfig Singleton**: Centralized configuration and state management
- ✅ **Extern "C" Linkage**: Proper interfacing with LVGL and SDL2 libraries
- ✅ File-based boot detection (`first_boot_complete.flag`)
- ✅ Automatic stage transitions with configurable delays
- ✅ Complete setup guide integration (9 configuration screens)
- ✅ Comprehensive subsequent boot flow (10 information screens)
- ✅ Visual feedback with progress bars, spinners, and countdowns
- ✅ Clean LVGL object lifecycle management (no memory leaks)
- ✅ Comprehensive OOP design documentation

---

## Architecture

### Modular File Structure (C++)

The bootup system is distributed across specialized C++ modules:

```
bootup/
├── AppConfig.h/cpp     - Singleton configuration class (NEW)
├── common.h            - Shared enums, type definitions
├── bootup.h/cpp        - First-time boot (BIEN-06-01-xx)
├── setup_guide.h/cpp   - Setup guide (BIEN-04-01-xx)
├── subsequent_boot.h/cpp - Subsequent boot (BIEN-08-02-xx)
├── main_ui.h/cpp       - Main screen (transition target)
└── main.cpp            - Application entry point
```

### Module Responsibilities

| Module              | Language | Responsibility           | Lines of Code | Key Functions                                  |
| ------------------- | -------- | ------------------------ | ------------- | ---------------------------------------------- |
| **AppConfig**       | C++      | Global state management  | 175           | Singleton pattern, getters/setters             |
| **common**          | C++      | Type definitions, enums  | 100           | Bootup states, stage enumerations              |
| **bootup**          | C++      | First-time boot sequence | 393           | `bootup_manager_init()`, BIEN-06-01-xx screens |
| **setup_guide**     | C++      | Configuration wizard     | 746           | 9 setup screens, navigation, reboot            |
| **subsequent_boot** | C++      | Returning user flow      | 477           | 10 subsequent screens, timer                   |
| **main_ui**         | C++      | Application UI           | 324           | Main screen, panels, clock                     |
| **main**            | C++      | Entry point              | 75            | LVGL/SDL init, main loop                       |

### Dependency Graph

```mermaid
graph TB
    Main[main.cpp] --> AppConfig[AppConfig.h]
    Main --> Bootup[bootup.h]

    Bootup --> AppConfig
    Bootup --> Common[common.h]
    Bootup --> Setup[setup_guide.h]
    Bootup --> Subsequent[subsequent_boot.h]
    Bootup --> MainUI[main_ui.h]

    Setup --> AppConfig
    Setup --> Common
    Setup --> MainUI

    Subsequent --> AppConfig
    Subsequent --> Common
    Subsequent --> MainUI

    MainUI --> AppConfig
    MainUI --> Common

    style AppConfig fill:#90EE90
    style Main fill:#87CEEB

    style Main fill:#1a1a2e,color:#fff
    style Common fill:#16c79a,color:#000
    style Bootup fill:#00d9ff,color:#000
    style Setup fill:#ffaa00,color:#000
    style Subsequent fill:#2196F3,color:#fff
    style MainUI fill:#9C27B0,color:#fff
```

---

## C++ Implementation Details

### Language Migration Strategy

The codebase has been migrated from C to C++11 while maintaining compatibility with C libraries (LVGL and SDL2).

#### Compilation Configuration

**CMakeLists.txt:**

```cmake
project(LVGL_VSCode_Demo CXX C)  # Both C++ and C compilers
set(CMAKE_CXX_STANDARD 11)        # C++11 for application
set(CMAKE_C_STANDARD 11)          # C11 for LVGL/SDL libraries

add_executable(lvgl_demo
    main.cpp               # C++ application code
    AppConfig.cpp          # C++ singleton class
    bootup.cpp             # C++ with C-style functions
    setup_guide.cpp        # C++ with C-style functions
    subsequent_boot.cpp    # C++ with C-style functions
    main_ui.cpp            # C++ with C-style functions
    ${LVGL_SOURCES}        # C library files (.c)
    ${DRIVER_SOURCES}      # C library files (.c)
)
```

#### Extern "C" Linkage

All header files use `extern "C"` blocks for C library compatibility:

**Header Pattern:**

```cpp
#ifndef BOOTUP_H
#define BOOTUP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"  // C library
#include "common.h"      // Type definitions

// Function declarations
void bootup_manager_init(void);
bool is_first_boot(void);

#ifdef __cplusplus
}
#endif

#endif /* BOOTUP_H */
```

**Implementation Pattern:**

```cpp
// bootup.cpp - compiled as C++, callable from C
#include "bootup.h"
#include "common.h"
// ... other includes

void bootup_manager_init(void)  // C-linkage function
{
    // C++ code with C LVGL calls
    if (is_first_boot()) {
        create_booting_notification_screen();
        lv_timer_create(first_boot_stage_timer, 100, NULL);
    }
}
```

### AppConfig Singleton Class

**Purpose**: Centralized configuration and state management using singleton pattern

**Class Definition (AppConfig.h):**

```cpp
class AppConfig
{
public:
    // Singleton access (no constructor allowed externally)
    static AppConfig& getInstance();

    // Destructor
    ~AppConfig();

    // Prevent copying (singleton)
    AppConfig(const AppConfig&) = delete;
    AppConfig& operator=(const AppConfig&) = delete;

    // State accessors
    bootup_state_t getBootupState() const;
    void setBootupState(bootup_state_t state);

    const char* getVehicleType() const;
    void setVehicleType(const char* type);
    // ... more getters/setters

private:
    // Private constructor (singleton pattern)
    AppConfig();

    // Member variables
    bootup_state_t m_bootupState;
    const char* m_vehicleType;
    lv_obj_t* m_timeLabel;
    // ... more private members
};
```

**Usage Pattern:**

```cpp
// Get singleton instance
AppConfig& config = AppConfig::getInstance();

// Use accessors
config.setVehicleType("Sedan");
if (config.getBootupState() == BOOTUP_COMPLETE) {
    // System ready
}
```

**Backward Compatibility:**

For existing C-style code, global variables are mapped to the singleton:

```cpp
// In AppConfig.cpp
extern "C" {
    bootup_state_t current_bootup_state = BOOTUP_FIRST_TIME;
    const char *vehicle_type = "Not Set";
    lv_obj_t *bootup_screen = nullptr;
}

// Old code still works:
current_bootup_state = BOOTUP_NORMAL;  // Updates global variable
```

### C++11 Features Used

1. **nullptr**: Type-safe null pointer instead of NULL

   ```cpp
   lv_obj_t *screen = nullptr;  // C++11
   ```

2. **Auto Type Deduction**: Let compiler determine type

   ```cpp
   auto config = AppConfig::getInstance();
   ```

3. **Range-Based For Loops**: (not used yet, but available)

   ```cpp
   // Future enhancement
   for (const auto& stage : bootStages) { ... }
   ```

4. **Deleted Functions**: Prevent copying

   ```cpp
   AppConfig(const AppConfig&) = delete;
   ```

5. **Constructor Initialization Lists**: Efficient member init
   ```cpp
   AppConfig::AppConfig()
       : m_bootupState(BOOTUP_FIRST_TIME)
       , m_vehicleType("Not Set")
   { }
   ```

### Memory Management

**C++ Stack Allocation (Automatic Cleanup):**

```cpp
void someFunction() {
    AppConfig& config = AppConfig::getInstance();  // Reference
    // Use config...
}  // No cleanup needed, singleton persists
```

**LVGL Object Management (Manual):**

```cpp
void create_screen() {
    lv_obj_t *screen = lv_obj_create(lv_scr_act());  // Create
    // ... use screen ...
    lv_obj_del(screen);  // Manual cleanup when done
}
```

**Global Variables (Static Storage):**

```cpp
// In AppConfig.cpp
lv_obj_t *bootup_screen = nullptr;  // Static storage
// Lifetime: entire program execution
```

### Benefits of C++ Migration

1. ✅ **Type Safety**: Stronger compile-time checking
2. ✅ **nullptr**: No more NULL macro confusion
3. ✅ **Encapsulation**: AppConfig class hides implementation
4. ✅ **Singleton Pattern**: Controlled global state access
5. ✅ **Better Tooling**: Modern IDE support for C++
6. ✅ **Future-Proof**: Easy to add classes/templates later
7. ✅ **Backward Compatible**: Existing C libraries work seamlessly

### Migration Path Forward

**Current State:** C++ with C-style functions + AppConfig singleton

**Future Enhancements (Documented in OOP_DESIGN.md):**

- BootupManager class with member variables
- SetupGuide class with encapsulated state
- SubsequentBoot class with timer management
- MainUI class with panel management
- Full RAII (Resource Acquisition Is Initialization)

---

## Boot Sequences

### Complete Boot Flow Diagram

```mermaid
flowchart TD
    Start([System Start]) --> Init[main.c:<br/>LVGL/SDL Init]
    Init --> BootMgr[bootup_manager_init]
    BootMgr --> Check{is_first_boot?<br/>Check flag file}

    Check -->|No flag file<br/>First Boot| FB1[BIEN-06-01-01<br/>Booting Notification<br/>4s auto-advance]
    Check -->|Flag exists<br/>Subsequent| SB1[BIEN-08-02-01<br/>Boot Notification<br/>4s auto-advance]

    %% First-Time Boot Path
    FB1 --> FB2[BIEN-06-01-02<br/>Safety Confirm<br/>4s auto-advance]
    FB2 --> FB3[BIEN-06-01-03<br/>Vehicle Setup<br/>Wait for user]
    FB3 --> |User clicks<br/>BEGIN SETUP| Setup[Setup Guide<br/>BIEN-04-01-08]

    Setup --> SG1[BIEN-04-01-01<br/>Vehicle Type]
    SG1 --> SG2[BIEN-04-01-02<br/>Camera L/R]
    SG2 --> SG3[BIEN-04-01-03<br/>Camera Position]
    SG3 --> SG4[BIEN-04-01-04<br/>Level Adjust]
    SG4 --> SG5[BIEN-04-01-05<br/>Detection Range]
    SG5 --> SG6[BIEN-04-01-06<br/>Confirmation]
    SG6 --> SG7[BIEN-04-01-07<br/>NF/F Switching]
    SG7 --> Reboot[Reboot Countdown<br/>5-second visual]
    Reboot --> MainScreen1[Main Screen]

    %% Subsequent Boot Path
    SB1 --> SB2[BIEN-08-02-02<br/>Safety 4s]
    SB2 --> SB3[BIEN-08-02-03<br/>NF/F Switch 5s]
    SB3 --> SB4[BIEN-08-02-04<br/>Contract Info 4s]
    SB4 --> SB5[BIEN-08-02-05<br/>Data Deploy 4s]
    SB5 --> SB6[BIEN-08-02-06<br/>Server Info 4s]
    SB6 --> SB7[BIEN-08-02-07<br/>Impact Detect 5s]
    SB7 --> SB8[BIEN-08-02-08<br/>Event Detect 5s]
    SB8 --> SB9[BIEN-08-02-09<br/>Unauthorized 4s]
    SB9 --> SB10[BIEN-08-02-10<br/>Transition 5s]
    SB10 --> MainScreen2[Main Screen]

    MainScreen1 --> Running[Application Running]
    MainScreen2 --> Running

    style FB1 fill:#1a1a2e,color:#00d9ff
    style FB2 fill:#2d1b00,color:#ffaa00
    style FB3 fill:#0f3460,color:#16c79a
    style SB1 fill:#0f3460,color:#16c79a
    style SB3 fill:#1a1a2e,color:#16c79a
    style SB7 fill:#2d1b00,color:#ffaa00
    style Running fill:#4CAF50,color:#fff
```

### Sequence Timing Comparison

| Sequence Type       | Total Stages | Total Duration         | Auto/Manual | User Actions          |
| ------------------- | ------------ | ---------------------- | ----------- | --------------------- |
| **First-Time Boot** | 3 + 9 setup  | 8s + setup + 5s reboot | Mixed       | 9 configuration steps |
| **Subsequent Boot** | 10 stages    | 44 seconds             | Automatic   | None (watch only)     |
| **Legacy Normal**   | 1 stage      | 2.8 seconds            | Automatic   | None (deprecated)     |

### First-Time Boot Sequence Detail

**Total: ~13 seconds + user setup time**

```
BIEN-06-01-01 (4s) → BIEN-06-01-02 (4s) → BIEN-06-01-03 (user) →
Setup Guide (BIEN-04-01-01 through 07, user) →
Reboot Countdown (5s) →
Main Screen
```

**Characteristics:**

- File `first_boot_complete.flag` created after completion
- Mandatory 8-second safety period
- Interactive setup guide
- Visual reboot countdown

### Subsequent Boot Sequence Detail

**Total: 44 seconds**

```
01(4s)→02(4s)→03(5s)→04(4s)→05(4s)→06(4s)→07(5s)→08(5s)→09(4s)→10(5s)→Main
```

**Stage Breakdown:**

1. Boot Notification (4s) - System starting
2. Safety Confirmation (4s) - Safety reminders
3. NF/F Switching (5s) - Mode update notification
4. Contract Information (4s) - Server retrieval
5. Data Deployment (4s) - Update notification
6. Server Information (4s) - Announcements, reports
7. Impact Detection (5s) - Shock event dialog
8. Event Detection (5s) - Other events
9. Unauthorized Installation (4s) - Installation warnings
10. Server Transition (5s) - Final server screen transition

---

## Module Specifications

### 0. AppConfig Module (`AppConfig.cpp/h`) **[NEW in v3.0]**

**Purpose**: Centralized configuration and state management using singleton pattern

**Language**: C++ class with C compatibility layer

**Exported Class:**

```cpp
class AppConfig {
public:
    static AppConfig& getInstance();  // Singleton access
    ~AppConfig();

    // State management
    bootup_state_t getBootupState() const;
    void setBootupState(bootup_state_t state);
    first_boot_stage_t getFirstBootStage() const;
    void setFirstBootStage(first_boot_stage_t stage);

    // Configuration
    const char* getVehicleType() const;
    void setVehicleType(const char* type);
    const char* getCameraLR() const;
    void setCameraLR(const char* lr);

    // UI elements
    lv_obj_t* getTimeLabel() const;
    void setTimeLabel(lv_obj_t* label);

private:
    AppConfig();  // Private constructor
    AppConfig(const AppConfig&) = delete;
    AppConfig& operator=(const AppConfig&) = delete;
};
```

**C Compatibility Layer:**

```cpp
// Global variables for backward compatibility
extern "C" {
    extern bootup_state_t current_bootup_state;
    extern first_boot_stage_t first_boot_stage;
    extern const char *vehicle_type;
    extern lv_obj_t *bootup_screen;
}
```

**Key Features:**

- ✅ Singleton pattern ensures single instance
- ✅ Type-safe getters and setters
- ✅ Deleted copy constructor/assignment (prevent duplication)
- ✅ C-compatible global variables for legacy code
- ✅ Private constructor with initialization list

**Usage Example:**

```cpp
AppConfig& config = AppConfig::getInstance();
config.setBootupState(BOOTUP_FIRST_TIME);

// Or use C-style globals:
current_bootup_state = BOOTUP_FIRST_TIME;
```

---

### 1. Bootup Module (`bootup.cpp/h`)

**Purpose**: Manages first-time boot detection and initial 3-stage sequence

**Language**: C++ with C-style functions and extern "C" linkage

**Exported Functions:**

```cpp
extern "C" {
    void bootup_manager_init(void);
    bool is_first_boot(void);
    void create_booting_notification_screen(void);      // BIEN-06-01-01
    void create_safety_confirmation_screen(void);        // BIEN-06-01-02
    void create_vehicle_setup_screen(void);             // BIEN-06-01-03
    void first_boot_stage_timer(lv_timer_t *timer);
    void transition_to_main_screen(lv_timer_t *timer);
    void bootup_progress_timer(lv_timer_t *timer);
    void create_normal_bootup_screen(void);             // Legacy
}
```

**Boot Detection Algorithm:**

```c
bool is_first_boot(void) {
    const char *flag_file = "first_boot_complete.flag";
    FILE *fp = fopen(flag_file, "r");

    if (fp != NULL) {
        fclose(fp);
        return false;  // Flag exists → Subsequent boot
    }

    // First boot → Create flag file
    fp = fopen(flag_file, "w");
    if (fp != NULL) {
        fprintf(fp, "First boot completed\n");
        fclose(fp);
    }
    return true;
}
```

**State Machine:**

```c
typedef enum {
    FIRST_BOOT_NOTIFICATION,    // Stage 1: 4s notification
    FIRST_BOOT_SAFETY_CONFIRM,  // Stage 2: 4s safety
    FIRST_BOOT_VEHICLE_SETUP,   // Stage 3: User waits
    FIRST_BOOT_DONE
} first_boot_stage_t;
```

**Timer Logic:**

- 100ms tick interval
- 40 ticks = 4 seconds
- `stage_delay_count` increments each tick
- Transitions occur at tick 40

### 2. Setup Guide Module (`setup_guide.c/h`)

**Purpose**: Interactive vehicle configuration wizard

**Exported Functions:**

```c
void create_setup_guide_screen(void);               // BIEN-04-01-08 (Main menu)
void create_vehicle_type_screen(void);              // BIEN-04-01-01
void create_camera_lr_screen(void);                 // BIEN-04-01-02
void create_camera_position_screen(void);           // BIEN-04-01-03
void create_level_adjust_screen(void);              // BIEN-04-01-04
void create_detection_range_screen(void);           // BIEN-04-01-05
void create_setup_confirmation_screen(void);        // BIEN-04-01-06
void create_nf_f_switching_screen(void);            // BIEN-04-01-07
void create_reboot_countdown_screen(void);
void nf_f_reboot_timer(lv_timer_t *timer);
void reboot_countdown_timer(lv_timer_t *timer);
```

**Navigation Flow:**

```
MAIN → Vehicle Type → Camera L/R → Camera Pos →
Level → Detection → Confirm → NF/F → Reboot → Main Screen
  ↑         ↓            ↓          ↓         ↓
  └─────────BACK buttons (or MIC ON/OFF)─────┘
```

**State Machine:**

```c
typedef enum {
    SETUP_GUIDE_MAIN,        // Entry point
    SETUP_VEHICLE_TYPE,      // Configuration screens
    SETUP_CAMERA_LR,
    SETUP_CAMERA_POSITION,
    SETUP_LEVEL_ADJUST,
    SETUP_DETECTION_RANGE,
    SETUP_CONFIRMATION,      // Summary
    SETUP_NF_F_SWITCHING,    // Mode selection
    SETUP_COMPLETE
} setup_guide_stage_t;
```

**Event Handlers:**

- `next_setup_stage_event_cb()` - NEXT button navigation
- `prev_setup_stage_event_cb()` - BACK button navigation
- `return_to_prev_setup_event_cb()` - MIC ON/OFF back navigation (BIEN-04-01-09)

**Reboot Countdown Features:**

- 5-second visual countdown
- Progress bar (0% → 100%)
- Animated spinner
- 1-second update interval
- One-shot timer for final transition

### 3. Subsequent Boot Module (`subsequent_boot.c/h`)

**Purpose**: Returning user information sequence

**Exported Functions:**

```c
void create_subsequent_boot_notification_screen(void);    // BIEN-08-02-01
void create_subsequent_safety_confirmation_screen(void);  // BIEN-08-02-02
void create_subsequent_nf_f_switching_screen(void);       // BIEN-08-02-03
void create_subsequent_contract_info_screen(void);        // BIEN-08-02-04
void create_subsequent_data_deployment_screen(void);      // BIEN-08-02-05
void create_subsequent_server_info_screen(void);          // BIEN-08-02-06
void create_subsequent_impact_detection_screen(void);     // BIEN-08-02-07
void create_subsequent_event_detection_screen(void);      // BIEN-08-02-08
void create_subsequent_unauthorized_install_screen(void); // BIEN-08-02-09
void create_subsequent_server_transition_screen(void);    // BIEN-08-02-10
void subsequent_boot_stage_timer(lv_timer_t *timer);
```

**State Machine:**

```c
typedef enum {
    SUBSEQUENT_BOOT_NOTIFICATION,       // 01: 4s
    SUBSEQUENT_SAFETY_CONFIRM,          // 02: 4s
    SUBSEQUENT_NF_F_SWITCHING,          // 03: 5s
    SUBSEQUENT_CONTRACT_INFO,           // 04: 4s
    SUBSEQUENT_DATA_DEPLOYMENT,         // 05: 4s
    SUBSEQUENT_SERVER_INFO,             // 06: 4s
    SUBSEQUENT_IMPACT_DETECTION,        // 07: 5s
    SUBSEQUENT_EVENT_DETECTION,         // 08: 5s
    SUBSEQUENT_UNAUTHORIZED_INSTALL,    // 09: 4s
    SUBSEQUENT_SERVER_TRANSITION,       // 10: 5s
    SUBSEQUENT_COMPLETE
} subsequent_boot_stage_t;
```

**Timing Configuration:**

```c
// Timer runs at 100ms intervals
switch (stage) {
    case STAGE_4S:
        if (stage_delay_count >= 40) { /* 4 seconds */ }
        break;
    case STAGE_5S:
        if (stage_delay_count >= 50) { /* 5 seconds */ }
        break;
}
```

### 4. Common Module (`common.c/h`)

**Purpose**: Shared global state and enumerations

**Global Variables:**

```c
extern lv_obj_t *bootup_screen;      // Current boot screen
extern lv_obj_t *bootup_label;       // Dynamic text label
extern lv_obj_t *progress_bar;       // Progress indicator

extern bootup_state_t current_bootup_state;
extern first_boot_stage_t first_boot_stage;
extern subsequent_boot_stage_t subsequent_boot_stage;
extern setup_guide_stage_t setup_stage;

extern int stage_delay_count;       // Timer tick counter
extern int reboot_countdown;         // Countdown seconds

// Configuration values
extern const char *vehicle_type;
extern const char *camera_lr;
extern const char *camera_position;
extern const char *level_adjust;
extern const char *detection_range;
```

**Boot State Enumeration:**

```c
typedef enum {
    BOOTUP_FIRST_TIME,    // First run
    BOOTUP_NORMAL,        // Subsequent run (deprecated)
    BOOTUP_COMPLETE       // Main screen active
} bootup_state_t;
```

---

## API Reference

### Core Boot Functions

#### `bootup_manager_init()`

**Description**: Entry point for bootup system. Determines boot type and initiates appropriate sequence.

**Prototype**:

```c
void bootup_manager_init(void);
```

**Behavior**:

1. Calls `is_first_boot()` to check flag file
2. If first boot:
   - Sets `current_bootup_state = BOOTUP_FIRST_TIME`
   - Creates `create_booting_notification_screen()`
   - Starts `first_boot_stage_timer` at 100ms
3. If subsequent boot:
   - Sets `current_bootup_state = BOOTUP_NORMAL`
   - Creates `create_subsequent_boot_notification_screen()`
   - Starts `subsequent_boot_stage_timer` at 100ms

**Console Output**:

```
First-time bootup sequence started - BIEN-06-01-01
```

or

```
Subsequent launch sequence started - BIEN-08-02-01
```

**Called From**: `main.c` after LVGL/SDL initialization

#### `is_first_boot()`

**Description**: Checks for existence of boot configuration JSON file.

**Prototype**:

```c
bool is_first_boot(void);
```

**Returns**:

- `true`: First boot (config file doesn't exist or `first_boot_complete` is not true)
- `false`: Subsequent boot (config file exists with `first_boot_complete: true`)

**Side Effects**:

- Creates `boot_config.json` on first boot with default configuration
- Configuration file persists across application restarts
- Stores: boot status, boot count, last boot time, fleet mode

**File Location**: Current working directory (typically build folder)

**JSON Format**:
```json
{
  "first_boot_complete": true,
  "boot_count": 1,
  "last_boot_time": "2026-01-05T00:00:00Z",
  "fleet_mode": false
}
```

#### `first_boot_stage_timer()`

**Description**: Timer callback for first-time boot stage progression.

**Prototype**:

```c
void first_boot_stage_timer(lv_timer_t *timer);
```

**Parameters**:

- `timer`: LVGL timer object (100ms period)

**Logic**:

```c
stage_delay_count++;  // Increment every 100ms

switch (first_boot_stage) {
    case FIRST_BOOT_NOTIFICATION:
        if (stage_delay_count >= 40) {  // 4 seconds
            // Delete current screen
            // Create safety confirmation screen
            // Advance to next stage
            // Reset counter
        }
        break;
    // ... similar for other stages
}
```

**Auto-Deletion**: Timer deletes itself when entering `FIRST_BOOT_VEHICLE_SETUP` (user-driven)

#### `subsequent_boot_stage_timer()`

**Description**: Timer callback for subsequent boot stage progression.

**Prototype**:

```c
void subsequent_boot_stage_timer(lv_timer_t *timer);
```

**Parameters**:

- `timer`: LVGL timer object (100ms period)

**Logic**: Sequential progression through all 10 stages with varying delays (4s or 5s)

**Auto-Deletion**: Timer deletes itself when reaching `SUBSEQUENT_COMPLETE`

### Screen Creation Functions

All screen creation functions follow this pattern:

```c
void create_<screen_name>_screen(void) {
    // 1. Create full-screen container
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, COLOR, LV_PART_MAIN);

    // 2. Add visual elements (icon, title, text, buttons)
    // 3. Configure styles and alignment
    // 4. Attach event handlers if interactive
}
```

**Memory Management**:

- Previous `bootup_screen` deleted before creating new one
- LVGL handles child object deletion automatically
- No manual `free()` needed for LVGL objects

---

## Data Flow

### Boot Detection Data Flow

```mermaid
sequenceDiagram
    participant Main as main.c
    participant BootMgr as bootup_manager_init()
    participant Check as is_first_boot()
    participant FS as File System
    participant FirstBoot as First Boot Path
    participant SubBoot as Subsequent Boot Path

    Main->>BootMgr: Initialize bootup
    BootMgr->>Check: Check boot status
    Check->>FS: Open "first_boot_complete.flag"

    alt Flag file exists
        FS-->>Check: File handle
        Check-->>BootMgr: return false
        BootMgr->>SubBoot: Start subsequent boot
        SubBoot->>Main: Show BIEN-08-02-01
    else Flag file not found
        FS-->>Check: NULL
        Check->>FS: Create flag file
        FS-->>Check: File created
        Check-->>BootMgr: return true
        BootMgr->>FirstBoot: Start first boot
        FirstBoot->>Main: Show BIEN-06-01-01
    end
```

### Timer-Driven State Transitions

```mermaid
sequenceDiagram
    participant Timer as LVGL Timer (100ms)
    participant Handler as Stage Timer Callback
    participant Counter as stage_delay_count
    participant Screen as Screen Manager
    participant State as State Variable

    loop Every 100ms
        Timer->>Handler: Tick
        Handler->>Counter: Increment
        Counter-->>Handler: New count

        alt Count >= Threshold (40 for 4s, 50 for 5s)
            Handler->>Screen: Delete current screen
            Screen-->>Handler: Deleted
            Handler->>Screen: Create next screen
            Screen-->>Handler: Created
            Handler->>State: Update stage enum
            Handler->>Counter: Reset to 0
        else Count < Threshold
            Handler-->>Timer: Continue waiting
        end
    end
```

### Setup Guide Navigation Data Flow

```mermaid
graph LR
    User[User Action] --> Event[Button Event]
    Event --> Handler[Event Handler]
    Handler --> Check{Which Button?}

    Check -->|NEXT| Next[next_setup_stage_event_cb]
    Check -->|BACK| Back[prev_setup_stage_event_cb]
    Check -->|MIC ON/OFF| Mic[return_to_prev_setup_event_cb]

    Next --> DeleteCurrent[Delete bootup_screen]
    Back --> DeleteCurrent
    Mic --> DeleteCurrent

    DeleteCurrent --> UpdateState[Update setup_stage]
    UpdateState --> CreateNew[Create new screen]
    CreateNew --> Display[Display to user]
```

---

---

## Screen Specifications

### Color Palette

| Screen Category    | Background | Primary   | Secondary | Text      | Usage                            |
| ------------------ | ---------- | --------- | --------- | --------- | -------------------------------- |
| First Boot Stage 1 | `#1a1a2e`  | `#00d9ff` | -         | `#ffffff` | Dark navy + cyan for tech        |
| First Boot Stage 2 | `#2d1b00`  | `#ffaa00` | -         | `#ffffff` | Dark brown + orange for warnings |
| First Boot Stage 3 | `#0f3460`  | `#16c79a` | -         | `#ffffff` | Ocean blue + teal for setup      |
| Setup Screens      | `#1a1a2e`  | `#00d9ff` | `#666666` | `#ffffff` | Consistent setup theme           |
| Subsequent Boot    | Varied     | Varied    | -         | `#ffffff` | Context-appropriate colors       |
| Confirmation       | `#0f3460`  | `#16c79a` | -         | `#ffffff` | Positive green for success       |
| Reboot             | `#1a1a2e`  | `#ffaa00` | `#444466` | `#ffffff` | Warning orange for reboot        |

### Font Usage

| Element       | Font       | Size | Weight  | Color         |
| ------------- | ---------- | ---- | ------- | ------------- |
| Screen Titles | Montserrat | 20pt | Bold    | Primary color |
| Body Text     | Montserrat | 14pt | Regular | White         |
| Small Labels  | Montserrat | 14pt | Regular | White         |
| Button Text   | Montserrat | 16pt | Medium  | White         |
| Icons         | Montserrat | 24pt | Bold    | Primary color |

### Layout Grid

```
┌──────────────────────────────────────────┐  ← 0px
│  [MIC ON/OFF]                            │  ← 10px (optional back button)
│                                          │
│              [ICON 24pt]                 │  ← -80px from center
│                                          │
│          [TITLE 20pt]                    │  ← -40px from center
│                                          │
│         [Body Text 14pt]                 │  ← Center or +30px
│       Multiple lines allowed             │
│                                          │
│                                          │
│  [BACK Button]    [NEXT/CONFIRM Button]  │  ← Bottom -20px
└──────────────────────────────────────────┘
         480px × 320px Resolution
```

### BIEN-06-01-01: Booting Notification Screen

**Screen ID**: First Boot Stage 1  
**Duration**: 4 seconds (automatic advance)  
**File**: `bootup.c::create_booting_notification_screen()`

**Visual Design**:

```
┌────────────────────────────────────────┐
│                                        │
│              ⚙️ (Settings Icon)        │ ← 24pt, cyan
│                                        │
│         SYSTEM BOOTING UP             │ ← 24pt, cyan, bold
│                                        │
│          Please wait...                │ ← 14pt, white
│    Initializing system components     │ ← 14pt, white
│                                        │
│              🌀 Spinner                │ ← 50×50px, rotating
│                                        │
└────────────────────────────────────────┘
```

**Technical Specifications**:

```c
// Background
lv_obj_set_style_bg_color(screen, lv_color_hex(0x1a1a2e), LV_PART_MAIN);

// Icon (Settings)
lv_label_set_text(icon, LV_SYMBOL_SETTINGS);
lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, LV_PART_MAIN);
lv_obj_set_style_text_color(icon, lv_color_hex(0x00d9ff), LV_PART_MAIN);
lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

// Spinner
lv_obj_t *spinner = lv_spinner_create(screen, 1000, 60);
lv_obj_set_size(spinner, 50, 50);
lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 90);
```

**Purpose**: Inform user that first-time initialization has started  
**Transition**: Auto-advances to BIEN-06-01-02 after 4 seconds  
**Console Log**: `"Stage BIEN-06-01-01 complete, moving to BIEN-06-01-02"`

---

### BIEN-06-01-02: Safety Confirmation Screen

**Screen ID**: First Boot Stage 2  
**Duration**: 4 seconds (automatic advance)  
**File**: `bootup.c::create_safety_confirmation_screen()`

**Visual Design**:

```
┌────────────────────────────────────────┐
│                                        │
│           ⚠️ (Warning Icon)            │ ← 24pt, orange
│                                        │
│       SAFETY CONFIRMATION             │ ← 20pt, orange, bold
│                                        │
│    IMPORTANT SAFETY NOTICE            │ ← 14pt, white
│                                        │
│  - Keep hands on steering wheel       │ ← 14pt, white, left-aligned
│  - Stay alert at all times            │
│  - Follow traffic regulations         │
│  - System is for assistance only      │
│                                        │
└────────────────────────────────────────┘
```

**Technical Specifications**:

```c
// Background (dark brown/orange)
lv_obj_set_style_bg_color(screen, lv_color_hex(0x2d1b00), LV_PART_MAIN);

// Warning Icon
lv_label_set_text(icon, LV_SYMBOL_WARNING);
lv_obj_set_style_text_color(icon, lv_color_hex(0xffaa00), LV_PART_MAIN);

// Safety Message
lv_label_set_text(label,
    "IMPORTANT SAFETY NOTICE\n\n"
    "- Keep hands on steering wheel\n"
    "- Stay alert at all times\n"
    "- Follow traffic regulations\n"
    "- System is for assistance only");
```

**Purpose**: Display mandatory safety information to first-time users  
**Transition**: Auto-advances to BIEN-06-01-03 after 4 seconds  
**Accessibility**: 4-second display ensures sufficient reading time

---

### BIEN-06-01-03: Initial Vehicle Setup Screen

**Screen ID**: First Boot Stage 3  
**Duration**: User-controlled (wait for button click)  
**File**: `bootup.c::create_vehicle_setup_screen()`

**Visual Design**:

```
┌────────────────────────────────────────┐
│                                        │
│           ⚙️ (Settings Icon)           │ ← 24pt, teal
│                                        │
│      INITIAL VEHICLE SETUP            │ ← 20pt, teal, bold
│                                        │
│    Welcome to the setup guide         │ ← 14pt, white
│                                        │
│    You will configure:                │
│    • Vehicle Type                     │
│    • Camera Settings                  │
│    • Detection Parameters             │
│                                        │
│    ┌────────────────────┐             │
│    │   BEGIN SETUP      │             │ ← 180×50px button, teal
│    └────────────────────┘             │
│                                        │
└────────────────────────────────────────┘
```

**Technical Specifications**:

```c
// Background (ocean blue)
lv_obj_set_style_bg_color(screen, lv_color_hex(0x0f3460), LV_PART_MAIN);

// BEGIN SETUP Button
lv_obj_t *begin_btn = lv_btn_create(screen);
lv_obj_set_size(begin_btn, 180, 50);
lv_obj_set_style_bg_color(begin_btn, lv_color_hex(0x16c79a), LV_PART_MAIN);
lv_obj_add_event_cb(begin_btn, enter_setup_guide_btn_event_cb,
                    LV_EVENT_CLICKED, NULL);
```

**Interaction**:

- User must click "BEGIN SETUP" button
- Button event triggers `enter_setup_guide_btn_event_cb()`
- Transitions to Setup Guide (BIEN-04-01-08)
- First boot timer stops (no auto-advance)

**Purpose**: Entry point to interactive setup wizard

---

### BIEN-04-01-01 through 05: Setup Configuration Screens

**Common Pattern**: All setup screens share consistent layout

**Standard Elements**:

1. **Top-Right**: MIC ON/OFF button (100×35px, gray) for BIEN-04-01-09 back navigation
2. **Title**: Screen number + description (e.g., "1. VEHICLE TYPE")
3. **Body**: Configuration options or information
4. **Bottom-Left**: BACK button (100×45px, gray)
5. **Bottom-Right**: NEXT button (100×45px, teal)

**Screen Flow**:

```
BIEN-04-01-01: Vehicle Type
  ↓ NEXT
BIEN-04-01-02: Driver's L/R Camera Setting
  ↓ NEXT
BIEN-04-01-03: Camera Installation Position
  ↓ NEXT
BIEN-04-01-04: Level Adjust Setting
  ↓ NEXT
BIEN-04-01-05: Detection Range Setting
  ↓ NEXT
BIEN-04-01-06: Setup Confirmation
```

**Example: BIEN-04-01-01 (Vehicle Type)**

```c
// Title
lv_label_set_text(title, "1. VEHICLE TYPE");

// Configuration display
lv_label_set_text(info, "Select your vehicle type:\n\n[ Sedan / SUV / Truck ]");

// Set default value
vehicle_type = "Sedan (Default)";

// MIC ON/OFF for back navigation (BIEN-04-01-09)
lv_obj_add_event_cb(mic_btn, return_to_prev_setup_event_cb,
                    LV_EVENT_CLICKED, NULL);
```

**Data Persistence**:

- Configuration values stored in global `const char*` variables
- Values displayed in BIEN-04-01-06 confirmation screen
- Currently defaults only (full implementation pending)

---

### BIEN-04-01-06: Setup Confirmation Screen

**Screen ID**: Setup Summary  
**Duration**: User-controlled  
**File**: `setup_guide.c::create_setup_confirmation_screen()`

**Visual Design**:

```
┌────────────────────────────────────────┐
│                                        │
│    ✓ SETUP COMPLETE                   │ ← 20pt, teal, with checkmark
│                                        │
│    Configuration Summary:              │
│                                        │
│    Vehicle Type: Sedan (Default)      │ ← 14pt, white
│    Camera L/R: Left (Default)         │
│    Camera Position: Front (Default)   │
│    Level Adjust: Medium (Default)     │
│    Detection Range: Medium (Default)  │
│                                        │
│                                        │
│        ┌────────────────┐             │
│        │   CONTINUE     │             │ ← 160×50px button
│        └────────────────┘             │
└────────────────────────────────────────┘
```

**Technical Specifications**:

```c
// Build summary string dynamically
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
```

**Purpose**: Display all configured settings for user review  
**Transition**: CONTINUE button → BIEN-04-01-07 (NF/F Switching)

---

### BIEN-04-01-07: NF/F Switching Screen

**Screen ID**: Fleet/Non-Fleet Mode Selection  
**Duration**: User-controlled  
**File**: `setup_guide.c::create_nf_f_switching_screen()`

**Visual Design**:

```
┌────────────────────────────────────────┐
│ [MIC ON/OFF]                           │ ← Back button top-left
│                                        │
│     FLEET / NON-FLEET MODE            │ ← 20pt, orange
│                                        │
│    Current Operating Mode:             │
│                                        │
│    NON-FLEET MODE                     │ ← 14pt, white, center
│                                        │
│    To switch to Fleet mode,           │
│    otherwise display home screen      │
│                                        │
│    System will reboot after           │
│    user application in 5 seconds      │
│                                        │
│  [NON-FLEET]         [FLEET]          │ ← 140×45px buttons
└────────────────────────────────────────┘
```

**Interaction**:

- Both buttons trigger reboot countdown
- MIC ON/OFF button returns to BIEN-04-01-06 (confirmation)
- Selecting either mode → Reboot Countdown Screen

**Purpose**: Allow mode selection before first launch

---

### Reboot Countdown Screen

**Screen ID**: System Reboot Simulation  
**Duration**: 5 seconds (automatic countdown)  
**File**: `setup_guide.c::create_reboot_countdown_screen()`

**Visual Design**:

```
┌────────────────────────────────────────┐
│                                        │
│          🔄 (Refresh Icon)             │ ← 24pt, orange
│                                        │
│       SYSTEM REBOOTING                │ ← 20pt, orange
│                                        │
│     Reboot in 5 seconds...            │ ← 16pt, white, dynamic
│                                        │
│  ▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░  40%         │ ← Progress bar 300×20px
│                                        │
│              🌀 Spinner                │ ← 50×50px
│                                        │
└────────────────────────────────────────┘
```

**Technical Specifications**:

```c
// Countdown timer (1 second interval)
lv_timer_create(reboot_countdown_timer, 1000, NULL);

// Timer callback
void reboot_countdown_timer(lv_timer_t *timer) {
    reboot_countdown--;

    // Update text
    snprintf(text, sizeof(text), "Reboot in %d seconds...", reboot_countdown);
    lv_label_set_text(bootup_label, text);

    // Update progress bar
    int progress = ((5 - reboot_countdown) * 100) / 5;
    lv_bar_set_value(progress_bar, progress, LV_ANIM_ON);

    if (reboot_countdown <= 0) {
        lv_timer_t *final = lv_timer_create(nf_f_reboot_timer, 500, NULL);
        lv_timer_set_repeat_count(final, 1);  // One-shot timer
        lv_timer_del(timer);
    }
}
```

**Animation**:

- Countdown: 5 → 4 → 3 → 2 → 1 → 0
- Progress bar: 0% → 20% → 40% → 60% → 80% → 100%
- Spinner: Continuous rotation

**Purpose**: Visual feedback during simulated system reboot

---

### BIEN-08-02-01 through 10: Subsequent Boot Screens

**Total Duration**: 44 seconds  
**Pattern**: Automatic progression, no user interaction  
**File**: `subsequent_boot.c`

#### Stage Summary Table

| Screen               | ID  | Icon        | Color        | Duration | Purpose                  |
| -------------------- | --- | ----------- | ------------ | -------- | ------------------------ |
| Boot Notification    | 01  | ⚙️ Settings | Ocean Blue   | 4s       | System starting          |
| Safety Reminder      | 02  | ⚠️ Warning  | Brown/Orange | 4s       | Safety message           |
| NF/F Switch          | 03  | 🔄 Refresh  | Dark Navy    | 5s       | Mode change notification |
| Contract Info        | 04  | 📄 File     | Ocean Blue   | 4s       | Server data retrieval    |
| Data Deployment      | 05  | ⬇️ Download | Dark Navy    | 4s       | Update notification      |
| Server Info          | 06  | 📡 WiFi     | Ocean Blue   | 4s       | Announcements            |
| Impact Detection     | 07  | ⚠️ Warning  | Brown/Orange | 5s       | Shock event dialog       |
| Event Detection      | 08  | 🔔 Bell     | Dark Navy    | 5s       | Other events             |
| Unauthorized Install | 09  | ⚠️ Warning  | Brown/Orange | 4s       | Installation warning     |
| Server Transition    | 10  | 🏠 Home     | Ocean Blue   | 5s       | Final transition         |

#### Implementation Pattern

All subsequent boot screens follow this structure:

```c
void create_subsequent_<name>_screen(void) {
    bootup_screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bootup_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(bootup_screen, COLOR, LV_PART_MAIN);

    // Icon (-80px vertical offset)
    lv_label_set_text(icon, SYMBOL);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -80);

    // Title (-40px vertical offset)
    lv_label_set_text(title, "TITLE TEXT");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    // Body text (+30px vertical offset)
    lv_label_set_text(label, "Message content...");
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 30);
}
```

**Auto-Progression Logic**:

```c
void subsequent_boot_stage_timer(lv_timer_t *timer) {
    stage_delay_count++;

    switch (subsequent_boot_stage) {
        case STAGE_WITH_4S_DELAY:
            if (stage_delay_count >= 40) {  // 4 seconds
                lv_obj_del(bootup_screen);
                create_next_screen();
                subsequent_boot_stage = NEXT_STAGE;
                stage_delay_count = 0;
            }
            break;
        // ... similar for all 10 stages
    }
}
```

---

---

## State Machines

### Complete Boot State Machine

```mermaid
stateDiagram-v2
    [*] --> SystemInit: Power On

    SystemInit --> BootManager: main() calls<br/>bootup_manager_init()

    BootManager --> FirstBootCheck{is_first_boot()?}

    FirstBootCheck --> FirstBootPath: Flag file<br/>not found
    FirstBootCheck --> SubsequentBootPath: Flag file<br/>exists

    state FirstBootPath {
        [*] --> FB_Stage1: BIEN-06-01-01
        FB_Stage1 --> FB_Stage2: 4s timer
        FB_Stage2 --> FB_Stage3: 4s timer
        FB_Stage3 --> SetupGuide: User clicks<br/>BEGIN SETUP

        state SetupGuide {
            [*] --> SG_Main: BIEN-04-01-08
            SG_Main --> SG_VehicleType: START
            SG_VehicleType --> SG_CameraLR: NEXT
            SG_CameraLR --> SG_CameraPos: NEXT
            SG_CameraPos --> SG_Level: NEXT
            SG_Level --> SG_Detection: NEXT
            SG_Detection --> SG_Confirm: NEXT
            SG_Confirm --> SG_NF_F: CONTINUE
            SG_NF_F --> Reboot: NON-FLEET/FLEET
            Reboot --> [*]: 5s countdown
        }

        SetupGuide --> [*]
    }

    state SubsequentBootPath {
        [*] --> SB_01: BIEN-08-02-01
        SB_01 --> SB_02: 4s
        SB_02 --> SB_03: 4s
        SB_03 --> SB_04: 5s
        SB_04 --> SB_05: 4s
        SB_05 --> SB_06: 4s
        SB_06 --> SB_07: 4s
        SB_07 --> SB_08: 5s
        SB_08 --> SB_09: 5s
        SB_09 --> SB_10: 4s
        SB_10 --> [*]: 5s
    }

    FirstBootPath --> MainScreen
    SubsequentBootPath --> MainScreen

    MainScreen --> Running: Clock timer<br/>started
    Running --> [*]: Application<br/>ready
```

### First Boot Timer State Machine

```mermaid
stateDiagram-v2
    [*] --> TimerCreated: lv_timer_create(<br/>first_boot_stage_timer,<br/>100ms, NULL)

    TimerCreated --> Stage1_Wait: stage = NOTIFICATION

    state Stage1_Wait {
        [*] --> Counting
        Counting --> Counting: tick++<br/>(count < 40)
        Counting --> Threshold: count >= 40
        Threshold --> [*]
    }

    Stage1_Wait --> Stage1_Transition: Delete screen
    Stage1_Transition --> Stage2_Wait: Create BIEN-06-01-02<br/>stage = SAFETY

    state Stage2_Wait {
        [*] --> Counting2
        Counting2 --> Counting2: tick++<br/>(count < 40)
        Counting2 --> Threshold2: count >= 40
        Threshold2 --> [*]
    }

    Stage2_Wait --> Stage2_Transition: Delete screen
    Stage2_Transition --> Stage3_Manual: Create BIEN-06-01-03<br/>stage = SETUP

    Stage3_Manual --> TimerDeleted: lv_timer_del(timer)
    TimerDeleted --> [*]: Wait for user
```

### Setup Guide Navigation State Machine

```mermaid
stateDiagram-v2
    [*] --> GUIDE_MAIN

    GUIDE_MAIN --> VEHICLE_TYPE: NEXT

    VEHICLE_TYPE --> GUIDE_MAIN: BACK/MIC
    VEHICLE_TYPE --> CAMERA_LR: NEXT

    CAMERA_LR --> VEHICLE_TYPE: BACK/MIC
    CAMERA_LR --> CAMERA_POSITION: NEXT

    CAMERA_POSITION --> CAMERA_LR: BACK/MIC
    CAMERA_POSITION --> LEVEL_ADJUST: NEXT

    LEVEL_ADJUST --> CAMERA_POSITION: BACK/MIC
    LEVEL_ADJUST --> DETECTION_RANGE: NEXT

    DETECTION_RANGE --> LEVEL_ADJUST: BACK/MIC
    DETECTION_RANGE --> CONFIRMATION: NEXT

    CONFIRMATION --> DETECTION_RANGE: BACK
    CONFIRMATION --> NF_F_SWITCHING: CONTINUE

    NF_F_SWITCHING --> CONFIRMATION: BACK/MIC
    NF_F_SWITCHING --> REBOOT: NON-FLEET/FLEET

    REBOOT --> MAIN_SCREEN: 5s countdown<br/>completes

    MAIN_SCREEN --> [*]

    note right of GUIDE_MAIN: BIEN-04-01-08
    note right of VEHICLE_TYPE: BIEN-04-01-01
    note right of CAMERA_LR: BIEN-04-01-02
    note right of CAMERA_POSITION: BIEN-04-01-03
    note right of LEVEL_ADJUST: BIEN-04-01-04
    note right of DETECTION_RANGE: BIEN-04-01-05
    note right of CONFIRMATION: BIEN-04-01-06
    note right of NF_F_SWITCHING: BIEN-04-01-07
    note right of REBOOT: Visual countdown
```

---

## Timing & Performance

### Timer Configuration

| Timer Function                | Period | Purpose                     | Lifetime                    |
| ----------------------------- | ------ | --------------------------- | --------------------------- |
| `first_boot_stage_timer`      | 100ms  | First boot progression      | Until stage 3 (user-driven) |
| `subsequent_boot_stage_timer` | 100ms  | Subsequent boot progression | Until stage 10 complete     |
| `reboot_countdown_timer`      | 1000ms | Reboot countdown display    | 5 ticks (5 seconds)         |
| `nf_f_reboot_timer`           | 500ms  | Final transition delay      | 1 tick (one-shot)           |
| `update_time` (main UI)       | 1000ms | Clock update                | Continuous                  |

### Delay Calculation

**4-Second Delay**:

```c
// Timer period: 100ms
// Tick count: 40
// Total delay: 40 × 100ms = 4000ms = 4 seconds
if (stage_delay_count >= 40) {
    // Transition
}
```

**5-Second Delay**:

```c
// Timer period: 100ms
// Tick count: 50
// Total delay: 50 × 100ms = 5000ms = 5 seconds
if (stage_delay_count >= 50) {
    // Transition
}
```

### Performance Metrics

| Metric                    | Value            | Notes                       |
| ------------------------- | ---------------- | --------------------------- |
| **First Boot Total**      | ~13s + user time | 8s auto + 5s reboot + setup |
| **Subsequent Boot Total** | 44 seconds       | Fully automatic             |
| **Memory per Screen**     | ~5KB             | LVGL objects + buffers      |
| **Peak Memory**           | ~256KB           | Display buffer allocation   |
| **CPU Load**              | <5%              | Efficient LVGL rendering    |
| **Timer Overhead**        | <1%              | Lightweight callbacks       |

### Optimization Considerations

1. **Screen Deletion**: Always delete previous screen before creating new one
2. **One-Shot Timers**: Use `lv_timer_set_repeat_count(timer, 1)` for single-use timers
3. **Static Buffers**: Use static char arrays for text formatting to avoid heap allocation
4. **Font Caching**: LVGL font rendering is cached automatically
5. **Color Depth**: 16-bit color (RGB565) balances quality and performance

---

## Testing & Validation

### Unit Test Scenarios

#### Test 1: First Boot Detection

```
1. Delete first_boot_complete.flag if exists
2. Run application
3. Verify: is_first_boot() returns true
4. Verify: Flag file created
5. Verify: BIEN-06-01-01 displayed
6. Close application
7. Run application again
8. Verify: is_first_boot() returns false
9. Verify: BIEN-08-02-01 displayed
```

**Expected Console Output**:

```
First run:
  First-time bootup sequence started - BIEN-06-01-01
  LVGL GUI Started!
  Stage BIEN-06-01-01 complete, moving to BIEN-06-01-02
  ...

Second run:
  Subsequent launch sequence started - BIEN-08-02-01
  LVGL GUI Started!
  Stage BIEN-08-02-01 complete, moving to BIEN-08-02-02
  ...
```

#### Test 2: First Boot Stage Timing

```
1. Start application (first boot)
2. Measure time to stage transitions:
   - Start → BIEN-06-01-02: Should be ~4 seconds
   - BIEN-06-01-02 → BIEN-06-01-03: Should be ~8 seconds total
3. Verify spinner animation running
4. Verify auto-transitions without user input
```

**Acceptance Criteria**:

- ± 200ms tolerance on timing
- Smooth visual transitions
- No screen flicker

#### Test 3: Setup Guide Navigation

```
1. Reach BIEN-06-01-03
2. Click BEGIN SETUP
3. Test NEXT button progression through all screens
4. Go back to middle screen
5. Test BACK button navigation
6. Test MIC ON/OFF button on each screen
7. Complete all steps to reboot countdown
```

**Acceptance Criteria**:

- All NEXT transitions work
- All BACK transitions work
- MIC ON/OFF goes to previous screen (BIEN-04-01-09)
- Configuration values preserved
- Confirmation screen shows all settings

#### Test 4: Reboot Countdown

```
1. Complete setup guide to NF/F switching
2. Select NON-FLEET or FLEET
3. Verify countdown screen appears
4. Verify countdown: 5 → 4 → 3 → 2 → 1 → 0
5. Verify progress bar animates 0% → 100%
6. Verify spinner rotates
7. Verify transition to main screen after countdown
```

**Expected Timing**:

- Each second decreases countdown by 1
- Total duration: 5.5 seconds (5s countdown + 0.5s transition)
- Progress bar updates smoothly

#### Test 5: Subsequent Boot Complete Sequence

```
1. Ensure first_boot_complete.flag exists
2. Start application
3. Let all 10 stages auto-advance
4. Verify each stage displays correct content
5. Verify total duration ~44 seconds
6. Verify smooth transition to main screen
```

**Stage Checklist**:

- ✅ BIEN-08-02-01: Boot notification (4s)
- ✅ BIEN-08-02-02: Safety confirmation (4s)
- ✅ BIEN-08-02-03: NF/F switching (5s)
- ✅ BIEN-08-02-04: Contract info (4s)
- ✅ BIEN-08-02-05: Data deployment (4s)
- ✅ BIEN-08-02-06: Server info (4s)
- ✅ BIEN-08-02-07: Impact detection (5s)
- ✅ BIEN-08-02-08: Event detection (5s)
- ✅ BIEN-08-02-09: Unauthorized install (4s)
- ✅ BIEN-08-02-10: Server transition (5s)

#### Test 6: Memory Leak Detection

```
1. Run application through complete boot cycle
2. Monitor memory usage
3. Verify no memory growth after reaching main screen
4. Repeat boot sequence 10 times
5. Verify consistent memory usage
```

**Tools**:

- Task Manager (Windows)
- Valgrind (Linux)
- LVGL memory monitor API

#### Test 7: Button Interaction

```
1. Test all clickable elements:
   - BEGIN SETUP button (BIEN-06-01-03)
   - NEXT buttons (setup guide)
   - BACK buttons (setup guide)
   - MIC ON/OFF buttons (all setup screens)
   - NON-FLEET/FLEET buttons (BIEN-04-01-07)
2. Verify visual feedback (hover/press states)
3. Verify correct screen transitions
```

### Integration Test Scenarios

#### End-to-End Test: Complete First Boot

```
Test Steps:
1. Clean slate (delete flag file)
2. Launch application
3. Watch BIEN-06-01-01 (4s)
4. Watch BIEN-06-01-02 (4s)
5. Click BEGIN SETUP on BIEN-06-01-03
6. Navigate through all 5 setup screens with NEXT
7. Review confirmation screen
8. Select mode on NF/F switching
9. Watch reboot countdown (5s)
10. Verify main screen appears
11. Verify clock running

Expected Duration: ~15-20 seconds (depends on user speed)
```

#### End-to-End Test: Complete Subsequent Boot

```
Test Steps:
1. Ensure flag file exists
2. Launch application
3. Watch all 10 stages auto-advance
4. Verify main screen appears
5. Verify clock running

Expected Duration: ~44 seconds
```

### Regression Test Checklist

Before each release, verify:

- [ ] First boot detection works correctly
- [ ] Flag file created and persists
- [ ] All 3 first boot stages display
- [ ] All 10 subsequent boot stages display
- [ ] Setup guide navigation works (NEXT/BACK/MIC)
- [ ] Reboot countdown displays correctly
- [ ] Timers auto-delete when done
- [ ] No memory leaks
- [ ] Console logs correct
- [ ] Main screen launches after boot
- [ ] Clock updates every second

### Known Issues & Limitations

| Issue                        | Severity | Status    | Workaround                               |
| ---------------------------- | -------- | --------- | ---------------------------------------- |
| Configuration not persistent | Low      | Future    | Values are defaults only                 |
| No server communication      | Low      | By Design | Subsequent screens simulate server data  |
| Reboot is simulated          | Low      | By Design | Visual countdown only, no actual restart |
| MIC ON/OFF has no audio      | Low      | By Design | Button name only, no audio functionality |

---

## Deployment & Build

### Build Instructions

```powershell
# Clean build
cd c:\BienTH\00.Learning\17.LVGL\1.Coding\lvgl_gui\build
Remove-Item * -Recurse -Force
cmake -G "Ninja" ..
cmake --build .

# Run
.\lvgl_demo.exe
```

### File Manifest

```
lvgl_gui/
├── main.c                     (75 lines)   - Entry point
├── common.h/c                 (117 lines)  - Global state
├── bootup.h/c                 (393 lines)  - First boot
├── setup_guide.h/c            (746 lines)  - Setup wizard
├── subsequent_boot.h/c        (477 lines)  - Subsequent boot
├── main_ui.h/c                (324 lines)  - Main screen
├── CMakeLists.txt             (46 lines)   - Build config
├── lv_conf.h                              - LVGL config
├── BOOTUP_DESIGN.md                       - This document
├── FILE_STRUCTURE.md                      - Module documentation
├── README.md                              - Project overview
├── lvgl/                                  - LVGL v8.3.11 library
├── lv_drivers/                            - SDL driver
└── build/
    ├── lvgl_demo.exe                      - Executable
    ├── first_boot_complete.flag           - Boot state file
    └── SDL2.dll                           - SDL runtime

Total LOC: ~2,130 lines (across all modules)
```

### Configuration Files

**lv_conf.h** settings:

```c
#define LV_COLOR_DEPTH 16          // RGB565 color
#define LV_TICK_CUSTOM 0           // Use lv_tick_inc()
#define LV_FONT_MONTSERRAT_14 1    // Enable required fonts
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_24 1
```

**SDL Configuration**:

```c
#define SDL_HOR_RES 480
#define SDL_VER_RES 320
#define SDL_ZOOM 1
#define SDL_FULLSCREEN 0
```

---

## Maintenance & Extensions

### Adding New Boot Stages

To add a new subsequent boot stage:

1. **Update Enum** (`common.h`):

```c
typedef enum {
    // ... existing stages
    SUBSEQUENT_NEW_STAGE,     // Add before COMPLETE
    SUBSEQUENT_COMPLETE
} subsequent_boot_stage_t;
```

2. **Create Screen Function** (`subsequent_boot.c`):

```c
void create_subsequent_new_stage_screen(void) {
    // Follow standard pattern
    bootup_screen = lv_obj_create(lv_scr_act());
    // ... add elements
}
```

3. **Add to Timer** (`subsequent_boot.c`):

```c
case SUBSEQUENT_PREV_STAGE:
    if (stage_delay_count >= 40) {
        lv_obj_del(bootup_screen);
        create_subsequent_new_stage_screen();
        subsequent_boot_stage = SUBSEQUENT_NEW_STAGE;
        stage_delay_count = 0;
    }
    break;

case SUBSEQUENT_NEW_STAGE:
    if (stage_delay_count >= 40) {  // Your duration
        // Transition to next stage
    }
    break;
```

4. **Declare in Header** (`subsequent_boot.h`):

```c
void create_subsequent_new_stage_screen(void);
```

### Modifying Stage Timing

To change stage duration:

```c
// 4 seconds: stage_delay_count >= 40
// 5 seconds: stage_delay_count >= 50
// 3 seconds: stage_delay_count >= 30
// 10 seconds: stage_delay_count >= 100

// General formula:
// ticks_needed = (desired_seconds * 1000) / timer_period_ms
// ticks_needed = (desired_seconds * 1000) / 100
// ticks_needed = desired_seconds * 10
```

### Customizing Colors

Update color constants:

```c
// Ocean Blue Theme
#define BG_OCEAN_BLUE    0x0f3460
#define PRIMARY_TEAL     0x16c79a

// Dark Navy Theme
#define BG_DARK_NAVY     0x1a1a2e
#define PRIMARY_CYAN     0x00d9ff

// Warning Theme
#define BG_DARK_BROWN    0x2d1b00
#define PRIMARY_ORANGE   0xffaa00
```

---

## Revision History

| Version | Date         | Author | Changes                                                                                                                             |
| ------- | ------------ | ------ | ----------------------------------------------------------------------------------------------------------------------------------- |
| 1.0     | Initial      | -      | Basic bootup design with 2 paths                                                                                                    |
| 2.0     | Dec 31, 2025 | BienTH | Complete redesign with modular architecture, 10-stage subsequent boot, detailed specifications, comprehensive testing documentation |

---

## References

- **LVGL v8 Documentation**: https://docs.lvgl.io/8.3/
- **SDL2 Documentation**: https://wiki.libsdl.org/
- **Project Repository**: bbbbth14/LVGL-Learning
- **Related Documents**:
  - [FILE_STRUCTURE.md](FILE_STRUCTURE.md) - Module organization
  - [LVGL_Guide.md](../2.Guide/LVGL_Guide.md) - LVGL tutorial
  - [CMake_Tutorial.md](../2.Guide/CMake_Tutorial.md) - Build system guide
