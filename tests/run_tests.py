#!/usr/bin/env python3
"""
Dolphin Language Automated Test Suite Runner
---------------------------------------------
Runs .dolphin test files against .expected output files.
Supports regex line matching, test filtering, auto-generation of .expected files,
and detailed diff reporting across unit and integration test directories.
"""

import os
import re
import sys
import argparse
import subprocess

# Enable ANSI colors on Windows terminals if possible
if sys.platform == "win32":
    os.system("")

COLOR_PASS  = "\033[92m"
COLOR_FAIL  = "\033[91m"
COLOR_SKIP  = "\033[93m"
COLOR_RESET = "\033[0m"
COLOR_BOLD  = "\033[1m"

def get_actual_output(dolphin_bin, dolphin_file, timeout=30):
    """Executes a .dolphin file and cleans up CLI wrapper lines."""
    res = subprocess.run(
        [dolphin_bin, "run", dolphin_file],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=timeout
    )
    
    if res.returncode != 0:
        return res.returncode, None, res.stderr
        
    actual_lines = []
    for line in res.stdout.splitlines():
        line_stripped = line.strip()
        if line_stripped.startswith("run ") and line_stripped.endswith(dolphin_file):
            continue
        actual_lines.append(line.rstrip("\r\n"))
        
    while actual_lines and not actual_lines[-1]:
        actual_lines.pop()
        
    return 0, actual_lines, ""

def generate_expected(dolphin_bin, dolphin_file, timeout=30):
    """Generates or updates the .expected file for a .dolphin file."""
    base = dolphin_file[:-8] if dolphin_file.endswith(".dolphin") else dolphin_file
    expected_file = f"{base}.expected"
    dolphin_path = f"{base}.dolphin" if not dolphin_file.endswith(".dolphin") else dolphin_file

    print(f"Generating expected output for {dolphin_path}...", end=" ")
    try:
        code, lines, err = get_actual_output(dolphin_bin, dolphin_path, timeout=timeout)
        if code != 0:
            print(f"{COLOR_FAIL}FAIL (Compilation/Execution error){COLOR_RESET}")
            if err:
                print(err)
            return False
            
        with open(expected_file, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        print(f"{COLOR_PASS}OK{COLOR_RESET} (Saved to {expected_file})")
        return True
    except Exception as e:
        print(f"{COLOR_FAIL}ERROR: {e}{COLOR_RESET}")
        return False

def matches_expected(actual_lines, expected_lines):
    """Compares actual output lines with expected lines, supporting 're:' and '<REGEX:...>' syntax."""
    if len(actual_lines) != len(expected_lines):
        return False
        
    for act, exp in zip(actual_lines, expected_lines):
        if exp.startswith("re:"):
            pattern = exp[3:]
            if not re.fullmatch(pattern, act):
                return False
        elif "<REGEX:" in exp:
            pattern = re.sub(r"<REGEX:(.*?)>", r"\1", exp)
            if not re.fullmatch(pattern, act):
                return False
        else:
            if act != exp:
                return False
    return True

def run_test(dolphin_bin, dolphin_file, expected_file, verbose=False, timeout=30):
    """Runs a single test and compares against its .expected file."""
    test_name = os.path.basename(dolphin_file)
    try:
        with open(expected_file, "r", encoding="utf-8") as f:
            expected_lines = [l.rstrip("\r\n") for l in f.readlines()]
            while expected_lines and not expected_lines[-1]:
                expected_lines.pop()
    except Exception as e:
        print(f"  {test_name:<30} [{COLOR_FAIL}FAIL{COLOR_RESET}] (Cannot read expected file: {e})")
        return False

    try:
        code, actual_lines, err = get_actual_output(dolphin_bin, dolphin_file, timeout=timeout)
    except subprocess.TimeoutExpired:
        print(f"  {test_name:<30} [{COLOR_FAIL}TIMEOUT{COLOR_RESET}] (Exceeded {timeout}s)")
        return False
    except Exception as e:
        print(f"  {test_name:<30} [{COLOR_FAIL}ERROR{COLOR_RESET}] ({e})")
        return False

    if code != 0:
        print(f"  {test_name:<30} [{COLOR_FAIL}FAIL{COLOR_RESET}] (Process returned exit code {code})")
        if verbose and err:
            print("\n--- Stderr ---")
            print(err.strip())
            print("--------------\n")
        return False

    if matches_expected(actual_lines, expected_lines):
        print(f"  {test_name:<30} [{COLOR_PASS}PASS{COLOR_RESET}]")
        return True
    else:
        print(f"  {test_name:<30} [{COLOR_FAIL}FAIL{COLOR_RESET}] (Output mismatch)")
        if verbose:
            print("\n--- Expected Output ---")
            for l in expected_lines:
                print(l)
            print("--- Actual Output ---")
            for l in actual_lines:
                print(l)
            print("-----------------------\n")
        return False

def main():
    parser = argparse.ArgumentParser(description="Dolphin Language Automated Test Runner")
    parser.add_argument("--bin", default="dolphin.exe", help="Path to dolphin executable")
    parser.add_argument("--filter", default="", help="Run only tests matching this substring")
    parser.add_argument("--verbose", "-v", action="store_true", help="Show verbose failure diffs")
    parser.add_argument("--generate", "-g", help="Generate/Update .expected file for a given .dolphin file")
    parser.add_argument("--timeout", type=int, default=30, help="Test execution timeout in seconds")
    args = parser.parse_args()

    # Search for dolphin binary
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    
    dolphin_bin = args.bin
    if not os.path.isabs(dolphin_bin):
        candidates = [
            os.path.join(project_root, dolphin_bin),
            os.path.join(project_root, "build", dolphin_bin),
            os.path.join(script_dir, dolphin_bin),
            dolphin_bin
        ]
        for c in candidates:
            if os.path.exists(c):
                dolphin_bin = c
                break

    if not os.path.exists(dolphin_bin):
        print(f"{COLOR_FAIL}Error: dolphin executable not found at {args.bin}{COLOR_RESET}")
        sys.exit(1)

    if args.generate:
        success = generate_expected(dolphin_bin, args.generate, timeout=args.timeout)
        sys.exit(0 if success else 1)

    # Discover tests in tests/integration and tests/
    search_dirs = [
        os.path.join(script_dir, "integration"),
        script_dir
    ]
    
    dolphin_tests = []
    for d in search_dirs:
        if os.path.exists(d):
            for f in sorted(os.listdir(d)):
                if f.startswith("test") and f.endswith(".dolphin"):
                    full_path = os.path.join(d, f)
                    if full_path not in dolphin_tests:
                        dolphin_tests.append(full_path)
    
    if args.filter:
        dolphin_tests = [f for f in dolphin_tests if args.filter.lower() in os.path.basename(f).lower()]

    if not dolphin_tests:
        print(f"No test files found matching filter '{args.filter}'.")
        sys.exit(1)

    print(f"\n{COLOR_BOLD}==========================================")
    print(f" Dolphin Language Automated Test Suite")
    print(f"=========================================={COLOR_RESET}\n")

    passed = 0
    failed = 0
    skipped = 0

    for full_dolphin_path in dolphin_tests:
        dolphin_file = os.path.basename(full_dolphin_path)
        base = full_dolphin_path[:-8]
        expected_file = f"{base}.expected"

        if not os.path.exists(expected_file):
            print(f"  {dolphin_file:<30} [{COLOR_SKIP}SKIP{COLOR_RESET}] (No .expected file)")
            skipped += 1
            continue

        if run_test(dolphin_bin, full_dolphin_path, expected_file, verbose=args.verbose, timeout=args.timeout):
            passed += 1
        else:
            failed += 1

    total = passed + failed
    print(f"\n{COLOR_BOLD}------------------------------------------")
    print(f" Summary: {passed} passed, {failed} failed, {skipped} skipped (total {len(dolphin_tests)} tests)")
    print(f"------------------------------------------{COLOR_RESET}")

    if failed == 0 and total > 0:
        print(f"\n{COLOR_PASS}{COLOR_BOLD}[OK] All {passed} deterministic test suite(s) passed successfully!{COLOR_RESET}\n")
        sys.exit(0)
    else:
        print(f"\n{COLOR_FAIL}{COLOR_BOLD}[FAIL] Test suite run completed with {failed} failure(s).{COLOR_RESET}\n")
        sys.exit(1)

if __name__ == "__main__":
    main()
