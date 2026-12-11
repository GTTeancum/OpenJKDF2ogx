"""Exercise the production Xbox crosshair rectangle construction."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[3]
source = (root / 'src/Main/jkHud.c').read_text(encoding='utf-8')
anchor = 'static void jkHud_BuildXboxCrosshair('
start = source.index(anchor)
end = source.index('\n#endif', start)
block = source[start:end]
assert source.count('jkHud_BuildXboxCrosshair(') == 2, "geometry must be used in the HUD"
program = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
typedef float flex_t;
typedef struct { int x,y,width,height; } rdRect;
BLOCK

static int overlap(rdRect a, rdRect b) {
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

static int check(int x, int y, float size, float width) {
    rdRect r[4];
    int i, j, stroke, odd;
    jkHud_BuildXboxCrosshair(r, x, y, 1.0f, size, width);
    stroke = r[0].height;
    odd = stroke & 1;
    assert(stroke >= 2);
    assert(r[1].height == stroke && r[2].width == stroke && r[3].width == stroke);
    assert(r[0].width == r[1].width && r[0].width == r[2].height && r[0].width == r[3].height);
    assert(r[0].width >= 2);
    assert(r[0].y == r[1].y && r[2].x == r[3].x);
    assert(r[0].y * 2 + stroke == 2*y + odd);
    assert(r[2].x * 2 + stroke == 2*x + odd);
    assert(r[0].x + r[1].x + r[0].width == 2*x + odd);
    assert(r[2].y + r[3].y + r[2].height == 2*y + odd);
    assert(r[0].x + r[0].width < x && r[1].x > x);
    assert(r[2].y + r[2].height < y && r[3].y > y);
    for (i = 0; i < 4; ++i) {
        assert(r[i].width >= 2 && r[i].height >= 2);
        for (j = i + 1; j < 4; ++j) assert(!overlap(r[i], r[j]));
    }
    /* 16:9 480-line scanout compresses horizontal logical coverage by 3/4.
     * Every arm still spans >=1.5 horizontal logical output pixels. The
     * 720p mapping increases both coverage factors. */
    assert(r[2].width * .75f >= 1.5f);
    return r[1].x + r[1].width - r[0].x;
}

int main(void) {
    int step, prev = 0;
    for (step = 0; step <= 10; ++step) {
        int span = check(320, 240, step * .2f, 1.0f);
        assert(span >= prev);
        check(319, 239, step * .2f, 3.5f);
        check(160, 120, step * .2f, .25f);
        prev = span;
    }
    assert(check(320, 240, 1, 1) == 36);
    assert(check(320, 240, 2, 1) == 72);
    assert(check(320, 240, -.1f, -1.0f) == check(320, 240, .2f, 2.0f));
    check(320, 240, NAN, NAN);
    check(320, 240, INFINITY, INFINITY);
    puts("PASS: Xbox crosshair arms remain visible, symmetric and separated at every slider step");
}
'''.replace('BLOCK', block)
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp) / 'test.c'
    exe = Path(tmp) / 'test.exe'
    c.write_text(program, encoding='utf-8')
    compiler = os.environ.get('CC') or shutil.which('clang') or shutil.which('cc') or r'C:\Program Files\LLVM\bin\clang.exe'
    subprocess.run([compiler, str(c), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
