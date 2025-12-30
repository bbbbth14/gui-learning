# LVGL VS Code Project - Setup Guide

## ✅ Project Created Successfully!

This is a complete LVGL project configured for **Visual Studio Code** with CMake and SDL2.

---

## 📋 Prerequisites

Before building, you need to install:

### 1. **MinGW-w64 (GCC Compiler)**

Download from: https://www.msys2.org/

```powershell
# After installing MSYS2, run in MSYS2 terminal:
pacman -S mingw-w64-x86_64-gcc
pacman -S mingw-w64-x86_64-cmake
pacman -S mingw-w64-x86_64-SDL2
```

Add to PATH: `C:\msys64\mingw64\bin`

### 2. **CMake**

Download from: https://cmake.org/download/
Or install via MSYS2 (above)

### 3. **SDL2 Development Libraries**

Already included in MSYS2 (see above)

### 4. **VS Code Extensions**

Install these extensions in VS Code:

- **C/C++** (Microsoft)
- **CMake Tools** (Microsoft)
- **CMake** (twxs)

---

## 🚀 How to Build and Run

### **Method 1: Using VS Code Tasks (Recommended)**

1. Open this folder in VS Code:

   - File → Open Folder → Select `lvgl_vscode_project`

2. **Configure CMake:**

   - Press `Ctrl+Shift+P`
   - Type: "Tasks: Run Task"
   - Select: "Configure CMake"

3. **Build the project:**

   - Press `Ctrl+Shift+B` (default build task)
   - Or: Ctrl+Shift+P → "Tasks: Run Build Task"

4. **Run the demo:**
   - Press `F5` to build and debug
   - Or: Ctrl+Shift+P → "Tasks: Run Task" → "Build and Run"

### **Method 2: Using Terminal**

```powershell
# Step 1: Configure with CMake
cmake -B build -G "MinGW Makefiles"

# Step 2: Build
cmake --build build

# Step 3: Run
./build/lvgl_demo.exe
```

### **Method 3: One-Line Build and Run**

```powershell
cmake -B build -G "MinGW Makefiles"; cmake --build build; ./build/lvgl_demo.exe
```

---

## 🎨 What You'll See

When you run the demo:

- A **800x480 window** appears
- Interactive **buttons** (click to see message boxes)
- A **slider** (drag to change values)
- A **checkbox**
- Real-time **click counter**
- Console output showing events

---

## 📁 Project Structure

```
lvgl_vscode_project/
├── .vscode/
│   ├── tasks.json              # Build tasks
│   ├── launch.json             # Debug configuration
│   └── c_cpp_properties.json   # IntelliSense config
├── lvgl/                       # LVGL library source
├── lv_drivers/                 # SDL2 display drivers
├── build/                      # Build output (generated)
├── main.c                      # Your demo application
├── lv_conf.h                   # LVGL configuration
├── CMakeLists.txt              # Build configuration
└── README.md                   # This file
```

---

## 🔧 Customizing the Demo

### **Edit the UI**

Open [main.c](main.c) and modify the `create_demo_ui()` function:

```c
// Add your own widgets
lv_obj_t *my_button = lv_btn_create(cont);
lv_obj_set_size(my_button, 120, 50);
lv_obj_align(my_button, LV_ALIGN_CENTER, 0, 0);
```

### **Change Window Size**

In [main.c](main.c), modify:

```c
#define HOR_RES 1024  // Change from 800
#define VER_RES 600   // Change from 480
```

### **Enable More Widgets**

In [lv_conf.h](lv_conf.h), enable additional widgets:

```c
#define LV_USE_CHART 1
#define LV_USE_CALENDAR 1
// etc.
```

---

## 🐛 Troubleshooting

### **"cmake: command not found"**

- Install CMake and add to PATH
- Or use MSYS2: `pacman -S mingw-w64-x86_64-cmake`

### **"gcc: command not found"**

- Install MinGW-w64 via MSYS2
- Add `C:\msys64\mingw64\bin` to PATH

### **"SDL.h: No such file or directory"**

- Install SDL2: `pacman -S mingw-w64-x86_64-SDL2`
- Make sure MSYS2 bin folder is in PATH

### **Build succeeds but window doesn't appear**

- Check console for errors
- Make sure SDL2.dll is accessible (should be in PATH)
- Try running from terminal to see error messages

### **"Cannot find SDL2"**

Update CMakeLists.txt to point to your SDL2 installation, or set environment variable:

```powershell
$env:SDL2_DIR = "C:\msys64\mingw64"
```

---

## 🎯 Next Steps

1. ✅ **Modify the demo** - Change colors, add widgets
2. ✅ **Create multiple screens** - Implement navigation
3. ✅ **Add custom events** - Handle button presses differently
4. ✅ **Experiment with styles** - Try different themes
5. ✅ **Add animations** - Make UI elements move
6. ✅ **Study LVGL docs** - https://docs.lvgl.io

---

## 📚 Resources

- **LVGL Documentation**: https://docs.lvgl.io
- **LVGL Examples**: https://docs.lvgl.io/master/examples.html
- **SDL2 Documentation**: https://wiki.libsdl.org/
- **Your Main Guide**: `../LVGL_Guide.md`

---

## ✅ Quick Start Summary

```powershell
# 1. Install prerequisites (MSYS2 with MinGW + SDL2)
# 2. Open folder in VS Code
# 3. Press Ctrl+Shift+P → "Tasks: Run Task" → "Configure CMake"
# 4. Press Ctrl+Shift+B to build
# 5. Press F5 to run!
```

**Enjoy building with LVGL in VS Code!** 🚀
