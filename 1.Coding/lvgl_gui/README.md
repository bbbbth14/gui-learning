# LVGL GUI Application - Vehicle Dashboard System

## Overview

A comprehensive vehicle dashboard GUI application built with **LVGL v8.3.11** and **SDL2**, featuring a sophisticated bootup system, configuration wizard, and multi-panel main interface. Implemented in **C++11** with full compatibility with C libraries (LVGL and SDL2).

**Version**: 3.0  
**Language**: C++11 with extern "C" linkage  
**Graphics Library**: LVGL v8.3.11 (C)  
**Platform**: Windows (SDL2 simulation)  
**Build System**: CMake 3.15+ with Ninja  
**Compiler**: MinGW-w64 GCC 15.2.0

## Quick Start

### Build & Run

```powershell
# Set MinGW path for SDL2 DLLs
$env:Path = "C:\msys64\mingw64\bin;$env:Path"

# Navigate and build
cd c:\BienTH\00.Learning\17.LVGL\1.Coding\lvgl_gui\build
cmake -G "Ninja" ..
cmake --build .

# Run
.\lvgl_demo.exe
```

### Clean Rebuild

```powershell
cd c:\BienTH\00.Learning\17.LVGL\1.Coding\lvgl_gui\build
Remove-Item * -Recurse -Force
cmake -G "Ninja" ..
cmake --build .
.\lvgl_demo.exe
```

## Key Features

### 🚀 Dual Boot System

- **First-Time Boot**: 3-stage initialization (BIEN-06-01-xx) with safety confirmation
- **Subsequent Boot**: 10-stage returning user flow (BIEN-08-02-xx) - 44 seconds
- **Persistent State**: File-based boot detection

### ⚙️ Configuration Wizard (9 Screens)

- Vehicle Type Selection
- Camera Settings (L/R, Position)
- Level Adjust & Detection Range
- NF/F Switching (FLEET/Non-FLEET)
- Visual 5-second Reboot Countdown

### 📱 Main Dashboard

- Real-time Clock & Status Bar
- Emergency Call & MIC Toggle
- Navigation Controls (UP/DOWN/LEFT/RIGHT/MENU)
- Function Panel (Motion/Shock Detection)

### 💻 Modern C++ Architecture

- **AppConfig Singleton**: Centralized state management
- **Modular Design**: 7 modules, 2,458 LOC application code
- **Extern "C" Linkage**: Seamless LVGL integration
- **Type Safety**: C++11 features (nullptr, auto, deleted functions)

## Project Structure

```
lvgl_gui/
├── main.cpp                   # Entry point (75 LOC)
├── AppConfig.h/cpp           # Singleton config (175 LOC) ⭐ NEW
├── common.h                  # Type definitions (100 LOC)
├── bootup.h/cpp              # First-time boot (393 LOC)
├── setup_guide.h/cpp         # Setup wizard (746 LOC)
├── subsequent_boot.h/cpp     # Subsequent boot (477 LOC)
├── main_ui.h/cpp             # Dashboard (324 LOC)
├── CMakeLists.txt            # Build configuration
├── BOOTUP_DESIGN.md          # Detailed specification
├── FILE_STRUCTURE.md         # Architecture docs
├── OOP_DESIGN.md             # C++ patterns
└── README.md                 # This file
```

## Boot Sequences

### First-Time Boot (~13s + user setup)

```
Booting Notification (4s) → Safety Confirmation (4s) →
Vehicle Setup (user) → Setup Guide (9 screens) →
Reboot Countdown (5s) → Main Dashboard
```

### Subsequent Boot (44s automatic)

```
01→02→03→04→05→06→07→08→09→10→Dashboard
 4s  4s  5s  4s  4s  4s  5s  5s  4s  5s
```

## Documentation

| Document              | Description                          |
| --------------------- | ------------------------------------ |
| **README.md**         | Quick start (this file)              |
| **BOOTUP_DESIGN.md**  | Detailed design specification (v3.0) |
| **FILE_STRUCTURE.md** | C++ modular architecture             |
| **OOP_DESIGN.md**     | Object-oriented patterns             |

## Development

### Prerequisites

- MinGW-w64 GCC 15.2.0
- CMake 3.15+
- Ninja build system
- SDL2 development libraries

### Adding New Screens

1. Add function in appropriate module (.cpp)
2. Add state to enum (common.h)
3. Implement timer transition
4. Update documentation

Example:

```cpp
void create_my_screen(void) {
    lv_obj_t *screen = lv_obj_create(lv_scr_act());
    // Create UI elements...
}
```

## Troubleshooting

**Window freezes**: Ensure `lv_tick_inc()` is in main loop  
**Missing DLLs**: Add MinGW to PATH: `$env:Path = "C:\msys64\mingw64\bin;$env:Path"`  
**Build errors**: Clean rebuild (see above)

## Version History

- **v3.0** (2025-12-31) - C++11 migration with AppConfig singleton
- **v2.0** (2025-12-30) - Modular refactoring (7 modules)
- **v1.0** (2025-12-29) - Initial implementation

## Future Enhancements

See [OOP_DESIGN.md](OOP_DESIGN.md) for planned class-based refactoring with constructors, destructors, and full RAII support.

---

**Built with ❤️ using LVGL v8.3.11 and C++11**
