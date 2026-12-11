"""Host-side test of the Xbox HUD automap path. The level and GPU are stand-ins;
the buffer binding, clipper, patterned line raster, palette and submit loop are real."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[3]

def function(path, name):
    text = (root / path).read_text()
    start = text.index(name)
    # These functions end with an unindented closing brace.
    return text[start:text.index('\n}', start) + 2]

prim = 'src/Primitives/rdPrimit2.c'
clip = 'src/Engine/rdClip.c'
gpu = 'src/Platform/Xbox/std3D.c'
hud = 'src/Main/jkHud.c'
overlay = 'src/Gameplay/sithOverlayMap.c'
assert 'jkHud_XboxDrawOverlayMap(pOverlayCanvas);' in function(hud, 'void jkHud_DrawGPU()\n{')
pad = (root / 'src/Platform/Xbox/stdControl_xbox.c').read_text()
assert 'stdControl_SetKeydown(DIK_TAB, (buttons & XINPUT_GAMEPAD_BACK)' in pad

program = r'''
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
typedef float flex_t;
typedef double flex_d_t;
enum { CLIP_LEFT=1, CLIP_RIGHT=2, CLIP_TOP=4, CLIP_BOTTOM=8, GL_TEXTURE_2D, GL_TRIANGLES };
struct stdVBuffer {
    struct { int width, height, width_in_pixels, width_in_bytes; struct { int bpp; } format; } format;
    char *surface_lock_alloc;
};
struct rdCanvas { int xStart, yStart, widthMinusOne, heightMinusOne; stdVBuffer *vbuffer; };
struct rdColor24_local { unsigned char r,g,b; };
static rdColor24_local palette[256], *g_pCurrentPalette=palette;
static unsigned char g_texScratch[640*480];
static int g_initialized=1, sithOverlayMap_bShowMap=0, moved=0, renders=0, batches=0;
static int g_xboxViewportX=0, g_xboxViewportY=0, g_xboxViewportW=640, g_xboxViewportH=480;
static int xMin, xMax, yMin, yMax, vertexCount;
static float pixelAspect=1;
static bool split=false, sawWall, sawDots;
static void xbox_set_ui_state(int x) { assert(!x); }
static void glViewport(int x, int y, int w, int h) { assert(x==0 && y==0 && w==640 && h==480); }
static void glDisable(int x) { assert(x==GL_TEXTURE_2D); }
static const void *xbox_get_world_palette() { return palette; }
static float xboxVideo_GetPixelAspectRatio() { return pixelAspect; }
static void glBegin(int what) {
    assert(what==GL_TRIANGLES); ++batches; vertexCount=0;
    xMin=640; xMax=0; yMin=480; yMax=0; sawWall=false; sawDots=false;
}
static void glEnd() { assert(vertexCount%6==0); }
static void glColor4f(float r,float g,float b,float a) {
    assert(b==0 && a==1); if(r==1 && g==0) sawWall=true;
    else { assert(g==1 && r==0); sawDots=true; }
}
static void glVertex3f(float x,float y,float z) {
    assert(z==0); ++vertexCount;
    assert(x>=0 && x<=640 && y>=0 && y<=480);
    if(split) assert(x>=320 && y>=240);
    if(x<xMin) xMin=(int)x; if(x>xMax) xMax=(int)std::ceil(x);
    if(y<yMin) yMin=(int)y; if(y>yMax) yMax=(int)std::ceil(y);
}
'''
program += '\n'.join([
    function(clip, 'int rdClip_CalcOutcode2('),
    function(clip, 'int rdClip_Line2('),
    function(prim, 'int rdPrimit2_DrawLine('),
    function(prim, 'int rdPrimit2_DrawClippedLine('),
    function(overlay, 'void sithOverlayMap_ToggleMapDrawn()'),
    function(gpu, 'unsigned char *std3D_XboxBeginMapRaster('),
    function(gpu, 'void std3D_XboxDrawMapRaster('),
])
program += r'''
static int sithOverlayMap_Render1(rdCanvas *c) {
    ++renders;
    assert(c->vbuffer->format.format.bpp==8 && c->vbuffer->format.width_in_bytes==640);
    int y=moved ? 41 : 31;
    // The first line is clipped at the left boundary. The other has the
    // actual distant-floor 0xCCCCCCCC mask (two pixels on, two off).
    assert(rdPrimit2_DrawClippedLine(c, -8, y, 8, y, 3, -1));
    assert(rdPrimit2_DrawClippedLine(c, 10, y+1, 17, y+1, 4, (int)0xccccccccU));
    return 1;
}
'''
program += function(hud, 'static void jkHud_XboxDrawOverlayMap(')
program += r'''
int main() {
    stdVBuffer bootstrap={}; bootstrap.format.width=640; bootstrap.format.height=480;
    rdCanvas canvas={0,0,639,479,&bootstrap};
    palette[3].r=255; palette[4].g=255;
    memset(g_texScratch, 72, sizeof(g_texScratch));
    jkHud_XboxDrawOverlayMap(&canvas);
    assert(!renders && !batches && g_texScratch[0]==72); // off: no clear or draw
    sithOverlayMap_ToggleMapDrawn(); jkHud_XboxDrawOverlayMap(&canvas);
    assert(canvas.vbuffer==&bootstrap && !bootstrap.surface_lock_alloc);
    assert(sawWall && sawDots && renders==1 && batches==1 && vertexCount==18);
    assert(xMin==0 && xMax==16 && yMin==31 && yMax==33); // transparent background not emitted
    for(int x=0;x<9;++x) assert(g_texScratch[31*640+x]==3);
    for(int x=10;x<18;++x) assert(g_texScratch[32*640+x]==(((x-10)%4)<2 ? 4 : 0));
    moved=1; jkHud_XboxDrawOverlayMap(&canvas);
    assert(renders==2 && batches==2 && yMin==41 && !g_texScratch[31*640]);
    split=true; g_xboxViewportX=320; g_xboxViewportW=320; g_xboxViewportH=240;
    pixelAspect=4.f/3.f; g_pCurrentPalette=NULL;
    jkHud_XboxDrawOverlayMap(&canvas);
    assert(renders==3 && batches==3 && sawWall && sawDots && xMin>=320 && yMin>=240);
    sithOverlayMap_ToggleMapDrawn(); g_texScratch[0]=37; jkHud_XboxDrawOverlayMap(&canvas);
    assert(g_texScratch[0]==37 && renders==3 && batches==3);
    assert(!std3D_XboxBeginMapRaster(0,480) && !std3D_XboxBeginMapRaster(640,100000));
    puts("PASS: map toggle, real clipped/stippled raster, clear on motion, transparent viewport submit");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp) / 'map.cpp'
    exe = Path(tmp) / ('map.exe' if os.name == 'nt' else 'map')
    src.write_text(program)
    cc = shutil.which('clang++') or shutil.which('g++') or r'C:\Program Files\LLVM\bin\clang++.exe'
    subprocess.run([cc, '-std=c++11', str(src), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
