import subprocess
import os

passing_files = [
    "test_functional.dolphin",
    "test_import.dolphin",
    "test_object_rotate.dolphin",
    "test_files.dolphin",
    "test_template.dolphin",
    "test_complex.dolphin",
    "test_iot_sim.dolphin",
    "test_arrow_simple.dolphin",
    "test_arrow.dolphin"
]

for dolphin_file in passing_files:
    base = dolphin_file[:-8]
    expected_file = f"{base}.expected"
    print(f"Generating expected output for {dolphin_file}...")
    res = subprocess.run(["./dolphin.exe", "run", dolphin_file], capture_output=True, text=True, timeout=15)
    
    actual_lines = []
    for line in res.stdout.splitlines():
        line_stripped = line.strip()
        if line_stripped.startswith("run ") and line_stripped.endswith(dolphin_file):
            continue
        actual_lines.append(line.rstrip("\r\n"))
        
    while actual_lines and not actual_lines[-1]:
        actual_lines.pop()
        
    content = "\n".join(actual_lines) + "\n"
    with open(expected_file, "w", encoding="utf-8") as f:
        f.write(content)
    print(f"  [OK] Saved {expected_file}")

print("Done generating expected files!")
