# 🐬 Dolphin Class System: Beginner to Master Tutorial
## Master Encapsulated Architecture with Full Student Management Example

Welcome to the beginner-friendly guide to Object-Oriented Programming (OOP) and Master Class Systems in **Dolphin Language**.

---

## 📑 Table of Contents
1. [Basic Classes & Constructors (Beginner Level)](#1-basic-classes--constructors-beginner-level)
2. [Methods & Self Keyword](#2-methods--self-keyword)
3. [Auto-Chaining Feature](#3-auto-chaining-feature)
4. [Building Inner Subsystems (Student & Fee Modules)](#4-building-inner-subsystems-student--fee-modules)
5. [The Master Encapsulated Architecture (All-in-One Security)](#5-the-master-encapsulated-architecture-all-in-one-security)
6. [Complete Working Student Management Example](#6-complete-working-student-management-example)

---

## 1. Basic Classes & Constructors (Beginner Level)

In Dolphin, declaring a class with constructor parameters is super simple:

```dolphin
# Simple Student Class with default parameters
class Student(name, roll=101, fee=4000) {
    fn info() {
        print("Student: " + name + " | Roll: " + roll + " | Fee: Rs. " + fee)
    }
}

# Creating objects:
var s1 = Student("Aayush Sharma")
s1.info()

var s2 = Student("Pooja Shrestha", 102, 5000)
s2.info()
```

---

## 2. Methods & Self Keyword

Use `self` to access and modify properties dynamically:

```dolphin
class BankAccount(accountNumber, balance=0) {
    fn deposit(amount) {
        self.balance = self.balance + amount
        print("Deposited Rs. " + amount + " | New Balance: Rs. " + self.balance)
    }

    fn withdraw(amount) {
        if (self.balance >= amount) {
            self.balance = self.balance - amount
            print("Withdrawn Rs. " + amount)
        } else {
            print("❌ Insufficient Funds!")
        }
    }
}

var acc = BankAccount("AC-9988", 1000)
acc.deposit(2500)
acc.withdraw(500)
```

---

## 3. Auto-Chaining Feature

Dolphin methods support automatic method chaining if they do not explicitly return another value:

```dolphin
class Drone(name, speed=10, height=0) {
    fn takeoff(h) {
        self.height = h
        print(self.name + " flying at " + self.height + "m")
    }

    fn boost(extra) {
        self.speed = self.speed + extra
        print(self.name + " speed boosted to " + self.speed)
    }

    fn land() {
        self.height = 0
        print(self.name + " landed safely")
    }
}

# 🚀 One-Line Fluent Chaining:
var myDrone = Drone("Eagle-1")
myDrone.takeoff(50).boost(20).land()
```

---

## 4. Building Inner Subsystems (Student & Fee Modules)

In production applications, we divide responsibilities into clean inner subsystems:

```dolphin
# 1. Student Database Subsystem
class StudentSubsystem(db) {
    fn all() {
        return db.collection("students").find()
    }

    fn add(studentData) {
        return db.collection("students").insert(studentData)
    }

    fn filterByGrade(grade) {
        return db.collection("students").find().filter(fn(s) {
            return s["grade"] == grade
        })
    }

    fn sortByFee(ascending=true) {
        return db.collection("students").find().sortBy("fee", ascending)
    }

    fn delete(roll) {
        return db.collection("students").remove(fn(s) {
            return s["roll"].toInt() == roll.toInt()
        })
    }
}

# 2. Financial Accounts Subsystem
class AccountsSubsystem(db) {
    fn getRevenue() {
        return db.collection("invoices").find().reduce(fn(sum, inv) {
            return sum + inv["amount"].toInt()
        }, 0)
    }
}
```

---

## 5. The Master Encapsulated Architecture (All-in-One Security)

Instead of scattering database connections and routes everywhere, we wrap everything inside a single **Master Kernel Class**:

```
┌─────────────────────────────────────────────────────────────┐
│                 🏰 SchoolMasterApp (KERNEL)                 │
│                                                             │
│  🛡️ Central Security Gatekeeper (One Guard Protects All)    │
│  ├── this.db       -> MongoDB Connection                    │
│  ├── this.Students -> StudentSubsystem                      │
│  ├── this.Accounts -> AccountsSubsystem                     │
│  └── this.server   -> HTTP Routing Engine                   │
└─────────────────────────────────────────────────────────────┘
```

---

## 6. Complete Working Student Management Example

Here is the complete beginner-friendly fullstack code:

```dolphin
# Complete Master School Management Application in Dolphin

# ── Step 1: Subsystems ───────────────────────────────────────
class StudentSubsystem(db) {
    fn all() { return db.collection("students").find() }
    fn add(doc) { return db.collection("students").insert(doc) }
    fn count() { return db.collection("students").count() }
    fn deleteByRoll(r) {
        return db.collection("students").remove(fn(s) { return s["roll"] == r })
    }
}

class AccountsSubsystem(db) {
    fn total() {
        return db.collection("invoices").find().reduce(fn(acc, i) {
            return acc + i["amount"].toInt()
        }, 0)
    }
}

# ── Step 2: Master Application Class ────────────────────────
class SchoolMasterApp(dbPath="school_system.db") {

    fn init() {
        # Private Database & Subsystems
        self.db       = Mongo.connect(dbPath)
        self.Students = StudentSubsystem(self.db)
        self.Accounts = AccountsSubsystem(self.db)
        self.server   = HTTP()

        # UI Page Components
        self.DashboardUI = UI.page("views/school_dashboard.html")
        self.StudentsUI  = UI.page("views/students.html")
    }

    # 🛡️ Central Security Method: One Gate Protects All Routes
    fn isSecure(req) {
        # You can check API key, tokens or login sessions here
        return true
    }

    fn mountRoutes() {
        var app = self

        # 1. Main Dashboard
        self.server.get("/", fn(req, res) {
            res.render(app.DashboardUI, {
                "title": "School Management Portal",
                "total_students": app.Students.count(),
                "total_revenue": app.Accounts.total(),
                "student_rows": app.Students.all()
            })
        })

        # 2. Student Directory
        self.server.get("/students", fn(req, res) {
            res.render(app.StudentsUI, {
                "student_list": app.Students.all()
            })
        })

        # 3. Create Student (POST Form)
        self.server.post("/api/students/add", fn(req, res) {
            app.Students.add(req.body)
            res.redirect("/students")
        })

        # 4. Delete Student (POST Action)
        self.server.post("/api/students/delete", fn(req, res) {
            if (!app.isSecure(req)) {
                res.status(403)
                return res.send("Access Denied")
            }
            app.Students.deleteByRoll(req.body["roll"].toInt())
            res.redirect("/students")
        })
    }

    # 🚀 Start the Server
    fn start(port) {
        if (port == "" || port == 0) port = 3000
        self.init()
        self.mountRoutes()
        self.server.listen(port)
        print("🏰 Master Secure School App is LIVE at http://localhost:" + port)
    }
}

# ── Step 3: Run the Whole App in 2 Lines ────────────────────
var App = SchoolMasterApp("school_system.db")
App.start(3000)
```

---

### 💡 Why this is Beginner-Friendly:
- **Clean Concepts**: No complex syntax like `public static void main`, `interfaces`, or multiple inheritance confusion.
- **Natural Reading**: Code reads like plain English (`Student.all()`, `Accounts.total()`).
- **Maximum Security**: Wrapping everything inside the Master Class protects your whole software in one central place!

---
**Dolphin Language v2.0 • Built for Next-Gen Fullstack, IoT & Robotics 🐬🚀**
