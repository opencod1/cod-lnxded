#ifndef __WIN_VARS_H__
#define __WIN_VARS_H__

typedef struct {
	void           *reflib_library;
	int             reflib_active;
	void           *hWnd;
	void           *hInstance;
	int             activeApp;
	int             isMinimized;
	struct {                            /* OSVERSIONINFOA */
		unsigned long   dwOSVersionInfoSize;
		unsigned long   dwMajorVersion;
		unsigned long   dwMinorVersion;
		unsigned long   dwBuildNumber;
		unsigned long   dwPlatformId;
		char            szCSDVersion[128];
	}               osversion;
	unsigned int    sysMsgTime;
} WinVars_t;

extern WinVars_t g_wv;

#define g_wv_hWnd           g_wv.hWnd
#define g_wv_hInstance      g_wv.hInstance
#define g_wv_activeApp      g_wv.activeApp
#define g_wv_isMinimized    g_wv.isMinimized
#define g_wv_sysMsgTime     g_wv.sysMsgTime

extern int in_appactive;
extern int networkingEnabled;
extern void *g_splashWnd;

typedef struct {
	int             oldButtonState;
	int             mouseActive;
	int             mouseInitialized;
} WinMouseVars_t;
extern WinMouseVars_t s_wmv;
#define s_wmv_oldButtonState    s_wmv.oldButtonState
#define s_wmv_mouseActive       s_wmv.mouseActive
#define s_wmv_mouseInitialized  s_wmv.mouseInitialized

#endif /* __WIN_VARS_H__ */
