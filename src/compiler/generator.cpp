#include "ast.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include <sstream>
#include <stdexcept>
#include <regex>
#include <iostream>
#include <unordered_set>
#include <fstream>

// ─── Helper: compileArgs ─────────────────────────────────────────────────────
static std::string compileArgs(const std::vector<std::unique_ptr<Expr>>& args, CodegenContext& ctx) {
    std::string result = "std::vector<var>{";
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0) result += ", ";
        result += args[i]->compile(ctx);
    }
    return result + "}";
}

static std::string compileArgsComma(const std::vector<std::unique_ptr<Expr>>& args, CodegenContext& ctx) {
    std::string result = "";
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0) result += ", ";
        result += args[i]->compile(ctx);
    }
    return result;
}

// ─── LiteralExpr ─────────────────────────────────────────────────────────────
std::string LiteralExpr::compile(CodegenContext& ctx) const {
    switch (kind) {
        case LIT_NULL:    return "var()";
        case LIT_BOOL:    return value == "true" ? "var(true)" : "var(false)";
        case LIT_INT:     return "var(" + value + ")";
        case LIT_DOUBLE:  return "var(" + value + ")";
        case LIT_STRING:  {
            // value is already "\"...\""
            std::string escaped = "";
            for (char c : value) {
                if (c == '\n') {
                    escaped += "\\n";
                } else if (c == '\r') {
                    escaped += "\\r";
                } else {
                    escaped += c;
                }
            }
            return "var(" + escaped + ")";
        }
        case LIT_TEMPLATE: {
            // Convert `hello ${name}!` to C++ string concatenation
            // Template literal is stored as "`...`"
            std::string raw = value.substr(1, value.length() - 2); // strip backticks
            std::string result = "var(std::string(\"\")";
            size_t i = 0;
            std::string buf;
            while (i < raw.size()) {
                if (raw[i] == '$' && i + 1 < raw.size() && raw[i+1] == '{') {
                    if (!buf.empty()) {
                        result += " + var(\"" + buf + "\")";
                        buf.clear();
                    }
                    i += 2; // skip ${
                    std::string expr_str;
                    int depth = 1;
                    while (i < raw.size() && depth > 0) {
                        if (raw[i] == '{') depth++;
                        else if (raw[i] == '}') { depth--; if (depth == 0) break; }
                        expr_str += raw[i++];
                    }
                    if (i < raw.size()) i++; // skip }
                    result += " + var(" + expr_str + ")";
                } else if (raw[i] == '\\' && i + 1 < raw.size()) {
                    char esc = raw[i+1];
                    switch (esc) {
                        case 'n':  buf += "\\n"; break;
                        case 't':  buf += "\\t"; break;
                        case 'r':  buf += "\\r"; break;
                        default:   buf += '\\'; buf += esc; break;
                    }
                    i += 2;
                } else {
                    // Escape double quotes and newlines inside C++ string
                    if (raw[i] == '"') buf += "\\\"";
                    else if (raw[i] == '\n') buf += "\\n";
                    else if (raw[i] == '\r') buf += "\\r";
                    else buf += raw[i];
                    i++;
                }
            }
            if (!buf.empty()) result += " + var(\"" + buf + "\")";
            result += ")";
            return result;
        }
    }
    return "var()";
}

// ─── IdentifierExpr ───────────────────────────────────────────────────────────
std::string IdentifierExpr::compile(CodegenContext& ctx) const {
    // User declarations shadow built-in function/namespace names. Without
    // this, e.g. `int count = 42; print(count)` would emit dolphin_count().
    if (ctx.isDeclared(name) && name != "self" && name != "__super__") {
        return name;
    }
    // Map IoT namespaces + builtins
    if (name == "print")       return "dolphin_print";
    if (name == "println")     return "dolphin_println";
    if (name == "input")       return "dolphin_input";
    if (name == "len")         return "dolphin_len";
    if (name == "range")       return "dolphin_range";
    if (name == "type")        return "dolphin_typeof";
    if (name == "parseInt")    return "dolphin_parseInt";
    if (name == "parseFloat")  return "dolphin_parseFloat";
    if (name == "str")         return "dolphin_str";
    if (name == "int")         return "dolphin_int";
    if (name == "float")       return "dolphin_float";
    if (name == "Math")        return "DolphinMath";
    if (name == "JSON")        return "DolphinJSON";
    if (name == "File")        return "DolphinFile";
    if (name == "Audio")       return "DolphinAudio";
    if (name == "Date")        return "DolphinDate";
    if (name == "miti")        return "dolphin_miti";
    if (name == "samaya")      return "dolphin_samaya";
    if (name == "gate")        return "dolphin_gate";
    if (name == "bar")         return "dolphin_bar";
    if (name == "mahina")      return "dolphin_mahina";
    if (name == "barsa")       return "dolphin_barsa";
    if (name == "aja" || name == "aaja" || name == "Aja" || name == "Aaja") return "dolphin_aja";
    if (name == "nepali")      return "dolphin_nepali";
    if (name == "Miti" || name == "Patro" || name == "NepaliDate") return "DolphinMiti";
    if (name == "UB" || name == "DolphinUB" || name == "DolphinCSS") return "DolphinUB";
    if (name == "Danphe")      return "DolphinDanphe";
    if (name == "DB" || name == "Mongo" || name == "MongoDB") return "DB";
    if (name == "Random")      return "DolphinRandom";
    if (name == "Process")     return "DolphinProcess";
    if (name == "System" || name == "Sys" || name == "Board") return "DolphinSystem";
    if (name == "Dolphin")     return "DolphinRuntime";
    if (name == "Wifi" || name == "WiFi") return "DolphinWifi";
    if (name == "Bluetooth")   return "DolphinBT";
    if (name == "GPIO")        return "DolphinGPIO";
    if (name == "Http" || name == "HTTP") return "DolphinHttp";
    if (name == "Tcp" || name == "TCP")   return "DolphinTCP";
    if (name == "Modbus")      return "DolphinModbus";
    if (name == "CAN")         return "DolphinCAN";
    if (name == "Zigbee")      return "DolphinZigbee";
    if (name == "HL7")         return "DolphinHL7";
    if (name == "OUTPUT")      return "DOLPHIN_OUTPUT";
    if (name == "INPUT")       return "DOLPHIN_INPUT";
    if (name == "INPUT_PULLUP") return "DOLPHIN_INPUT_PULLUP";
    if (name == "HIGH")        return "DOLPHIN_HIGH";
    if (name == "LOW")         return "DOLPHIN_LOW";
    if (name == "Sleep" || name == "sleep") return "DolphinSleep";
    if (name == "count")       return "dolphin_count";
    if (name == "watch")       return "dolphin_watch";
    if (name == "pulse")       return "dolphin_pulse";
    if (name == "pipe")        return "dolphin_pipe";
    if (name == "sync")        return "dolphin_sync";
    if (name == "self")        return "__self__";
    if (name == "__super__")   return "__super_class__";  // parent factory for super() calls
    return name;
}

// ─── BinaryExpr ──────────────────────────────────────────────────────────────
std::string BinaryExpr::compile(CodegenContext& ctx) const {
    if (op == ".") {
        std::string lhs_str = lhs->compile(ctx);
        auto id = dynamic_cast<IdentifierExpr*>(rhs.get());
        if (id) {
            std::string name = id->name;
            if (name == "length") {
                return lhs_str + ".length()";
            }
            auto lhs_id = dynamic_cast<IdentifierExpr*>(lhs.get());
            // GPIO constants must not be emitted as `DolphinGPIO.OUTPUT`: on
            // real Arduino/ESP targets `OUTPUT`, `INPUT`, `INPUT_PULLUP`,
            // `HIGH` and `LOW` are preprocessor macros, so `DolphinGPIO.OUTPUT`
            // expands to invalid C++ (`DolphinGPIO.0x1`). Map them to the
            // macro-safe DOLPHIN_* constants instead.
            if (lhs_id && lhs_id->name == "GPIO") {
                if (name == "INPUT")        return "DOLPHIN_INPUT";
                if (name == "OUTPUT")       return "DOLPHIN_OUTPUT";
                if (name == "INPUT_PULLUP") return "DOLPHIN_INPUT_PULLUP";
                if (name == "HIGH")         return "DOLPHIN_HIGH";
                if (name == "LOW")          return "DOLPHIN_LOW";
            }
            if ((lhs_str.length() >= 7 && lhs_str.substr(0, 7) == "Dolphin") ||
                lhs_str == "DanpheReg" ||
                lhs_str == "WiFi" || lhs_str == "Bluetooth" || lhs_str == "Zigbee" || 
                lhs_str == "CAN" || lhs_str == "Modbus" || lhs_str == "HL7" || lhs_str == "Titan" || lhs_str == "WebSocket" ||
                lhs_str == "HTTP" || lhs_str == "TCP" || lhs_str == "File" || lhs_str == "Dolphin" || lhs_str == "GPIO" || lhs_str == "Template" ||
                lhs_str == "Matrix" || lhs_str == "ML") {
                return lhs_str + "." + name;
            }
            if (lhs_id && ctx.getDeclaredType(lhs_id->name) == "pin") {
                return lhs_str + "." + name;
            }
            static const std::unordered_set<std::string> native_var_methods = {
                "on", "emit", "once", "off", "listen", "get", "post", "serve_static",
                "push", "add", "size", "has", "trim", "isEven", "isOdd", "keys",
                "values", "entries", "filter", "map", "forEach", "toInt", "toDouble", "toString",
                "transpose", "matmul", "sigmoid", "sigmoidDerivative", "relu", "reluDerivative", "toArray",
                "close", "status", "send", "json", "split", "join", "indexOf", "toLowerCase", "toUpperCase", "substring"
            };
            if (native_var_methods.count(name)) {
                return lhs_str + "." + name;
            } else {
                return lhs_str + "[\"" + name + "\"]";
            }
        }
        return lhs_str + "." + rhs->compile(ctx);
    }

    std::string l = lhs->compile(ctx);
    std::string r = rhs->compile(ctx);

    // Exponent
    if (op == "**") return "dolphin_pow(" + l + ", " + r + ")";

    // Bitwise / logical operators
    if (op == "&")  return "(" + l + " & " + r + ")";
    if (op == "|")  return "(" + l + " | " + r + ")";
    if (op == "^")  return "(" + l + " ^ " + r + ")";
    if (op == "<<") return "(" + l + " << " + r + ")";
    if (op == ">>") return "(" + l + " >> " + r + ")";

    return "(" + l + " " + op + " " + r + ")";
}

// ─── UnaryExpr ────────────────────────────────────────────────────────────────
std::string UnaryExpr::compile(CodegenContext& ctx) const {
    std::string operand = rhs->compile(ctx);
    if (postfix) return "(" + operand + op + ")";
    if (op == "~") return "dolphin_bitnot(" + operand + ")";
    return "(" + op + operand + ")";
}

// ─── TypeofExpr ──────────────────────────────────────────────────────────────
std::string TypeofExpr::compile(CodegenContext& ctx) const {
    return "dolphin_typeof(" + expr->compile(ctx) + ")";
}

// ─── NewExpr ─────────────────────────────────────────────────────────────────
std::string NewExpr::compile(CodegenContext& ctx) const {
    std::string compiled_class_name = class_name;
    if (class_name == "Date") compiled_class_name = "DolphinDate";
    else if (class_name == "Pin" || class_name == "pin") compiled_class_name = "Pin";
    std::string result = compiled_class_name + "(" + compileArgs(args, ctx) + ")";
    return result;
}

// ─── AwaitExpr ────────────────────────────────────────────────────────────────
std::string AwaitExpr::compile(CodegenContext& ctx) const {
    return "co_await " + expr->compile(ctx);
}

// ─── CallExpr ────────────────────────────────────────────────────────────────
std::string CallExpr::compile(CodegenContext& ctx) const {
    auto* binExpr = dynamic_cast<BinaryExpr*>(callee.get());
    if (binExpr && binExpr->op == ".") {
        // Method call: obj.method(args)
        std::string obj_code = binExpr->lhs->compile(ctx);
        auto* id = dynamic_cast<IdentifierExpr*>(binExpr->rhs.get());
        std::string method_name = id ? id->name : binExpr->rhs->compile(ctx);
        std::string args_code = compileArgs(args, ctx);

        // server.static(dir) — C++ keyword "static" maps to serve_static
        if (method_name == "static") {
            return obj_code + ".serve_static(" + compileArgsComma(args, ctx) + ")";
        }

        // Embed File.read at compile time on hardware targets
        if (obj_code == "DolphinFile" && method_name == "read" && ctx.hardware_target && !args.empty()) {
            auto* lit = dynamic_cast<LiteralExpr*>(args[0].get());
            if (lit && (lit->kind == LiteralExpr::LIT_STRING || lit->kind == LiteralExpr::LIT_TEMPLATE)) {
                std::string path = lit->value;
                if (path.length() >= 2 && (path.front() == '"' || path.front() == '`')) {
                    path = path.substr(1, path.length() - 2);
                }
                std::ifstream f(path);
                if (f.is_open()) {
                    std::stringstream ss;
                    ss << f.rdbuf();
                    std::string file_content = ss.str();
                    std::string escaped = "\"";
                    for (char c : file_content) {
                        if (c == '"') escaped += "\\\"";
                        else if (c == '\n') escaped += "\\n";
                        else if (c == '\r') escaped += "\\r";
                        else escaped += c;
                    }
                    escaped += "\"";
                    return "var(" + escaped + ")";
                }
            }
        }

        // ── Arduino Library Bridge: method call on a lib object ──────────────
        auto* lhs_id = dynamic_cast<IdentifierExpr*>(binExpr->lhs.get());
        if (lhs_id && ctx.arduino_lib_objects.count(lhs_id->name)) {
            return obj_code + "." + method_name + "(" + compileArgsComma(args, ctx) + ")";
        }

        // Check if object is a pin
        if (lhs_id && ctx.getDeclaredType(lhs_id->name) == "pin") {
            return obj_code + "." + method_name + "(" + compileArgsComma(args, ctx) + ")";
        }

        // Check if native namespace
        if ((obj_code.length() >= 7 && obj_code.substr(0, 7) == "Dolphin") ||
            obj_code == "DanpheReg" ||
            obj_code == "WiFi" || obj_code == "Bluetooth" || obj_code == "Zigbee" || 
            obj_code == "CAN" || obj_code == "Modbus" || obj_code == "PLC" || obj_code == "RTSP" || obj_code == "SIP" || obj_code == "HL7" || obj_code == "Titan" || obj_code == "WebSocket" || 
            obj_code == "GPS" || obj_code == "SDCard" || obj_code == "SD" || obj_code == "Sensor" ||
            obj_code == "HTTP" || obj_code == "TCP" || obj_code == "File" || obj_code == "DB" || obj_code == "Mongo" || obj_code == "MongoDB" || obj_code == "UI" ||
            obj_code == "Data" || obj_code == "Table" || obj_code == "Patro" || obj_code == "NepaliDate" ||
            obj_code == "Miti" || obj_code == "Aaja" || obj_code == "Aja" || obj_code == "Date" ||
            obj_code == "Dolphin" || obj_code == "GPIO" || obj_code == "Template" ||
            obj_code == "Matrix" || obj_code == "ML") {
            return obj_code + "." + method_name + "(" + compileArgsComma(args, ctx) + ")";
        }

        // Check if native var method. Keep this list in sync with the methods
        // defined on class var in runtime/core.hpp so calls resolve directly
        // instead of degrading into obj["method"]() (which turns arrays/strings
        // into objects and returns null).
        static const std::unordered_set<std::string> native_var_methods = {
            "add", "pop", "shift", "unshift",
            "on", "emit", "once", "off", "listen", "get", "post", "put", "del", "use", "write",
            "isArray", "isBool", "isDouble", "isFunction", "isInt", "isMatrix", "isNull",
            "isObject", "isPromise", "isString", "toBool",
            "push", "size", "has", "trim", "isEven", "isOdd", "keys", "length",
            "values", "entries", "filter", "map", "find", "findOne", "forEach", "reduce",
            "sort", "sortBy", "reverse", "join", "split", "indexOf", "substring",
            "toLowerCase", "toUpperCase",
            "toInt", "toDouble", "toString", "toHex", "toBin", "toBcd",
            "transpose", "matmul", "sigmoid", "sigmoidDerivative", "relu", "reluDerivative", "toArray",
            "rotateLeft", "rotateRight", "erase",
            "close", "status", "send", "json",
            // HTTP response & Server methods
            "html", "file", "sendFile", "redirect", "setHeader", "cors", "rateLimit", "serve_static",
            "static"
        };

        if (native_var_methods.count(method_name)) {
            return obj_code + "." + method_name + "(" + compileArgsComma(args, ctx) + ")";
        }

        // General: object-stored function property
        return obj_code + "[\"" + method_name + "\"](" + compileArgsComma(args, ctx) + ")";
    }

    std::string callee_code = callee->compile(ctx);

    // super(args) — call parent factory and copy resulting fields to self
    if (callee_code == "__super_class__") {
        std::string flat;
        for (size_t i = 0; i < args.size(); ++i) {
            if (i) flat += ", ";
            flat += args[i]->compile(ctx);
        }
        return "[&]() -> var { "
               "var __sr__ = __super_class__(std::vector<var>{" + flat + "}); "
               "for (auto& __sf__ : __sr__.as_object()) { "
               "    __self__[__sf__.first] = __sf__.second; } "
               "return var(); }()";
    }

    // Some builtins use different call convention
    if (callee_code == "dolphin_print"   ||
        callee_code == "dolphin_println" ||
        callee_code == "dolphin_len"     ||
        callee_code == "dolphin_range"   ||
        callee_code == "dolphin_input"   ||
        callee_code == "dolphin_typeof"  ||
        callee_code == "dolphin_parseInt"||
        callee_code == "dolphin_parseFloat" ||
        callee_code == "dolphin_str"     ||
        callee_code == "dolphin_int"     ||
        callee_code == "dolphin_float"   ||
        callee_code == "dolphin_pow"     ||
        callee_code == "dolphin_bitnot"  ||
        callee_code == "setTimeout"      ||
        callee_code == "setInterval"     ||
        callee_code == "Pin"             ||
        callee_code == "pin") {
        // These take direct args  
        if (!args.empty()) {
            std::string flat;
            for (size_t i = 0; i < args.size(); ++i) {
                if (i) flat += ", ";
                flat += args[i]->compile(ctx);
            }
            return callee_code + "(" + flat + ")";
        }
        return callee_code + "()";
    }

    return callee_code + "(" + compileArgsComma(args, ctx) + ")";
}

// ─── IndexExpr ────────────────────────────────────────────────────────────────
std::string IndexExpr::compile(CodegenContext& ctx) const {
    return expr->compile(ctx) + "[" + index->compile(ctx) + "]";
}

// ─── ArrayLiteralExpr ────────────────────────────────────────────────────────
std::string ArrayLiteralExpr::compile(CodegenContext& ctx) const {
    std::string result = "var(var_array{";
    for (size_t i = 0; i < elements.size(); ++i) {
        if (i > 0) result += ", ";
        result += elements[i]->compile(ctx);
    }
    return result + "})";
}

// ─── ObjectLiteralExpr ───────────────────────────────────────────────────────
std::string ObjectLiteralExpr::compile(CodegenContext& ctx) const {
    std::string result = "var(var_object{{";
    for (size_t i = 0; i < properties.size(); ++i) {
        if (i > 0) result += ", ";
        result += "{\"" + properties[i].first + "\", " + properties[i].second->compile(ctx) + "}";
    }
    return result + "}})";
}

// ─── LambdaExpr ──────────────────────────────────────────────────────────────
std::string LambdaExpr::compile(CodegenContext& ctx) const {
    std::stringstream ss;
    ss << "var([=](const std::vector<var>& __args__) mutable -> var {\n";

    // Declare parameters from __args__
    for (size_t i = 0; i < args.size(); ++i) {
        ss << "    var " << args[i] << " = __args__.size() > " << i << " ? __args__[" << i << "] : var();\n";
    }
    
    if (is_async) {
        ctx.indent(ss);
        ss << "var _promise = var::Promise();\n";
        ctx.indent(ss);
        ss << "Dolphin.async([=]() mutable {\n";
        
        ctx.indent_level += 2;
        ctx.scope_stack.push_back({ Scope::SCOPE_BLOCK, std::set<std::string>(), "" });
        ctx.typed_scope_stack.push_back({});
        bool old_in_async = ctx.in_async_func;
        ctx.in_async_func = true;
        
        auto block_body = dynamic_cast<BlockStmt*>(body.get());
        if (block_body) {
            for (auto const& stmt : block_body->statements) {
                if (!stmt) continue;
                ctx.indent(ss);
                ss << stmt->compile(ctx);
            }
        } else {
            ctx.indent(ss);
            ss << body->compile(ctx);
        }
        
        ctx.in_async_func = old_in_async;
        ctx.scope_stack.pop_back();
        ctx.typed_scope_stack.pop_back();
        ctx.indent(ss);
        ss << "_promise.resolve(var());\n";
        ctx.indent_level -= 2;
        
        ctx.indent(ss);
        ss << "});\n";
        ctx.indent(ss);
        ss << "return _promise;\n";
        ss << "})";
    } else {
        bool old_in_func = ctx.in_function;
        ctx.in_function = true;
        ctx.scope_stack.push_back({ Scope::SCOPE_BLOCK, std::set<std::string>(), "" });
        ctx.typed_scope_stack.push_back({});

        auto block_body = dynamic_cast<BlockStmt*>(body.get());
        if (block_body) {
            for (auto const& stmt : block_body->statements) {
                if (!stmt) continue;
                ctx.indent(ss);
                ss << stmt->compile(ctx);
            }
            ctx.indent(ss);
            ss << "return var();\n";
        } else {
            ctx.indent(ss);
            ss << body->compile(ctx);
        }

        ctx.scope_stack.pop_back();
        ctx.typed_scope_stack.pop_back();
        ctx.in_function = old_in_func;
        ss << "})";
    }
    return ss.str();
}

// ─── MatchExpr ───────────────────────────────────────────────────────────────
std::string MatchExpr::compile(CodegenContext& ctx) const {
    std::string v = val->compile(ctx);
    std::string tmp = "__match_val__";
    std::string result = "[&]() -> var { var " + tmp + " = " + v + ";";

    for (auto& arm : arms) {
        result += " if (" + tmp + " == " + arm.first->compile(ctx) + ") return " + arm.second->compile(ctx) + ";";
    }
    if (default_arm) {
        result += " return " + default_arm->compile(ctx) + ";";
    } else {
        result += " return var();";
    }
    result += " }()";
    return result;
}

// ─── ListComprehensionExpr ───────────────────────────────────────────────────
std::string ListComprehensionExpr::compile(CodegenContext& ctx) const {
    std::string tmp_arr = "__comp_result__";
    std::string tmp_el  = var_name;
    std::string coll    = container->compile(ctx);
    std::string body_e  = expr->compile(ctx);

    std::string result = "[&]() { var " + tmp_arr + " = var(var_array{});";
    result += " for (auto& " + tmp_el + " : " + coll + ".as_array()) {";
    if (condition) {
        result += " if (" + condition->compile(ctx) + ".toBool()) {";
        result += " " + tmp_arr + ".push_back(" + body_e + ");";
        result += " }";
    } else {
        result += " " + tmp_arr + ".push_back(" + body_e + ");";
    }
    result += " } return " + tmp_arr + "; }()";
    return result;
}

// ─── BlockStmt ───────────────────────────────────────────────────────────────
std::string BlockStmt::compile(CodegenContext& ctx) const {
    std::stringstream ss;
    ss << "{\n";
    ctx.indent_level++;
    ctx.scope_stack.push_back({ Scope::SCOPE_BLOCK, {}, "" });
    ctx.typed_scope_stack.push_back({});

    for (auto const& stmt : statements) {
        if (!stmt) continue;
        ctx.indent(ss);
        std::string code = stmt->compile(ctx);
        ss << code;
        if (code.empty() || code.back() != '\n') ss << "\n";
    }

    ctx.scope_stack.pop_back();
    ctx.typed_scope_stack.pop_back();
    ctx.indent_level--;
    ctx.indent(ss);
    ss << "}\n";
    return ss.str();
}

// ─── ExprStmt ────────────────────────────────────────────────────────────────
std::string ExprStmt::compile(CodegenContext& ctx) const {
    return expr->compile(ctx) + ";";
}

// ─── VarDeclStmt ─────────────────────────────────────────────────────────────
std::string VarDeclStmt::compile(CodegenContext& ctx) const {
    ctx.declare(name);

    // ── Arduino Library Bridge ──────────────────────────────────────────────
    // If the RHS is a call to a known Arduino library class (e.g. DHT(4, DHT22)),
    // emit a native C++ declaration instead of wrapping in var.
    if (initializer) {
        auto* callExpr = dynamic_cast<CallExpr*>(initializer.get());
        if (callExpr) {
            auto* callee_id = dynamic_cast<IdentifierExpr*>(callExpr->callee.get());
            if (callee_id && ctx.arduino_libs.count(callee_id->name)) {
                // Register this variable as an arduino lib object
                ctx.arduino_lib_objects[name] = callee_id->name;
                std::string args_str = compileArgsComma(callExpr->args, ctx);
                std::string lib_type = callee_id->name;
                std::string decl = args_str.empty()
                    ? lib_type + " " + name + ";"
                    : lib_type + " " + name + "(" + args_str + ");";
                if (ctx.hardware_target && ctx.scope_stack.size() == 1) {
                    ctx.global_stream << decl << "\n";
                    return "";
                }
                return decl;
            }
        }
    }
    // ── end Arduino Library Bridge ──────────────────────────────────────────

    std::string val = initializer ? initializer->compile(ctx) : "var()";
    if (ctx.hardware_target && ctx.scope_stack.size() == 1) {
        ctx.global_stream << "var " << name << ";\n";
        return name + " = " + val + ";";
    }
    return "var " + name + " = " + val + ";";
}

std::string TypedDeclStmt::compile(CodegenContext& ctx) const {
    ctx.declareTyped(name, type_name);

    // Arduino Library Bridge: `var dht = DHT(4, DHT22)` parses as a typed
    // declaration (type "var"), so handle it here as well as in VarDeclStmt.
    // Emit a native C++ object declaration instead of wrapping the library
    // object in var (which on AVR would treat it as a callable).
    if (type_name == "var" && initializer) {
        auto* callExpr = dynamic_cast<CallExpr*>(initializer.get());
        if (callExpr) {
            auto* callee_id = dynamic_cast<IdentifierExpr*>(callExpr->callee.get());
            if (callee_id && ctx.arduino_libs.count(callee_id->name)) {
                ctx.arduino_lib_objects[name] = callee_id->name;
                std::string args_str = compileArgsComma(callExpr->args, ctx);
                std::string decl = args_str.empty()
                    ? callee_id->name + " " + name + ";\n"
                    : callee_id->name + " " + name + "(" + args_str + ");\n";
                if (ctx.hardware_target && ctx.scope_stack.size() == 1) {
                    ctx.global_stream << decl;
                    return "";
                }
                return decl;
            }
        }
    }

    std::string actual_type = type_name;
    if (type_name == "const") {
        actual_type = "const var";
    } else if (type_name == "int" || type_name == "string" || type_name == "bool" || type_name == "double" || type_name == "float") {
        actual_type = "var";
    }
    
    std::string init = initializer ? initializer->compile(ctx) : (type_name == "const" ? "var()" : (actual_type == "var" ? "var()" : type_name + "()"));
    
    if (type_name == "const") {
        if (ctx.hardware_target && ctx.scope_stack.size() == 1) {
            ctx.global_stream << "const var " << name << " = " << init << ";\n";
            return "";
        }
        return "const var " + name + " = " + init + ";\n";
    }
    
    if (ctx.hardware_target && ctx.scope_stack.size() == 1) {
        ctx.global_stream << actual_type << " " << name << ";\n";
        return name + " = " + init + ";";
    }
    return actual_type + " " + name + " = " + init + ";\n";
}

// ─── AssignStmt ──────────────────────────────────────────────────────────────
std::string AssignStmt::compile(CodegenContext& ctx) const {
    std::string l = lhs->compile(ctx);
    std::string r = rhs->compile(ctx);

    // Check if lhs is an identifier that has been declared
    auto* id = dynamic_cast<IdentifierExpr*>(lhs.get());
    bool declared = id && ctx.isDeclared(id->name);

    // Also check for self.field assignments (always treated as assignment, not decl)
    bool is_member_access = (l.find('[') != std::string::npos);

    if (!declared && !is_member_access && id && id->name != "self") {
        ctx.declare(id->name);
        if (op == "=") return "var " + l + " = " + r + ";";
        return "var " + l + " = " + l + " " + op.substr(0, op.size()-1) + " " + r + ";";
    }

    if (op == "=") return l + " = " + r + ";";
    return l + " " + op + " " + r + ";";
}

// ─── FuncDeclStmt ─────────────────────────────────────────────────────────────
std::string FuncDeclStmt::compile(CodegenContext& ctx) const {
    std::stringstream ss;
    bool old_fn = ctx.in_function;
    ctx.in_function = true;

    if (is_async) {
        ss << "var " << name << " = var([=](const std::vector<var>& __args__) mutable -> var {\n";
        ss << "    var _promise = var::Promise();\n";
        ss << "    Dolphin.async([=]() mutable {\n";
        ctx.indent_level += 2;
        ctx.scope_stack.push_back({ Scope::SCOPE_INITIALIZER, {}, "" });
        ctx.typed_scope_stack.push_back({});
        bool old_in_async = ctx.in_async_func;
        ctx.in_async_func = true;
        for (size_t i = 0; i < args.size(); ++i) {
            ctx.declare(args[i]);
            ss << "        var " << args[i] << " = __args__.size() > " << i << " ? __args__[" << i << "] : var();\n";
        }
        ss << body->compile(ctx);
        ctx.in_async_func = old_in_async;
        ctx.scope_stack.pop_back();
        ctx.typed_scope_stack.pop_back();
        ss << "        _promise.resolve(var());\n";
        ctx.indent_level -= 2;
        ss << "    });\n";
        ss << "    return _promise;\n";
        ss << "});";
    } else {
        ss << "var " << name << " = var([=](const std::vector<var>& __args__) -> var {\n";
        ctx.scope_stack.push_back({ Scope::SCOPE_INITIALIZER, {}, "" });
        ctx.typed_scope_stack.push_back({});
        for (size_t i = 0; i < args.size(); ++i) {
            ctx.declare(args[i]);
            ss << "    var " << args[i] << " = __args__.size() > " << i << " ? __args__[" << i << "] : var();\n";
        }
        ss << body->compile(ctx);
        ctx.scope_stack.pop_back();
        ctx.typed_scope_stack.pop_back();
        ss << "    return var();\n});";
    }

    ctx.in_function = old_fn;
    ctx.declare(name);
    return ss.str();
}

// ─── IfStmt ──────────────────────────────────────────────────────────────────
std::string IfStmt::compile(CodegenContext& ctx) const {
    std::string result = "if (dolphin_is_true(" + condition->compile(ctx) + ")) {\n";
    ctx.indent_level++;
    result += then_branch->compile(ctx);
    ctx.indent_level--;
    result += "}";
    if (else_branch) {
        result += " else {\n";
        ctx.indent_level++;
        result += else_branch->compile(ctx);
        ctx.indent_level--;
        result += "}";
    }
    return result;
}

// ─── WhileStmt ───────────────────────────────────────────────────────────────
std::string WhileStmt::compile(CodegenContext& ctx) const {
    std::string result = "while (dolphin_is_true(" + condition->compile(ctx) + ")) {\n";
    ctx.indent_level++;
    result += body->compile(ctx);
    ctx.indent_level--;
    result += "}";
    return result;
}

// ─── ForRangeStmt ────────────────────────────────────────────────────────────
std::string ForRangeStmt::compile(CodegenContext& ctx) const {
    std::string s  = start->compile(ctx);
    std::string e  = end->compile(ctx);
    std::string result = "for (var " + var_name + " = " + s + "; " +
                         "(" + var_name + " < " + e + ").as_bool(); ++" + var_name + ") {\n";
    ctx.declare(var_name);
    ctx.indent_level++;
    result += body->compile(ctx);
    ctx.indent_level--;
    result += "}";
    return result;
}

// ─── ForEachStmt ─────────────────────────────────────────────────────────────
std::string ForEachStmt::compile(CodegenContext& ctx) const {
    std::string coll = container->compile(ctx);
    std::string result = "for (auto& __raw_" + var_name + " : (" + coll + ").as_iterable()) {\n";
    ctx.declare(var_name);
    result += "    var " + var_name + " = __raw_" + var_name + ";\n";
    ctx.indent_level++;
    result += body->compile(ctx);
    ctx.indent_level--;
    result += "}";
    return result;
}

// ─── InfiniteLoopStmt ────────────────────────────────────────────────────────
std::string InfiniteLoopStmt::compile(CodegenContext& ctx) const {
    std::string result = "while (true) {\n";
    ctx.indent_level++;
    result += body->compile(ctx);
    ctx.indent_level--;
    result += "}";
    return result;
}

// ─── ReturnStmt ──────────────────────────────────────────────────────────────
std::string ReturnStmt::compile(CodegenContext& ctx) const {
    if (value) return "return " + value->compile(ctx) + ";";
    return "return var();";
}

// ─── BreakStmt ───────────────────────────────────────────────────────────────
std::string BreakStmt::compile(CodegenContext& ctx) const {
    return "break;";
}

// ─── ContinueStmt ────────────────────────────────────────────────────────────
std::string ContinueStmt::compile(CodegenContext& ctx) const {
    return "continue;";
}

// ─── ImportStmt ──────────────────────────────────────────────────────────────
std::string ImportStmt::compile(CodegenContext& ctx) const {
    if (is_cpp_lib) {
        // Register the library name so VarDecl/CallExpr know it is a native C++ type
        ctx.arduino_libs.insert(lib_name);
        // On hardware targets: emit #include (tracked by generateHardwareCode for the header)
        // On non-hardware targets: lib imports are silently skipped (PC has no Arduino.h)
        return "";
    }
    std::stringstream ss;
    for (auto& stmt : resolved_stmts) {
        ctx.indent(ss);
        ss << stmt->compile(ctx) << "\n";
    }
    return ss.str();
}

// ─── TryCatchStmt ────────────────────────────────────────────────────────────
std::string TryCatchStmt::compile(CodegenContext& ctx) const {
    std::string result = "try {\n";
    ctx.indent_level++;
    result += try_block->compile(ctx);
    ctx.indent_level--;
    result += "}";

    if (catch_block) {
        result += " catch (const var& " + catch_var + ") {\n";
        ctx.indent_level++;
        ctx.declare(catch_var);
        result += catch_block->compile(ctx);
        ctx.indent_level--;
        result += "} catch (const std::exception& __ex__) {\n";
        result += "    var " + catch_var + " = var(std::string(__ex__.what()));\n";
        ctx.indent_level++;
        result += catch_block->compile(ctx);
        ctx.indent_level--;
        result += "} catch (...) {\n";
        result += "    var " + catch_var + " = var(\"unknown exception\");\n";
        ctx.indent_level++;
        result += catch_block->compile(ctx);
        ctx.indent_level--;
        result += "}";
    }

    if (finally_block) {
        // Simulate finally using RAII
        result += "\n// finally\n{\n";
        ctx.indent_level++;
        result += finally_block->compile(ctx);
        ctx.indent_level--;
        result += "}";
    }

    return result;
}

// ─── ThrowStmt ───────────────────────────────────────────────────────────────
std::string ThrowStmt::compile(CodegenContext& ctx) const {
    return "throw " + expr->compile(ctx) + ";";
}

// ─── ClassDeclStmt ───────────────────────────────────────────────────────────
// Compiles class declarations to factory functions using the var_object runtime.
//
// class Dog extends Animal {
//     fn init(name) { self.name = name }
//     fn bark() { print(self.name + " barks!") }
// }
// →
// var Dog = var([=](const std::vector<var>& __ctor_args__) mutable -> var {
//     var __self__ = var(var_object{});
//     // Inherited methods from Animal
//     var __parent__ = Animal.__proto__;
//     // Define methods as closures capturing self by reference
//     var __init__ = var([&__self__](const std::vector<var>& __args__) mutable -> var {
//         var name = __args__[0];
//         __self__["name"] = name;
//         return var();
//     });
//     __self__["init"] = __init__;
//     __self__["bark"] = var([&__self__](const std::vector<var>& __args__) mutable -> var {
//         dolphin_print(__self__["name"] + var(" barks!"));
//         return var();
//     });
//     if (__self__["init"].is_callable()) __self__["init"](__ctor_args__);
//     return __self__;
// });
//
std::string ClassDeclStmt::compile(CodegenContext& ctx) const {
    std::stringstream ss;

    // Self-Flow Class Factory ──────────────────────────────────────────────
    ss << "var " << name << " = var([=](const std::vector<var>& __ctor_args__) mutable -> var {\n";
    ss << "    var __self__ = var(var_object{});\n";

    // Initialize Primary Constructor Parameters (e.g. class Drone(name, speed=10, height=0))
    for (size_t i = 0; i < params.size(); ++i) {
        std::string def_val = params[i].default_val ? params[i].default_val->compile(ctx) : "var()";
        ss << "    __self__[\"" << params[i].name << "\"] = __ctor_args__.size() > " << i
           << " ? __ctor_args__[" << i << "] : " << def_val << ";\n";
    }

    // Inheritance: copy parent prototype methods onto __self__ first
    if (!base_class.empty()) {
        ss << "    // Inherit from " << base_class << "\n";
        ss << "    {\n";
        ss << "        var __base__ = " << base_class << "(std::vector<var>{});\n";
        ss << "        for (auto& __kv__ : __base__.as_object()) {\n";
        ss << "            __self__[__kv__.first] = __kv__.second;\n";
        ss << "        }\n";
        ss << "    }\n";
        // __super_class__ is available inside every method for super() calls
        ss << "    var __super_class__ = " << base_class << ";\n";
    }

    // Generate each method (value-capture of __self__; safe via shared_ptr)
    for (auto& method : methods) {
        ss << "\n    // Method: " << method.name << "\n";
        // Capture all by value + __self__ (shared_ptr ensures shared state)
        std::string capture = "=, __self_ref__ = __self__";
        if (!base_class.empty()) capture += ", __super_class__";
        ss << "    __self__[\"" << method.name << "\"] = var(["
           << capture << "](const std::vector<var>& __args__) mutable -> var {\n";
        // Re-bind __self__ so generated code can use it by name
        ss << "        var __self__ = __self_ref__;\n";

        // Primary parameters mapped into method scope if needed
        for (auto& p : params) {
            ss << "        var& " << p.name << " = __self__[\"" << p.name << "\"];\n";
        }

        // Parameter bindings
        for (size_t i = 0; i < method.params.size(); ++i) {
            ss << "        var " << method.params[i] << " = __args__.size() > " << i
               << " ? __args__[" << i << "] : var();\n";
        }

        // Compile body with class context
        CodegenContext method_ctx;
        method_ctx.scope_stack.push_back({ Scope::SCOPE_CLASS, {}, name });
        method_ctx.in_function   = true;
        method_ctx.in_class      = true;
        method_ctx.current_class = name;
        method_ctx.indent_level  = 2;
        for (auto& p : params) method_ctx.declare(p.name);
        for (auto& p : method.params) method_ctx.declare(p);

        std::string body_code = method.body->compile(method_ctx);
        ss << body_code;
        // Auto-Chaining: if method doesn't explicitly return a value, return __self__
        ss << "        return __self__;\n";
        ss << "    });\n";
    }

    // Static pipe method on class instance
    ss << "    __self__[\"pipe\"] = var([__self_ref__ = __self__](const std::vector<var>& __pipe_args__) mutable -> var {\n";
    ss << "        if (__pipe_args__.empty()) return __self_ref__;\n";
    ss << "        var __data__ = __pipe_args__[0];\n";
    ss << "        for (size_t __k__ = 1; __k__ < __pipe_args__.size(); ++__k__) {\n";
    ss << "            std::string __fn_name__ = __pipe_args__[__k__].toString();\n";
    ss << "            if (__self_ref__.has(std::string(__fn_name__)).toBool() && __self_ref__[__fn_name__].isFunction()) {\n";
    ss << "                __data__ = __self_ref__[__fn_name__](std::vector<var>{__data__});\n";
    ss << "            }\n";
    ss << "        }\n";
    ss << "        return __data__;\n";
    ss << "    });\n";

    // Call constructor if custom init() is defined
    ss << "\n    if (__self__.has(std::string(\"init\")).toBool()) {\n";
    ss << "        __self__[\"init\"](__ctor_args__);\n";
    ss << "    }\n";
    ss << "    return __self__;\n";
    ss << "});";

    ctx.declare(name);
    return ss.str();
}

// ─── Top-level code generation ────────────────────────────────────────────────
std::string generateCode(const std::unique_ptr<BlockStmt>& ast) {
    CodegenContext ctx;
    ctx.scope_stack.push_back({ Scope::SCOPE_BLOCK, {}, "" });
    ctx.typed_scope_stack.push_back({});

    std::stringstream ss;
    ss << "// Generated by Dolphin transpiler\n";
    ss << "#include \"dolphin_runtime.hpp\"\n\n";
    ss << "int main() {\n";
    ss << "    dolphin_init();\n";

    for (auto& stmt : ast->statements) {
        ss << "    ";
        ss << stmt->compile(ctx);
        ss << "\n";
    }

    ss << "    DolphinRuntime::EventLoop::instance().run();\n";
    ss << "    return 0;\n";
    ss << "}\n";

    return ss.str();
}

std::string generateHardwareCode(const std::unique_ptr<BlockStmt>& ast) {
    CodegenContext ctx;
    ctx.hardware_target = true;
    ctx.scope_stack.push_back({ Scope::SCOPE_BLOCK, {}, "" });
    ctx.typed_scope_stack.push_back({});

    std::stringstream global_ss;
    std::stringstream setup_ss;
    std::stringstream loop_ss;

    // ── First: collect arduino lib imports (pass 0) ───────────────────────────
    std::vector<std::string> lib_includes;
    for (const auto& stmt : ast->statements) {
        auto* imp = dynamic_cast<const ImportStmt*>(stmt.get());
        if (imp && imp->is_cpp_lib) {
            ctx.arduino_libs.insert(imp->lib_name);
            std::string header = imp->lib_name;
            if (header.length() < 2 || header.substr(header.length() - 2) != ".h")
                header += ".h";
            lib_includes.push_back(header);
        }
    }

    // Find the first top-level infinite loop block
    const Stmt* loopBlock = nullptr;
    const Stmt* loopStmt = nullptr;
    
    for (const auto& stmt : ast->statements) {
        if (auto* loop = dynamic_cast<const InfiniteLoopStmt*>(stmt.get())) {
            loopBlock = loop->body.get();
            loopStmt = stmt.get();
            break;
        }
    }

    // First pass: function and class declarations go to global
    for (const auto& stmt : ast->statements) {
        if (dynamic_cast<const FuncDeclStmt*>(stmt.get()) || dynamic_cast<const ClassDeclStmt*>(stmt.get())) {
            global_ss << stmt->compile(ctx) << "\n";
        }
    }
    // Second pass: variables and other setups go to setup()
    for (const auto& stmt : ast->statements) {
        if (dynamic_cast<const FuncDeclStmt*>(stmt.get()) || dynamic_cast<const ClassDeclStmt*>(stmt.get())) {
            continue;
        }
        if (stmt.get() == loopStmt) {
            continue;
        }
        std::string compiled = stmt->compile(ctx);
        if (!compiled.empty()) {
            setup_ss << "    " << compiled << "\n";
        }
    }

    // Third pass: loop body goes to loop()
    if (loopBlock) {
        // If the loop body is a block statement, compile its inner statements, else compile the statement itself
        if (auto* block = dynamic_cast<const BlockStmt*>(loopBlock)) {
            for (const auto& stmt : block->statements) {
                std::string compiled = stmt->compile(ctx);
                if (!compiled.empty()) {
                    loop_ss << "    " << compiled << "\n";
                }
            }
        } else {
            std::string compiled = loopBlock->compile(ctx);
            if (!compiled.empty()) {
                loop_ss << "    " << compiled << "\n";
            }
        }
    }

    global_ss << ctx.global_stream.str();

    std::stringstream ss;
    ss << "// Generated by Dolphin transpiler for Hardware target\n";
    // Emit Arduino library includes first
    for (const auto& hdr : lib_includes) {
        ss << "#include <" << hdr << ">\n";
    }
    ss << "#include \"dolphin_hardware_runtime.hpp\"\n\n";
    ss << global_ss.str() << "\n";
    ss << "void setup() {\n";
    ss << "    Serial.begin(115200);\n";
    ss << setup_ss.str();
    ss << "}\n\n";
    ss << "void loop() {\n";
    ss << loop_ss.str();
    ss << "    DolphinRuntime::pollPins();\n";
    ss << "}\n";

    return ss.str();
}

std::string generateDanpheNdkCode(const std::unique_ptr<BlockStmt>& ast) {
    CodegenContext ctx;
    ctx.scope_stack.push_back({ Scope::SCOPE_BLOCK, {}, "" });
    ctx.typed_scope_stack.push_back({});

    std::stringstream globals_ss;
    std::stringstream funcs_ss;
    std::stringstream init_ss;
    std::stringstream tick_ss;

    const Stmt* loopBlock = nullptr;
    const Stmt* loopStmt = nullptr;
    for (const auto& stmt : ast->statements) {
        if (auto* loop = dynamic_cast<const InfiniteLoopStmt*>(stmt.get())) {
            loopBlock = loop->body.get();
            loopStmt = stmt.get();
            break;
        }
    }

    // Hoist top-level state into file scope so both danphe_logic_init() and
    // danphe_logic_tick() can see and share it (matching Arduino setup/loop
    // and long-lived NDK firmware expectations).
    std::set<const Stmt*> hoisted;
    for (const auto& stmt : ast->statements) {
        if (!stmt || stmt.get() == loopStmt) continue;
        if (auto* vd = dynamic_cast<const VarDeclStmt*>(stmt.get())) {
            ctx.declare(vd->name);
            globals_ss << "var " << vd->name << ";\n";
            hoisted.insert(stmt.get());
        } else if (auto* td = dynamic_cast<const TypedDeclStmt*>(stmt.get())) {
            ctx.declareTyped(td->name, td->type_name);
            std::string actual_type = td->type_name;
            if (td->type_name == "const") actual_type = "const var";
            else if (td->type_name == "int" || td->type_name == "string" ||
                     td->type_name == "bool" || td->type_name == "double" ||
                     td->type_name == "float") actual_type = "var";
            if (td->type_name == "const") {
                std::string init = td->initializer ? td->initializer->compile(ctx) : "var()";
                globals_ss << "const var " << td->name << " = " << init << ";\n";
            } else {
                globals_ss << actual_type << " " << td->name << ";\n";
            }
            hoisted.insert(stmt.get());
        } else if (auto* assign = dynamic_cast<const AssignStmt*>(stmt.get())) {
            if (auto* id = dynamic_cast<const IdentifierExpr*>(assign->lhs.get())) {
                if (!ctx.isDeclared(id->name) && assign->op == "=") {
                    ctx.declare(id->name);
                    globals_ss << "var " << id->name << ";\n";
                    hoisted.insert(stmt.get());
                }
            }
        }
    }

    // Functions and classes can reference hoisted globals, so compile them now.
    for (const auto& stmt : ast->statements) {
        if (dynamic_cast<const FuncDeclStmt*>(stmt.get()) || dynamic_cast<const ClassDeclStmt*>(stmt.get())) {
            funcs_ss << stmt->compile(ctx) << "\n";
        }
    }
    // Top-level statements run once during init, preserving source order.
    for (const auto& stmt : ast->statements) {
        if (!stmt) continue;
        if (dynamic_cast<const FuncDeclStmt*>(stmt.get()) ||
            dynamic_cast<const ClassDeclStmt*>(stmt.get())) continue;
        if (stmt.get() == loopStmt) continue;
        if (hoisted.count(stmt.get())) {
            if (auto* vd = dynamic_cast<const VarDeclStmt*>(stmt.get())) {
                if (vd->initializer) {
                    init_ss << "    " << vd->name << " = "
                            << vd->initializer->compile(ctx) << ";\n";
                }
            } else if (auto* td = dynamic_cast<const TypedDeclStmt*>(stmt.get())) {
                if (td->type_name != "const") {
                    std::string actual_type = td->type_name;
                    if (td->type_name == "int" || td->type_name == "string" ||
                        td->type_name == "bool" || td->type_name == "double" ||
                        td->type_name == "float") actual_type = "var";
                    std::string init = td->initializer
                        ? td->initializer->compile(ctx)
                        : (actual_type == "var" ? "var()" : td->type_name + "()");
                    init_ss << "    " << td->name << " = " << init << ";\n";
                }
            } else if (auto* assign = dynamic_cast<const AssignStmt*>(stmt.get())) {
                if (auto* id = dynamic_cast<const IdentifierExpr*>(assign->lhs.get())) {
                    init_ss << "    " << id->name << " = "
                            << assign->rhs->compile(ctx) << ";\n";
                }
            }
            continue;
        }
        std::string compiled = stmt->compile(ctx);
        if (!compiled.empty()) init_ss << "    " << compiled << "\n";
    }
    // The infinite loop body becomes the periodic tick handler.
    if (loopBlock) {
        if (auto* block = dynamic_cast<const BlockStmt*>(loopBlock)) {
            for (const auto& stmt : block->statements) {
                if (!stmt) continue;
                std::string compiled = stmt->compile(ctx);
                if (!compiled.empty()) tick_ss << "    " << compiled << "\n";
            }
        } else {
            std::string compiled = loopBlock->compile(ctx);
            if (!compiled.empty()) tick_ss << "    " << compiled << "\n";
        }
    }

    std::stringstream ss;
    ss << "// Generated by Dolphin transpiler for Danphe-Native Pro (Offline NDK / Embedded)\n";
    ss << "#if __has_include(\"danphe_core.hpp\")\n";
    ss << "#include \"danphe_core.hpp\"\n";
    ss << "#elif __has_include(\"runtime/danphe_core.hpp\")\n";
    ss << "#include \"runtime/danphe_core.hpp\"\n";
    ss << "#else\n";
    ss << "#include \"dolphin_runtime.hpp\"\n";
    ss << "#endif\n\n";
    ss << globals_ss.str();
    if (!globals_ss.str().empty()) ss << "\n";
    ss << funcs_ss.str();
    if (!funcs_ss.str().empty()) ss << "\n";
    ss << ctx.global_stream.str();
    ss << "extern \"C\" {\n\n";
    ss << "void danphe_logic_init() {\n";
    ss << init_ss.str();
    ss << "}\n\n";
    ss << "void danphe_logic_tick() {\n";
    ss << tick_ss.str();
    ss << "}\n\n";
    ss << "void danphe_reg_write(uint16_t reg, uint8_t slot, int16_t val) {\n";
    ss << "    DolphinDanphe.bus.write(reg, slot, val);\n";
    ss << "}\n\n";
    ss << "int16_t danphe_reg_read(uint16_t reg, uint8_t slot) {\n";
    ss << "    return DolphinDanphe.bus.read(reg, slot);\n";
    ss << "}\n\n";
    ss << "bool danphe_siso_ingest6(const uint8_t* data, size_t len) {\n";
    ss << "    return DolphinDanphe.bus.ingest6(data, len);\n";
    ss << "}\n\n";
    ss << "bool danphe_siso_ingest7(const uint8_t* data, size_t len) {\n";
    ss << "    return DolphinDanphe.bus.ingest7(data, len);\n";
    ss << "}\n\n";
    ss << "} // extern \"C\"\n";
    return ss.str();
}
