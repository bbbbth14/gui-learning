# LVGL GUI - Modular File Structure (C++ Implementation)

## Overview

The codebase has been refactored from a single 1926-line `main.c` file into a well-organized modular C++ structure for better maintainability, type safety, and modern C++ practices while maintaining full compatibility with LVGL (C library).

**Language**: C++11 with extern "C" linkage for LVGL/SDL2 integration

## Compilation Configuration

**Build System**: CMake 3.15+ with Ninja generator
**Compilers**:

- C++ Compiler: g++ (MinGW-w64 GCC 15.2.0) for application code
- C Compiler: gcc for LVGL and SDL2 driver libraries

**CMakeLists.txt:**

```cmake
project(LVGL_VSCode_Demo CXX C)  # Dual language project
set(CMAKE_CXX_STANDARD 11)        # C++11 features
set(CMAKE_C_STANDARD 11)          # C11 for libraries
```

## File Structure

### Header Files (`.h`)

- **AppConfig.h** ⭐ **[NEW]** - Singleton configuration class (C++)

  - AppConfig class definition with singleton pattern
  - State management (bootup state, setup stage, etc.)
  - Configuration storage (vehicle type, camera settings)
  - C-compatible global variable declarations
  - Deleted copy constructor/assignment (prevent duplication)
  - Getters and setters for type-safe access

- **common.h** - Common type definitions and enumerations

  - Boot state enumerations (bootup_state_t)
  - Setup guide stage enumerations (setup_guide_stage_t)
  - Subsequent boot stage enumerations (subsequent_boot_stage_t)
  - First boot stage enumerations (first_boot_stage_t)
  - Extern "C" blocks for C++ compatibility

- **bootup.h** - First-time boot sequence interface

  - Bootup manager functions with extern "C" linkage
  - First-time boot screen creators (BIEN-06-01-xx)
  - Boot detection logic (is_first_boot)
  - Timer callback declarations

- **setup_guide.h** - Setup guide interface (BIEN-04-01-xx)

  - Setup guide screen creators with extern "C"
  - NF/F switching screen (BIEN-04-01-07)
  - Reboot countdown screen
  - Navigation event handlers

- **subsequent_boot.h** - Subsequent boot interface (BIEN-08-02-xx)

  - All 10 subsequent boot screen creators (BIEN-08-02-01 through 10)
  - Subsequent boot timer with extern "C" linkage
  - Stage transition logic

- **main_ui.h** - Main user interface
  - Main screen creation with extern "C"
  - Panel creation functions
  - Clock and status bar updates

### Implementation Files (`.cpp`) **[Migrated from .c]**

- **main.cpp** (75 lines) - Application entry point

  - LVGL initialization (lv_init)
  - SDL2 initialization (sdl_init)
  - Display driver setup (lv_disp_drv_t)
  - Input device driver setup (lv_indev_drv_t)
  - Main event loop with lv_tick_inc() fix
  - Calls bootup_manager_init()

- **AppConfig.cpp** ⭐ **[NEW]** - Singleton configuration implementation (175 lines)

  - AppConfig class implementation
  - Private constructor with initialization list
  - Destructor for cleanup
  - getInstance() static method for singleton access
  - Getter and setter implementations
  - C-compatible global variable definitions:
    ```cpp
    extern "C" {
        bootup_state_t current_bootup_state = BOOTUP_FIRST_TIME;
        first_boot_stage_t first_boot_stage = FIRST_BOOT_NOTIFICATION;
        lv_obj_t *bootup_screen = nullptr;
        lv_obj_t *progress_bar = nullptr;
        const char *vehicle_type = "Not Set";
    }
    ```

- **bootup.cpp** (393 lines) - First-time boot implementation

  - `is_first_boot()` - File-based boot detection using FILE\* operations
  - `bootup_manager_init()` - Routes to first-time or subsequent boot
  - `create_booting_notification_screen()` - BIEN-06-01-01 (4s)
  - `create_safety_confirmation_screen()` - BIEN-06-01-02 (4s)
  - `create_vehicle_setup_screen()` - BIEN-06-01-03 (user wait)
  - `first_boot_stage_timer()` - Timer for stage transitions
  - Legacy normal boot screen (deprecated)
  - Uses global variables: bootup_screen, bootup_label, first_boot_stage

- **setup_guide.cpp** (746 lines) - Setup guide implementation

  - Event callbacks for navigation (NEXT/BACK buttons)
  - `return_to_prev_setup_event_cb()` - BIEN-04-01-09 (MIC ON/OFF navigation)
  - 9 setup screens (BIEN-04-01-01 through 09):
    1. **BIEN-04-01-08**: Display Setup Guide (main entry)
    2. **BIEN-04-01-01**: Vehicle Type Setting (Sedan/Hatchback/SUV)
    3. **BIEN-04-01-02**: Driver's L/R Camera Setting
    4. **BIEN-04-01-03**: Camera Installation Position
    5. **BIEN-04-01-04**: Level Adjust Setting (High/Mid/Low)
    6. **BIEN-04-01-05**: Detection Range Setting (Long/Mid/Short)
    7. **BIEN-04-01-06**: Setup Confirmation of Completion
    8. **BIEN-04-01-07**: NF/F Switching (FLEET/Non-FLEET selection)
    9. **BIEN-04-01-09**: Return to Previous Setup (via MIC buttons)
  - Reboot countdown with visual feedback (5-second countdown)
  - Timer callbacks for countdown and reboot transitions
  - Uses global variables: setup_stage, vehicle_type, camera_lr, etc.

- **subsequent_boot.cpp** (477 lines) - Subsequent boot implementation

  - All 10 subsequent boot screens (BIEN-08-02-01 through 10):
    1. **BIEN-08-02-01**: Booting-up Notifications (4s)
    2. **BIEN-08-02-02**: Safety Confirmation (4s)
    3. **BIEN-08-02-03**: NF/F Switching Notification (5s)
    4. **BIEN-08-02-04**: Retrieved Contract Information (4s)
    5. **BIEN-08-02-05**: Data Deployment Notification (4s)
    6. **BIEN-08-02-06**: Display Server Information (4s)
    7. **BIEN-08-02-07**: Display Impact Detection Dialog (5s)
    8. **BIEN-08-02-08**: Event Other Than Impact Detection (5s)
    9. **BIEN-08-02-09**: Display Unauthorized Installations (4s)
    10. **BIEN-08-02-10**: Transition From Server Information (5s)
  - `subsequent_boot_stage_timer()` - Manages 44-second sequence
  - Automatic transitions through all 10 stages
  - Uses global variables: subsequent_boot_stage, stage_delay_count

- **main_ui.cpp** (324 lines) - Main UI implementation
  - `create_main_screen()` - Creates main GUI layout with 4 panels
  - `create_bottom_panel()` - Bottom control panel (Emergency Call, MIC, Navigation)
  - `create_right_panel()` - Right navigation panel (UP/DOWN/LEFT/RIGHT/MENU)
  - `create_status_bar()` - Top status bar with time and REC indicator
  - `create_main_display_area()` - Central display area
  - `update_time()` - Clock update callback
  - `start_clock_timer()` - Starts 1-second clock timer
  - Uses global variables: time_label, rec_indicator
  - `create_status_bar()` - Top status bar with clock
  - `create_main_display()` - Main display area
  - Event handlers for all buttons
  - Clock update timer

## Build Configuration

**CMakeLists.txt** updated to include all source files:

````cmake
add_executable(lvgl_demo
    main.c

### LVGL Library Files (`.c`) **[Compiled as C11]**

Located in `lvgl/src/` directory (LVGL v8.3.11):
- Core graphics engine (compiled as C, not C++)
- Widget implementations
- Drawing and rendering engine
- Memory management

### SDL2 Driver Files (`.c`) **[Compiled as C11]**

Located in `lv_drivers/sdl/` directory:
- SDL display driver (sdl.c)
- SDL input driver for mouse/keyboard
- Platform-specific integration

## CMakeLists.txt Configuration

```cmake
cmake_minimum_required(VERSION 3.15)
project(LVGL_VSCode_Demo CXX C)  # Dual-language project

# C++ standard for application code
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# C standard for LVGL and SDL libraries
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# LVGL configuration
add_definitions(-DLV_CONF_INCLUDE_SIMPLE)

# Find SDL2
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/lvgl
    ${CMAKE_CURRENT_SOURCE_DIR}/lv_drivers
)

# Collect LVGL source files (v8) - compiled as C
file(GLOB_RECURSE LVGL_SOURCES lvgl/src/*.c)

# Collect driver source files - compiled as C
file(GLOB DRIVER_SOURCES lv_drivers/sdl/*.c)

# Create executable with C++ application + C libraries
add_executable(lvgl_demo
    main.cpp              # C++
    AppConfig.cpp         # C++ singleton
    bootup.cpp            # C++ with extern "C"
    setup_guide.cpp       # C++ with extern "C"
    subsequent_boot.cpp   # C++ with extern "C"
    main_ui.cpp           # C++ with extern "C"
    ${LVGL_SOURCES}       # C library
    ${DRIVER_SOURCES}     # C library
)

# Link SDL2
target_link_libraries(lvgl_demo ${SDL2_LIBRARIES})

# Windows-specific console window
if(WIN32)
    target_link_options(lvgl_demo PRIVATE -mconsole)
endif()
````

## Benefits of C++ Migration

### Type Safety

- ✅ **nullptr** instead of NULL macro (type-safe null pointer)
- ✅ **Strong typing** with compile-time checks
- ✅ **Better error messages** from C++ compiler

### Code Organization

- ✅ **AppConfig singleton** for centralized state management
- ✅ **Encapsulation** ready for future class refactoring
- ✅ **Namespace support** (can add namespaces later)

### Modern Features

- ✅ **Auto type deduction** for complex types
- ✅ **Initialization lists** for efficient construction
- ✅ **Deleted functions** to prevent copying (singleton)
- ✅ **Static initialization** for thread-safe singletons

### Backward Compatibility

- ✅ **extern "C" blocks** for seamless LVGL integration
- ✅ **C-compatible globals** for legacy code
- ✅ **No API changes** - existing code still works
- ✅ **Incremental migration** - can refactor piece by piece

### Future Extensibility

- ✅ **Easy to add classes** for BootupManager, SetupGuide, etc.
- ✅ **RAII support** for automatic resource management
- ✅ **Template support** for generic programming
- ✅ **STL containers** available when needed

## Benefits of Modular Structure

### Code Organization

- **Logical separation**: Each module handles one specific responsibility
- **Easy navigation**: Find functions quickly in their respective files
- **Reduced complexity**: Smaller files are easier to understand
- **Clear interfaces**: Header files define module APIs

### Maintainability

- **Isolated changes**: Modifications to one screen don't affect others
- **Clear dependencies**: Header files explicitly show module relationships
- **Easier debugging**: Smaller compilation units speed up builds
- **Type safety**: C++ compiler catches more errors at compile time

### Team Collaboration

- **Parallel development**: Multiple developers can work on different modules
- **Reduced merge conflicts**: Changes are isolated to specific files
- **Clear ownership**: Each module has a well-defined purpose
- **Better code reviews**: Smaller diffs for focused changes

### Code Reusability

- **Independent modules**: Can be reused in other projects
- **Clean interfaces**: Header files define clear APIs
- **Minimal coupling**: Modules communicate through AppConfig and common.h
- **C++ compatibility**: Ready for modern C++ practices

## Module Dependencies (Updated for C++)

```
main.cpp
  ├── AppConfig.h (singleton configuration) ⭐ NEW
  ├── common.h (type definitions and enums)
  ├── bootup.h (first-time boot)
  ├── setup_guide.h (setup wizard)
  ├── subsequent_boot.h (returning user flow)
  └── main_ui.h (main application UI)

bootup.cpp
  ├── bootup.h
  ├── AppConfig.h ⭐ NEW
  ├── common.h
  ├── subsequent_boot.h (for subsequent boot path)
  ├── setup_guide.h (for vehicle setup entry)
  └── main_ui.h (for transition to main screen)

setup_guide.cpp
  ├── setup_guide.h
  ├── AppConfig.h ⭐ NEW
  ├── common.h
  └── main_ui.h (for reboot completion)

subsequent_boot.cpp
  ├── subsequent_boot.h
  ├── AppConfig.h ⭐ NEW
  ├── common.h
  └── main_ui.h (for final transition)

main_ui.cpp
  ├── main_ui.h
  ├── AppConfig.h ⭐ NEW
  └── common.h

AppConfig.cpp ⭐ NEW
  ├── AppConfig.h
  └── common.h (for type definitions)
```

## Line Count Summary (C++ Version)

| File                | Lines    | Language | Purpose                    |
| ------------------- | -------- | -------- | -------------------------- |
| main.cpp            | 75       | C++      | Entry point                |
| AppConfig.h         | 175      | C++      | Singleton class definition |
| AppConfig.cpp       | 50       | C++      | Singleton implementation   |
| common.h            | 100      | C++      | Type definitions           |
| bootup.h            | 38       | C++      | Interface                  |
| bootup.cpp          | 393      | C++      | First-time boot            |
| setup_guide.h       | 28       | C++      | Interface                  |
| setup_guide.cpp     | 746      | C++      | Setup wizard               |
| subsequent_boot.h   | 32       | C++      | Interface                  |
| subsequent_boot.cpp | 477      | C++      | Subsequent boot            |
| main_ui.h           | 20       | C++      | Interface                  |
| main_ui.cpp         | 324      | C++      | Main UI                    |
| **Total**           | **2458** | **C++**  | **Application code**       |
| lvgl/src/           | ~50000   | C        | Graphics library           |
| lv_drivers/         | ~2000    | C        | SDL drivers                |

**Note**: Common.cpp removed in favor of AppConfig.cpp for global variable management.

## Building the Project (C++ Version)

```powershell
# Set MinGW path for SDL2 DLLs
$env:Path = "C:\msys64\mingw64\bin;$env:Path"

# Navigate to build directory
cd c:\BienTH\00.Learning\17.LVGL\1.Coding\lvgl_gui\build

# Clean build (recommended after C++ migration)
Remove-Item * -Recurse -Force
cmake -G "Ninja" ..
cmake --build .

# Run application
.\lvgl_demo.exe
```

## Compilation Output

```
-- The CXX compiler identification is GNU 15.2.0
-- The C compiler identification is GNU 15.2.0
-- Detecting CXX compiler ABI info
-- Detecting CXX compile features - done
-- Configuring done
-- Generating done
-- Build files have been written to: .../build
[203/203] Linking CXX executable lvgl_demo.exe
```

## Runtime Output

```
AppConfig constructed
First-time bootup sequence started - BIEN-06-01-01
LVGL GUI Started!
Stage BIEN-06-01-01 complete, moving to BIEN-06-01-02
Stage BIEN-06-01-02 complete, moving to BIEN-06-01-03
Entering setup guide - BIEN-04-01-08
...
AppConfig destroyed
```

## Documentation Files

- **BOOTUP_DESIGN.md** - Detailed design specification (updated for C++)
- **FILE_STRUCTURE.md** - This file (modular architecture documentation)
- **OOP_DESIGN.md** - Object-oriented programming design and future enhancements
- **README.md** - Project overview and quick start guide

## Related Documentation

See [OOP_DESIGN.md](OOP_DESIGN.md) for:

- Full class-based refactoring examples
- Constructor/destructor patterns
- RAII and resource management
- Future enhancement roadmap

## File Size Comparison

### Before Refactoring

- main.c: **1926 lines** (everything in one file)

### After Refactoring

- main.c: **75 lines** (25x smaller!)
- common.h/c: **117 lines**
- bootup.h/c: **393 lines**
- setup_guide.h/c: **746 lines**
- subsequent_boot.h/c: **477 lines**
- main_ui.h/c: **324 lines**
- **Total: 2132 lines** (distributed across 12 files)

## Backup

The original monolithic `main.c` has been saved as `main_old.c` for reference.

## Testing

All functionality verified:

- ✅ First-time boot sequence (BIEN-06-01-01 through 03)
- ✅ Setup guide navigation (BIEN-04-01-01 through 09)
- ✅ Subsequent boot sequence (BIEN-08-02-01 through 10)
- ✅ Main UI with all panels
- ✅ Clock updates
- ✅ Button interactions
- ✅ Boot state persistence

## Future Enhancements

With this modular structure, it's now easier to:

- Add new boot stages
- Create additional setup screens
- Implement new UI panels
- Add unit tests for individual modules
- Port modules to other projects
