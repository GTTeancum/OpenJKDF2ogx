"""Exercise final Xbox crosshair submission and modeled framebuffer coverage."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[3]
hud = (root / 'src/Main/jkHud.c').read_text(encoding='utf-8')
assert 'std3D_XboxDrawCrosshair((unsigned char)tmpInt' in hud
source = (root / 'src/Platform/Xbox/std3D.c').read_text(encoding='utf-8')
start = source.index('static int xbox_crosshair_round(')
end = source.index('void std3D_DrawUIClearedRect(', start)
program = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
typedef struct { unsigned char r,g,b; } rdColor24_local;
static const rdColor24_local *g_pCurrentPalette = 0;
static int g_initialized = 1;
static int g_xboxViewportX, g_xboxViewportY, g_xboxViewportW, g_xboxViewportH;
static int g_xboxUiViewportOverlay, g_restored;
static int physicalW,physicalH,safeW,safeH,vidX,vidY,verts;
static float aspect, vertices[24][2];
enum { GL_TEXTURE_2D, GL_TRIANGLES };
static void *xbox_get_world_palette(void) { return 0; }
static float xboxVideo_GetPixelAspectRatio(void) { return aspect; }
static void xboxVideo_GetSafeViewportEdges(int x,int y,int w,int h,int edge[4]) {
    edge[0] = (physicalW-safeW)/2 + x*safeW/640;
    edge[1] = (physicalH-safeH)/2 + y*safeH/480;
    edge[2] = (physicalW-safeW)/2 + (x+w)*safeW/640;
    edge[3] = (physicalH-safeH)/2 + (y+h)*safeH/480;
}
static void xbox_set_ui_state(int blend) {}
static void glViewport(int x,int y,int w,int h) { vidX=w;vidY=h; }
static void std3D_XboxApplyViewport(void) { g_restored++; }
static void glDisable(int cap) {}
static void glBegin(int mode) { assert(vidX==640 && vidY==480); verts=0; }
static void glColor4f(float a,float b,float c,float d) {}
static void glVertex3f(float x,float y,float z) {
    assert(verts<24);vertices[verts][0]=x;vertices[verts][1]=y;++verts;
}
static void glEnd(void) { assert(verts==24); }
BLOCK
static int test(float size, float linewidth, int square) {
    int v[4], result[4][4];
    xboxVideo_GetSafeViewportEdges(g_xboxViewportX,480-g_xboxViewportY-g_xboxViewportH,
        g_xboxViewportW,g_xboxViewportH,v);
    g_restored=0; std3D_XboxDrawCrosshair(48,1,size,linewidth);
    assert(g_restored == !g_xboxUiViewportOverlay);
    for(int i=0;i<4;++i) {
        float minx=100000,miny=100000,maxx=-100000,maxy=-100000;
        for(int j=0;j<6;++j) {
            float x=vertices[i*6+j][0]*safeW/640.f+(physicalW-safeW)/2;
            float y=vertices[i*6+j][1]*safeH/480.f+(physicalH-safeH)/2;
            if(x<minx)minx=x;if(x>maxx)maxx=x;
            if(y<miny)miny=y;if(y>maxy)maxy=y;
        }
        result[i][0]=(int)ceil(minx);result[i][1]=(int)ceil(miny);
        result[i][2]=(int)ceil(maxx);result[i][3]=(int)ceil(maxy);
        assert(result[i][0]<result[i][2] && result[i][1]<result[i][3]);
    }
    assert(result[0][0]+result[1][2] == v[0]+v[2]);
    assert(result[0][2]+result[1][0] == v[0]+v[2]);
    assert(result[2][1]+result[3][3] == v[1]+v[3]);
    assert(result[2][3]+result[3][1] == v[1]+v[3]);
    assert(result[0][1]+result[0][3] == v[1]+v[3]);
    assert(result[2][0]+result[2][2] == v[0]+v[2]);
    assert(result[0][2]<=result[2][0] && result[1][0]>=result[2][2]);
    assert(result[2][3]<=result[0][1] && result[3][1]>=result[0][3]);
    if(square) assert(result[0][2]-result[0][0] == result[2][3]-result[2][1]);
    return (result[1][2]-result[0][0])+(result[3][3]-result[2][1]);
}
int main() {
    /* Separate 480i and 480p entries intentionally share native raster size. */
    const int sizes[][2]={{640,480},{640,480},{1280,720},{640,480}};
    for(int mode=0;mode<4;++mode) {
        physicalW=safeW=sizes[mode][0];physicalH=safeH=sizes[mode][1];
        aspect=mode<2?1.f:4.f/3.f;
        g_xboxViewportX=0;g_xboxViewportY=0;g_xboxViewportW=640;g_xboxViewportH=480;
        g_xboxUiViewportOverlay=0;
        int prev=0;
        for(int step=0;step<=10;++step) {
            int span=test(step*.2f,1.f,mode!=3);
            assert(span>=prev); if(step==1)assert(span>prev);
            prev=span;
        }
        test(NAN,NAN,mode!=3);test(INFINITY,INFINITY,mode!=3);
    }
    safeW=574;safeH=433;
    g_xboxViewportX=320;g_xboxViewportY=240;g_xboxViewportW=320;g_xboxViewportH=240;
    g_xboxUiViewportOverlay=1;
    for(int step=0;step<=10;++step) test(step*.2f,3.5f,0);
    puts("PASS: final Xbox crosshair vertices model centered, symmetric coverage in 480i, 480p, 720p and a calibrated split viewport");
}
'''.replace('BLOCK', source[start:end])
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / 'test.cpp'
    exe = Path(tmp) / 'test.exe'
    cpp.write_text(program, encoding='utf-8')
    compiler = os.environ.get('CXX') or shutil.which('clang++') or shutil.which('c++') or r'C:\Program Files\LLVM\bin\clang++.exe'
    subprocess.run([compiler, str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
