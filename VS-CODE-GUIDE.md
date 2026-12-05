# 🐬 Dolphin Language - VS Code Guide

## ✅ Setup Complete!

VS Code configuration files बनाइसक्यो:
- `.vscode/tasks.json` - Run & Build tasks
- `.vscode/settings.json` - Dolphin syntax highlighting
- `.vscode/keybindings.json` - Keyboard shortcuts

---

## 🚀 कसरी Use गर्ने:

### **Step 1: VS Code मा Folder खोल्नुहोस्**

```
VS Code खोल्नुहोस्
File → Open Folder → d:\dolphin-cpp छान्नुहोस्
```

### **Step 2: New Dolphin File बनाउनुहोस्**

```
File → New File → myapp.dolphin (save गर्नुहोस्)
```

### **Step 3: Code लेख्नुहोस्**

```javascript
println("Hello from VS Code!")

var name = "Shankar"
var age = 25

fn greet(n) {
    return "नमस्ते, " + n + "!"
}

println(greet(name))
println("Age: " + age)
```

---

## ⚡ Run गर्ने 4 तरिका:

### **तरिका 1: Keyboard Shortcut (सबैभन्दा छिटो!)**

```
Ctrl + Shift + R  →  Run program
Ctrl + Shift + B  →  Build executable
```

### **तरिका 2: Terminal**

```
Ctrl + `  (Terminal खोल्न)
↓
.\dlang.ps1 run myapp.dolphin
```

### **तरिका 3: Right-click Menu**

```
File मा Right-click
↓
"Run Task" छान्नुहोस्
↓
"Run Dolphin Program" छान्नुहोस्
```

### **तरिका 4: Command Palette**

```
Ctrl + Shift + P
↓
"Tasks: Run Task" टाइप गर्नुहोस्
↓
"Run Dolphin Program" छान्नुहोस्
```

---

## 🎨 Syntax Highlighting:

`.dolphin` files JavaScript syntax highlighting use गर्छन्

यी keywords काम गर्छन्:
- `var`, `fn`, `if`, `else`, `while`, `for`
- `return`, `import`, `println`, `print`

---

## 🔥 Pro Tips:

### **1. Integrated Terminal Setup:**

```powershell
# VS Code Terminal मा यो automatic set हुन्छ:
$env:DOLPHIN_RUNTIME = "d:\dolphin-cpp\runtime"
```

### **2. Quick Commands:**

```bash
# Run
.\dlang.ps1 run file.dolphin

# Build
.\dlang.ps1 build file.dolphin -o output.exe

# REPL
.\dlang.ps1 repl

# Version
.\dlang.ps1 --version
```

### **3. Auto-fix if broken:**

```bash
.\fix-dolphin.ps1
```

---

## 📝 Example Workflow:

```
1. VS Code खोल्नुहोस् (d:\dolphin-cpp folder)
2. myapp.dolphin बनाउनुहोस्
3. Code लेख्नुहोस्
4. Ctrl + Shift + R थिच्नुहोस्
5. Output Terminal मा देखिन्छ!
```

---

## 🎯 Recommended VS Code Extensions:

```
1. Code Runner - Run code with right-click
2. Error Lens - Inline error display
3. Better Comments - Colorful comments
4. Material Icon Theme - Better file icons
```

Install गर्न:
```
Ctrl + Shift + X → Extension name खोज्नुहोस्
```

---

## 🛠️ Troubleshooting:

### **Error: "dlang.ps1 cannot be loaded"**

**Fix:**
```powershell
Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
```

### **Error: "DOLPHIN_RUNTIME not set"**

**Fix:**
```powershell
$env:DOLPHIN_RUNTIME = "d:\dolphin-cpp\runtime"
```

### **Syntax highlighting काम गरेन?**

**Fix:**
```
Right-click on .dolphin file
→ "Change Language Mode"
→ "JavaScript" छान्नुहोस्
```

---

## 🎉 You're Ready!

**Most Common Workflow:**

```
1. VS Code → Open d:\dolphin-cpp
2. Create .dolphin file
3. Write code
4. Press Ctrl + Shift + R
5. Done! ✨
```

---

## 📚 More Examples:

### Simple Calculator:
```javascript
fn add(a, b) { return a + b }
fn sub(a, b) { return a - b }
fn mul(a, b) { return a * b }
fn div(a, b) { return a / b }

println("10 + 5 = " + add(10, 5))
println("10 - 5 = " + sub(10, 5))
println("10 * 5 = " + mul(10, 5))
println("10 / 5 = " + div(10, 5))
```

### IoT Sensor:
```javascript
import "@dolphin/mcu"

var temperature = 25.5
var humidity = 60

println("🌡️  Temperature: " + temperature + "°C")
println("💧 Humidity: " + humidity + "%")

if (temperature > 30) {
    println("⚠️  High temperature alert!")
}
```

### Web Server:
```javascript
import "@dolphin/web"

var app = HTTP.Server()

app.get("/", fn(req, res) {
    res.send("Hello from Dolphin!")
})

app.listen(8080)
println("🚀 Server: http://localhost:8080")
```

---

**Happy Coding in VS Code! 🐬**
