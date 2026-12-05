# 🐬 Complete Guide: Building Full-Stack Web Apps with Dolphin UB & Titan

Welcome to the fullstack web tutorial for **Dolphin Language v2.0**!

Dolphin is designed for **Zero-Boilerplate Full-Stack Web Applications, Smart Kiosks, NVR Appliances, and IoT Control Consoles** compiling directly to native C++17 with ~5MB RAM usage.

---

## 📑 Table of Contents
1. [Why Dolphin for Web & Appliances?](#1-why-dolphin-for-web--appliances)
2. [Project Setup with Packages (`@dolphin/web`, `@dolphin/ub`)](#2-project-setup-with-packages)
3. [Dolphin UB (Universal Blocks & Reactive UI Engine)](#3-dolphin-ub-universal-blocks--reactive-ui-engine)
4. [Live System & Hardware Monitoring (`System.memory()`)](#4-live-system--hardware-monitoring)
5. [Native Bikram Sambat Date Integration (`aja()`)](#5-native-bikram-sambat-date-integration)
6. [Embedded Document Database (`DB.open`)](#6-embedded-document-database)
7. [REST APIs & Static File Serving](#7-rest-apis--static-file-serving)
8. [Real-time WebSocket & Titan Protocol Streams](#8-real-time-websocket--titan-protocol-streams)

---

## 1. Why Dolphin for Web & Appliances?

| Feature | ⚛️ Traditional (Node / React / Python) | 🐬 Dolphin Native Web Engine |
| :--- | :--- | :--- |
| **Dependencies** | 500 MB – 1 GB `node_modules` | **0 KB (Zero external dependencies)** |
| **Memory Footprint** | 200 MB – 500 MB RAM | **5 MB RAM (100x lighter)** |
| **Execution Speed** | V8 / Python Interpreter overhead | **Native C++17 Machine Speed** |
| **Hardware Metrics** | Third-party packages | **Native OS Kernel Monitoring (`System.memory()`)** |
| **Deployment** | Docker + Node runtime + Nginx | **Single standalone `.exe` or Linux binary** |

---

## 2. Project Setup with Packages

```bash
# Create a new fullstack project
dolphin new my_app --web
cd my_app

# Add official modules
dolphin add @dolphin/web
dolphin add @dolphin/ub
dolphin add @dolphin/patro
```

---

## 3. Dolphin UB (Universal Blocks & Reactive UI Engine)

Dolphin UB allows you to build modern, responsive, and styled interfaces directly in Dolphin code without managing separate complex HTML/JS boilerplates:

```javascript
import "@dolphin/web"
import "@dolphin/ub"

var app = HTTP.Server()

app.get("/", fn(req, res) {
    var page = UB.page({
        title: "Enterprise Dashboard",
        theme: "dark"
    })

    // Header Block
    page.add(UB.header({
        title: "🐬 Dolphin Smart Appliance Hub",
        subtitle: "Real-time Monitoring & Management Console",
        badge: "v2.0 Live"
    }))

    // Real-time Metrics Grid
    var mem = System.memory()
    var cpu = System.cpu()
    var disk = System.disk()

    page.add(UB.grid([
        UB.stat({ label: "RAM Usage", value: mem.formatted, icon: "🧠", color: "blue" }),
        UB.stat({ label: "CPU Load", value: cpu.formatted, icon: "⚡", color: "green" }),
        UB.stat({ label: "Storage Free", value: disk.formatted, icon: "💾", color: "purple" }),
        UB.stat({ label: "Nepali Miti", value: aja().miti, icon: "🇳🇵", color: "red" })
    ]))

    // Interactive Action Card
    page.add(UB.card({
        title: "Device Controls",
        content: UB.button({
            label: "🚨 Trigger Security Alarm",
            action: "/api/alarm",
            style: "danger"
        })
    }))

    res.html(page.render())
})

app.listen(8080)
println("🚀 Live at http://localhost:8080")
```

---

## 4. Live System & Hardware Monitoring

Dolphin includes built-in OS-level kernel diagnostic functions for commercial appliances:

```javascript
var mem = System.memory()
println("Process RAM: " + mem.process_mb + " MB")
println("Total RAM:   " + mem.total_gb + " GB")
println("Used RAM:    " + mem.used_gb + " GB")
println("Load:        " + mem.percent + "%")

var disk = System.disk()
println("Free Space:  " + disk.free_gb + " GB")
println("Total Space: " + disk.total_gb + " GB")

var cpu = System.cpu()
println("CPU Load:    " + cpu.formatted)
```

---

## 5. Native Bikram Sambat Date Integration

Dolphin provides native, 100-year Bikram Sambat (वि.सं. २००० - २१००) functions out of the box:

```javascript
var today = aja()
println("नेपाली मिति: " + today.miti)    // २०८३ भाद्र २, मंगलबार
println("समय:        " + today.samaya)  // 12:30 PM
println("गते:        " + today.gate)    // 2
println("बार:        " + today.bar)     // मंगलबार
println("महिना:      " + today.mahina)  // भाद्र
println("वर्ष:       " + today.barsa)   // २०८३
```

---

## 6. Embedded Document Database

Persistent JSON document storage with zero setup:

```javascript
var db = DB.open("storage/data.db")
var devices = db.collection("devices")

// Insert
devices.insert({ id: 101, name: "Gate Camera", ip: "192.168.1.50" })

// Query
var all = devices.find()

// Remove
devices.remove(fn(d) { return d.id == 101 })
```

---

## 7. Real-Time WebSocket & Titan Protocol

```javascript
// WebSocket Server
var ws = WebSocket.Server(8081)
ws.on("connection", fn(client) {
    client.send("Connected to Dolphin Real-Time Stream")
})

// Titan 24-Byte Binary Server
var titan = Titan.Server()
titan.listen(8888)
titan.on("packet", fn(pkt) {
    println("Received Titan Packet: Opcode " + pkt.cmd + " from Ext " + pkt.senderExt)
})
```
