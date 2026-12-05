#include "dolphin_runtime.hpp"
#include <cassert>
#include <iostream>

int main() {
    dolphin_init();
    std::cout << "[Test] Testing DolphinFile.list and DolphinFile.mkdir..." << std::endl;
    var ok = DolphinFile.mkdir(var("test_mkdir_tmp"));
    if (!dolphin_is_true(ok)) {
        std::cerr << "[Fail] mkdir failed" << std::endl;
        return 1;
    }
    DolphinFile.write(var("test_mkdir_tmp/sample.txt"), var("hello dolphin"));
    var items = DolphinFile.list(var("test_mkdir_tmp"));
    if (items.length().toInt() != 1) {
        std::cerr << "[Fail] expected 1 item, got " << items.length().toInt() << std::endl;
        return 1;
    }
    std::cout << "[Test] Found " << items.length().toInt() << " item(s): " << items[0]["name"].toString() << std::endl;
    DolphinFile.remove(var("test_mkdir_tmp/sample.txt"));
    std::filesystem::remove("test_mkdir_tmp");
    std::cout << "[✓] DolphinFile native filesystem tests PASSED 100%!" << std::endl;
    return 0;
}
