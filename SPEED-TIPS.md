# ⚡ Dolphin Language - Speed Optimization Guide

## 📊 Current Performance:

Compilation time: **~0.06 seconds** (Already Fast!)

यदि slow लाग्यो भने:

---

## 🚀 Fast Development Workflow:

### **Option 1: Use REPL (Instant!)**

```bash
# VS Code Terminal मा:
.\dolphin.exe repl
```

**Benefits:**
- कुनै compilation छैन
- Instant execution
- Interactive testing
- Perfect for experimenting

**Usage:**
```javascript
>>> var x = 10
>>> var y = 20
>>> println(x + y)
30
>>> fn greet(n) { return "Hello, " + n }
>>> greet("Shankar")
Hello, Shankar
```

---

### **Option 2: Pre-compile Large Files**

```bash
# Build once
.\dolphin.exe build myapp.dolphin -o myapp.exe

# Run multiple times (instant!)
.\myapp.exe
.\myapp.exe
.\myapp.exe
```

**Speed:** Instant execution (no compilation)

---

### **Option 3: Use Smaller Test Files**

Development मा small files use गर्नुहोस्:

```javascript
// test-small.dolphin
println("Quick test")
var x = 10
println(x * 2)
```

Small files = Faster compilation

---

### **Option 4: Disable Optimization During Development**

```bash
# Fast compilation (less optimized)
set CXX_FLAGS=-O0
.\dolphin.exe run myapp.dolphin

# Slow compilation (fully optimized)
set CXX_FLAGS=-O2
.\dolphin.exe build myapp.dolphin -o final.exe
```

---

## 🎯 Recommended Workflow:

### **During Development (Fast Iteration):**

```
1. Use REPL for quick testing
   .\dolphin.exe repl

2. Test small code snippets
   
3. Use Ctrl+Shift+R for quick runs
```

### **For Production (Optimized):**

```
1. Build executable once
   .\dolphin.exe build app.dolphin -o app.exe

2. Run the compiled .exe
   .\app.exe
```

---

## ⏱️ Speed Comparison:

| Method | Speed | Use Case |
|--------|-------|----------|
| **REPL** | Instant | Testing, experimenting |
| **run** | ~0.06s | Development, debugging |
| **Pre-compiled .exe** | Instant | Production, final version |

---

## 💡 Pro Tips:

### **1. Use REPL for Function Testing:**

```bash
.\dolphin.exe repl

>>> fn add(a,b) { return a + b }
>>> add(10, 20)
30
```

### **2. Build Release Version:**

```bash
# Development (fast compile, slow runtime)
.\dolphin.exe run app.dolphin

# Release (slow compile, fast runtime)
.\dolphin.exe build app.dolphin -o app.exe
```

### **3. Keep Files Small:**

Break large projects into modules:

```
main.dolphin        (small, runs fast)
utils.dolphin       (functions only)
config.dolphin      (constants only)
```

---

## 🔧 If Still Slow:

### **Check Antivirus:**

Antivirus ले temp files scan गर्दा slow हुन सक्छ:

```
Exclude folder: C:\Users\USER\AppData\Local\Temp\dolphin_*
```

### **Use SSD:**

Compilation SSD मा fast हुन्छ

### **Close Other Apps:**

RAM/CPU free राख्नुहोस्

---

## 🎉 Bottom Line:

**Current speed (0.06s) is already fast!**

यदि instant चाहियो:
1. **REPL use गर्नुहोस्** - Instant!
2. **Pre-compile** गर्नुहोस् - Run .exe directly

---

**Most Common: REPL mode for fast development!**

```bash
.\dolphin.exe repl
```

Instant execution, no waiting! ⚡
