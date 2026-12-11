#!/usr/bin/env python3
"""Compile the actual Xbox surface packet implementation against tiny fixtures."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / "src/Dss/sithDSS.c").read_text()
more = (root / "src/Dss/sithMulti.h").read_text()
macros = more[more.index("#define NETMSG_START "):more.index("#define NETMSG_POPSTR")]
setup = r"""
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define TARGET_XBOX 1
#define DSS_SURFACESTATUS 14
typedef float flex32_t;
typedef struct { float x,y; } rdVector2;
typedef int rdGeoMode_t, rdLightMode_t, rdTexMode_t, rdVector3, rdVector3i, rdMatrix34;
typedef struct { unsigned int id; char mat_full_fpath[128]; unsigned int num_texinfo; } rdMaterial;
typedef struct { rdMaterial *material; int wallCel; rdVector2 clipIdk; float extraLight; unsigned type,geometryMode,lightingMode,textureMode; } face_t;
typedef struct { unsigned flags; } adjoin_t;
typedef struct { unsigned index; unsigned surfaceFlags; struct { face_t face; } surfaceInfo; adjoin_t *adjoin; } sithSurface;
typedef struct { rdMaterial *materials; unsigned numMaterialsLoaded, numSurfaces; sithSurface *surfaces; } sithWorld;
typedef struct { struct { unsigned flag_maybe,cogMsgId,msg_size; } netMsg; uint32_t pktData[512]; } sithCogMsg;
static sithCogMsg sithComm_netMsgTmp;
static sithWorld *sithWorld_pStatic, *sithWorld_pCurrentWorld;
static rdMaterial *sithMaterial_GetByIdx(int index) {
    if (index < 0) return NULL;
    sithWorld *w = index & 0x8000 ? sithWorld_pStatic : sithWorld_pCurrentWorld;
    unsigned i = index & 0x7fff;
    return w && i < w->numMaterialsLoaded ? w->materials+i : NULL;
}
static void sithComm_SendMsgToPlayer(sithCogMsg *m,int a,int b,int c) {(void)m;(void)a;(void)b;(void)c;}
"""
test = r"""
static void run(int with_adjoin) {
    sithSurface surface = {0};
    adjoin_t adjoin = {7};
    rdMaterial level[2] = {{0,"MAT\\wall.mat",3},{1,"3do/mat/grip.mat",5}};
    rdMaterial statics[1] = {{0x8000,"mat/wall.mat",1}};
    sithWorld world = {level,2,1,&surface}, stat = {statics,1,0,0};
    sithWorld_pCurrentWorld = &world;
    sithWorld_pStatic = &stat;
    surface.adjoin = with_adjoin ? &adjoin : NULL;
    surface.surfaceFlags = 0x321;
    surface.surfaceInfo.face.material = level;
    surface.surfaceInfo.face.wallCel = 2;
    sithDSS_SendSurfaceStatus(&surface,0,1);
    sithCogMsg network = sithComm_netMsgTmp;
    unsigned base = with_adjoin ? 44 : 40;
    assert(network.netMsg.msg_size == base);
    sithDSS_SendSavedSurfaceStatus(&surface);
    sithCogMsg saved = sithComm_netMsgTmp;
    assert(saved.netMsg.msg_size > base);
    assert(!memcmp(saved.pktData,network.pktData,base));
    rdMaterial swap = level[0]; level[0]=level[1]; level[1]=swap;
    level[0].id=0; level[1].id=1;
    strcpy(level[1].mat_full_fpath,"mat/wall.mat");
    assert(sithDSS_ProcessSurfaceStatus(&network) && surface.surfaceInfo.face.material == level);
    assert(sithDSS_ProcessSavedSurfaceStatus(&network) && surface.surfaceInfo.face.material == level);
    assert(sithDSS_ProcessSavedSurfaceStatus(&saved) && surface.surfaceInfo.face.material == level+1);
    assert(surface.surfaceInfo.face.wallCel == 2);
    sithCogMsg bad = saved;
    ((unsigned char*)bad.pktData)[base+4] = 99;
    assert(sithDSS_ProcessSavedSurfaceStatus(&bad) && surface.surfaceInfo.face.material == level+1);
    bad = saved;
    bad.netMsg.msg_size--;
    assert(sithDSS_ProcessSavedSurfaceStatus(&bad) && surface.surfaceInfo.face.material == level+1);
    bad = saved;
    bad.netMsg.msg_size = base-1;
    assert(!sithDSS_ProcessSavedSurfaceStatus(&bad));
    sithWorld_pCurrentWorld->numMaterialsLoaded=1;
    surface.surfaceInfo.face.material = level;
    surface.surfaceInfo.face.wallCel = 4;
    assert(sithDSS_ProcessSavedSurfaceStatus(&saved) && surface.surfaceInfo.face.material == level);
    assert(surface.surfaceInfo.face.wallCel == 4);
    surface.surfaceInfo.face.material = statics;
    sithDSS_SendSavedSurfaceStatus(&surface);
    assert(sithDSS_ProcessSavedSurfaceStatus(&sithComm_netMsgTmp));
    assert(surface.surfaceInfo.face.material == statics && surface.surfaceInfo.face.wallCel == -1);
    surface.surfaceInfo.face.material = NULL;
    sithDSS_SendSavedSurfaceStatus(&surface);
    surface.surfaceInfo.face.material = level;
    assert(sithDSS_ProcessSavedSurfaceStatus(&sithComm_netMsgTmp));
    assert(!surface.surfaceInfo.face.material && surface.surfaceInfo.face.wallCel == -1);
}
int main(void) {run(0);run(1);}
"""
section = src[src.index("#ifdef TARGET_XBOX\n/* Xbox save-only"):src.index("void sithDSS_SendSectorStatus(")]
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp) / "test.c"
    exe = Path(tmp) / ("test.exe" if os.name == "nt" else "test")
    c.write_text(setup + macros + section + test)
    subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-Wall",
                    "-Wno-unused-variable", "-Wno-unused-value", str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("Xbox save surface packet tests passed")
