"""Compare two lintc binaries. Run from the checkout containing src/kernels.h."""
from pathlib import Path
import re
import statistics
import subprocess
import sys
import tempfile
import time

before, after = (Path(arg).resolve() for arg in sys.argv[1:])
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    for n in (256, 768):
        data = work / "input"
        data.write_bytes(b"16 " * (n*n))
        for unit, expected in (("m", 16), ("mm", 0.016)):
            source = work / "matrix.lnt"
            source.write_text(f"let a = read({n},{n}) * {unit}\nlet row = a[0]\nprint row\n")
            binaries = []
            sizes = []
            for idx, compiler in enumerate((before, after)):
                c = work / f"matrix{idx}.c"
                exe = c.with_suffix("")
                subprocess.run([compiler, source, "-o", c], check=True)
                sizes.append(sum(map(int, re.findall(r"static double t\d+\[(\d+)\]", c.read_text()))) * 8)
                subprocess.run(["cc","-std=c17","-O2","-Isrc",c,"-lm","-o",exe],check=True)
                binaries.append(exe)
            times = [[], []]
            for iteration in range(10):
                for idx in ((0,1) if iteration % 2 == 0 else (1,0)):
                    with data.open("rb") as stream:
                        start = time.perf_counter()
                        result = subprocess.check_output([binaries[idx]],stdin=stream)
                        elapsed = time.perf_counter() - start
                    if iteration: times[idx].append(elapsed)
                    rows = result.splitlines()
                    assert rows[0].endswith(b" m") and list(map(float,rows[1].split())) == [expected]*n
            print(n,unit,sizes,[round(1000*statistics.median(t),2) for t in times])
