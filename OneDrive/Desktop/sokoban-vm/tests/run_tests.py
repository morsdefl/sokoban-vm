import subprocess
import sys
from pathlib import Path

def main():
    binary = sys.argv[1] if len(sys.argv) > 1 else "./sokoban"
    tests_dir = Path("tests")
    in_files = sorted(tests_dir.glob("*.in"))

    if not in_files:
        print("Тестовые файлы *.in не найдены")
        sys.exit(1)

    failed = 0
    for in_file in in_files:
        expected_file = in_file.with_suffix(".expected")
        data = in_file.read_text(encoding="utf-8")
        proc = subprocess.run(
            [binary],
            input=data,
            text=True,
            capture_output=True,
            check=True,
        )
        actual = proc.stdout.replace("\r\n", "\n")
        expected = expected_file.read_text(encoding="utf-8").replace("\r\n", "\n")

        if actual == expected:
            print(f"[PASS] {in_file.name}")
        else:
            print(f"[FAIL] {in_file.name}")
            failed += 1

    sys.exit(1 if failed else 0)

if __name__ == "__main__":
    main()