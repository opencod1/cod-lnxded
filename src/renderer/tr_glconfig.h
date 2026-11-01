/*
 * tr_glconfig.h -- glconfig_t, shared by the renderer (tr_public.h, and
 * tr_local.h's glConfig) and the client (cl_refapi.h).
 */
#ifndef TR_GLCONFIG_H
#define TR_GLCONFIG_H

typedef struct {
    char   *renderer_string;
    char   *vendor_string;
    char   *version_string;
    char   *extensions_string;
    char   *wextensions_string;
    int     maxTextureSize;
    int     maxActiveTextures;
    int     maxLights;
    int     colorBits;
    int     depthBits;
    int     stencilBits;
    int     deviceSupportsGamma;
    int     maxAnisotropy;
    int     maxTextureFilterAnisotropy;
    int     textureEnvAddAvailable;
    int     textureCubeMap;
    int     textureEnvCombine;
    int     textureEnvDot3;
    int     ARBVertexBufferObject;
    int     ARBVertexProgram;
    int     rescaleNormal;
    int     NVFogAvailable;
    int     NVFogMode;
    int     NVVertexArrayRange;
    int     NVFenceAvailable;        /* set by GLW_InitExtensions for GL_NV_fence */
    int     NVRegisterCombiners;
    int     NVTextureShader;
    int     maxPNTrianglesTessellationLevel;
    int     pnTrianglesNormalMode;
    int     pnTrianglesPointMode;
    int     ATIVertexArrayObject;
    int     ATIElementArray;
    int     ATIFragmentShader;
    int     vidWidth;
    int     vidHeight;
    float   windowAspect;
    int     displayFrequency;
    int     isFullscreen;
    int     stereoEnabled;
    int     smpActive;
} glconfig_t;

#endif /* TR_GLCONFIG_H */
