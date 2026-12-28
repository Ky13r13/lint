"""Run from the repository root after make. The measurement prints exact binary64 outputs."""
import math
import subprocess
import tempfile
from fractions import Fraction
from pathlib import Path

cases = [
    ("one ulp", [9.], [3.]),
    ("raw product overflows", [1e308], [10.]),
    ("eager scale underflows", [5e-324], [1e308]),
    ("final underflow", [5e-324], [1.]),
    ("product rounding", [1 + 2**-27, -1.], [1 - 2**-27, 1.]),
]

with tempfile.TemporaryDirectory() as folder:
    path = Path(folder)
    for label, x, y in cases:
        source = path / "product.lnt"
        source.write_text(f"let a = read(1,{len(x)})\nlet b = read({len(y)},1)\n"
                          "let z = (a * mm) @ b\nprint z\n")
        inputs = " ".join(map(repr, x+y))
        exact = sum(Fraction(a)*Fraction(b) for a,b in zip(x,y))/1000
        print(label, "reference", float(exact).hex())
        for flags in ([], ["--defer-product-units"]):
            c = path / "product.c"
            subprocess.run(["build/lintc", *flags, source, "-o", c], check=True)
            # Preserve all bits when observing results; leave arithmetic untouched.
            c.write_text(c.read_text().replace('printf(" %g"', 'printf(" %a"'))
            exe = path / "product"
            subprocess.run(["cc","-O2","-std=c17","-Isrc",c,"-lm","-o",exe],check=True)
            run = subprocess.run([exe],input=inputs,text=True,capture_output=True)
            if run.returncode:
                print(flags or "eager", run.stderr.strip())
            else:
                result = float.fromhex(run.stdout.splitlines()[-1].strip())
                print(flags or "eager", result.hex(), "abs error", float(abs(Fraction(result)-exact)))
# Exact cancellation witness for the product residual in a dot product.
a, b = 1 + 2**-27, 1 - 2**-27
rounded = a*b
residual = math.fma(a,b,-rounded)
assert Fraction(rounded) + Fraction(residual) == Fraction(a)*Fraction(b)
print("unscaled dot: ordinary", rounded-1, "with FMA residual", (rounded-1)+residual)
