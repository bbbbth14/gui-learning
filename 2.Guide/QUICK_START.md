# Quick Start Guide - LVGL Windows Project

✅ **Project successfully cloned and ready to run!**

## **Quick Start Flowchart**

```mermaid
flowchart TD
    A[Start] --> B{Have Visual Studio<br/>2022/2026?}
    B -->|No| C[Install Visual Studio]
    B -->|Yes| D[Open LVGL.slnx]
    C --> D

    D --> E[Select Project:<br/>LvglWindowsSimulator]
    E --> F{Platform = ARM64?}
    F -->|Yes| G[Change to x64/x86]
    F -->|No| H[Build & Run F5]
    G --> H

    H --> I{Build Success?}
    I -->|No| J[Check Prerequisites]
    I -->|Yes| K[LVGL Demo Window Appears]

    J --> D
    K --> L[Explore Widgets]
    L --> M[Modify Code]
    M --> N[Rebuild F5]
    N --> K

    style A fill:#e1f5ff
    style K fill:#e8f5e9
    style J fill:#ffe4e1
```

---

## 📁 Project Location

Your LVGL Windows project is located at:

```
c:\BienTH\00.Learning\17.LVGL\0.Tutorial\1.Coding\lvgl_windows_project\
```

---

## 🚀 How to Run

### **Step 1: Open the Project in Visual Studio**

1. Make sure you have **Visual Studio 2022 (version 17.13 or later)** or **Visual Studio 2026** installed
2. Navigate to: `c:\BienTH\00.Learning\17.LVGL\0.Tutorial\1.Coding\lvgl_windows_project\`
3. Double-click on **`LVGL.slnx`** to open the solution in Visual Studio

### **Step 2: Select the Right Project**

In Visual Studio Solution Explorer, you'll see several projects:

- **LvglWindowsSimulator** ← Start with this one! (Recommended for learning)
- LvglWindowsDesktopApplication
- LvglPlatform
- And others...

Right-click on **`LvglWindowsSimulator`** and select **"Set as Startup Project"**

### **Step 3: Select the Target Platform**

⚠️ **Important**: The default target might be ARM64. Change it to match your PC:

1. At the top of Visual Studio, look for the platform dropdown (near the Run button)
2. Change it from "ARM64" to:
   - **x64** (if you have a 64-bit Intel/AMD processor) ← Most common
   - **x86** (if you have a 32-bit processor)

### **Step 4: Build and Run**

1. Press **F5** or click the green **▶ Start Debugging** button
2. Wait for the project to compile (first time takes 1-2 minutes)
3. A window will appear showing the LVGL demo!

---

## 🎨 What You'll See

When the application runs, you'll see:

- A beautiful GUI window with LVGL widgets
- Demo buttons, sliders, charts, and other UI elements
- Interactive controls you can click and drag

![LVGL Demo Window](Screenshot.png)

---

## 📝 Making Your Own Changes

### **Where to Edit Code**

The main code for the simulator is in:

```
lvgl_windows_project\LvglWindowsSimulator\
```

### **Create Your Own UI**

1. Open **`LvglWindowsSimulator`** project files
2. Look for the main application file where the demo is created
3. Replace or modify the demo code with your own LVGL widgets

Example - Add a simple label:

```c
lv_obj_t *label = lv_label_create(lv_scr_act());
lv_label_set_text(label, "Hello from my LVGL app!");
lv_obj_center(label);
```

---

## 🔧 Configuration

### **LVGL Configuration**

The LVGL library configuration is in:

```
lvgl_windows_project\LvglPlatform\lvgl\lv_conf.h
```

You can modify:

- Color depth
- Memory size (currently set to 256 KB)
- Enabled widgets and features
- Font settings

### **Display Resolution**

To change the window size, look for display settings in the simulator project files.

---

## 📚 Project Structure

```
lvgl_windows_project/
├── LVGL.slnx                      # Main Visual Studio solution file
├── LvglPlatform/
│   ├── lvgl/                      # LVGL library source code
│   └── freetype/                  # Font rendering library
├── LvglWindowsSimulator/          # Simulator project (START HERE)
├── LvglWindowsDesktopApplication/ # Desktop app template
└── README.md                      # Official project documentation
```

---

## ❓ Troubleshooting

### **Build Errors**

1. **"Cannot find Windows SDK"**

   - Install Windows SDK through Visual Studio Installer
   - Go to: Visual Studio Installer → Modify → Individual Components → Windows SDK

2. **"ARM64 target not found"**

   - Change platform to x64 (see Step 3 above)

3. **"Out of memory"**
   - The project is already configured with 256 KB memory
   - If you still have issues, increase `LV_MEM_SIZE` in `lv_conf.h`

### **Runtime Issues**

1. **Window doesn't appear**

   - Check Output window in Visual Studio for errors
   - Make sure you selected the correct platform (x64/x86)
   - Try running as administrator

2. **Application crashes**
   - Build in Debug mode (not Release) for better error messages
   - Check the console output for LVGL error messages

---

## 🎯 Next Steps

1. **Explore the Demo**: Click around, interact with widgets
2. **Read the Code**: Understand how the demo UI is created
3. **Modify Existing Widgets**: Change colors, sizes, positions
4. **Add New Widgets**: Create buttons, sliders, charts
5. **Learn LVGL API**: Refer to [LVGL Documentation](https://docs.lvgl.io)

---

## 📖 Additional Resources

- **LVGL Official Docs**: https://docs.lvgl.io
- **LVGL Examples**: https://docs.lvgl.io/master/examples.html
- **This Project's README**: See `README.md` in the project folder
- **Your LVGL Guide**: See `0.Tutorial\LVGL_Guide.md`

---

## ✅ You're All Set!

Everything is installed and ready. Just open `LVGL.slnx` in Visual Studio and press F5 to start exploring LVGL!

Happy coding! 🚀
