#ifndef TR_PUBLIC_H
#define TR_PUBLIC_H

#include "tr_glconfig.h"   /* glconfig_t */

typedef struct {
    int (*Printf)();
    int (*Error)();
    int (*Milliseconds)();
    int (*Hunk_Alloc)();
    int (*Hunk_AllocateTempMemory)();
    int (*Malloc)();
    int (*Free)();
    int (*Hunk_FreeTempMemory)();
    int (*Cvar_Get)();
    int (*Cvar_FindVar)();
    int (*Cvar_Set)();
    int (*Cmd_AddCommand)();
    int (*Cmd_RemoveCommand)();
    int (*Cmd_Argc)();
    int (*Cmd_Argv)();
    int (*Cmd_ExecuteText)();
    int (*SaveCvarsToBuffer)();
    int (*LoadCvarsFromBuffer)();
    int (*FS_FileIsInPAK)();
    int (*FS_ReadFile)();
    int (*FS_FreeFile)();
    int (*FS_ListFiles)();
    int (*FS_FreeFileList)();
    int (*FS_WriteFile)();
    int (*FS_FileExists)();
    int (*FS_FOpenFileByMode)();
    int (*FS_FCloseFile)();
    int (*FS_Read)();
    int (*FS_Write)();
    int (*CM_SaveLump)();
    int (*CM_GetPlaneNum)();
    int (*CIN_UploadCinematic)();
    int (*CIN_PlayCinematic)();
    int (*CIN_RunCinematic)();
    int (*CG_GetGameModel)( short handle );
    int (*CG_DObjCalcPose)();
    int (*SCR_AdjustFrom640)();
    int (*GetFontInfo)();
} refimport_t;

extern refimport_t ri;

typedef struct {
    void  (*Shutdown)( int destroyWindow );
    void  (*BeginRegistration)( glconfig_t *glconfigOut );
    int   (*GetXModelByHandle)();
    int   (*RegisterModel)( const char *name, int arg2 );
    int   (*RegisterShader)( const char *name, int arg2 );
    int   (*RegisterShaderNoMip)( const char *name, int arg2 );
    int   (*LoadWorldMap)();
    int   (*FinishLoadingModels)();
    int   (*SetIgnorePrecacheErrors)();
    int   (*GetIgnorePrecacheErrors)();
    int   (*GetShaderFromModel)();
    int   (*GetImageMemory)();
    int   (*GetShaderName)();
    int   (*GetFarPlaneDist)();
    int   (*EndRegistration)();
    void  (*ClearScene)( void );
    void  (*AddRefEntityToScene)( const void *ent, int arg2 );
    void  (*AddPolyToScene)( int hShader, int numVerts,
                                         const void *verts );
    void  (*AddPolysToScene)( int hShader, int numVerts,
                                          const void *verts, int numPolys );
    void  (*AddLightToScene)( const float *org, float intensity,
                                          float r, float g, float b );
    int   (*SetFarPlaneDist)();
    void  (*AddCoronaToScene)( const float *org, float r, float g,
                                           float b, float scale, int id,
                                           int visible );
    int   (*SetFog)();
    int   (*SaveFogState)();
    int   (*RestoreFogState)();
    void  (*RenderScene)( const void *fd );
    int   (*ClearFlares)();
    void  (*SetColor)( const float *rgba );
    void  (*StretchPic)( float x, float y, float w, float h,
                                     float s1, float t1, float s2, float t2,
                                     int hShader );
    int   (*StretchPicGradient)();
    int   (*StretchPicRotate)();
    int   (*DrawQuadPic)();
    int   (*StretchRaw)();
    int   (*UploadCinematic)();
    void  (*BeginFrame)( int stereoFrame );
    void  (*EndFrame)( int *frontEndMsec, int *backEndMsec );
    int   (*SaveScreen)();
    int   (*BlendSavedScreen)();
    int   (*LerpTag)();
    void  (*ModelBounds)( int model, float *mins, float *maxs );
    int   (*TrackStatistics)();
    int   (*PickShader)();
    int   (*RegisterFont)();
    int   (*GetEntityToken)();
    int   (*ResetImageAllocations)();
    int   (*FreeImageAllocations)();
    int   (*CubemapShot)();
    int   (*CubemapWaterShot)();
    int   (*LocateDebugStrings)();
    int   (*LocateDebugLines)();
    int   (*AddPlume)();
    int   (*Text_Width)();
    int   (*Text_Height)();
    int   (*Text_Paint)();
    int   (*Text_ConsoleWidth)();
    int   (*Text_ConsolePaint)();
    int   (*Text_PaintWithCursor)();
} refexport_t;

#endif /* TR_PUBLIC_H */
