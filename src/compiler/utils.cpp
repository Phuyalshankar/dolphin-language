#include "utils.hpp"
#include <sstream>

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::string getDirectoryPath(const std::string& filepath) {
    size_t found = filepath.find_last_of("/\\");
    if (found == std::string::npos) return "";
    return filepath.substr(0, found + 1);
}

std::string formatArgs(const std::string& args_str, const std::string& type_prefix) {
    if (trim(args_str).empty()) return "";
    std::stringstream ss(args_str);
    std::string arg;
    std::string result = "";
    while (std::getline(ss, arg, ',')) {
        arg = trim(arg);
        if (!result.empty()) result += ", ";
        result += type_prefix + arg;
    }
    return result;
}

#include <fstream>
#include <filesystem>

bool inject_into_json_manifest(const std::string& manifest_path, const std::string& block_name, const std::string& key, const std::string& value) {
    if (!std::filesystem::exists(manifest_path)) {
        std::ofstream out(manifest_path);
        out << "{\n  \"" << block_name << "\": {\n    \"" << key << "\": \"" << value << "\"\n  }\n}\n";
        return true;
    }

    std::ifstream f(manifest_path);
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    f.close();

    const std::string block_quote = "\"" + block_name + "\"";
    const std::string key_quote = "\"" + key + "\"";
    size_t block_pos = content.find(block_quote);

    if (block_pos != std::string::npos) {
        size_t brace_pos = content.find('{', block_pos);
        if (brace_pos != std::string::npos) {
            size_t end_brace = content.find('}', brace_pos);
            if (end_brace != std::string::npos) {
                // Only skip when the key already exists inside this block.
                if (content.find(key_quote, brace_pos + 1) < end_brace) return true;

                std::string inner = content.substr(brace_pos + 1, end_brace - brace_pos - 1);
                bool has_entries = (inner.find_first_not_of(" \t\r\n") != std::string::npos);

                std::string entry = "    \"" + key + "\": \"" + value + "\"";
                if (has_entries) {
                    // Append after the last existing entry, keeping its trailing
                    // whitespace before the closing brace.
                    size_t last_char = content.find_last_not_of(" \t\r\n", end_brace - 1);
                    size_t insert_at = last_char + 1;
                    content.insert(insert_at, ",\n" + entry);
                } else {
                    content.insert(brace_pos + 1, "\n" + entry + "\n  ");
                }
            }
        }
    } else {
        size_t last_brace = content.rfind('}');
        if (last_brace != std::string::npos) {
            size_t last_char = content.find_last_not_of(" \t\r\n", last_brace - 1);
            bool needs_comma = (last_char != std::string::npos &&
                                content[last_char] != '{' && content[last_char] != ',');
            std::string section = "\n  \"" + block_name + "\": {\n    \"" +
                                  key + "\": \"" + value + "\"\n  }\n";
            if (needs_comma) {
                content.insert(last_char + 1, ",\n  \"" + block_name + "\": {\n    \"" +
                                               key + "\": \"" + value + "\"\n  }");
            } else {
                content.insert(last_brace, section.substr(1));
            }
        } else {
            content = "{\n  \"" + block_name + "\": {\n    \"" + key + "\": \"" + value + "\"\n  }\n}\n";
        }
    }

    std::ofstream out(manifest_path);
    out << content;
    return true;
}
