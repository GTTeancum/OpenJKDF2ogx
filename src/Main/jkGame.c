#include "jkGame.h"

#include "General/stdPalEffects.h"
#include "Main/sithMain.h"
#include "Engine/rdroid.h"
#include "Raster/rdCache.h"
#include "Engine/sithRender.h"
#include "World/sithWorld.h"
#include "World/jkPlayer.h"
#include "World/sithSector.h"
#include "Win95/Video.h"
#include "Win95/stdComm.h"
#include "Platform/std3D.h"
#include "Win95/stdDisplay.h"
#include "Main/jkHud.h"
#include "Main/jkHudInv.h"
#include "Main/jkHudScope.h"
#include "Main/jkHudCameraView.h"
#include "Main/jkDev.h"
#include "Main/jkQuakeConsole.h"
#include "Engine/rdColormap.h"
#include "Engine/sithCamera.h"
#include "General/stdString.h"

#include "engine_config.h"
#include "stdPlatform.h"
#include "jk.h"
#include "Main/Main.h"

#ifdef TARGET_XBOX
#include "Platform/Xbox/xbox_debug.h"
#include "Platform/Xbox/xbox_splitscreen.h"
#endif

#if defined(TARGET_XBOX) && defined(XBOX_PERF_SMOKE)
extern unsigned int stdDisplay_xboxFlipCalls;
extern unsigned int stdDisplay_xboxFlipSuppressed;
extern unsigned int stdDisplay_xboxFlipMenuDraws;
#ifdef __cplusplus
extern "C" {
#endif
extern unsigned int std3D_xboxFrameDrawLists;
extern unsigned int std3D_xboxFrameTris;
extern unsigned int std3D_xboxFrameVerts;
extern unsigned int std3D_xboxFrameTexUploads;
extern unsigned int std3D_xboxFrameBitmapUploads;
#ifdef __cplusplus
}
#endif
#endif

#if defined(TARGET_TWL)
#include <nds.h>
#endif

int jkGame_Startup()
{
    stdPlatform_Printf("OpenJKDF2: %s\n", __func__);
    
    sithWorld_SetSectionParser("jk", jkGame_ParseSection);
    jkGame_bInitted = 1;
    return 1;
}

int jkGame_ParseSection(sithWorld* a1, int a2)
{
    return a2 == 0;
}

void jkGame_ForceRefresh()
{
    sithCamera_Close();
    rdCanvas_Free(Video_pCanvas);
#ifdef SDL2_RENDER
    rdCanvas_Free(Video_pCanvasOverlayMap);
#endif
}

void jkGame_Shutdown()
{
    stdPlatform_Printf("OpenJKDF2: %s\n", __func__);
    
    jkGame_bInitted = 0;
}

void jkGame_ScreensizeIncrease()
{
    if ( Video_modeStruct.viewSizeIdx < 0xAu )
    {
        // MOTS added
        if (Main_bMotsCompat) {
            jkHudScope_Close();
            jkHudCameraView_Close();
        }

#ifndef LINUX_TMP
        sithCamera_Close();
        rdCanvas_Free(Video_pCanvas);
#ifdef SDL2_RENDER
        rdCanvas_Free(Video_pCanvasOverlayMap);
#endif
        ++Video_modeStruct.viewSizeIdx;
        Video_camera_related();
#endif
        // MOTS added
        if (Main_bMotsCompat) {
            jkHudScope_Open();
            jkHudCameraView_Open();
        }
    }
}

void jkGame_ScreensizeDecrease()
{
    if ( Video_modeStruct.viewSizeIdx )
    {
        // MOTS added
        if (Main_bMotsCompat) {
            jkHudScope_Close();
            jkHudCameraView_Close();
        }

#ifndef LINUX_TMP
        sithCamera_Close();
        rdCanvas_Free(Video_pCanvas);
#ifdef SDL2_RENDER
        rdCanvas_Free(Video_pCanvasOverlayMap);
#endif
        --Video_modeStruct.viewSizeIdx;
        Video_camera_related();
#endif
        // MOTS added
        if (Main_bMotsCompat) {
            jkHudScope_Open();
            jkHudCameraView_Open();
        }
    }
}

void jkGame_SetDefaultSettings()
{
    jkPlayer_setFullSubtitles = 0;
    jkPlayer_setDisableCutscenes = 0;
#ifdef TARGET_XBOX
    if (Main_xboxSmokeDisableCutscenes)
        jkPlayer_setDisableCutscenes = 1;
#endif
    jkPlayer_setRotateOverlayMap = 1;
    jkPlayer_setDrawStatus = 1;
#ifdef TARGET_XBOX
    jkPlayer_setCrosshair = 1;
#else
    jkPlayer_setCrosshair = 0;
#endif
    jkPlayer_setSaberCam = 1;
}

int jkGame_Update()
{
    int64_t v0; // rcx
    sithThing *v2; // esi
    int v3; // eax
    flex_d_t v4; // st7
    int result; // eax
    int v6; // [esp+1Ch] [ebp-1Ch]

    static int jkGame_Update_Start = 0;
    static int jkGame_Update_ClearScreen = 0;
    static int jkGame_Update_AdvanceFrame = 0;
    static int jkGame_Update_UpdateCamera = 0;
    static int jkGame_Update_DrawPov = 0;
    static int jkGame_Update_HudDrawn = 0;
    static int jkGame_Update_End = 0;

    jkGame_Update_Start = stdPlatform_GetTimeMsec();

    // HACK HACK HACK: Adjust zNear depending on if we're using the scope/camera views
#if defined(SDL2_RENDER) || defined(TARGET_TWL)
    if (sithCamera_cameras[0].rdCam.pClipFrustum) {
        sithCamera_cameras[0].rdCam.pClipFrustum->zNear = SITHCAMERA_ZNEAR_FIRSTPERSON;

        if (Main_bMotsCompat) {
            if (playerThings[playerThingIdx].actorThing->actorParams.typeflags & SITH_AF_SCOPEHUD) {
                sithCamera_cameras[0].rdCam.pClipFrustum->zNear = SITHCAMERA_ZNEAR;
            }
            if ((playerThings[playerThingIdx].actorThing->actorParams.typeflags & SITH_AF_80000000) != 0) {
                sithCamera_cameras[0].rdCam.pClipFrustum->zNear = SITHCAMERA_ZNEAR;
            }
        }
    }
    
#endif

#if defined(SDL2_RENDER) || defined(TARGET_TWL)
    // HACK
    Video_modeStruct.b3DAccel = (HKEY)1;
#endif

#ifdef TARGET_XBOX
    {
        static int s_xboxFrameDbg = 0;
        if (s_xboxFrameDbg < 12 || (s_xboxFrameDbg % 120) == 0)
        {
            XDBGF("XboxFrame: begin n=%d split=%d multi=%d server=%d b3d=%d geo=%d light=%d tex=%d viewIdx=%d palEn=%d tint=(%.3f,%.3f,%.3f) filter=(%d,%d,%d) add=(%d,%d,%d) fade=%.3f\n",
                  s_xboxFrameDbg,
                  xboxSplitScreen_IsEnabled(),
                  sithNet_isMulti,
                  sithNet_isServer,
                  (int)Video_modeStruct.b3DAccel,
                  Video_modeStruct.geoMode,
                  Video_modeStruct.lightMode,
                  Video_modeStruct.texMode,
                  Video_modeStruct.viewSizeIdx,
                  stdPalEffects_state.bEnabled,
                  (double)stdPalEffects_state.effect.tint.x,
                  (double)stdPalEffects_state.effect.tint.y,
                  (double)stdPalEffects_state.effect.tint.z,
                  stdPalEffects_state.effect.filter.x,
                  stdPalEffects_state.effect.filter.y,
                  stdPalEffects_state.effect.filter.z,
                  stdPalEffects_state.effect.add.x,
                  stdPalEffects_state.effect.add.y,
                  stdPalEffects_state.effect.add.z,
                  (double)stdPalEffects_state.effect.fade);
        }
        s_xboxFrameDbg++;
    }

    if (xboxSplitScreen_IsEnabled())
        return xboxSplitScreen_RenderGameplayFrame();
#endif

#if !defined(SDL2_RENDER) && !defined(TARGET_TWL)
    if ( Video_modeStruct.Video_8606C0 || Video_modeStruct.geoMode <= 2 )
#endif
#if !defined(TARGET_TWL)
        stdDisplay_VBufferFill(Video_pMenuBuffer, Video_fillColor, 0); // Significant delay on TWL
#endif
    jkDev_DrawLog();
    jkHudInv_ClearRects();
    jkHud_ClearRects(0);
    jkGame_Update_ClearScreen = stdPlatform_GetTimeMsec();

    stdPalEffects_UpdatePalette(stdDisplay_GetPalette());
#if !defined(SDL2_RENDER) && !defined(TARGET_TWL)
    if ( Video_modeStruct.b3DAccel )
#endif
        rdSetColorEffects(&stdPalEffects_state.effect);

#if defined(SDL2_RENDER) || defined(TARGET_TWL)
    _memcpy(stdDisplay_masterPalette, sithWorld_pCurrentWorld->colormaps->colors, 0x300);
#endif
    rdAdvanceFrame();
    jkGame_Update_AdvanceFrame = stdPlatform_GetTimeMsec();
#if !defined(SDL2_RENDER) && !defined(TARGET_TWL)
    if ( Video_modeStruct.b3DAccel )
#endif
    {
        sithMain_UpdateCamera();
    }
#if !defined(SDL2_RENDER) && !defined(TARGET_TWL)
    else
    {
        stdDisplay_VBufferLock(Video_pMenuBuffer);
        stdDisplay_VBufferLock(Video_pVbufIdk);
        sithMain_UpdateCamera();
        stdDisplay_VBufferUnlock(Video_pVbufIdk);
        stdDisplay_VBufferUnlock(Video_pMenuBuffer);
    }
#endif
    jkGame_Update_UpdateCamera = stdPlatform_GetTimeMsec();
#ifdef TARGET_XBOX
    {
        static int s_xboxCameraDbg = 0;
        if (Main_bMotsCompat && s_xboxCameraDbg < 24)
        {
            sithCamera *cam = sithCamera_currentCamera;
            rdClipFrustum *fr = cam ? cam->rdCam.pClipFrustum : NULL;
            sithThing *focus = cam ? cam->primaryFocus : NULL;
            xbox_debug_Printf("XboxFrame: cam n=%d cam=%p persp=0x%X focus=%p worldFocus=%p sector=%p fov=%.2f aspect=%.4f rdFov=%.2f rdAspect=%.4f fr=%p zn=%.6f zf=%.2f l/r/t/b=(%.4f,%.4f,%.4f,%.4f) canvas=%p half=(%.1f,%.1f)\n",
                  s_xboxCameraDbg,
                  (void*)cam,
                  cam ? (unsigned)cam->cameraPerspective : 0,
                  (void*)focus,
                  sithWorld_pCurrentWorld ? (void*)sithWorld_pCurrentWorld->cameraFocus : NULL,
                  cam ? (void*)cam->sector : NULL,
                  cam ? (double)cam->fov : 0.0,
                  cam ? (double)cam->aspectRatio : 0.0,
                  cam ? (double)cam->rdCam.fov : 0.0,
                  cam ? (double)cam->rdCam.screenAspectRatio : 0.0,
                  (void*)fr,
                  fr ? (double)fr->zNear : 0.0,
                  fr ? (double)fr->zFar : 0.0,
                  fr ? (double)fr->farLeft : 0.0,
                  fr ? (double)fr->right : 0.0,
                  fr ? (double)fr->farTop : 0.0,
                  fr ? (double)fr->bottom : 0.0,
                  cam ? (void*)cam->rdCam.canvas : NULL,
                  cam && cam->rdCam.canvas ? (double)cam->rdCam.canvas->half_screen_width : 0.0,
                  cam && cam->rdCam.canvas ? (double)cam->rdCam.canvas->half_screen_height : 0.0);
        }
        s_xboxCameraDbg++;
    }
#endif
    jkPlayer_DrawPov();
#ifdef TARGET_XBOX
    std3D_XboxDrawColorEffects();
#endif
    jkGame_Update_DrawPov = stdPlatform_GetTimeMsec();

#if 1
    //if (Main_bMotsCompat)
    ++Video_dword_5528A0; // MOTS added
    if ( Main_bDispStats )
    {
        v2 = sithWorld_pCurrentWorld->playerThing;
        //++Video_dword_5528A0; // MOTS removed
        v3 = stdPlatform_GetTimeMsec();
        v0 = v3 - Video_lastTimeMsec;
        Video_dword_5528A8 = v3;
        if ( (unsigned int)(v3 - Video_lastTimeMsec) > 0x3E8 )
        {
            if ( Main_bDispStats )
            {
                v6 = v2->sector->id;
                Video_flt_55289C = (flex_d_t)(Video_dword_5528A0 - Video_dword_5528A4) * 1000.0 / (flex_d_t)v0;
                _sprintf(
                    std_genBuffer,
                    "%02.3f (%02d%%)f %3ds %3da %3dz %4dp %3d curSector %3d fo",
                    Video_flt_55289C,
                    (unsigned int)(__int64)((flex_d_t)(unsigned int)jkGame_updateMsecsTotal / (flex_d_t)(int)v0 * 100.0),
                    sithRender_sectorsDrawn,
                    sithRender_geoThingsDrawn,
                    sithRender_nongeoThingsDrawn,
                    rdCache_drawnFaces,
                    v6,
                    sithNet_thingsIdx);
                if ( sithNet_isMulti )
                    _sprintf(&std_genBuffer[_strlen(std_genBuffer)], " %d m %d b", stdComm_dword_8321F4, stdComm_dword_8321F0);
                jkDev_sub_41FC40(100, std_genBuffer);
                v3 = Video_dword_5528A8;
            }
            Video_lastTimeMsec = v3;
            Video_dword_5528A4 = Video_dword_5528A0;
            jkGame_dword_552B5C = 0;
            jkGame_updateMsecsTotal = 0;
            stdComm_dword_8321F0 = 0;
            stdComm_dword_8321F4 = 0;
        }
    }
    else if ( Main_bFrameRate )
    {
        //++Video_dword_5528A0; // MOTS removed
        Video_dword_5528A8 = stdPlatform_GetTimeMsec();
        if ( (unsigned int)(Video_dword_5528A8 - Video_lastTimeMsec) > 1000 )
        {
            v4 = (flex_d_t)(Video_dword_5528A0 - Video_dword_5528A4) * 1000.0 / (flex_d_t)(unsigned int)(Video_dword_5528A8 - Video_lastTimeMsec);
            Video_flt_55289C = v4;
            _sprintf(std_genBuffer, "%02.3f", v4);
            jkDev_sub_41FC40(100, std_genBuffer);
            Video_lastTimeMsec = Video_dword_5528A8;
            Video_dword_5528A4 = Video_dword_5528A0;
        }
    }
#endif

#if defined(SDL2_RENDER) && !defined(TARGET_XBOX)
    stdVBuffer* pOverlayBuffer = Video_pCanvasOverlayMap->vbuffer;
    stdDisplay_VBufferLock(pOverlayBuffer);
    stdDisplay_VBufferFill(pOverlayBuffer, Video_fillColor, 0);
    stdDisplay_VBufferUnlock(pOverlayBuffer);
#endif

    // MOTS added: scope/security cam overlays
#ifdef TARGET_XBOX
    {
        static int s_xboxHudGateDbg = 0;
        if (s_xboxHudGateDbg < 12 || (s_xboxHudGateDbg % 120) == 0)
        {
            sithThing *actor = playerThings[playerThingIdx].actorThing;
            unsigned actorFlags = actor ? (unsigned)actor->actorParams.typeflags : 0;
            XDBGF("XboxFrame: hudGate n=%d mots=%d actor=%p typeflags=0x%X noHud=%d scope=%d camHud=%d viewIdx=%d hudOpen=%d localThing=%p playerIdx=%d\n",
                  s_xboxHudGateDbg,
                  Main_bMotsCompat,
                  (void*)actor,
                  actorFlags,
                  actor ? !!(actor->actorParams.typeflags & SITH_AF_NOHUD) : -1,
                  actor ? !!(actor->actorParams.typeflags & SITH_AF_SCOPEHUD) : -1,
                  actor ? !!(actor->actorParams.typeflags & SITH_AF_80000000) : -1,
                  Video_modeStruct.viewSizeIdx,
                  jkHud_bOpened,
                  (void*)sithPlayer_pLocalPlayerThing,
                  playerThingIdx);
        }
        s_xboxHudGateDbg++;
    }
#endif
#ifdef TARGET_XBOX
    /* Both single-player and single-local-player multiplayer use this path.
     * Anchor their HUDs to the full viewport, preserving physical proportions. */
    std3D_XboxBeginViewportUI(0, 0, 640, 480);
#endif
    if (!Main_bMotsCompat) {
        if ( (playerThings[playerThingIdx].actorThing->actorParams.typeflags & SITH_AF_NOHUD) == 0 ) {
            jkHud_Draw();
        }
    }
    else {
        if (playerThings[playerThingIdx].actorThing->actorParams.typeflags & SITH_AF_SCOPEHUD) {
            jkHudScope_Draw();
        }
        if ((playerThings[playerThingIdx].actorThing->actorParams.typeflags & SITH_AF_80000000) == 0) {
            if ((playerThings[playerThingIdx].actorThing->actorParams.typeflags & SITH_AF_NOHUD) == 0) {
                jkHud_Draw();
            }
        }
        else {
            jkHudCameraView_Draw();
        }
    }

    jkGame_Update_HudDrawn = stdPlatform_GetTimeMsec();

    jkDev_BlitLogToScreen();
    jkHudInv_Draw();
#ifdef TARGET_XBOX
    std3D_XboxEndViewportUI();
#endif
#if !defined(SDL2_RENDER) && !defined(TARGET_TWL)
    if ( Video_modeStruct.b3DAccel )
        std3D_DrawOverlay();
#endif

    // MOTS added
    /*
    if (Main_bRecord != 0) {
        jkGame_Screenshot();
    }
    */

#if defined(SDL2_RENDER)
    jkQuakeConsole_Render();
#endif

#if defined(SDL2_RENDER) || defined(TARGET_TWL)
    std3D_DrawMenu();
    rdFinishFrame();
#endif

    // MOTS removed
    if ( Video_modeStruct.b3DAccel )
        result = stdDisplay_DDrawGdiSurfaceFlip();
    else
        result = stdDisplay_VBufferCopy(Video_pOtherBuf, Video_pMenuBuffer, 0, 0, 0, 0);
    // end MOTS removed

    // MOTS added
    /*
    if ((Video_modeStruct.Video_motsNew1 != 0) && (Video_modeStruct.b3DAccel == 0)) {
        result = stdDisplay_VBufferCopy(Video_pOtherBuf,Video_pMenuBuffer,0,0,NULL,0);
        return result;
    }
    result = stdDisplay_DDrawGdiSurfaceFlip();
    */

    jkGame_Update_End = stdPlatform_GetTimeMsec();
#ifdef TARGET_XBOX
    xbox_debug_ProfileFrame(1, sithTime_curMs);
#endif

#if defined(TARGET_XBOX) && defined(XBOX_PERF_SMOKE)
    {
        static int s_perfFrameTotal = 0;
        static int s_perfFrameLast = 0;
        static int s_perfMsStart = 0;
        static int s_perfMsLast = 0;
        static unsigned long s_perfClearMs = 0;
        static unsigned long s_perfAdvanceMs = 0;
        static unsigned long s_perfCameraMs = 0;
        static unsigned long s_perfPovMs = 0;
        static unsigned long s_perfHudMs = 0;
        static unsigned long s_perfEndMs = 0;
        int spanMs;
        int spanFrames;
        int fps100;
        sithWorld *world;
        sithThing *player;
        int playerSector;

        if (!s_perfMsStart)
        {
            s_perfMsStart = jkGame_Update_End;
            s_perfMsLast = jkGame_Update_End;
        }

        s_perfFrameTotal++;
        s_perfClearMs += jkGame_Update_ClearScreen - jkGame_Update_Start;
        s_perfAdvanceMs += jkGame_Update_AdvanceFrame - jkGame_Update_ClearScreen;
        s_perfCameraMs += jkGame_Update_UpdateCamera - jkGame_Update_AdvanceFrame;
        s_perfPovMs += jkGame_Update_DrawPov - jkGame_Update_UpdateCamera;
        s_perfHudMs += jkGame_Update_HudDrawn - jkGame_Update_DrawPov;
        s_perfEndMs += jkGame_Update_End - jkGame_Update_HudDrawn;
        spanMs = jkGame_Update_End - s_perfMsLast;
        if (spanMs >= 5000)
        {
            world = sithWorld_pCurrentWorld;
            player = world ? world->playerThing : NULL;
            playerSector = (player && player->sector) ? player->sector->id : -1;
            spanFrames = s_perfFrameTotal - s_perfFrameLast;
            fps100 = spanMs > 0 ? (spanFrames * 100000) / spanMs : 0;
            XPERF("Perf: frame=%d spanFrames=%d spanMs=%d fps=%d.%02d totalMs=%d ddraw=%d flips=%u flipSupp=%u flipMenu=%u drawLists=%u gpuTris=%u gpuVerts=%u texUp=%u uiUp=%u map='%s' worldSectors=%d worldSurfaces=%d playerSector=%d drawnSectors=%d faces=%d geoThings=%d nonGeoThings=%d result=%d\n",
                  s_perfFrameTotal, spanFrames, spanMs,
                  fps100 / 100, fps100 % 100,
                  jkGame_Update_End - s_perfMsStart,
                  jkGame_isDDraw,
                  stdDisplay_xboxFlipCalls,
                  stdDisplay_xboxFlipSuppressed,
                  stdDisplay_xboxFlipMenuDraws,
                  std3D_xboxFrameDrawLists,
                  std3D_xboxFrameTris,
                  std3D_xboxFrameVerts,
                  std3D_xboxFrameTexUploads,
                  std3D_xboxFrameBitmapUploads,
                  world ? world->map_jkl_fname : "(null)",
                  world ? world->numSectors : -1,
                  world ? world->numSurfaces : -1,
                  playerSector,
                  sithRender_sectorsDrawn,
                  rdCache_drawnFaces,
                  sithRender_geoThingsDrawn,
                  sithRender_nongeoThingsDrawn,
                  result);
            XPERF("PerfUpdate: frames=%d clearMs=%lu advanceMs=%lu cameraMs=%lu povMs=%lu hudMs=%lu endMs=%lu\n",
                  spanFrames, s_perfClearMs, s_perfAdvanceMs, s_perfCameraMs,
                  s_perfPovMs, s_perfHudMs, s_perfEndMs);
            s_perfFrameLast = s_perfFrameTotal;
            s_perfMsLast = jkGame_Update_End;
            s_perfClearMs = 0;
            s_perfAdvanceMs = 0;
            s_perfCameraMs = 0;
            s_perfPovMs = 0;
            s_perfHudMs = 0;
            s_perfEndMs = 0;
        }
    }
#endif

#if defined(TARGET_XBOX) && !defined(XBOX_PERF_SMOKE)
    {
        static int s_liveLastMs = 0;
        static int s_liveFrame = 0;
        int liveSpan = jkGame_Update_End - s_liveLastMs;
        s_liveFrame++;
        if (!s_liveLastMs || liveSpan >= 3000)
        {
            MEMORYSTATUS memStatus;
            sithWorld *world = sithWorld_pCurrentWorld;
            sithThing *player = world ? world->playerThing : NULL;
            int sectorId = (player && player->sector) ? player->sector->id : -1;
            memStatus.dwLength = sizeof(memStatus);
            GlobalMemoryStatus(&memStatus);
            XDBGF("LiveHB: frame=%d map='%s' player=%p flags=%X af=%X health=%.2f sector=%d pos=(%.3f,%.3f,%.3f) vel=(%.3f,%.3f,%.3f) faces=%d geo=%d nongeo=%d memPhys=%lu memPage=%lu result=%d\n",
                  s_liveFrame,
                  world ? world->map_jkl_fname : "(null)",
                  (void*)player,
                  player ? (unsigned)player->thingflags : 0,
                  player ? (unsigned)player->actorParams.typeflags : 0,
                  player ? (double)player->actorParams.health : 0.0,
                  sectorId,
                  player ? (double)player->position.x : 0.0,
                  player ? (double)player->position.y : 0.0,
                  player ? (double)player->position.z : 0.0,
                  player ? (double)player->physicsParams.vel.x : 0.0,
                  player ? (double)player->physicsParams.vel.y : 0.0,
                  player ? (double)player->physicsParams.vel.z : 0.0,
                  rdCache_drawnFaces,
                  sithRender_geoThingsDrawn,
                  sithRender_nongeoThingsDrawn,
                  (unsigned long)memStatus.dwAvailPhys,
                  (unsigned long)memStatus.dwAvailPageFile,
                  result);
            s_liveLastMs = jkGame_Update_End;
        }
    }
#endif

#if defined(TARGET_TWL)
    int jkGame_Delta_Start_ClearScreen = jkGame_Update_ClearScreen - jkGame_Update_Start;
    int jkGame_Delta_ClearScreen_AdvanceFrame = jkGame_Update_AdvanceFrame - jkGame_Update_ClearScreen;
    int jkGame_Delta_AdvanceFrame_UpdateCamera = jkGame_Update_UpdateCamera - jkGame_Update_AdvanceFrame;
    int jkGame_Delta_UpdateCamera_DrawPov = jkGame_Update_DrawPov - jkGame_Update_UpdateCamera;
    int jkGame_Delta_DrawPov_HudDrawn = jkGame_Update_HudDrawn - jkGame_Update_DrawPov;
    int jkGame_Delta_HudDrawn_End = jkGame_Update_End - jkGame_Update_HudDrawn;
    
    static int last_time_ms = 0;
    int now_ms = stdPlatform_GetTimeMsec();
    int total_delta = now_ms - last_time_ms;
    last_time_ms = now_ms;
    extern int std3D_timeWastedWaitingAround;
    extern int32_t sithRender_numSectors;

    int healthNum = 0;
    int shieldsNum = 0;
    int forceNum = 0;
    int ammoNum = 0;
    int currentItemBin = 0;
    int currentForceBin = 0;
    int bHasSuperShields = 0;
    int bHasSuperWeapon = 0;
    int bHasForceSurge = 0;
    int bHasFieldLight = 0;

    if (sithWorld_pCurrentWorld) {
        sithThing* pPlayer = sithWorld_pCurrentWorld->playerThing;
        if ( pPlayer->type == SITH_THING_PLAYER ) {
            healthNum = pPlayer->actorParams.health;
            shieldsNum = (int32_t)sithInventory_GetBinAmount(pPlayer, SITHBIN_SHIELDS);
            forceNum = (int32_t)sithInventory_GetBinAmount(pPlayer, SITHBIN_FORCEMANA);
            ammoNum = jkHud_GetWeaponAmmo(pPlayer);

            bHasSuperShields = playerThings[playerThingIdx].bHasSuperShields;
            bHasSuperWeapon = playerThings[playerThingIdx].bHasSuperWeapon;
            bHasForceSurge = playerThings[playerThingIdx].bHasForceSurge;
            bHasFieldLight = sithInventory_GetActivate(pPlayer, SITHBIN_FIELDLIGHT);
        }
    }

    char resetConsole[16];
    int consoleX, consoleY;
    consoleGetCursor(NULL, &consoleX, &consoleY);
    snprintf(resetConsole, sizeof(resetConsole)-1, "\x1b[%d;%dH\x1b[97m", consoleY, consoleX);
    stdPlatform_Printf("\x1b[0;0H                                \r\x1b[0;0H\x1b[%d;1m%cHLTH %03d \x1b[%d;1m%cSHLD %03d \x1b[39;0m%c\n                               \n", (bHasSuperShields ? 33 : 31), (bHasSuperShields ? '*' : ' '), healthNum, (bHasSuperShields ? 33 : 32), (bHasSuperShields ? '*' : ' '), shieldsNum, (bHasFieldLight ? '*' : ' '));
    stdPlatform_Printf(resetConsole);
    if (ammoNum < 0) {
        stdPlatform_Printf("\x1b[1;0H                                \r\x1b[1;0H\x1b[%d;1m%cAMMO --- \x1b[%d;1m%cMANA %03d   \n                               \n\x1b[39;0m", (bHasSuperWeapon ? 33 : 39), (bHasSuperWeapon ? '*' : ' '), (bHasForceSurge ? 33 : 39), (bHasForceSurge ? '*' : ' '), forceNum);
    }
    else {
        stdPlatform_Printf("\x1b[1;0H                                \r\x1b[1;0H\x1b[33;%dm%cAMMO %03d \x1b[%d;1m%cMANA %03d   \n                               \n\x1b[39;0m", (bHasSuperWeapon ? 1 : 0), (bHasSuperWeapon ? '*' : ' '), ammoNum, (bHasForceSurge ? 33 : 36), (bHasForceSurge ? '*' : ' '), forceNum);
    }
    stdPlatform_Printf("\x1b[6;0H                                \r");
    stdPlatform_Printf("\x1b[5;0H                                \r");
    stdPlatform_Printf("\x1b[4;0H                                \r");
    stdPlatform_Printf("\x1b[3;0H                                \r");
    stdPlatform_Printf("\x1b[2;0H                                \r\x1b[2;0H");
    
    jkDev_UpdateEntries();
    jkDev_PrintfLog();
    stdPlatform_Printf("\x1b[7;0H                                \r");
    stdPlatform_Printf(resetConsole);
    stdPlatform_Printf("\x1b[10;0H                               \rdlt all=%d mn=%d %d wrld=%d\n                               \r pov=%d hud=%d drw=%d wst=%d %d \n                               \n                               \n", total_delta-std3D_timeWastedWaitingAround, sithMain_tickEndMs-sithMain_tickStartMs, jkGame_Delta_ClearScreen_AdvanceFrame, jkGame_Delta_AdvanceFrame_UpdateCamera, jkGame_Delta_UpdateCamera_DrawPov, jkGame_Delta_DrawPov_HudDrawn, jkGame_Delta_HudDrawn_End - std3D_timeWastedWaitingAround, std3D_timeWastedWaitingAround, sithRender_numSectors);
    stdPlatform_Printf(resetConsole);
    stdPlatform_Printf("\x1b[13;0H                               \r");
    stdPlatform_PrintHeapStats();
    stdPlatform_Printf(resetConsole);
    //world=28 drw=15 emu
    //world=48 drw=33 dsi, 33 down to 25 with jank phys?
#endif

    return result;
}

#ifdef SDL2_RENDER
void jkGame_Screenshot()
{
    //stdPlatform_Printf("TODO: Implement screenshots\n");
    char local_80[128];
    int bVar2 = 0;
    do {
        stdString_snprintf(local_80, sizeof(local_80), "SHOT%04d.PNG", Video_dword_5528B0);
        stdFile_t fp = pHS->fileOpen(local_80, "r");
        if (fp == 0) {
            bVar2 = 1;
        }
        else {
            pHS->fileClose(fp);
        }
        Video_dword_5528B0++;
        if (Video_dword_5528B0 > 9999) {
            bVar2 = 1;
        }
    } while (!bVar2);

    std3D_Screenshot(local_80);
}
#endif

void jkGame_Gamma()
{
    int v0; // eax
    char *v1; // eax

    v0 = ++Video_modeStruct.Video_8606A4;
    if ( Video_modeStruct.Video_8606A4 >= 0xAu )
    {
        v0 = 0;
        Video_modeStruct.Video_8606A4 = 0;
    }
    stdDisplay_GammaCorrect3(v0);
#if !defined(SDL2_RENDER) && !defined(TARGET_TWL)
    stdPalEffects_RefreshPalette();
    if ( Video_modeStruct.b3DAccel )
    {
        v1 = stdDisplay_GetPalette();
        sithRender_SetPalette(v1);
    }
#endif
}

void jkGame_PrecalcViewSizes(int width, int height, jkViewSize *aOut)
{
    flex_d_t v5; // st7
    flex_d_t v6; // st6
    flex_t v7; // [esp+4h] [ebp-Ch]
    flex_t v8;
    flex_t widtha; // [esp+14h] [ebp+4h]
    flex_t widthb; // [esp+14h] [ebp+4h]
    flex_t heighta; // [esp+18h] [ebp+8h]

    v5 = (flex_d_t)width;

    widtha = (flex_t)height;
    heighta = widtha;
    v6 = widtha * 0.5;
    widthb = v5 * 0.5;
    v8 = v6;
    v7 = heighta * 0.36000001;
    aOut[10].xMax = widthb;
    aOut[10].yMax = v6;
    aOut[9].xMax = widthb;
    aOut[9].yMax = v8;
    aOut[10].xMin = width;
    aOut[10].yMin = height;
    aOut[9].xMin = width;
    aOut[9].yMin = height;
    aOut[8].xMin = (__int64)(v5 * 0.9375 - -0.5);
    aOut[8].xMax = widthb;
    aOut[8].yMax = v8;
    aOut[8].yMin = (__int64)(heighta * 0.9375 - -0.5);
    aOut[7].xMin = (__int64)(v5 * 0.875 - -0.5);
    aOut[7].xMax = widthb;
    aOut[7].yMax = v8;
    aOut[7].yMin = (__int64)(heighta * 0.875 - -0.5);
    aOut[6].xMin = (__int64)(v5 * 0.8125 - -0.5);
    aOut[6].xMax = widthb;
    aOut[6].yMax = v8;
    aOut[6].yMin = (__int64)(heighta * 0.8125 - -0.5);
    aOut[5].xMin = (__int64)(v5 * 0.71875 - -0.5);
    aOut[5].xMax = widthb;
    aOut[5].yMax = v7;
    aOut[5].yMin = (__int64)(heighta * 0.71875 - -0.5);
    aOut[4].xMin = (__int64)(v5 * 0.625 - -0.5);
    aOut[4].xMax = widthb;
    aOut[4].yMax = v7;
    aOut[4].yMin = (__int64)(heighta * 0.625 - -0.5);
    aOut[3].xMin = (__int64)(v5 * 0.53125 - -0.5);
    aOut[3].xMax = widthb;
    aOut[3].yMax = v7;
    aOut[3].yMin = (__int64)(heighta * 0.53125 - -0.5);
    aOut[2].xMin = (__int64)(v5 * 0.4375 - -0.5);
    aOut[2].xMax = widthb;
    aOut[2].yMax = v7;
    aOut[2].yMin = (__int64)(heighta * 0.4375 - -0.5);
    aOut[1].xMin = (__int64)(v5 * 0.34375 - -0.5);
    aOut[1].xMax = widthb;
    aOut[1].yMax = v7;
    aOut[1].yMin = (__int64)(heighta * 0.34375 - -0.5);
    aOut->xMin = (__int64)(v5 * 0.25 - -0.5);
    aOut->yMin = (__int64)(heighta * 0.25 - -0.5);
    aOut->xMax = widthb;
    aOut->yMax = v7;
}

void jkGame_ddraw_idk_palettes()
{
    if ( Video_bOpened )
    {
        stdDisplay_VBufferFill(Video_pMenuBuffer, Video_fillColor, 0);
        stdDisplay_DDrawGdiSurfaceFlip();
        stdDisplay_ddraw_surface_flip2();
        stdDisplay_VBufferFill(Video_pMenuBuffer, Video_fillColor, 0);
        sithRender_SetPalette(stdDisplay_GetPalette());
    }
}

void jkGame_nullsub_36()
{
    ;
}
