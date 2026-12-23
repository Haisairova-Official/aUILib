"""Generate temporary Android C sources for the ARM64 hardware double build.

The Android ARM64 ABI fixes long double at 128 bits. Convert the sample,
its libm calls, its numeric literals and its printf formats together.
No system or shared sources are modified.
"""
from pathlib import Path
import re
import sys

def binary64(text):
    text = re.sub(r'\blong\s+double\b', 'double', text)
    text = re.sub(r'\bLDBL_', 'DBL_', text)
    text = re.sub(r'\bstrtold\b', 'strtod', text)
    text = re.sub(r'\b(fabs|fmod|copysign|hypot|fmin|fmax|trunc|round|floor|ceil|pow|exp|'
                  r'sqrt|cbrt|log|log10|asin|acos|atan|atan2|sin|cos|tan|fma|remainder|ldexp|'
                  r'frexp|scalbn|nearbyint|rint|llround|lround|exp2|log2|sinh|cosh|tanh)l\b',
                  r'\1', text)
    text = re.sub(r'(?<![\w.])(\d+\.\d*|\.\d+|\d+)([eE][+-]?\d+)?L\b',
                  lambda m: m[1] + (m[2] or '') if '.' in m[1] or m[2] else m[0], text)
    return re.sub(r"(%[-+ #0-9.*]*)L([aAeEfFgG])", r"\1\2", text)

if __name__ == '__main__':
    root = Path(__file__).resolve().parent.parent
    dest = Path(sys.argv[1])
    for folder in (root, root / 'android'):
        for src in folder.glob('*.[ch]'):
            target = dest / src.relative_to(root)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(binary64(src.read_text()))
