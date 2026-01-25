import subprocess
import os
import sys

# Define test scenarios
# Format: (Description, Arguments, Expected Exit Code, Expected Output Snippet)
TESTS = [
    (
        "Help Flag (Long)", 
        ["--help"], 
        0, 
        "Usage:"
    ),
    (
        "Help Flag (Short)", 
        ["-h"], 
        0, 
        "Usage:"
    ),
    (
        "Valid Flags (Long, Order A)", 
        ["--input", "samples/test.bmp", "--message", "Test A"], 
        0, 
        "Visual Steganography"
    ),
    (
        "Valid Flags (Long, Order B)", 
        ["--message", "Test B", "--input", "samples/test.bmp"], 
        0, 
        "Visual Steganography"
    ),
    (
        "Valid Flags (Short, Order A)", 
        ["-i", "samples/test.bmp", "-m", "Test C"], 
        0, 
        "Visual Steganography"
    ),
    (
        "Valid Flags (Mixed)", 
        ["--input", "samples/test.bmp", "-m", "Test D"], 
        0, 
        "Visual Steganography"
    ),
    (
        "Legacy Positional", 
        ["samples/test.bmp", "Legacy Test"], 
        0, 
        "Legacy Input Mode"
    ),
    (
        "Missing Input Flag", 
        ["--message", "Fail"], 
        1, # App checks flags first, if present but valid invalid combination -> error?
           # Wait, my logic: if !opts.inputFile.empty() || !opts.message.empty() -> Enters flag validation.
           # So if I provide message but no input, opts.inputFile is empty.
           # It should fail with "Missing input file".
        "Missing input file"
    ),
    (
        "Missing Message Flag", 
        ["--input", "samples/test.bmp"], 
        1, 
        "Missing message"
    ),
    (
        "File Not Found", 
        ["-i", "nonexistent.bmp", "-m", "test"], 
        1, 
        "File not found"
    ),
    (
        "No Arguments", 
        [], 
        0, 
        "Usage:" # Empty args triggers help
    )
]

def run_tests():
    exe = "stego_tool.exe"
    if not os.path.exists(exe):
        print(f"Error: {exe} not found in current directory.")
        return

    # Ensure sample exists
    if not os.path.exists("samples/test.bmp"):
        print("Creating dummy test.bmp...")
        subprocess.run(["python", "generate_bmp.py"], capture_output=True)

    print(f"Running {len(TESTS)} CLI robustness tests...\n")
    
    passed = 0
    failed = 0

    for idx, (desc, args, expected_code, expected_str) in enumerate(TESTS):
        cmd = [exe] + args
        print(f"[{idx+1}/{len(TESTS)}] Testing: {desc}")
        print(f"      Command: {' '.join(cmd)}")
        
        try:
            result = subprocess.run(cmd, capture_output=True, text=True)
            output = result.stdout + result.stderr
            
            # Check Exit Code
            code_match = (result.returncode == expected_code)
            
            # Check Output
            str_match = (expected_str in output)
            
            if code_match and str_match:
                print("      STATUS: PASS")
                passed += 1
            else:
                print("      STATUS: FAIL")
                print(f"      Expected Code: {expected_code}, Got: {result.returncode}")
                print(f"      Expected String: '{expected_str}' in output.")
                print(f"      Actual Output:\n{output}")
                failed += 1
                
        except Exception as e:
            print(f"      STATUS: EXCEPTION {e}")
            failed += 1
        print("-" * 40)

    print(f"\nFinal Results: {passed} PASSED, {failed} FAILED")
    if failed == 0:
        print("SUCCESS: The system is robust.")
    else:
        print("WARNING: Some tests failed.")

if __name__ == "__main__":
    run_tests()
