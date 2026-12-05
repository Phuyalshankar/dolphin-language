# 🐬 Dolphin Language - Complete Usage Guide

## ⚡ Quick Start

### Basic Command:
```powershell
cd d:\dolphin-cpp
.\dlang.ps1 run your_file.dolphin
```

### Examples:
```powershell
# Run demo app
.\dlang.ps1 run demo_app.dolphin

# Check version
.\dlang.ps1 --version

# Interactive REPL
.\dlang.ps1 repl

# Build executable
.\dlang.ps1 build your_file.dolphin -o myapp.exe
```

## 📝 Language Syntax

### Variables:
```javascript
var name = "Shankar"
var age = 25
var price = 99.99
var isActive = true
```

### Functions:
```javascript
fn greet(name) {
    return "Hello, " + name + "!"
}

fn add(a, b) {
    return a + b
}

var result = add(10, 20)
println(result)  // Output: 30
```

### Arrays:
```javascript
var items = ["Apple", "Banana", "Orange"]
println(items[0])  // Apple
```

### Conditionals:
```javascript
if (age >= 18) {
    println("Adult")
} else {
    println("Minor")
}
```

### While Loops:
```javascript
var i = 0
while (i < 5) {
    println(i)
    i = i + 1
}
```

### Nepali Unicode Support:
```javascript
// ✅ Works in strings
println("नमस्ते! स्वागत छ!")
var message = "डल्फिन भाषा"

// ❌ Does NOT work in identifiers
var नाम = "test"  // ERROR!
```

## 🌐 IoT & Web Features

### HTTP Server:
```javascript
import "@dolphin/web"

var app = HTTP.Server()

app.get("/", fn(req, res) {
    res.send("Hello World!")
})

app.get("/api/data", fn(req, res) {
    res.json({
        status: "ok",
        data: [1, 2, 3]
    })
})

app.listen(8080)
println("Server running on http://localhost:8080")
```

### System Info:
```javascript
var mem = System.memory()
var cpu = System.cpu()
var disk = System.disk()

println("RAM: " + mem.formatted)
println("CPU: " + cpu.formatted)
println("Disk: " + disk.formatted)
```

### Nepali Date (Bikram Sambat):
```javascript
import "@dolphin/patro"

println("आज: " + aja().miti)
println("समय: " + aja().samaya)
println("बार: " + bar())
println("महिना: " + mahina())
```

## 🛠️ Troubleshooting

### If Dolphin Stops Working:
```powershell
# Run auto-fix
.\fix-dolphin.ps1

# Manual test
$env:DOLPHIN_RUNTIME = "d:\dolphin-cpp\runtime"
.\dolphin.exe --version
```

### Common Errors:

**Error**: `'dolphin_init' was not declared`
**Fix**: Runtime header corrupted, run `.\fix-dolphin.ps1`

**Error**: `Unexpected character`
**Fix**: Don't use Nepali characters in variable names

**Error**: `Expected ')' after arguments`
**Fix**: Check syntax - for loops may have issues, use while instead

**Error**: `C++ compilation failed`
**Fix**: Check g++ is installed: `g++ --version`

## 📚 More Examples

### Calculator:
```javascript
fn calculate(operation, a, b) {
    if (operation == "add") {
        return a + b
    } else if (operation == "subtract") {
        return a - b
    } else if (operation == "multiply") {
        return a * b
    } else if (operation == "divide") {
        return a / b
    }
    return 0
}

println("10 + 5 = " + calculate("add", 10, 5))
println("10 - 5 = " + calculate("subtract", 10, 5))
println("10 * 5 = " + calculate("multiply", 10, 5))
println("10 / 5 = " + calculate("divide", 10, 5))
```

### Temperature Converter:
```javascript
fn celsiusToFahrenheit(celsius) {
    return (celsius * 9 / 5) + 32
}

fn fahrenheitToCelsius(fahrenheit) {
    return (fahrenheit - 32) * 5 / 9
}

var tempC = 25
var tempF = celsiusToFahrenheit(tempC)
println(tempC + "°C = " + tempF + "°F")

var tempF2 = 77
var tempC2 = fahrenheitToCelsius(tempF2)
println(tempF2 + "°F = " + tempC2 + "°C")
```

## 🎯 Pro Tips

1. **Always use `.\dlang.ps1`** instead of direct `.\dolphin.exe` - it sets environment automatically

2. **Backup your working installation**:
   ```powershell
   Copy-Item d:\dolphin-cpp d:\dolphin-cpp-backup -Recurse
   ```

3. **Don't run install scripts** - they will corrupt your working installation

4. **Use UTF-8 encoding** for .dolphin files with Nepali text

5. **Check compilation** - Dolphin transpiles to C++, so check temp files if errors occur:
   ```
   C:\Users\USER\AppData\Local\Temp\dolphin_*\program.cpp
   ```

## 📖 Documentation Files

- `WHY_IT_BREAKS.md` - Why dolphin breaks and how to prevent it
- `README_FIXED.md` - What was fixed and how
- `demo_app.dolphin` - Full demo program
- `fix-dolphin.ps1` - Auto-fix script

## 🆘 Get Help

If nothing works, rebuild from scratch:
```powershell
cd C:\Users\USER\.dolphin
git reset --hard origin/main
.\fix-dolphin.ps1
Copy-Item dolphin.exe d:\dolphin-cpp\ -Force
```

---

**Dolphin Language v2.0** - IoT & Embedded Systems Programming
