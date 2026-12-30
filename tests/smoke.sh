#!/bin/sh
# Smoke test: compile Lint programs to C, build and run them, and check rejections.
set -eu
LINTC=build/lintc
CC=${CC:-cc}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
fail() { echo "FAIL: $*"; exit 1; }

build() { # $1 = .lnt source -> $OUT/p
    "$LINTC" "$1" -o "$OUT/p.c" || fail "lintc rejected $1"
    "$CC" -Isrc -std=c17 -O2 -Wall -Wextra -Werror -o "$OUT/p" "$OUT/p.c" -lm || fail "cc failed on C generated from $1"
    if grep -q 'malloc' "$OUT/p.c"; then fail "generated C for $1 allocates on the heap"; fi
}

# AC-006, AC-009: hand-checkable velocity fixture and built-ins
build tests/velocity.lnt
"$OUT/p" > "$OUT/out.txt" || fail "velocity program exited nonzero"
diff -u tests/velocity.expected "$OUT/out.txt" || fail "velocity output differs"

# AC-008: an unused let must still compile under -Werror
printf 'let k = 2\nlet u = 3 * mm\n' > "$OUT/unused.lnt"
build "$OUT/unused.lnt"

# AC-007: example program reading marker frames from stdin
build examples/knee.lnt
"$OUT/p" < examples/knee_markers.txt > "$OUT/knee.txt" || fail "knee example exited nonzero"
diff -u tests/knee.expected "$OUT/knee.txt" || fail "knee output differs"
if "$OUT/p" < /dev/null > /dev/null 2>&1; then fail "knee example accepted missing input"; fi

# AC-002..AC-005, AC-010..AC-012: programs the checker must reject with the named
# diagnostic (first line '# expect: <text>') and no output file
for f in tests/reject_*.lnt; do
    [ -e "$f" ] || fail "no reject tests found"
    want=$(sed -n 's/^# expect: //p' "$f")
    [ -n "$want" ] || fail "$f has no '# expect:' line"
    rm -f "$OUT/r.c"
    if "$LINTC" "$f" -o "$OUT/r.c" 2> "$OUT/err.txt"; then fail "lintc accepted $f"; fi
    grep -q "^$f:[0-9]*: error: " "$OUT/err.txt" || fail "$f: no file:line diagnostic"
    grep -qF "$want" "$OUT/err.txt" || fail "$f: wrong diagnostic, wanted '$want', got: $(cat "$OUT/err.txt")"
    [ ! -e "$OUT/r.c" ] || fail "lintc wrote output for rejected $f"
done

build tests/kernels.lnt
"$OUT/p" > "$OUT/kernels.txt"
diff -u tests/kernels.expected "$OUT/kernels.txt" || fail "numerical kernel output differs"

runtime_failure() {
    printf 'let x = %s\nprint x\n' "$1" > "$OUT/fault.lnt"
    build "$OUT/fault.lnt"
    if "$OUT/p" > "$OUT/output" 2> "$OUT/error"; then fail "accepted $1"; fi
    grep -qF "$2" "$OUT/error" || fail "wrong numerical diagnostic for $1"
}
runtime_failure '1 / 0' 'division by zero'
runtime_failure '0^0' 'zero to the zeroth power'
runtime_failure 'angle([0,0,0],[1,0,0])' 'angle of zero vector'
runtime_failure 'sqrt(-1)' 'nonfinite magnitude'
runtime_failure '1e-200 * 1e-200' 'product underflowed to zero'
runtime_failure '1e200 * 1e200' 'nonfinite magnitude'

# Unit annotations can share storage. A named input remains available in raw units.
cat > "$OUT/units.lnt" <<'LNT'
let raw = read(2, 2)
let metric = m * raw
let converted = raw * mm
let fresh = mm * read(2, 2)
print raw
print metric
print converted
print fresh
LNT
build "$OUT/units.lnt"
printf '2 4 6 8 2 4 6 8\n' | "$OUT/p" > "$OUT/units.txt"
cat > "$OUT/units.expected" <<'EXPECTED'
raw [2x2] 1
  2 4
  6 8
metric [2x2] m
  2 4
  6 8
converted [2x2] m
  0.002 0.004
  0.006 0.008
fresh [2x2] m
  0.002 0.004
  0.006 0.008
EXPECTED
diff -u "$OUT/units.expected" "$OUT/units.txt" || fail "unit storage aliasing"
count=$(grep -c '^static double t[0-9]*\[4\]' "$OUT/p.c")
[ "$count" = 3 ] || fail "expected three matrix buffers; found $count"

# Exercise packed codegen through a rectangular, dimensioned product.
cat > "$OUT/packed.lnt" <<'LNT'
let a = read(128,129) * m
let b = read(129,130) / s
let velocity = a @ b
print velocity
LNT
build "$OUT/packed.lnt"
grep -q 'packed_matrix_product(' "$OUT/p.c" || fail "packed kernel was not emitted"
awk 'BEGIN {
    for (i=0;i<128;i++) for (k=0;k<129;k++) print (i==k)
    for (k=0;k<129;k++) for (j=0;j<130;j++) print (k-j)
}' | "$OUT/p" > "$OUT/packed.txt"
awk 'NR==1 {if ($0!="velocity [128x130] m s^-1") exit 1; next}
     NF!=130 {exit 1}
     {for (j=1;j<=NF;j++) if ($j!=NR-2-(j-1)) exit 1}
     END {if (NR!=129) exit 1}' "$OUT/packed.txt" || fail "rectangular typed product differs"

cat > "$OUT/deferred.lnt" <<'LNT'
let a = read(1,2)
let b = read(2,1)
let z = (a * mm) @ (cm * b)
print z
LNT
"$LINTC" --defer-product-units "$OUT/deferred.lnt" -o "$OUT/deferred.c"
"$CC" -Isrc -std=c17 -O2 -Wall -Wextra -Werror "$OUT/deferred.c" -lm -o "$OUT/p"
printf '2 3 4 5\n' | "$OUT/p" > "$OUT/z"
printf 'z [1x1] m^2\n  0.00023\n' | diff - "$OUT/z" || fail "deferred scale or dimension"
if printf '1e308 0 10 0\n' | "$OUT/p" > /dev/null 2>"$OUT/err"; then fail "raw overflow missed"; fi
grep -q 'nonfinite magnitude' "$OUT/err" || fail "wrong raw overflow diagnostic"

build tests/quaternion.lnt
printf '1 0 0 0\n' | "$OUT/p" > "$OUT/quat"
cat > "$OUT/expected" <<'EXPECTED'
rotated [3x3] m @body
  0 1 0
  -1 0 0
  0 0 1
reference [3x3] m @body
  0 1 0
  -1 0 0
  0 0 1
result [3x3] m @body
  1 0 0
  0 1 0
  0 0 1
EXPECTED
diff -u "$OUT/expected" "$OUT/quat" || fail "quaternion convention"
if printf '0 0 0 0\n' | "$OUT/p" >/dev/null 2>"$OUT/err"; then fail "zero quaternion"; fi
grep -q 'unit quaternion' "$OUT/err" || fail "wrong quaternion diagnostic"
build tests/inertia.lnt
"$OUT/p" > "$OUT/inertia"
diff -u tests/inertia.expected "$OUT/inertia" || fail "inertia tensor"

echo "smoke: all checks passed"
