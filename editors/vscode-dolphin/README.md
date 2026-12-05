# 🐬 Dolphin Language — VS Code Extension

Provides first-class VS Code support for the [Dolphin programming language](https://github.com/Phuyalshankar/dolphin-language).

## Features

- **Syntax highlighting** for `.dolphin` files (keywords, strings, numbers, comments, pins)
- **Code snippets** — `fn`, `loop`, `if`, `pin`, `blink`, `httpserver`, and more
- **Run file** button in the status bar and editor title bar
- **Syntax check** via right-click context menu
- **REPL** integration — open Dolphin REPL in VS Code terminal
- **IntelliSense-ready** bracket matching, auto-close pairs, indentation rules

## Requirements

- The `dolphin` binary must be installed and available on your `PATH`.
- Install Dolphin:
  ```bash
  git clone https://github.com/Phuyalshankar/dolphin-language
  cd dolphin-language
  chmod +x install.sh && ./install.sh
  ```

## Extension Settings

| Setting | Default | Description |
|---------|---------|-------------|
| `dolphin.executablePath` | `"dolphin"` | Path to the `dolphin` binary |
| `dolphin.runtimePath`    | `""`        | Path to runtime headers (`DOLPHIN_RUNTIME`) |
| `dolphin.verboseOutput`  | `false`     | Enable `DOLPHIN_VERBOSE=1` |

## Keyboard Shortcuts

| Action | Shortcut |
|--------|----------|
| Run file | `Ctrl+F5` |
| Check syntax | `Ctrl+Shift+C` |

## Building the Extension

```bash
cd vscode-dolphin
npm install
npm run compile
npm run package      # produces vscode-dolphin-x.x.x.vsix
```

Install locally:
```bash
code --install-extension vscode-dolphin-1.0.0.vsix
```
