"""Rejects magic numbers in core/src and parameters that are never used.

Model numbers must live in data/params. Only structural numbers and unit conversions may appear in code.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ALLOWED = {"0", "1", "2", "0.0", "1.0", "2.0", "0.5"}      # zero, one, two and a half
NUMERICS = {"mathematics.cpp", "random.cpp"}                    # numerical algorithms, not physiology
LIBRARY = re.compile(r"\bstd::(sqrt|cbrt|exp\w*|log\w*|pow|sin|cos|tan|tanh|erf|hypot|\w+_distribution|mt19937\w*)\b")  # results may differ between platforms
NUM = re.compile(r"(?<![\w.])(\d+\.?\d*(?:[eE][-+]?\d+)?)[uUlLfF]*(?![\w.])")


def clean(s):
    s = re.sub(r'"(?:\\.|[^"\\])*"', '""', s)
    s = re.sub(r"//[^\n]*", "", s)
    s = re.sub(r"/\*.*?\*/", "", s, flags=re.S)
    return re.sub(r"^\s*#.*$", "", s, flags=re.M)


def main():
    error, code = [], ""
    for b in sorted((ROOT / "core/src").glob("*.cpp")):
        content = clean(b.read_text(encoding="utf8"))
        code += content
        error += [f"{b.name}: std::{m} is banned in the core; use mathematics.hpp or random.hpp" for m in LIBRARY.findall(content)]
        if b.name in NUMERICS:
            continue
        for no, row in enumerate(content.splitlines(), 1):
            error += [f"{b.name}:{no}: number {a} belongs in data/params or units.hpp"
                      for a in NUM.findall(row) if a not in ALLOWED]
    for b in (ROOT / "core/include/forma").glob("*.hpp"):
        code += clean(b.read_text(encoding="utf8"))
    for f in sorted((ROOT / "data/params").glob("*.json")):
        for p in json.loads(f.read_text(encoding="utf8"))["parameter"]:
            if not re.search(rf"\b{p['id']}\b", code):
                error.append(f"{f.name}: parameter {p['id']} is not used by any code")
    print("\n".join(error) if error else "code is clean: no magic numbers, every parameter is used")
    return 1 if error else 0


if __name__ == "__main__":
    sys.exit(main())
