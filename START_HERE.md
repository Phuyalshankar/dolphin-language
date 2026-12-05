# 🐬 Dolphin Language - START HERE

## ✅ Installation Status: **FIXED & WORKING**

तपाईंको Dolphin Language installation पूर्ण रूपमा काम गरिरहेको छ!

---

## 🚀 Quick Start (3 Steps)

### 1. Test Installation:
```powershell
cd d:\dolphin-cpp
.\dlang.ps1 --version
```

**Expected Output:**
```
Dolphin 2.0.0
C++ transpiler-based language for IoT and embedded systems
```

### 2. Run Demo:
```powershell
.\dlang.ps1 run demo_app.dolphin
```

### 3. Create Your First Program:
```powershell
# Create file: hello.dolphin
echo 'println("नमस्ते Dolphin!")' > hello.dolphin

# Run it
.\dlang.ps1 run hello.dolphin
```

---

## 📚 Documentation Guide

| File | Purpose |
|------|---------|
| **USAGE_GUIDE.md** | Complete syntax reference & examples |
| **WHY_IT_BREAKS.md** | Why dolphin breaks & how to prevent |
| **README_FIXED.md** | Technical details of fixes applied |
| **demo_app.dolphin** | Comprehensive working example |

---

## ⚠️ IMPORTANT - Don't Break Your Installation!

### ✅ DO:
- Use `.\dlang.ps1` to run programs
- Run `.\fix-dolphin.ps1` if issues occur
- Create backups before experimenting

### ❌ DON'T:
- **Don't run** `.\install-windows.ps1` again
- **Don't run** `git pull` in this directory
- **Don't delete** `runtime/` folder
- **Don't modify** `dolphin_runtime.hpp` files

---

## 🛠️ Common Commands

```powershell
# Run program
.\dlang.ps1 run file.dolphin

# Check version
.\dlang.ps1 --version

# Interactive REPL
.\dlang.ps1 repl

# Build executable
.\dlang.ps1 build file.dolphin -o output.exe

# Fix if broken
.\fix-dolphin.ps1
```

---

## 🔧 If Something Breaks:

### Quick Fix:
```powershell
.\fix-dolphin.ps1
```

### Still Broken? Manual Fix:
```powershell
# Fix runtime header
$h = "#pragma once`n#include `"full.hpp`"`n#include `"ub.hpp`"`n"
Set-Content "runtime\dolphin_runtime.hpp" $h

# Test
$env:DOLPHIN_RUNTIME = "d:\dolphin-cpp\runtime"
.\dolphin.exe --version
```

---

## 📝 Example Programs

### Basic Variables & Functions:
```javascript
var name = "Shankar"
var age = 25

fn greet(n) {
    return "Hello, " + n + "!"
}

println(greet(name))
println("Age: " + age)
```

### With Nepali Text:
```javascript
println("नमस्ते! डल्फिन भाषामा स्वागत छ!")

var name = "शंकर"  // Note: Use English identifiers
println("नाम: " + name)

fn add(a, b) {
    return a + b
}

println("योगफल: " + add(10, 20))
```

### IoT/System Info:
```javascript
import "@dolphin/web"

var mem = System.memory()
var cpu = System.cpu()

println("RAM Usage: " + mem.formatted)
println("CPU Usage: " + cpu.formatted)
```

---

## 🎯 Why Was This Fixed?

**Problem**: GitHub repository had corrupted files and wrong directory structure

**Solution**: 
1. Copied missing headers from `runtime_headers/` to `src/`
2. Fixed corrupted `dolphin_runtime.hpp` (had literal `\n` instead of newlines)
3. Built with g++ using correct paths
4. Created auto-fix script for future issues

**Result**: Fully working Dolphin Language compiler!

---

## 🆘 Need Help?

1. Read **USAGE_GUIDE.md** for syntax & examples
2. Read **WHY_IT_BREAKS.md** to understand issues
3. Run `.\fix-dolphin.ps1` if anything breaks
4. Check compilation temp files: `C:\Users\USER\AppData\Local\Temp\dolphin_*`

---

## 🎉 You're Ready!

```powershell
# Start coding!
.\dlang.ps1 run demo_app.dolphin
```

**Happy Coding! 🐬**
