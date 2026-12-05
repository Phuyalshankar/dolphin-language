# 🔍 Dolphin Language - किन बार-बार बिग्रन्छ?

## समस्याको मूल कारण:

### 1. **Git Repository मा Corrupted Files**
GitHub repository मा `dolphin_runtime.hpp` file नै corrupt छ:
```cpp
// Wrong (जस्तो repository मा छ):
#pragma once\n#if __has_include("full.hpp")\n...

// Right (जस्तो हुनुपर्छ):
#pragma once
#if __has_include("full.hpp")
...
```

**कारण**: Repository maintainer ले accidentally literal `\n` text commit गरे (actual newlines को सट्टा)

### 2. **Git Line Ending Conversion (CRLF vs LF)**
- Windows uses: `\r\n` (CRLF)
- Linux/Mac uses: `\n` (LF)
- Git automatically convert गर्छ
- यसले sometimes files corrupt बनाउँछ

### 3. **Missing Header Structure**
Repository मा proper structure छैन:
- ✅ `runtime_headers/` मा headers छन्
- ❌ `include/dolphin/` छैन (CMakeLists.txt ले यो expect गर्छ)
- ❌ `src/compiler/` मा headers छैनन् (cpp files ले चाहिन्छ)

### 4. **Outdated Install Script**
`install-windows.ps1` ले पुरानो file structure expect गर्छ:
```powershell
# Script expects (old structure):
dolphin.cpp, lexer.cpp, parser.cpp (in root)

# Reality (new structure):
src/cli/dolphin.cpp
src/compiler/lexer.cpp, parser.cpp
```

## 🛡️ कसरी Prevent गर्ने:

### Option 1: **Git Ignore Updates (सबैभन्दा सजिलो)**
Working installation मा git pull **नगर्नुहोस्**:
```powershell
# d:\dolphin-cpp मा git ignore गर्नुहोस्
cd d:\dolphin-cpp
# .git folder delete गर्नुहोस् (optional)
Remove-Item .git -Recurse -Force
```

### Option 2: **Auto-Fix Script Use गर्नुहोस्**
हरेक git pull पछि:
```powershell
git pull
.\fix-dolphin.ps1  # Automatically fixes corruption
```

### Option 3: **Git Attributes Set गर्नुहोस्**
`.gitattributes` file बनाउनुहोस् (already created):
```
*.hpp text eol=lf
*.cpp text eol=lf
```

## 🚫 के **नगर्नुहोस्**:

❌ **Install script फेरि नचलाउनुहोस्:**
```powershell
# यो script चलाउनु भयो भने फेरि बिग्रन्छ:
.\install-windows.ps1  # DON'T RUN THIS
& "$env:TEMP\dolphin-lang\scripts\install-windows.ps1"  # DON'T RUN THIS
```

❌ **C:\Users\USER\.dolphin update नगर्नुहोस्:**
```powershell
cd C:\Users\USER\.dolphin
git pull  # Might corrupt files again
```

## ✅ के **गर्नुहोस्**:

### यदि फेरि बिग्रियो भने:
```powershell
cd d:\dolphin-cpp
.\fix-dolphin.ps1  # Auto-fix
```

### Manual Fix (यदि auto-fix failed):
```powershell
# 1. Fix runtime header
$header = "#pragma once`n#include `"full.hpp`"`n#include `"ub.hpp`"`n"
Set-Content "d:\dolphin-cpp\runtime\dolphin_runtime.hpp" $header

# 2. Test
$env:DOLPHIN_RUNTIME = "d:\dolphin-cpp\runtime"
.\dolphin.exe --version
```

### Rebuild from Scratch (last resort):
```powershell
cd C:\Users\USER\.dolphin

# Reset git state
git reset --hard origin/main

# Copy headers
Copy-Item runtime_headers\*.hpp src\compiler\ -Force
Copy-Item runtime_headers\*.hpp src\cli\ -Force

# Fix runtime header
$header = "#pragma once`n#include `"full.hpp`"`n#include `"ub.hpp`"`n"
Set-Content "runtime\dolphin_runtime.hpp" $header

# Rebuild
g++ -std=c++17 -O2 -I. -Isrc/compiler -Isrc/cli `
    src/cli/dolphin.cpp src/cli/repl.cpp src/cli/toolchain_installer.cpp `
    src/compiler/*.cpp -static -lws2_32 -o dolphin.exe

# Copy to working dir
Copy-Item dolphin.exe d:\dolphin-cpp\ -Force
```

## 📝 Summary:

**मुख्य समस्या**: GitHub repository नै corrupted छ  
**समाधान**: Git updates ignore गर्नुहोस् वा auto-fix script use गर्नुहोस्  
**Long-term**: Repository maintainer लाई issue report गर्नुहोस्  

## 🔗 Repository Issue Report गर्नुहोस्:

```
Title: Corrupted dolphin_runtime.hpp in repository

Description:
The file `runtime/dolphin_runtime.hpp` contains literal `\n` characters 
instead of actual newlines, causing compilation failures.

Also, install scripts expect old directory structure (root-level cpp files) 
but actual structure has moved to src/cli/ and src/compiler/.

Please fix:
1. runtime/dolphin_runtime.hpp - replace literal \n with actual newlines
2. Update install-windows.ps1 to use src/cli/ and src/compiler/ paths
3. Add proper include/dolphin/ directory structure as CMakeLists.txt expects
```
