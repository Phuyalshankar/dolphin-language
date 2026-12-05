"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
exports.activate = activate;
exports.deactivate = deactivate;
const vscode = require("vscode");
const path = require("path");
const cp = require("child_process");
// ── Helpers ──────────────────────────────────────────────────────────────────
function getDolphinBin() {
    const cfg = vscode.workspace.getConfiguration('dolphin');
    return cfg.get('executablePath') || 'dolphin';
}
function getEnv() {
    const cfg = vscode.workspace.getConfiguration('dolphin');
    const runtimePath = cfg.get('runtimePath') || '';
    const verbose = cfg.get('verboseOutput') ? '1' : '';
    return {
        ...process.env,
        ...(runtimePath ? { DOLPHIN_RUNTIME: runtimePath } : {}),
        ...(verbose ? { DOLPHIN_VERBOSE: verbose } : {}),
    };
}
function getTerminal(name) {
    const existing = vscode.window.terminals.find(t => t.name === name);
    if (existing) {
        existing.show();
        return existing;
    }
    const t = vscode.window.createTerminal({ name, env: getEnv() });
    t.show();
    return t;
}
// ── Commands ─────────────────────────────────────────────────────────────────
async function runFile(uri) {
    const doc = uri
        ? await vscode.workspace.openTextDocument(uri)
        : vscode.window.activeTextEditor?.document;
    if (!doc || doc.languageId !== 'dolphin') {
        vscode.window.showWarningMessage('Open a .dolphin file first.');
        return;
    }
    await doc.save();
    const bin = getDolphinBin();
    const file = doc.uri.fsPath;
    const term = getTerminal('Dolphin: Run');
    term.sendText(`${bin} run "${file}"`);
}
async function checkFile(uri) {
    const doc = uri
        ? await vscode.workspace.openTextDocument(uri)
        : vscode.window.activeTextEditor?.document;
    if (!doc || doc.languageId !== 'dolphin') {
        vscode.window.showWarningMessage('Open a .dolphin file first.');
        return;
    }
    await doc.save();
    const bin = getDolphinBin();
    const file = doc.uri.fsPath;
    const cwd = vscode.workspace.workspaceFolders?.[0]?.uri.fsPath;
    cp.exec(`${bin} check "${file}"`, { env: getEnv(), cwd }, (err, stdout, stderr) => {
        const output = (stdout + stderr).trim();
        if (err) {
            vscode.window.showErrorMessage(`Dolphin syntax error:\n${output}`);
        }
        else {
            vscode.window.showInformationMessage(`✔ Syntax OK: ${path.basename(file)}`);
        }
    });
}
function openRepl() {
    const bin = getDolphinBin();
    const term = getTerminal('Dolphin: REPL');
    term.sendText(`${bin} repl`);
}
// ── Master Symbols Database ──────────────────────────────────────────────────
const DOLPHIN_SYMBOLS = [
    // ── Hardware Constants ────────────────────────────────────────────────────
    {
        name: "HIGH",
        kind: vscode.CompletionItemKind.Constant,
        detail: "HIGH = 1 (Hardware Logic Level 5V / 3.3V)",
        doc: "Digital logic state HIGH (True / 1). Used in `pin.write(HIGH)` or `digitalWrite(pin, HIGH)`."
    },
    {
        name: "LOW",
        kind: vscode.CompletionItemKind.Constant,
        detail: "LOW = 0 (Hardware Logic Level 0V / GND)",
        doc: "Digital logic state LOW (False / 0). Used in `pin.write(LOW)` or `digitalWrite(pin, LOW)`."
    },
    {
        name: "INPUT",
        kind: vscode.CompletionItemKind.Constant,
        detail: "INPUT = 0 (High-impedance GPIO Input mode)",
        doc: "Configures GPIO pin as standard digital input. Used in `pin(13, INPUT)`."
    },
    {
        name: "OUTPUT",
        kind: vscode.CompletionItemKind.Constant,
        detail: "OUTPUT = 1 (Low-impedance GPIO Output driver)",
        doc: "Configures GPIO pin as digital output. Used in `pin(13, OUTPUT)`."
    },
    {
        name: "INPUT_PULLUP",
        kind: vscode.CompletionItemKind.Constant,
        detail: "INPUT_PULLUP = 2 (Internal ~20kΩ Pull-up Resistor)",
        doc: "Enables internal microcontroller pull-up resistor for active-low push buttons without external resistors."
    },
    {
        name: "PIN_INPUT",
        kind: vscode.CompletionItemKind.Constant,
        detail: "PIN_INPUT = 0 (Alias for INPUT)",
        doc: "Hardware pin input mode constant."
    },
    {
        name: "PIN_OUTPUT",
        kind: vscode.CompletionItemKind.Constant,
        detail: "PIN_OUTPUT = 1 (Alias for OUTPUT)",
        doc: "Hardware pin output mode constant."
    },
    {
        name: "LED_BUILTIN",
        kind: vscode.CompletionItemKind.Constant,
        detail: "LED_BUILTIN = 13 (Arduino) / 2 (ESP32)",
        doc: "Default onboard diagnostic LED pin number."
    },
    {
        name: "CHANGE",
        kind: vscode.CompletionItemKind.Constant,
        detail: "CHANGE (Pin Interrupt Event)",
        doc: "Triggers callback on any voltage change (RISING or FALLING)."
    },
    {
        name: "FALLING",
        kind: vscode.CompletionItemKind.Constant,
        detail: "FALLING (Pin Interrupt Event: HIGH -> LOW)",
        doc: "Triggers callback on falling edge transition."
    },
    {
        name: "RISING",
        kind: vscode.CompletionItemKind.Constant,
        detail: "RISING (Pin Interrupt Event: LOW -> HIGH)",
        doc: "Triggers callback on rising edge transition."
    },
    // ── Language Keywords & Control Flow ──────────────────────────────────────
    {
        name: "var",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "var name = value",
        doc: "Declares a dynamic variable. Automatically infers type and supports objects, arrays, numbers, and strings.",
        snippet: "var ${1:name} = ${2:value}"
    },
    {
        name: "const",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "const name = value",
        doc: "Declares an immutable constant.",
        snippet: "const ${1:NAME} = ${2:value}"
    },
    {
        name: "fn",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "fn name(args) { ... }",
        doc: "Declares a named function or lambda closure.",
        snippet: "fn ${1:name}(${2:args}) {\n\t${0}\n}"
    },
    {
        name: "class",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "class Name(params) { ... }",
        doc: "Declares an object-oriented class with constructor parameters and methods.",
        snippet: "class ${1:Name}(${2:params}) {\n\tfn ${3:method}() {\n\t\t${0}\n\t}\n}"
    },
    {
        name: "self",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "self.member",
        doc: "Reference to the current class instance within method bodies."
    },
    {
        name: "import",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "import \"path/to/module.dolphin\"",
        doc: "Imports external Dolphin source files or drivers.",
        snippet: "import \"${1:path/to/file.dolphin}\""
    },
    {
        name: "loop",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "loop (i, 0, 10) / loop (item in items) / loop (cond) / loop { }",
        doc: "Unified looping keyword supporting Range Loops, Foreach, While Condition, and Infinite Loops.",
        snippet: "loop (${1:i}, ${2:0}, ${3:10}) {\n\t${0}\n}"
    },
    {
        name: "if",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "if (condition) { ... }",
        doc: "Conditional branch statement.",
        snippet: "if (${1:condition}) {\n\t${0}\n}"
    },
    {
        name: "else",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "else { ... }",
        doc: "Else branch for conditional statements.",
        snippet: "else {\n\t${0}\n}"
    },
    {
        name: "return",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "return value",
        doc: "Returns a value from a function."
    },
    {
        name: "break",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "break",
        doc: "Terminates the nearest enclosing loop."
    },
    {
        name: "continue",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "continue",
        doc: "Skips to the next iteration of the nearest enclosing loop."
    },
    {
        name: "true",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "true (Boolean)",
        doc: "Boolean true literal."
    },
    {
        name: "false",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "false (Boolean)",
        doc: "Boolean false literal."
    },
    {
        name: "null",
        kind: vscode.CompletionItemKind.Keyword,
        detail: "null",
        doc: "Null / empty reference literal."
    },
    // ── Hardware Classes & Pin APIs ───────────────────────────────────────────
    {
        name: "pin",
        kind: vscode.CompletionItemKind.Function,
        detail: "pin(pinNumber, mode) -> Pin",
        doc: "Creates a hardware GPIO pin controller. Example: `pin led = pin(13, OUTPUT)`.",
        snippet: "pin ${1:led} = pin(${2:13}, ${3|OUTPUT,INPUT,INPUT_PULLUP|})"
    },
    {
        name: "Pin",
        kind: vscode.CompletionItemKind.Class,
        detail: "Pin(pinNumber, mode) -> Pin",
        doc: "Class for hardware GPIO pin control with `.write()`, `.read()`, `.toggle()`, and `.on('change', cb)`.",
        snippet: "Pin(${1:13}, ${2|OUTPUT,INPUT,INPUT_PULLUP|})"
    },
    {
        name: "LEDDriver",
        kind: vscode.CompletionItemKind.Class,
        detail: "LEDDriver(pinNumber) -> LEDDriver",
        doc: "Hardware LED & Relay Driver with `.on()`, `.off()`, `.toggle()`, and `.beep(times, duration)`.",
        snippet: "LEDDriver(${1:13})"
    },
    {
        name: "watch",
        kind: vscode.CompletionItemKind.Function,
        detail: "watch(intervalMs, callback) -> Timer",
        doc: "Non-blocking cyclic timer and debounce engine. Runs callback periodically without blocking main execution.",
        snippet: "watch(${1:500}, fn() {\n\t${0}\n})"
    },
    {
        name: "pulse",
        kind: vscode.CompletionItemKind.Function,
        detail: "pulse(pin, pattern_or_count, delayMs?)",
        doc: "Generates square-wave pulses, PWM buzzer beeps, or LED blink patterns in 1 line.",
        snippet: "pulse(${1:pinNumber}, [${2:100, 50, 100}])"
    },
    {
        name: "count",
        kind: vscode.CompletionItemKind.Function,
        detail: "count(from, to, step?, delayMs?, callback?) -> Array",
        doc: "Universal mathematical iterator & progression engine supporting 12 patterns:\n- `count(5)` -> 0 to 5\n- `count(1, 5)` -> 1 to 5\n- `count(0, 10, 2)` -> step 2\n- `count(10, 0, '-2')` -> countdown\n- `count(1, 64, '*2')` -> exponential\n- `count(64, 1, '/2')` -> halving\n- `count(1, 20, '%2')` -> modulo filter\n- `count(1, 6, '^2')` -> power/square\n- `count(0, 50, '#5')` -> random jump\n- `count(1, 6, '~')` -> random shuffle\n- `count([3, 4])` -> 2D Grid [[0,0], ... [2,3]]\n- `count(0, 5, 1, 500, fn)` -> timed hardware loop",
        snippet: "count(${1:0}, ${2:10})"
    },
    {
        name: "grid",
        kind: vscode.CompletionItemKind.Function,
        detail: "grid(rows, cols, callback?) -> Array",
        doc: "2D Grid coordinates generator and matrix iterator `[[0,0], [0,1], ... [rows-1, cols-1]]`.",
        snippet: "grid(${1:3}, ${2:4})"
    },
    {
        name: "sleep",
        kind: vscode.CompletionItemKind.Function,
        detail: "sleep(ms) -> void",
        doc: "Suspends execution for specified milliseconds without CPU hogging.",
        snippet: "sleep(${1:1000})"
    },
    {
        name: "delay",
        kind: vscode.CompletionItemKind.Function,
        detail: "delay(ms) -> void",
        doc: "Hardware delay in milliseconds (Arduino compatible).",
        snippet: "delay(${1:500})"
    },
    {
        name: "millis",
        kind: vscode.CompletionItemKind.Function,
        detail: "millis() -> int",
        doc: "Returns the number of milliseconds passed since the microcontroller or application booted."
    },
    {
        name: "micros",
        kind: vscode.CompletionItemKind.Function,
        detail: "micros() -> int",
        doc: "Returns the number of microseconds passed since boot."
    },
    {
        name: "sync",
        kind: vscode.CompletionItemKind.Function,
        detail: "sync(fn, { retry: 3, delay: 500, fallback: val }) -> var",
        doc: "Universal auto-retry and fallback wrapper for network, sensor, and I/O tasks.",
        snippet: "sync(fn() {\n\t${1:return sensor.read()}\n}, { retry: ${2:3}, delay: ${3:500} })"
    },
    {
        name: "Patro",
        kind: vscode.CompletionItemKind.Module,
        detail: "Patro -> Native Nepali Date, Bikram Sambat & Panchang Module",
        doc: "Dolphin Native Nepali Calendar & Vedic Panchang Engine:\n- `Patro.today()` / `Patro.now()`\n- `Patro.adToBs(year, month, day)`\n- `Patro.bsToAd(year, month, day)`\n- `Patro.festivals(year)`\n- `Patro.month(year, month)`\n- `Patro.toNepali(num)`",
        snippet: "Patro.today()"
    },
    {
        name: "NepaliDate",
        kind: vscode.CompletionItemKind.Module,
        detail: "NepaliDate -> Alias for Patro",
        doc: "Alias for Patro module providing Bikram Sambat and Panchang calculations.",
        snippet: "NepaliDate.today()"
    },
    {
        name: "data",
        kind: vscode.CompletionItemKind.Function,
        detail: "data(source_or_id, col?, value_or_fn?) -> var",
        doc: "Universal Relational & Spreadsheet Data Engine:\n- Cell: `data(id, col)` / `data(id, col, val)`\n- Row: `data(id)` / `data(id, { updates })`\n- Column: `data(col)` / `data('sum(col)')`\n- Formula: `data('total = qty * price')`\n- Filter: `data(fn(row))`",
        snippet: "data(${1:source})"
    },
    {
        name: "pipe",
        kind: vscode.CompletionItemKind.Function,
        detail: "pipe(data, fn1, fn2, fn3...) -> var",
        doc: "Functional data pipeline passing results sequentially through transforming functions.",
        snippet: "pipe(${1:data}, ${2:fn1}, ${3:fn2})"
    },
    {
        name: "print",
        kind: vscode.CompletionItemKind.Function,
        detail: "print(...args) -> void",
        doc: "Prints formatted values to standard output or Serial monitor.",
        snippet: "print(${1:\"\"})"
    },
    {
        name: "println",
        kind: vscode.CompletionItemKind.Function,
        detail: "println(...args) -> void",
        doc: "Prints formatted values followed by a newline.",
        snippet: "println(${1:\"\"})"
    },
    {
        name: "input",
        kind: vscode.CompletionItemKind.Function,
        detail: "input(prompt?) -> string",
        doc: "Reads a line of input from stdin or Serial monitor.",
        snippet: "input(\"${1:Enter: }\")"
    },
    {
        name: "Port",
        kind: vscode.CompletionItemKind.Class,
        detail: "Port(PORT_REG, DDR_REG, defaultVal?) -> Port",
        doc: "Direct memory-mapped 8-bit hardware port register with zero-cycle overhead.",
        snippet: "Port(PORTD, DDRD, 0x00)"
    },
    {
        name: "BitPort",
        kind: vscode.CompletionItemKind.Class,
        detail: "BitPort(p0, p1, p2, p3, p4, p5, p6, p7) -> BitPort",
        doc: "Combines 8 discrete GPIO pins into a virtual parallel port.",
        snippet: "BitPort(${1:2, 3, 4, 5, 6, 7, 8, 9})"
    },
    // ── Hardware & Variable Member Methods ────────────────────────────────────
    {
        name: "write",
        kind: vscode.CompletionItemKind.Method,
        detail: "pin.write(HIGH | LOW | 0 | 1)",
        doc: "Sets digital output voltage level on the pin.",
        snippet: "write(${1|HIGH,LOW|})"
    },
    {
        name: "read",
        kind: vscode.CompletionItemKind.Method,
        detail: "pin.read() -> 0 | 1",
        doc: "Reads current digital voltage level from the GPIO pin."
    },
    {
        name: "toggle",
        kind: vscode.CompletionItemKind.Method,
        detail: "pin.toggle() -> void",
        doc: "Inverts current state of digital output pin (HIGH -> LOW, LOW -> HIGH)."
    },
    {
        name: "on",
        kind: vscode.CompletionItemKind.Method,
        detail: "obj.on(event, callback) -> void",
        doc: "Attaches an event listener callback (e.g. `button.on('click', cb)` or `pin.on('change', cb)`).",
        snippet: "on(\"${1:change}\", fn(${2:val}) {\n\t${0}\n})"
    },
    {
        name: "toHex",
        kind: vscode.CompletionItemKind.Method,
        detail: "num.toHex(width?) -> string",
        doc: "Converts integer to uppercase Hexadecimal string with optional zero-padding. Example: `(255).toHex(4)` -> `'00FF'`.",
        snippet: "toHex(${1:2})"
    },
    {
        name: "toBin",
        kind: vscode.CompletionItemKind.Method,
        detail: "num.toBin(width?) -> string",
        doc: "Converts integer to Binary bit string with optional byte padding. Example: `(5).toBin(8)` -> `'00000101'`.",
        snippet: "toBin(${1:8})"
    },
    {
        name: "toBcd",
        kind: vscode.CompletionItemKind.Method,
        detail: "num.toBcd() -> var",
        doc: "Converts decimal number to Binary-Coded Decimal (BCD) representation for 7-Segment drivers."
    },
    {
        name: "toInt",
        kind: vscode.CompletionItemKind.Method,
        detail: "val.toInt() -> int",
        doc: "Converts string/float value to integer."
    },
    {
        name: "toDouble",
        kind: vscode.CompletionItemKind.Method,
        detail: "val.toDouble() -> double",
        doc: "Converts value to 64-bit floating point number."
    },
    {
        name: "toString",
        kind: vscode.CompletionItemKind.Method,
        detail: "val.toString() -> string",
        doc: "Converts any variable to string representation."
    },
    {
        name: "toBool",
        kind: vscode.CompletionItemKind.Method,
        detail: "val.toBool() -> bool",
        doc: "Converts variable to truthy/falsy boolean."
    },
    {
        name: "has",
        kind: vscode.CompletionItemKind.Method,
        detail: "obj.has(key) -> bool",
        doc: "Checks if an object contains the specified property key.",
        snippet: "has(\"${1:key}\")"
    },
    {
        name: "length",
        kind: vscode.CompletionItemKind.Method,
        detail: "arr.length() -> int",
        doc: "Returns the number of elements in an array or length of a string."
    },
    {
        name: "size",
        kind: vscode.CompletionItemKind.Method,
        detail: "arr.size() -> int",
        doc: "Alias for length(). Returns element count."
    },
    {
        name: "push",
        kind: vscode.CompletionItemKind.Method,
        detail: "arr.push(item) -> void",
        doc: "Appends a new element to the end of the array.",
        snippet: "push(${1:item})"
    },
    // ── Web Server & SSR Engine ───────────────────────────────────────────────
    {
        name: "HTTP",
        kind: vscode.CompletionItemKind.Class,
        detail: "HTTP() -> HttpServer",
        doc: "High-speed native HTTP server with built-in CORS, in-memory Rate Limiting, and Full REST verbs.",
        snippet: "var app = HTTP()\n\napp.get(\"/\", fn(req, res) {\n\tres.html(\"<h1>Hello Dolphin!</h1>\")\n})\n\napp.listen(${1:3000})"
    },
    {
        name: "get",
        kind: vscode.CompletionItemKind.Method,
        detail: "app.get(path, fn(req, res) { ... })",
        doc: "Registers an HTTP GET route handler.",
        snippet: "get(\"${1:/}\", fn(req, res) {\n\t${0}\n})"
    },
    {
        name: "post",
        kind: vscode.CompletionItemKind.Method,
        detail: "app.post(path, fn(req, res) { ... })",
        doc: "Registers an HTTP POST route handler.",
        snippet: "post(\"${1:/api}\", fn(req, res) {\n\tvar body = req[\"body\"]\n\t${0}\n})"
    },
    {
        name: "put",
        kind: vscode.CompletionItemKind.Method,
        detail: "app.put(path, fn(req, res) { ... })",
        doc: "Registers an HTTP PUT route handler."
    },
    {
        name: "del",
        kind: vscode.CompletionItemKind.Method,
        detail: "app.del(path, fn(req, res) { ... })",
        doc: "Registers an HTTP DELETE route handler."
    },
    {
        name: "listen",
        kind: vscode.CompletionItemKind.Method,
        detail: "app.listen(port, callback?)",
        doc: "Starts listening for incoming HTTP connections on the given port.",
        snippet: "listen(${1:3000})"
    },
    {
        name: "html",
        kind: vscode.CompletionItemKind.Method,
        detail: "res.html(htmlContent)",
        doc: "Sends an HTML response with `Content-Type: text/html`.",
        snippet: "html(${1:\"\"})"
    },
    {
        name: "json",
        kind: vscode.CompletionItemKind.Method,
        detail: "res.json(dataObject)",
        doc: "Sends a JSON response with `Content-Type: application/json`.",
        snippet: "json(${1:data})"
    },
    {
        name: "redirect",
        kind: vscode.CompletionItemKind.Method,
        detail: "res.redirect(url)",
        doc: "Sends a 302 HTTP redirect to the specified URL.",
        snippet: "redirect(\"${1:/}\")"
    },
    {
        name: "status",
        kind: vscode.CompletionItemKind.Method,
        detail: "res.status(statusCode)",
        doc: "Sets HTTP response status code (e.g. 200, 404, 500).",
        snippet: "status(${1:200})"
    },
    // ── Database & Storage ────────────────────────────────────────────────────
    {
        name: "Mongo",
        kind: vscode.CompletionItemKind.Class,
        detail: "Mongo.connect(uri) -> MongoDatabase",
        doc: "Native embedded MongoDB and JSON document store.",
        snippet: "var db = Mongo.connect(\"${1:app.db}\")"
    },
    {
        name: "MongoDB",
        kind: vscode.CompletionItemKind.Class,
        detail: "MongoDB.connect(uri) -> MongoDatabase",
        doc: "Alias for Mongo.connect()."
    },
    {
        name: "collection",
        kind: vscode.CompletionItemKind.Method,
        detail: "db.collection(name) -> MongoCollection",
        doc: "Accesses a database collection for document CRUD operations.",
        snippet: "collection(\"${1:items}\")"
    },
    {
        name: "insert",
        kind: vscode.CompletionItemKind.Method,
        detail: "col.insert(documentObject) -> var",
        doc: "Inserts a document record into the collection.",
        snippet: "insert(${1:doc})"
    },
    {
        name: "find",
        kind: vscode.CompletionItemKind.Method,
        detail: "col.find(queryFilter?) -> Array",
        doc: "Queries and returns matching document records from the collection.",
        snippet: "find(${1:{}})"
    },
    {
        name: "remove",
        kind: vscode.CompletionItemKind.Method,
        detail: "col.remove(queryFilter) -> int",
        doc: "Deletes matching document records from the collection.",
        snippet: "remove(${1:{}})"
    },
    {
        name: "update",
        kind: vscode.CompletionItemKind.Method,
        detail: "col.update(queryFilter, updateDoc) -> int",
        doc: "Updates matching document records in the collection."
    },
    // ── Template Engine ───────────────────────────────────────────────────────
    {
        name: "Template",
        kind: vscode.CompletionItemKind.Class,
        detail: "Template.render(templateString, dataObject) -> string",
        doc: "Native SSR Template Engine with `{{variable}}`, `{{loop items as it}}`, `{{if cond}}`, and `{{include 'path'}}`.",
        snippet: "Template.render(${1:templateStr}, ${2:data})"
    },
    // ── Industrial IoT & Protocols ────────────────────────────────────────────
    {
        name: "PLC",
        kind: vscode.CompletionItemKind.Class,
        detail: "PLC.Engine(scanIntervalMs?) -> PLCEngine",
        doc: "IEC 61131-3 Industrial PLC Logic Engine (TON, TOF, TP, CTU, CTD)."
    },
    {
        name: "RTSP",
        kind: vscode.CompletionItemKind.Class,
        detail: "RTSP.stream(url) -> RTSPStream",
        doc: "Native IP Camera Video Ingest & H.264 Demuxer for CCTV systems."
    },
    {
        name: "SIP",
        kind: vscode.CompletionItemKind.Class,
        detail: "SIP.Server(port?) -> SIPServer",
        doc: "RFC 3261 Telecom VoIP Trunk Bridge."
    },
    {
        name: "Modbus",
        kind: vscode.CompletionItemKind.Class,
        detail: "Modbus.RTU(baud, tx, rx) / Modbus.TCP(ip, port)",
        doc: "Industrial Modbus Master & Slave for RS-485 and Ethernet."
    },
    {
        name: "CAN",
        kind: vscode.CompletionItemKind.Class,
        detail: "CAN.begin(baudrate) / CAN.write(packetId, data)",
        doc: "Automotive & Industrial CAN Bus Engine (MCP2515 / Native Controller)."
    },
    {
        name: "HL7",
        kind: vscode.CompletionItemKind.Class,
        detail: "HL7.parse(msg) / HL7.Server()",
        doc: "Healthcare MLLP MSH/PID/OBX message parser for Hospital Information Systems."
    },
    {
        name: "WebSocket",
        kind: vscode.CompletionItemKind.Class,
        detail: "WebSocket.Server() / WebSocket.connect(url)",
        doc: "Real-time bi-directional WebSocket server and client."
    },
    {
        name: "Titan",
        kind: vscode.CompletionItemKind.Class,
        detail: "Titan.Server() / Titan.Client()",
        doc: "Ultra-low latency 24-Byte Binary 'TB' Protocol for Mobile UI and P2P Calling."
    },
    {
        name: "Matrix",
        kind: vscode.CompletionItemKind.Class,
        detail: "Matrix(rows, cols, data?) -> MatrixClass",
        doc: "Native C++ Linear Algebra & Machine Learning Tensor Matrix Engine."
    },
    {
        name: "Sleep",
        kind: vscode.CompletionItemKind.Class,
        detail: "Sleep: { light(ms), deep(ms), until(pin, cond), hibernate() }",
        doc: "Ultra-low-power microcontroller sleep management engine."
    }
];
// Lookup Map for fast O(1) matching
const SYMBOL_MAP = new Map();
for (const sym of DOLPHIN_SYMBOLS) {
    SYMBOL_MAP.set(sym.name, sym);
}
const SIGNATURES = {
    "pin": {
        label: "pin(pinNumber: int, mode: PinMode) -> Pin",
        doc: "Creates a hardware GPIO pin controller.",
        parameters: [
            { label: "pinNumber", doc: "Digital / Analog pin number (e.g. 13, 2, A0)" },
            { label: "mode", doc: "GPIO Mode: OUTPUT, INPUT, or INPUT_PULLUP" }
        ]
    },
    "Pin": {
        label: "Pin(pinNumber: int, mode: PinMode) -> Pin",
        doc: "GPIO pin class instance.",
        parameters: [
            { label: "pinNumber", doc: "Pin number (e.g. 13)" },
            { label: "mode", doc: "Pin mode (OUTPUT, INPUT, INPUT_PULLUP)" }
        ]
    },
    "watch": {
        label: "watch(intervalMs: int, callback: fn()) -> Timer",
        doc: "Non-blocking cyclic timer and debounce scheduler.",
        parameters: [
            { label: "intervalMs", doc: "Time between executions in milliseconds (e.g. 500)" },
            { label: "callback", doc: "Callback function to run every cycle" }
        ]
    },
    "sleep": {
        label: "sleep(ms: int) -> void",
        doc: "Suspends execution for specified milliseconds.",
        parameters: [
            { label: "ms", doc: "Duration in milliseconds" }
        ]
    },
    "pulse": {
        label: "pulse(pin: int, pattern: Array | int, delayMs?: int) -> void",
        doc: "Generates wave pulses or beeps on a pin.",
        parameters: [
            { label: "pin", doc: "Target GPIO pin number" },
            { label: "pattern", doc: "Array of durations [high_ms, low_ms, ...] or repeat count" },
            { label: "delayMs", doc: "Optional pulse interval duration" }
        ]
    },
    "count": {
        label: "count(from: int, to: int, step?: int | string, delayMs?: int, callback?: fn(i)) -> Array",
        doc: "Universal mathematical iterator & progression engine supporting 12 patterns (*, /, %, ^, #, ~, 2D Grid [r, c]).",
        parameters: [
            { label: "from", doc: "Starting integer or 2D grid array [rows, cols]" },
            { label: "to", doc: "Ending integer" },
            { label: "step", doc: "Numeric or symbolic step (e.g. 2, '-2', '*2', '/2', '%2', '^2', '#5', '~')" },
            { label: "delayMs", doc: "Optional millisecond interval delay for timed hardware loop" },
            { label: "callback", doc: "Optional callback fn(i) invoked on every tick" }
        ]
    },
    "grid": {
        label: "grid(rows: int, cols: int, callback?: fn(r, c)) -> Array",
        doc: "2D Grid coordinates matrix generator [[0,0], ... [rows-1, cols-1]].",
        parameters: [
            { label: "rows", doc: "Number of grid rows" },
            { label: "cols", doc: "Number of grid columns" },
            { label: "callback", doc: "Optional callback fn(r, c) invoked on each coordinate" }
        ]
    },
    "sync": {
        label: "sync(callable: fn(), config?: { retry: int, delay: int, fallback: var }) -> var",
        doc: "Auto-retry and fallback engine for robust I/O.",
        parameters: [
            { label: "callable", doc: "Function to execute" },
            { label: "config", doc: "Options object with retry count and fallback value" }
        ]
    },
    "pipe": {
        label: "pipe(data: var, ...transformers: fn(val)) -> var",
        doc: "Data transformation pipeline.",
        parameters: [
            { label: "data", doc: "Initial input data" },
            { label: "...transformers", doc: "Sequential functions processing the data" }
        ]
    },
    "write": {
        label: "write(value: HIGH | LOW | 1 | 0) -> void",
        doc: "Sets digital voltage output state.",
        parameters: [
            { label: "value", doc: "HIGH (5V/3.3V) or LOW (GND/0V)" }
        ]
    },
    "toHex": {
        label: "toHex(width?: int) -> string",
        doc: "Converts integer to hex string.",
        parameters: [
            { label: "width", doc: "Minimum digit width (e.g. 2 for '0F', 4 for '00FF')" }
        ]
    },
    "toBin": {
        label: "toBin(width?: int) -> string",
        doc: "Converts integer to binary bit string.",
        parameters: [
            { label: "width", doc: "Minimum bit width (default 8)" }
        ]
    },
    "insert": {
        label: "insert(document: Object) -> var",
        doc: "Inserts a record document into the database collection.",
        parameters: [
            { label: "document", doc: "Key-value document object to store" }
        ]
    },
    "find": {
        label: "find(query?: Object) -> Array",
        doc: "Queries database collection.",
        parameters: [
            { label: "query", doc: "Optional filter criteria object (e.g. { category: 'tools' })" }
        ]
    },
    "listen": {
        label: "listen(port: int, callback?: fn()) -> void",
        doc: "Starts server on port.",
        parameters: [
            { label: "port", doc: "Port number (e.g. 3000, 8080)" }
        ]
    },
    "get": {
        label: "get(path: string, handler: fn(req, res)) -> void",
        doc: "Registers an HTTP GET route.",
        parameters: [
            { label: "path", doc: "URL route path (e.g. '/', '/items')" },
            { label: "handler", doc: "Callback function receiving req and res" }
        ]
    },
    "post": {
        label: "post(path: string, handler: fn(req, res)) -> void",
        doc: "Registers an HTTP POST route.",
        parameters: [
            { label: "path", doc: "URL route path (e.g. '/api/create')" },
            { label: "handler", doc: "Callback function receiving req and res" }
        ]
    }
};
// ── Extension Lifecycle ───────────────────────────────────────────────────────
function activate(context) {
    context.subscriptions.push(vscode.commands.registerCommand('dolphin.runFile', runFile), vscode.commands.registerCommand('dolphin.checkFile', checkFile), vscode.commands.registerCommand('dolphin.openRepl', openRepl));
    // 1. Comprehensive IntelliSense Auto-Completion Provider
    const completionProvider = vscode.languages.registerCompletionItemProvider('dolphin', {
        provideCompletionItems(document, position) {
            const linePrefix = document.lineAt(position).text.substring(0, position.character);
            const items = [];
            for (const sym of DOLPHIN_SYMBOLS) {
                const item = new vscode.CompletionItem(sym.name, sym.kind);
                item.detail = sym.detail;
                item.documentation = new vscode.MarkdownString(sym.doc);
                if (sym.snippet) {
                    item.insertText = new vscode.SnippetString(sym.snippet);
                }
                // Sort priority: Constants and Functions appear near top
                if (sym.kind === vscode.CompletionItemKind.Constant) {
                    item.sortText = '0_' + sym.name;
                }
                else if (sym.kind === vscode.CompletionItemKind.Keyword) {
                    item.sortText = '1_' + sym.name;
                }
                else if (sym.kind === vscode.CompletionItemKind.Method) {
                    item.sortText = '2_' + sym.name;
                }
                else {
                    item.sortText = '3_' + sym.name;
                }
                items.push(item);
            }
            return items;
        }
    }, '.', ':', '(', '"', '/');
    // 2. Rich Hover Documentation Provider
    const hoverProvider = vscode.languages.registerHoverProvider('dolphin', {
        provideHover(document, position) {
            const range = document.getWordRangeAtPosition(position);
            if (!range)
                return null;
            const word = document.getText(range);
            const sym = SYMBOL_MAP.get(word);
            if (sym) {
                const md = new vscode.MarkdownString();
                md.appendCodeblock(sym.detail, 'dolphin');
                md.appendMarkdown(`\n${sym.doc}`);
                return new vscode.Hover(md);
            }
            return null;
        }
    });
    // 3. Live Parameter Signature Help Provider
    const signatureProvider = vscode.languages.registerSignatureHelpProvider('dolphin', {
        provideSignatureHelp(document, position) {
            const lineText = document.lineAt(position).text.substring(0, position.character);
            const match = lineText.match(/([a-zA-Z0-9_]+)\s*\([^()]*$/);
            if (!match)
                return null;
            const fnName = match[1];
            const sigData = SIGNATURES[fnName];
            if (!sigData)
                return null;
            const help = new vscode.SignatureHelp();
            const sigInfo = new vscode.SignatureInformation(sigData.label, new vscode.MarkdownString(sigData.doc));
            for (const param of sigData.parameters) {
                sigInfo.parameters.push(new vscode.ParameterInformation(param.label, new vscode.MarkdownString(param.doc)));
            }
            // Count commas to determine active parameter index
            const argsText = lineText.substring(lineText.lastIndexOf('(') + 1);
            const commaCount = (argsText.match(/,/g) || []).length;
            help.signatures = [sigInfo];
            help.activeSignature = 0;
            help.activeParameter = Math.min(commaCount, sigInfo.parameters.length - 1);
            return help;
        }
    }, '(', ',');
    // 4. Document Symbols Outline Provider (Classes, Functions, Variables)
    const symbolProvider = vscode.languages.registerDocumentSymbolProvider('dolphin', {
        provideDocumentSymbols(document) {
            const symbols = [];
            const text = document.getText();
            const lines = text.split('\n');
            for (let i = 0; i < lines.length; i++) {
                const line = lines[i];
                // Match class declaration: class Name(...)
                const classMatch = line.match(/^class\s+([a-zA-Z0-9_]+)/);
                if (classMatch) {
                    const name = classMatch[1];
                    const range = new vscode.Range(i, 0, i, line.length);
                    symbols.push(new vscode.DocumentSymbol(name, "Class", vscode.SymbolKind.Class, range, range));
                    continue;
                }
                // Match function declaration: fn name(...)
                const fnMatch = line.match(/^\s*fn\s+([a-zA-Z0-9_]+)/);
                if (fnMatch) {
                    const name = fnMatch[1];
                    const range = new vscode.Range(i, 0, i, line.length);
                    symbols.push(new vscode.DocumentSymbol(name, "Function", vscode.SymbolKind.Function, range, range));
                    continue;
                }
                // Match top-level variable: var name = / pin name =
                const varMatch = line.match(/^(?:var|const|pin)\s+([a-zA-Z0-9_]+)/);
                if (varMatch) {
                    const name = varMatch[1];
                    const range = new vscode.Range(i, 0, i, line.length);
                    symbols.push(new vscode.DocumentSymbol(name, "Variable", vscode.SymbolKind.Variable, range, range));
                    continue;
                }
            }
            return symbols;
        }
    });
    context.subscriptions.push(completionProvider, hoverProvider, signatureProvider, symbolProvider);
    // 5. Status bar button for .dolphin files
    const runBtn = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Left, 100);
    runBtn.command = 'dolphin.runFile';
    runBtn.text = '$(play) Run Dolphin';
    runBtn.tooltip = 'Run current .dolphin file (Ctrl+F5)';
    context.subscriptions.push(runBtn);
    context.subscriptions.push(vscode.window.onDidChangeActiveTextEditor(editor => {
        if (editor?.document.languageId === 'dolphin') {
            runBtn.show();
        }
        else {
            runBtn.hide();
        }
    }));
    if (vscode.window.activeTextEditor?.document.languageId === 'dolphin') {
        runBtn.show();
    }
}
function deactivate() { }
//# sourceMappingURL=extension.js.map