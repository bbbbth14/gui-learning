# CMake Tutorial - Complete Guide

## **CMake Build Workflow**

```mermaid
flowchart LR
    A[Source Code<br/>main.c, utils.c] --> B[CMakeLists.txt<br/>Build Configuration]
    B --> C{cmake -G Ninja}
    C --> D[build.ninja<br/>Generated Build Files]
    D --> E{cmake --build .}
    E --> F[Compiler<br/>GCC/Clang/MSVC]
    F --> G[Linker]
    G --> H[Executable<br/>myapp.exe]

    style A fill:#e1f5ff
    style B fill:#fff4e1
    style D fill:#f0f0f0
    style H fill:#e8f5e9
```

---

## **What is CMake?**

CMake is a cross-platform build system generator. It doesn't build your project directly - instead, it generates build files (like Makefiles, Ninja files, or Visual Studio projects) that actual build tools use to compile your code.

**Why CMake?**

- Write build configuration once, works on Windows, Linux, macOS
- Supports multiple compilers (GCC, Clang, MSVC, MinGW)
- Widely used in C/C++ projects
- Better dependency management than manual Makefiles

---

## **1. Basic CMake Concepts**

```mermaid
graph TB
    subgraph "Project Structure"
        A[project/]
        A --> B[CMakeLists.txt]
        A --> C[src/]
        C --> C1[main.c]
        C --> C2[utils.c]
        A --> D[include/]
        D --> D1[utils.h]
        A --> E[build/]
        E --> E1[cmake_install.cmake]
        E --> E2[build.ninja]
        E --> E3[myapp.exe]
        E --> E4[*.o files]
    end

    style B fill:#fff4e1
    style E fill:#f0f0f0
    style E3 fill:#e8f5e9
```

### **CMakeLists.txt**

The main configuration file for CMake. Every CMake project needs at least one.

### **Build Directory**

CMake uses "out-of-source builds" - generated files go in a separate `build/` folder, keeping your source code clean.

### **Generators**

CMake can generate different build systems:

- **Ninja** - Fast, minimal build system (what we use)
- **Unix Makefiles** - Traditional make
- **Visual Studio** - VS project files
- **MinGW Makefiles** - For MinGW on Windows

---

## **2. Basic CMakeLists.txt Structure**

### **Minimal Example**

```cmake
# Minimum CMake version required
cmake_minimum_required(VERSION 3.10)

# Project name and language
project(MyProject C)

# Create executable
add_executable(myapp main.c)
```

### **Common Commands**

| Command                        | Purpose                   | Example                                        |
| ------------------------------ | ------------------------- | ---------------------------------------------- |
| `cmake_minimum_required()`     | Set minimum CMake version | `cmake_minimum_required(VERSION 3.10)`         |
| `project()`                    | Define project name       | `project(MyApp C CXX)`                         |
| `add_executable()`             | Create executable         | `add_executable(app main.c utils.c)`           |
| `add_library()`                | Create library            | `add_library(mylib lib.c)`                     |
| `target_link_libraries()`      | Link libraries            | `target_link_libraries(app mylib)`             |
| `target_include_directories()` | Add include paths         | `target_include_directories(app PRIVATE inc/)` |
| `set()`                        | Set variables             | `set(CMAKE_C_STANDARD 11)`                     |

---

## **3. Building with CMake**

### **Step-by-Step Build Process**

#### **1. Configure (Generate Build Files)**

```powershell
cd project_folder
mkdir build
cd build
cmake -G "Ninja" ..
```

Options:

- `-G "Ninja"` - Use Ninja generator (fast)
- `-G "Unix Makefiles"` - Use Make
- `-G "Visual Studio 17 2022"` - Visual Studio
- `..` - Path to CMakeLists.txt (parent directory)

#### **2. Build (Compile)**

```powershell
cmake --build .
```

Or with specific generator:

```powershell
ninja          # If using Ninja
make           # If using Make
```

#### **3. Run**

```powershell
.\myapp.exe    # Windows
./myapp        # Linux/Mac
```

---

## **4. LVGL Project Example**

### **LVGL Project Architecture**

```mermaid
graph TB
    subgraph "LVGL Project"
        A[main.c] --> B[LVGL Library]
        A --> C[lv_drivers]
        B --> D[lv_conf.h]
        C --> E[lv_drv_conf.h]
        C --> F[SDL2]

        subgraph "CMake Configuration"
            G[CMakeLists.txt] --> H[add_subdirectory lvgl]
            G --> I[add_subdirectory lv_drivers]
            G --> J[find_package SDL2]
            G --> K[target_link_libraries]
        end

        K --> L[lvgl_demo.exe]
        F --> L
        B --> L
        C --> L
    end

    style A fill:#e1f5ff
    style D fill:#fff4e1
    style E fill:#fff4e1
    style G fill:#fff4e1
    style L fill:#e8f5e9
```

### **Our CMakeLists.txt Breakdown**

```cmake
# 1. Set minimum version
cmake_minimum_required(VERSION 3.10)

# 2. Define project
project(LVGLDemo C)

# 3. Set C standard (C11 for LVGL)
set(CMAKE_C_STANDARD 11)

# 4. Add LVGL library as subdirectory
add_subdirectory(lvgl)

# 5. Add lv_drivers library
add_subdirectory(lv_drivers)

# 6. Find SDL2 package
find_package(SDL2 REQUIRED)

# 7. Create our executable
add_executable(lvgl_demo main.c)

# 8. Add include directories
target_include_directories(lvgl_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}          # For lv_conf.h
    ${CMAKE_CURRENT_SOURCE_DIR}/lvgl     # For LVGL headers
    ${CMAKE_CURRENT_SOURCE_DIR}/lv_drivers  # For driver headers
    ${SDL2_INCLUDE_DIRS}                 # For SDL2 headers
)

# 9. Link libraries
target_link_libraries(lvgl_demo
    lvgl           # LVGL library
    lv_drivers     # Driver library
    ${SDL2_LIBRARIES}  # SDL2
    m              # Math library (Linux)
)

# 10. Copy SDL2.dll on Windows (post-build command)
if(WIN32)
    add_custom_command(TARGET lvgl_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "C:/msys64/mingw64/bin/SDL2.dll"
        $<TARGET_FILE_DIR:lvgl_demo>
    )
endif()
```

---

## **5. Common CMake Variables**

### **System Variables**

```cmake
${CMAKE_CURRENT_SOURCE_DIR}  # Current CMakeLists.txt directory
${CMAKE_BINARY_DIR}          # Build directory (build/)
${CMAKE_SOURCE_DIR}          # Top-level source directory
${PROJECT_NAME}              # Project name from project()
```

### **Compiler Settings**

```cmake
set(CMAKE_C_STANDARD 11)           # Use C11 standard
set(CMAKE_C_STANDARD_REQUIRED ON)  # Require C11, fail if not available
set(CMAKE_C_FLAGS "-Wall")         # Add compiler flags
```

### **Platform Detection**

```cmake
if(WIN32)
    # Windows-specific code
endif()

if(UNIX)
    # Linux/Mac code
endif()

if(APPLE)
    # macOS only
endif()
```

---

## **6. Working with Libraries**

### **Library Linking Flow**

```mermaid
flowchart TD
    A[Your Application<br/>main.c] --> B{Link Libraries}

    B --> C[Method 1:<br/>add_subdirectory]
    B --> D[Method 2:<br/>find_package]
    B --> E[Method 3:<br/>Manual]

    C --> F[LVGL Source<br/>lvgl/]
    C --> G[lv_drivers Source<br/>lv_drivers/]

    D --> H[System Library<br/>SDL2]

    E --> I[Custom Library<br/>mylib.a]

    F --> J[Final Executable]
    G --> J
    H --> J
    I --> J

    style A fill:#e1f5ff
    style J fill:#e8f5e9
    style C fill:#fff4e1
    style D fill:#ffe4e1
    style E fill:#f0e1ff
```

### **Adding External Libraries**

#### **Method 1: Subdirectory (LVGL, lv_drivers)**

When you have the source code:

```cmake
add_subdirectory(external/mylib)
target_link_libraries(myapp mylib)
```

#### **Method 2: find_package (SDL2)**

For system-installed libraries:

```cmake
find_package(SDL2 REQUIRED)
target_include_directories(myapp PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(myapp ${SDL2_LIBRARIES})
```

#### **Method 3: Manual (Custom libs)**

```cmake
add_library(mylib STATIC lib/mylib.c)
target_include_directories(mylib PUBLIC lib/include)
target_link_libraries(myapp mylib)
```

---

## **7. Include Directories**

### **PUBLIC vs PRIVATE vs INTERFACE**

```cmake
target_include_directories(mylib PUBLIC inc/)
# PUBLIC: Both mylib AND targets linking to mylib can see inc/

target_include_directories(mylib PRIVATE src/)
# PRIVATE: Only mylib can see src/, not propagated

target_include_directories(mylib INTERFACE inc/)
# INTERFACE: Only targets linking to mylib see inc/, not mylib itself
```

**Rule of thumb:**

- **PRIVATE** - Internal implementation details
- **PUBLIC** - Headers that users of your library need
- **INTERFACE** - Header-only libraries

---

## **8. Build Types**

### **Debug vs Release**

```powershell
# Debug build (with debugging symbols, no optimization)
cmake -G "Ninja" -DCMAKE_BUILD_TYPE=Debug ..

# Release build (optimized, no debug info)
cmake -G "Ninja" -DCMAKE_BUILD_TYPE=Release ..
```

In CMakeLists.txt:

```cmake
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-DDEBUG)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -O0")
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3")
endif()
```

---

## **9. Useful CMake Commands**

### **File Operations**

```cmake
# Copy file
file(COPY ${CMAKE_SOURCE_DIR}/config.txt
     DESTINATION ${CMAKE_BINARY_DIR})

# Glob source files (not recommended for production)
file(GLOB SOURCES "src/*.c")
add_executable(app ${SOURCES})

# Better: List files explicitly
set(SOURCES
    src/main.c
    src/utils.c
    src/helper.c
)
```

### **Custom Commands**

```cmake
# Run command after building target
add_custom_command(TARGET myapp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        "${SOURCE_FILE}" "${DEST_FILE}"
)

# Run command to generate file
add_custom_command(OUTPUT generated.c
    COMMAND python generate.py > generated.c
    DEPENDS generate.py
)
```

### **Messages & Debugging**

```cmake
message(STATUS "Building for ${CMAKE_SYSTEM_NAME}")
message(WARNING "This is a warning")
message(FATAL_ERROR "This stops CMake")

# Print variable value
message(STATUS "SDL2 libraries: ${SDL2_LIBRARIES}")
```

---

## **10. Common Workflows**

### **Clean Rebuild**

```powershell
# Delete build directory
Remove-Item -Recurse -Force build

# Reconfigure and rebuild
mkdir build
cd build
$env:Path = "C:\msys64\mingw64\bin;" + $env:Path
cmake -G "Ninja" ..
cmake --build .
```

### **Rebuild Only Changed Files**

```powershell
cd build
cmake --build .  # Only rebuilds what changed
```

### **Parallel Build**

```powershell
cmake --build . -j 8  # Use 8 parallel jobs
```

### **Verbose Build**

```powershell
cmake --build . --verbose  # Show full compiler commands
```

---

## **11. Troubleshooting**

### **Problem: "CMake not found"**

```powershell
# Add CMake to PATH
$env:Path = "C:\msys64\mingw64\bin;" + $env:Path
```

### **Problem: "Ninja not found"**

```powershell
# Install via MSYS2
pacman -S mingw-w64-x86_64-ninja
```

### **Problem: "Cannot find lv_conf.h"**

Add to CMakeLists.txt:

```cmake
target_include_directories(myapp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
```

### **Problem: Changes not reflected**

```powershell
# Clean and rebuild
Remove-Item -Recurse build
mkdir build
cd build
cmake -G "Ninja" ..
cmake --build .
```

---

## **12. Best Practices**

✅ **DO:**

- Use out-of-source builds (separate `build/` folder)
- Explicitly list source files, don't use `GLOB`
- Use `target_*` commands instead of global variables
- Add comments to complex configurations
- Use `CMAKE_CURRENT_SOURCE_DIR` for paths

❌ **DON'T:**

- Build in source directory
- Use absolute paths (use `${CMAKE_CURRENT_SOURCE_DIR}`)
- Modify global CMAKE\_\* variables directly
- Use deprecated commands like `include_directories()` globally

---

## **13. Quick Reference**

### **Build Commands**

```powershell
# Configure
cmake -G "Ninja" ..

# Build
cmake --build .

# Clean
cmake --build . --target clean

# Install (if configured)
cmake --build . --target install
```

### **Common Options**

```cmake
-DCMAKE_BUILD_TYPE=Debug        # Debug build
-DCMAKE_BUILD_TYPE=Release      # Release build
-DCMAKE_C_COMPILER=gcc          # Set C compiler
-DCMAKE_INSTALL_PREFIX=/usr     # Install location
```

---

## **14. Complete LVGL Build Script**

Save as `build.ps1`:

```powershell
# LVGL Build Script for Windows with MinGW

param(
    [switch]$Clean,
    [switch]$Run
)

# Set MinGW path
$env:Path = "C:\msys64\mingw64\bin;" + $env:Path

# Project directory
$projectDir = "c:\BienTH\00.Learning\17.LVGL\1.Coding\simplest_example"
$buildDir = "$projectDir\build"

# Clean if requested
if ($Clean) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    if (Test-Path $buildDir) {
        Remove-Item -Recurse -Force $buildDir
    }
}

# Create build directory
if (-not (Test-Path $buildDir)) {
    mkdir $buildDir | Out-Null
}

# Configure
Write-Host "Configuring CMake..." -ForegroundColor Cyan
cd $buildDir
cmake -G "Ninja" ..

if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configuration failed!" -ForegroundColor Red
    exit 1
}

# Build
Write-Host "Building project..." -ForegroundColor Cyan
cmake --build .

if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed!" -ForegroundColor Red
    exit 1
}

Write-Host "Build successful!" -ForegroundColor Green

# Run if requested
if ($Run) {
    Write-Host "Running application..." -ForegroundColor Cyan
    .\lvgl_demo.exe
}
```

Usage:

```powershell
.\build.ps1           # Build
.\build.ps1 -Clean    # Clean and build
.\build.ps1 -Run      # Build and run
.\build.ps1 -Clean -Run  # Clean, build, and run
```

---

## **Resources**

- **Official Documentation**: https://cmake.org/documentation/
- **CMake Tutorial**: https://cmake.org/cmake/help/latest/guide/tutorial/
- **Modern CMake**: https://cliutils.gitlab.io/modern-cmake/
- **CMake Examples**: https://github.com/ttroy50/cmake-examples

---

**Remember**: CMake is a build system _generator_, not a build system. It creates files for Ninja/Make/VS which then actually compile your code!
