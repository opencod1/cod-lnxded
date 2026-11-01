#ifndef CL_REFAPI_H
#define CL_REFAPI_H

#define REF_API_VERSION     14

#include "../renderer/tr_public.h"

extern refexport_t  re;

#define re_ShutdownPtr               ( *(int (**)())&re.Shutdown )
#define re_BeginRegistration         ( *(int (**)())&re.BeginRegistration )
#define re_GetXModelByHandle         re.GetXModelByHandle
#define re_RegisterModel             ( *(int (**)())&re.RegisterModel )
#define re_RegisterShader            ( *(int (**)())&re.RegisterShader )
#define re_RegisterShaderNoMip       ( *(int (**)())&re.RegisterShaderNoMip )
#define re_LoadWorldMap              re.LoadWorldMap
#define re_FinishLoadingModels       ( *(void **)&re.FinishLoadingModels )
#define re_SetIgnorePrecacheErrors   re.SetIgnorePrecacheErrors
#define re_GetShaderFromModel        re.GetShaderFromModel
#define re_GetShaderName             re.GetShaderName
#define re_GetFarPlaneDist           ( *(void **)&re.GetFarPlaneDist )
#define re_EndRegistration           re.EndRegistration
#define re_ClearScene                ( *(void **)&re.ClearScene )
#define re_AddRefEntityToScene       ( *(int (**)())&re.AddRefEntityToScene )
#define re_AddPolyToScene            ( *(int (**)())&re.AddPolyToScene )
#define re_AddPolysToScene           ( *(int (**)())&re.AddPolysToScene )
#define re_AddLightToScene           ( *(int (**)())&re.AddLightToScene )
#define re_AddCoronaToScene          ( *(int (**)())&re.AddCoronaToScene )
#define re_SetFog                    re.SetFog
#define re_SaveFogState              re.SaveFogState
#define re_RestoreFogState           re.RestoreFogState
#define re_RenderScene               ( *(int (**)())&re.RenderScene )
#define re_ClearFlares               re.ClearFlares
#define re_SetColor                  ( *(int (**)())&re.SetColor )
#define re_DrawStretchPic            ( *(int (**)())&re.StretchPic )
#define re_StretchPicGradient        re.StretchPicGradient
#define re_StretchPicRotate          re.StretchPicRotate
#define re_DrawQuadPic               re.DrawQuadPic
#define re_DrawStretchRawPtr         re.StretchRaw
#define re_UploadCinematicPtr        re.UploadCinematic
#define re_BeginFrame                ( *(int (**)())&re.BeginFrame )
#define re_EndFrame                  ( *(int (**)())&re.EndFrame )
#define re_SaveScreen                ( *(void **)&re.SaveScreen )
#define re_BlendSavedScreen          re.BlendSavedScreen
#define re_LerpTag                   re.LerpTag
#define re_ModelBounds               ( *(int (**)())&re.ModelBounds )
#define re_TrackStatistics           re.TrackStatistics
#define re_PickShader                re.PickShader
#define re_RegisterFont              re.RegisterFont
#define re_GetEntityToken            re.GetEntityToken
#define re_ResetImageAllocations     re.ResetImageAllocations
#define re_CubemapShot               re.CubemapShot
#define re_CubemapWaterShot          re.CubemapWaterShot
#define re_LocateDebugStrings        re.LocateDebugStrings
#define re_LocateDebugLines          re.LocateDebugLines
#define re_AddPlume                  ( *(void **)&re.AddPlume )
#define re_Text_Width                re.Text_Width
#define re_Text_Height               re.Text_Height
#define re_Text_Paint                re.Text_Paint
#define re_Text_ConsoleWidth         re.Text_ConsoleWidth
#define re_Text_ConsolePaint         re.Text_ConsolePaint
#define re_Text_PaintWithCursor      re.Text_PaintWithCursor

#endif
