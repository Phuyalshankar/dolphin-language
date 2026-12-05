# 🐬 Dolphin Language — Complete API & Functions Master Book
> **100+ Native Functions & Methods Full Reference Manual**: Dolphin Language का सबै Built-in Functions, Array Methods, Object Methods, String Methods, Math, File I/O, Matrix/ML, HTTP Server, Dynamic Template Engine, Microcontrollers (GPIO/WiFi), र Titan Binary Protocol को पूर्ण प्रामाणिक दस्तावेज।

---

## 📋 विषय-सूची (Table of Contents)
1. [ग्लोबल फंक्शनहरू (Global Built-in Functions)](#1-ग्लोबल-फंक्शनहरू-global-built-in-functions)
2. [स्टिङ मेथडहरू (String Native Methods — 25+ Methods)](#2-स्टिङ-मेथडहरू-string-native-methods--25-methods)
3. [एरे मेथडहरू (Array Native Methods — 25+ Methods)](#3-एरे-मेथडहरू-array-native-methods--25-methods)
4. [अब्जेक्ट र म्याप मेथडहरू (Object & Map Methods — 10+ Methods)](#4-अब्जेक्ट-र-म्याप-मेथडहरू-object--map-methods--10-methods)
5. [गणितीय र र्यान्डम फंक्सनहरू (Math & Random Module)](#5-गणितीय-र-र्यान्डम-फंक्सनहरू-math--random-module)
6. [म्याट्रिक्स र मेसिन लर्निङ (Matrix & ML Module)](#6-म्याट्रिक्स-र-मेसिन-लर्निङ-matrix--ml-module)
7. [फाइल र सिस्टम मोड्युल (File, Date & Process)](#7-फाइल-र-सिस्टम-मोड्युल-file-date--process)
8. [वेब सर्भर र HTTP मोड्युल (HTTP & Template Engine)](#8-वेब-सर्भर-र-http-मोड्युल-http--template-engine)
9. [वेबसकेट र वेबसकेट सर्भर (WebSocket Module)](#9-वेबसकेट-र-वेबसकेट-सर्भर-websocket-module)
10. [टाइटन बाइनरी प्रोटोकल (Titan Protocol Module)](#10-टाइटन-बाइनरी-प्रोटोकल-titan-protocol-module)
11. [माइक्रोकन्ट्रोलर र हार्डवेयर (Hardware, GPIO & WiFi)](#11-माइक्रोकन्ट्रोलर-र-हार्डवेयर-hardware-gpio--wifi)
12. [टाइमर र एसिन्क्रोनस मोड्युल (Timers & Async/Await)](#12-टाइमर-र-एसिन्क्रोनस-मोड्युल-timers--asyncawait)

---

## 1. ग्लोबल फंक्शनहरू (Global Built-in Functions)

| फंक्शन (Function) | विवरण (Description) | उदाहरण (Example Code) |
|---|---|---|
| `print(...args)` | कन्सोलमा आउटपुट प्रिन्ट गर्छ। | `print("Hello", 123, true)` |
| `println(...args)` | कन्सोलमा नयाँ लाइनसहित प्रिन्ट गर्छ। | `println("Output with newline")` |
| `input(prompt)` | प्रयोगकर्ताबाट कन्सोल इन्पुट लिन्छ। | `var name = input("Enter Name: ")` |
| `count(from, to, step?, delay?, cb?)` | विश्वस्तरीय सार्वभौम इटरेटर र एरे जेनेरेटर (For loop को विकल्प)। | `var nums = count(1, 10)` # [1, 2, ..., 10] |
| `watch(target, condition, callback)` | नन-ब्लकिङ पेरिओडिक टाइमर, पिन डिबाउन्स र सेन्सर अलर्ट। | `watch(500, fn() { print("Tick") })` |
| `pulse(target, pattern, delay?)` | १ लाइनमा सिंगल पल्स, बहु-बीप, र PWM ब्रिदिङ फेड बनाउँछ। | `pulse(13, [100, 50, 100])` # LED Beep |
| `Sleep.deep(ms)` / `Sleep.light(ms)` | माइक्रोकन्ट्रोलरको ब्याट्री बचाउने अल्ट्रा-लो-पावर स्लिप। | `Sleep.deep(60000)` # ६० सेकेन्ड स्लिप |
| `len(val)` | String वा Array को लम्बाई फर्काउँछ। | `var size = len([10, 20, 30])` # Output: 3 |
| `range(start, end)` | तोकिएको संख्यासम्मको एरे लिस्ट बनाउँछ। | `var nums = range(0, 5)` # [0, 1, 2, 3, 4] |
| `type(val)` / `typeof val` | डेटा टाइप (string, int, array, etc.) फर्काउँछ। | `print(type("Dolphin"))` # Output: "string" |
| `toHex(width?)` | नम्बरलाई Hexadecimal स्ट्रिङ बनाउँछ। | `(255).toHex(2)` # "FF" |
| `toBin(width?)` | नम्बरलाई Binary बिट स्ट्रिङ बनाउँछ। | `(5).toBin(8)` # "00000101" |
| `toBcd()` | नम्बरलाई Binary-Coded Decimal (BCD) बनाउँछ। | `(25).toBcd()` # BCD Output |
| `parseInt(str)` | String लाई Integer मा रूपान्तरण गर्छ। | `var n = parseInt("42")` # Output: 42 |
| `parseFloat(str)` | String लाई Float/Double मा रूपान्तरण गर्छ। | `var f = parseFloat("3.14")` |
| `str(val)` | जुनसुकै डेटा लाई String मा बदल्छ। | `var s = str(100)` |
| `int(val)` | Number लाई Integer बनाउँछ। | `var i = int(45.99)` # Output: 45 |
| `float(val)` | Number लाई Decimal Float बनाउँछ। | `var d = float(50)` |
| `isOdd(num)` | संख्या बिजोर (Odd) हो कि होइन। | `print(isOdd(7))` # Output: true |
| `isEven(num)` | संख्या जोडी (Even) हो कि होइन। | `print(isEven(8))` # Output: true |

---

## 2. स्टिङ मेथडहरू (String Native Methods — 25+ Methods)

| मेथड (Method) | विवरण (Description) | उदाहरण (Example Code) |
|---|---|---|
| `str.split(delim)` | String लाई एरे लिस्टमा टुक्र्याउँछ। | `"a,b,c".split(",")` # ["a", "b", "c"] |
| `str.trim()` | अगाडि र पछाडिको खाली ठाउँ हटाउँछ। | `"  hello  ".trim()` # "hello" |
| `str.trimStart()` | अगाडिको खाली ठाउँ मात्र हटाउँछ। | `"  hi".trimStart()` # "hi" |
| `str.trimEnd()` | पछाडिको खाली ठाउँ मात्र हटाउँछ। | `"hi  ".trimEnd()` # "hi" |
| `str.toUpperCase()` | सबै अक्षरहरू ठूलो (Capital) बनाउँछ। | `"dolphin".toUpperCase()` # "DOLPHIN" |
| `str.toLowerCase()` | सबै अक्षरहरू सानो (Small) बनाउँछ। | `"DOLPHIN".toLowerCase()` # "dolphin" |
| `str.startsWith(sub)` | तोकिएको अक्षरबाट सुरु भएको छ कि छैन। | `"hello".startsWith("he")` # true |
| `str.endsWith(sub)` | तोकिएको अक्षरमा अन्त्य भएको छ कि छैन। | `"index.html".endsWith(".html")` # true |
| `str.includes(sub)` | तोकिएको substring छ कि छैन। | `"hello world".includes("world")` # true |
| `str.indexOf(sub)` | Substring को पहिलो Index फर्काउँछ। | `"dolphin".indexOf("ph")` # Output: 3 |
| `str.lastIndexOf(sub)` | Substring को अन्तिम Index फर्काउँछ। | `"banana".lastIndexOf("a")` # Output: 5 |
| `str.replace(old, new)` | पहिलो शब्द फेर्छ। | `"apple".replace("a", "o")` # "opple" |
| `str.replaceAll(o, n)` | सबै म्याच हुने शब्दहरू फेर्छ। | `"a-b-c".replaceAll("-", ":")` # "a:b:c" |
| `str.substring(start, end)` | तोकिएको भाग काट्छ। | `"dolphin".substring(0, 3)` # "dol" |
| `str.substr(start, len)` | सुरुवाती विन्दुबाट निश्चित लम्बाई काट्छ। | `"dolphin".substr(3, 4)` # "phin" |
| `str.slice(start, end)` | Python जस्तै index बाट काट्छ। | `"dolphin".slice(0, 3)` # "dol" |
| `str.padStart(len, pad)` | अगाडि थपेर लम्बाई पुऱ्याउँछ। | `"5".padStart(3, "0")` # "005" |
| `str.padEnd(len, pad)` | पछाडि थपेर लम्बाई पुऱ्याउँछ। | `"5".padEnd(3, "0")` # "500" |
| `str.repeat(n)` | String लाई n पटक दोहोऱ्याउँछ। | `"hi ".repeat(3)` # "hi hi hi " |
| `str.charAt(index)` | तोकिएको index को अक्षर फर्काउँछ। | `"cat".charAt(1)` # "a" |
| `str.charCodeAt(index)` | अक्षरको ASCII / Unicode Code फर्काउँछ। | `"A".charCodeAt(0)` # 65 |
| `str.concat(other)` | दुई वा बढी String लाई जोड्छ। | `"hello".concat(" ", "world")` # "hello world" |

---

## 3. एरे मेथडहरू (Array Native Methods — 25+ Methods)

| मेथड (Method) | विवरण (Description) | उदाहरण (Example Code) |
|---|---|---|
| `arr.push(val)` | एरेको अन्तिममा नयाँ वस्तु थप्छ। | `arr.push(40)` |
| `arr.pop()` | एरेको अन्तिम वस्तु निकाल्छ। | `var last = arr.pop()` |
| `arr.shift()` | एरेको पहिलो वस्तु निकाल्छ। | `var first = arr.shift()` |
| `arr.unshift(val)` | एरेको सुरुमा नयाँ वस्तु थप्छ। | `arr.unshift(5)` |
| `arr.join(delim)` | एरेलाई जोडेर String बनाउँछ। | `["a", "b"].join("-")` # "a-b" |
| `arr.indexOf(val)` | वस्तुको index खोज्छ। | `[10, 20].indexOf(20)` # Output: 1 |
| `arr.lastIndexOf(val)` | वस्तुको अन्तिम index खोज्छ। | `[10, 20, 10].lastIndexOf(10)` # Output: 2 |
| `arr.includes(val)` | वस्तु एरेमा छ कि छैन जाँच गर्छ। | `[1, 2, 3].includes(2)` # true |
| `arr.reverse()` | एरेको क्रम उल्टो बनाउँछ। | `[1, 2, 3].reverse()` # [3, 2, 1] |
| `arr.sort()` | एरेलाई क्रमानुसार मिलाउँछ। | `[3, 1, 2].sort()` # [1, 2, 3] |
| `arr.slice(start, end)` | एरेको निश्चित टुक्रा निकाल्छ। | `[1,2,3,4].slice(1, 3)` # [2, 3] |
| `arr.splice(start, count)` | एरेबाट निश्चित संख्यामा वस्तुहरू हटाउँछ। | `arr.splice(1, 2)` |
| `arr.concat(otherArr)` | दुई एरेलाई जोडेर एउटै बनाउँछ। | `[1].concat([2, 3])` # [1, 2, 3] |
| `arr.flat()` | Nested एरेलाई Flatten गर्छ। | `[[1, 2], [3]].flat()` # [1, 2, 3] |
| `arr.map(fn)` | हरेक वस्तुमा नियम लागू गरी नयाँ एरे बनाउँछ।| `[1, 2].map(fn(x) { return x * 2 })` # [2, 4] |
| `arr.filter(fn)` | शर्त पूरा गर्ने वस्तुहरू मात्र छान्छ। | `[1, 2, 3].filter(fn(x) { return x > 1 })` |
| `arr.reduce(fn, init)` | एरेको सबै वस्तु जोडेर/हिसाब गरेर एउटै मान दिन्छ। | `[1,2,3].reduce(fn(a,b){return a+b}, 0)` # 6 |
| `arr.forEach(fn)` | हरेक वस्तुमा लुप चलाउँछ। | `arr.forEach(fn(item) { print(item) })` |
| `arr.find(fn)` | शर्त म्याच गर्ने पहिलो वस्तु खोज्छ। | `[5, 12, 8].find(fn(x) { return x > 10 })` # 12 |
| `arr.findIndex(fn)` | शर्त म्याच गर्ने पहिलो वस्तुको index खोज्छ।| `[5, 12, 8].findIndex(fn(x) { return x > 10 })` # 1 |
| `arr.some(fn)` | कुनै एउटा वस्तुले शर्त पूरा गर्छ कि गर्दैन। | `[1, 2, 3].some(fn(x) { return x > 2 })` # true |
| `arr.every(fn)` | सबै वस्तुले शर्त पूरा गर्छन् कि गर्दैनन्। | `[2, 4, 6].every(fn(x) { return isEven(x) })` # true |
| `arr.fill(val)` | एरेका सबै ठाउँमा एउटै मान भर्छ। | `[1, 2, 3].fill(0)` # [0, 0, 0] |

---

## 4. अब्जेक्ट र म्याप मेथडहरू (Object & Map Methods — 10+ Methods)

| मेथड (Method) | विवरण (Description) | उदाहरण (Example Code) |
|---|---|---|
| `Object.keys(obj)` | Object को सबै Key हरू फर्काउँछ। | `Object.keys({"a": 1, "b": 2})` # ["a", "b"] |
| `Object.values(obj)` | Object को सबै Value हरू फर्काउँछ। | `Object.values({"a": 1, "b": 2})` # [1, 2] |
| `Object.entries(obj)` | Key-Value जोडी एरे फर्काउँछ। | `Object.entries({"a": 1})` # [["a", 1]] |
| `obj.has(key)` | Key छ कि छैन जाँच गर्छ। | `obj.has("name")` # Output: true |
| `obj.size()` | Object मा कतिवटा Key छन् फर्काउँछ। | `obj.size()` # Output: 2 |
| `obj.keys()` | Object का सबै Key हरू निकाल्छ। | `obj.keys()` # ["name", "age"] |
| `obj.values()` | Object का सबै Value हरू निकाल्छ। | `obj.values()` # ["Dolphin", 2.0] |
| `obj.entries()` | Nested Entry एरे लिस्ट निकाल्छ। | `obj.entries()` |

---

## 5. गणितीय र र्यान्डम फंक्सनहरू (Math & Random Module)

```dolphin
# Math Utilities
print(Math.abs(-10))       # Output: 10
print(Math.pow(2, 3))      # Output: 8 (2^3)
print(Math.sqrt(16))       # Output: 4
print(Math.floor(4.9))     # Output: 4
print(Math.ceil(4.1))      # Output: 5
print(Math.round(4.5))     # Output: 5
print(Math.min(10, 20))    # Output: 10
print(Math.max(10, 20))    # Output: 20
print(Math.sin(0))         # Output: 0
print(Math.cos(0))         # Output: 1
print(Math.PI)             # Output: 3.1415926535...

# Random Module
var randInt = Random.int(1, 100)    # 1 देखि 100 सम्मको र्यान्डम Integer
var randFloat = Random.float()      # 0.0 देखि 1.0 सम्मको Decimal
```

---

## 6. म्याट्रिक्स र मेसिन लर्निङ (Matrix & ML Module)

Dolphin मा Native C++ High-Speed Matrix Multiplications र Neural Network Activations समावेश छन्:

```dolphin
# 2D Matrix Multiplication
var A = [[1, 2], [3, 4]]
var B = [[5, 6], [7, 8]]

var C = Matrix.matmul(A, B)
print("Matrix Multiplication C:", C)

# Matrix Transpose
var T = Matrix.transpose(A)
print("Transposed Matrix:", T)

# Neural Network Activations
var sig = ML.sigmoid(0.5)
var relu = ML.relu(-2.0)
print("Sigmoid:", sig, "ReLU:", relu)
```

---

## 7. फाइल र सिस्टम मोड्युल (File, Date & Process)

### File Operations:
```dolphin
# Read File
var text = File.read("data.txt")

# Write File
File.write("output.txt", "Dolphin Language Output")

# Append File
File.append("log.txt", "New Log Entry\n")

# File Existence & Delete
if (File.exists("old.txt")) {
    File.delete("old.txt")
}
```

### Date & System Process:
```dolphin
var now = Date.now()          # Current Timestamp in ms
print("Current Time:", now)

var env_path = Process.env("PATH")  # System Environment Variable
print("System PATH:", env_path)

# Process.exit(0)             # Exit Application Cleanly
```

---

## 8. वेब सर्भर र HTTP मोड्युल (HTTP & Template Engine)

```dolphin
import "HTTP"

var server = HTTP.Server()

# GET Route with URL Params
server.get("/user/:id", fn(req, res) {
    var userId = req.params["id"]
    res.json({ "user_id": userId, "role": "Developer" })
})

# POST Route with Body JSON Auto-Parse
server.post("/api/save", fn(req, res) {
    var title = req.body["title"]
    res.status(201).json({ "saved": title })
})

# Static File Server
server.static("public")

# Dynamic Template Rendering
var tpl = "<h1>Hello {{ name }}</h1>"
server.get("/hello", fn(req, res) {
    var html = Template.render(tpl, { "name": "Shankar" })
    res.html(html)
})

server.listen(3000)
```

---

## 9. वेबसकेट र वेबसकेट सर्भर (WebSocket Module)

Real-time Bi-directional Push Messaging:

```dolphin
import "WebSocket"

var wsServer = WebSocket.Server(8080)

wsServer.on("connection", fn(ws) {
    print("⚡ New WebSocket Client Connected!")
    
    ws.on("message", fn(msg) {
        print("Received Client Message:", msg)
        ws.send("Server Reply: " + msg)
    })
})
```

---

## 10. टाइटन बाइनरी प्रोटोकल (Titan Protocol Module)

Microsecond Ultra-Low Latency 24-Byte Binary Signaling Protocol:

```dolphin
import "Titan"

# 1. Titan Protocol Server (Port 9123)
var server = Titan.Server()

server.on("invite", fn(ctx) {
    print("📞 Call Invite from Ext:", ctx.senderExt, "to Ext:", ctx.targetExt)
})

server.listen(9123)

# 2. Titan Protocol Client (Ext 101)
var client = Titan.Client("127.0.0.1", 9123, 101)
client.call(102, "video_stream")
```

---

## 11. माइक्रोकन्ट्रोलर र हार्डवेयर (Hardware, GPIO & WiFi)

```dolphin
# Hardware Digital Pin IO
pin led = pin(2, OUTPUT)
pin btn = pin(4, INPUT_PULLUP)

led.write(LOW)       # Active Low ON
var state = btn.read() # Read Digital State

# Analog IO
var sensorVal = GPIO.analogRead(34)
GPIO.analogWrite(12, 128) # PWM Control

# WiFi Station & Access Point (Hotspot)
WiFi.connect("MyRouter", "Password123")
WiFi.softAP("Dolphin_AP", "12345678")
print("Local IP:", WiFi.ip())
print("Hotspot IP:", WiFi.softAPIP())
```

---

## 12. टाइमर र एसिन्क्रोनस मोड्युल (Timers & Async/Await)

```dolphin
# One-time Timer Delay (ms)
setTimeout(fn() {
    print("Executed after 2 seconds!")
}, 2000)

# Periodic Interval Timer (ms)
var count = 0
setInterval(fn() {
    count = count + 1
    print("Heartbeat count:", count)
}, 1000)

# Blocking Sleep in Execution Loop
sleep(500)  # Sleep for 500ms
```

---

## 13. फूलस्ट्याक वेब, UI कम्पोनेन्ट र मोङ्गो डेटाबेस (Fullstack Web & Document DB)

### १. UI.page() "Page as a Variable" र Reusable Component `{{include}}`:

```dolphin
# १. मोङ्गो डकुमेन्ट डेटाबेस कनेक्ट गर्ने
var db = Mongo.connect("school.db")
var studentsCol = db.collection("students")

# २. HTML पेजहरूलाई सिधै C++ मेमोरी भेरिएबल बनाउने
var DashboardPage = UI.page("views/dashboard.html")
var StudentsPage  = UI.page("views/students.html")

# ३. HTTP सर्भर, CORS र DDoS Rate Limiting
var app = HTTP()
app.cors(true)
app.rateLimit(100, 60) # १०० अनुरोध प्रति मिनेट (Auto 429 Blocking)

# ४. डेटा इन्जेक्सन र ०.१ms Server-Side Rendering
app.get("/", fn(req, res) {
    res.render(DashboardPage, {
        "title": "Dolphin Academy OS",
        "student_list": studentsCol.find(),
        "total_count": studentsCol.count()
    })
})

app.listen(3000)
```

```html
<!-- views/dashboard.html -->
<!DOCTYPE html>
<html>
<head><title>{{title}}</title></head>
<body class="bg-slate-950 text-white">

    <!-- Reusable Navbar Component Included via 1 line -->
    {{include "components/navbar.html"}}

    <main class="max-w-7xl mx-auto py-10">
        <h1>Welcome, {{user.name}}</h1>
        {{loop student_list as s}}
            <div class="card">
                <h3>{{s.name}}</h3>
                <p>Roll: {{s.roll}} | Fee: Rs. {{s.fee}}</p>
            </div>
        {{endloop}}
    </main>

    <!-- Reusable Footer Component -->
    {{include "components/footer.html"}}
</body>
</html>
```

---

## 14. औद्योगिक स्वचालन र PLC इन्जिन (IEC 61131-3 Industrial PLC)

```dolphin
# १. औद्योगिक PLC इन्जिन सुरु गर्ने (20ms Scan Cycle)
var plc = PLC.Engine(20)

# २. फ्याक्ट्री Modbus RS-485 बस जोड्ने
var mb = Modbus.RTU(9600, 17, 16) # Baud, TX, RX

# ३. Cyclic Scan लजिक
watch(20, fn() {
    # On-Delay Timer T0 (500ms)
    var motorTimer = plc.TON("T0", plc.M[0].toBool(), 500)
    
    # Count Up Counter C0 (१० पटक गन्ने)
    var counter = plc.CTU("C0", plc.X[1].toBool(), false, 10)
    
    # भौतिक आउटपुट रिले Y0 चलाउने
    plc.Y[0] = motorTimer["Q"]
    
    # इन्भर्टरबाट डाटा पढ्ने
    var regs = mb.readHoldingRegisters(1, 40001, 10)
})
```

---

## 15. स्मार्ट NVR क्यामेरा र टाइटन P2P स्ट्रिमिङ (RTSP & Titan P2P Relay)

```dolphin
# १. IP क्यामेराको RTSP स्ट्रिम तान्ने (Port 554)
var camera = RTSP.stream("rtsp://admin:12345@192.168.1.100:554/live")
var titan = Titan.Server()

# २. शून्य-डिकोडिङ Zero-Copy H.264 भिडियो रिले
camera.on("frame", fn(rawNAL) {
    titan.broadcast(Titan.pack(Titan.CMD.VIDEO_FRAME, 0, 0, rawNAL))
})

# ३. क्यामेरा-टु-मोबाइल Direct P2P (<2ms Zero Server Bandwidth)
titan.on("p2pOffer", fn(ctx) {
    ctx.respondCandidate("192.168.1.100:554")
})
```

---

## 16. टेलिकम IP-PBX र SIP ट्रङ्किङ (RFC 3261 Telecom Gateway)

```dolphin
# १. स्ट्यान्डर्ड SIP टेलिकम गेटवे (Port 5060)
var sip = SIP.Server(5060)
sip.listen()

# २. आन्तरिक टाइटन PBX (Port 5442)
var pbx = Titan.Server()

# ३. बाहिरबाट आउने फोन कललाई मोबाइल एपमा पठाउने
sip.on("invite", fn(req) {
    print("📞 Incoming Telecom Call from: " + req["from"])
    pbx.broadcast(Titan.pack(Titan.CMD.INVITE, 0, 101, "Incoming Call"))
})
```

---

## 17. 🎨 Dolphin UB (Universal Blocks & Dynamic UI Engine)

Dolphin UB ले बिना कुनै React/Vue/Angular ब्वायलरप्लेट सिधै Dolphin कोडबाटै अति आकर्षक, आधुनिक र रेस्पोन्सिभ वेब/कियोस्क इन्टरफेस बनाउँछ:

```dolphin
import "@dolphin/web"
import "@dolphin/ub"

var app = HTTP.Server()

app.get("/", fn(req, res) {
    var page = UB.page({ title: "Smart NVR Kiosk", theme: "dark" })

    page.add(UB.header({
        title: "🐬 Dolphin Smart NVR Dashboard",
        subtitle: "Real-time 300-Camera Monitoring Console",
        badge: "v2.0 Live"
    }))

    var mem = System.memory()
    var cpu = System.cpu()
    var disk = System.disk()

    page.add(UB.grid([
        UB.stat({ label: "RAM Usage", value: mem.formatted, icon: "🧠", color: "blue" }),
        UB.stat({ label: "CPU Load", value: cpu.formatted, icon: "⚡", color: "green" }),
        UB.stat({ label: "Storage Free", value: disk.formatted, icon: "💾", color: "purple" }),
        UB.stat({ label: "नेपाली मिति", value: aja().miti, icon: "🇳🇵", color: "red" })
    ]))

    res.html(page.render())
})

app.listen(8080)
```

---

## 18. 🖥️ वास्तविक हार्डवेयर र OS कर्नल मोनिटरिङ (`System`)

विन्डोज र लिनक्स कर्नलबाट प्रत्यक्ष वास्तविक कार्यसम्पादन मेट्रिक्स पढ्ने इन्जिन:

```dolphin
var mem = System.memory()
println("RAM:  " + mem.formatted + " (Used: " + mem.used_gb + " GB / Total: " + mem.total_gb + " GB)")

var disk = System.disk()
println("Disk: " + disk.formatted + " (Free: " + disk.free_gb + " GB / Total: " + disk.total_gb + " GB)")

var cpu = System.cpu()
println("CPU:  " + cpu.formatted)
```

---

## 19. 🇳🇵 १००-वर्षीय नेपाली विक्रम संवत् क्यालेन्डर (वि.सं. २००० - २१००)

```dolphin
var today = aja()
println("नेपाली मिति: " + today.miti)    # २०८३ भाद्र २, मंगलबार
println("समय:        " + today.samaya)  # 12:35 PM
println("गते:        " + today.gate)    # 2
println("बार:        " + today.bar)     # मंगलबार
println("महिना:      " + today.mahina)  # भाद्र
println("वर्ष:       " + today.barsa)   # २०८३
```

---

## 20. 📐 टाइटन ज्योमेट्री र एभरेस्ट बस बाइनरी रिले (Titan Geometry & Everest Bus 0x5442)

Dolphin र C++20 को **TitanGeometryEngine** ले भिडियो सम्पादन (Video NLE), SCADA र PLC HMI का लागि साझा बाइनरी ट्रान्सफर्म इन्जिन प्रदान गर्दछ:

```dolphin
# १. C++20 हेडर इन्क्लुड (runtime/titan_geometry_engine.hpp)
# शून्य JSON र शून्य Modbus नीति (Zero-JSON, Zero-Modbus)

# २. २४-बाइट बाइनरी हेडर संरचना (0x5442 'TB'):
# [Signature 2B] [Version 1B] [Cmd 1B] [Sender 4B] [Target 4B]
# [Length 4B]    [Seq 4B]     [Session 2B] [Flags 1B] [CRC8 1B]

# ३. मुख्य बाइनरी अन्तरक्रियात्मक ओपकोडहरू (120 FPS Interactive Relay):
# - 0x60: CMD_SPATIAL_SELECT    (२९ बाइट्स) — नोड चयन/डिसेलेक्ट
# - 0x61: CMD_SPATIAL_DRAG      (४५ बाइट्स) — १२० FPS सब-पिक्सेल ड्र्याग
# - 0x62: CMD_SPATIAL_SCALE     (३८ बाइट्स) — ८-ह्यान्डल गिझ्मो स्केलिङ
# - 0x63: CMD_SPATIAL_ROTATE    (४१ बाइट्स) — पिभोट रोटेसन
# - 0x64: CMD_SPATIAL_CROP      (४५ बाइट्स) — नन-डिस्ट्रक्टिभ क्रप
# - 0x66: CMD_EVEREST_REG_WRITE (३० बाइट्स) — Everest Bus १६-बिट रेजिस्टर
# - 0x69: CMD_SPATIAL_DUPLICATE (४० बाइट्स) — १ साइकलमा हुबहु नोड क्लोन
# - 0x6B: CMD_SPATIAL_DRAW_PATH (४९ बाइट्स) — भेक्टर क्याड पेन स्ट्रोक

# ४. ब्राउजर र हार्डवेयर कम्युनिकेसन:
# - Browser: Native WebSocket (ArrayBuffer mode) — २४-बाइट बाइनरी फ्रेम पठाउँछ
# - PLC / SCADA / Hardware: Direct Raw TCP Relay (Port 9092)
```

---

*Official Complete Master Reference Guide — Dolphin Programming Language Ecosystem (v2.0).*

