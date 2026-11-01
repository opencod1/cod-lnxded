/*
 * The old split names (cls_state, cls_realtime, ...) are kept as member macros.
 * Exe only: the DLLs never include it.
 */
#ifndef CL_STATIC_H
#define CL_STATIC_H

#include "../renderer/tr_glconfig.h"

/* Debug strings/lines drawn for the client and the local server: one record,
   CL_ShutdownDebugData clears all 36 bytes with a single memset. */
typedef struct {
	int             stringCapacity;
	int             stringCount;
	void           *strings;
	void           *stringFromServer;
	int             lineCapacity;
	int             lineCount;
	void           *lines;
	void           *lineFromServer;
	void           *lineDurations;
} clientDebug_t;

typedef struct {
	int             state;
	int             keyCatchers;
	int             cddialog;
	char            servername[256];
	int             rendererStarted;
	int             soundStarted;
	int             uiStarted;
	int             framecount;
	int             frametime;
	int             realtime;
	int             realFrametime;
	int             logoStartTime;
	int             logoTotalDuration;
	int             logoFadeInDuration;
	int             logoFadeOutDuration;
	int             logoShaderTop;
	int             logoShaderBottom;
	int             numlocalservers;
	unsigned char   localServers[23552];
	int             numglobalservers;
	unsigned char   globalServers[0x5C000];
	int             numGlobalServerAddresses;
	unsigned char   globalServerAddresses[0x3000];
	int             numfavoriteservers;
	unsigned char   favoriteServers[23552];
	int             pingUpdateSource;
	netadr_t        updateServer;
	char            updateChallenge[MAX_TOKEN_CHARS];
	char            updateInfoString[MAX_INFO_STRING];
	unsigned char   authorizeServer[20];
	char            autoupdateServerNames[5][64];
	unsigned char   autoupdateServer[20];
	glconfig_t      glconfig;
	int             whiteShader;
	int             consoleShader;
	clientDebug_t   debug;
} clientStatic_t;

extern clientStatic_t cls;

#define cls_state                        cls.state
#define cls_keyCatchers                  cls.keyCatchers
#define cls_cddialog                     cls.cddialog
#define cls_servername                   cls.servername
#define cls_rendererStarted              cls.rendererStarted
#define cls_soundStarted                 cls.soundStarted
#define cls_loadingPlaque                cls.uiStarted
#define cls_framecount                   cls.framecount
#define cls_frametime                    cls.frametime
#define cls_realtime                     cls.realtime
#define cls_realFrametime                cls.realFrametime
#define cls_logoStartTime                cls.logoStartTime
#define cls_logoTotalDuration            cls.logoTotalDuration
#define cls_logoFadeInDuration           cls.logoFadeInDuration
#define cls_logoFadeOutDuration          cls.logoFadeOutDuration
#define cls_logoShaderTop                cls.logoShaderTop
#define cls_logoShaderBottom             cls.logoShaderBottom
#define cls_numlocalservers              cls.numlocalservers
#define cls_localServersStorage          cls.localServers
#define cls_numglobalservers             cls.numglobalservers
#define cls_globalServersStorage         cls.globalServers
#define cls_numGlobalServerAddresses     cls.numGlobalServerAddresses
#define cls_globalServerAddressesStorage cls.globalServerAddresses
#define cls_numfavoriteservers           cls.numfavoriteservers
#define cls_favoriteServersStorage       cls.favoriteServers
#define cls_pingUpdateSource             cls.pingUpdateSource
#define cls_updateServer                 cls.updateServer
#define cls_updateChallenge              cls.updateChallenge
#define cls_updateInfoString             cls.updateInfoString
#define cls_authorizeServer              cls.authorizeServer
#define cls_autoupdateServerNames_0_     cls.autoupdateServerNames[0]
#define cls_autoupdateServerNames_1_     cls.autoupdateServerNames[1]
#define cls_autoupdateServerNames_2_     cls.autoupdateServerNames[2]
#define cls_autoupdateServerNames_3_     cls.autoupdateServerNames[3]
#define cls_autoupdateServerNames_4_     cls.autoupdateServerNames[4]
#define cls_autoupdateServer             cls.autoupdateServer
#define cls_glconfig                     cls.glconfig
#define whiteShader                      cls.whiteShader
#define cls_consoleShader                cls.consoleShader
#define cls_debugStringCapacity          cls.debug.stringCapacity
#define cls_debugStringCount             cls.debug.stringCount
#define cls_debugStrings                 cls.debug.strings
#define cls_debugStringFromServer        cls.debug.stringFromServer
#define cls_debugLineCapacity            cls.debug.lineCapacity
#define cls_debugLineCount               cls.debug.lineCount
#define cls_debugLines                   cls.debug.lines
#define cls_debugLineFromServer          cls.debug.lineFromServer
#define cls_debugLineDurations           cls.debug.lineDurations

typedef struct {
	int             clientNum;
	int             lastPacketSentTime;
	int             lastPacketTime;
	unsigned char   serverAddress[20];
	int             connectTime;
	int             connectPacketCount;
	char            serverMessage[256];
	char            challenge[4];
	int             checksumFeed;
	int             onlyVisibleClients;
	int             reliableSequence;
	int             reliableAcknowledge;
	char            reliableCommands[65536];
	int             serverMessageSequence;
	int             serverCommandSequence;
	int             lastExecutedServerCommand;
	char            serverCommands[65536];
	int             download;
	unsigned char   downloadTempName[256];
	unsigned char   downloadName[256];
	int             downloadNumber;
	char            downloadBlock[4];
	int             downloadCount;
	int             downloadSize;
	unsigned char   downloadList[1024];
	int             downloadRestart;
	char            demoName[64];
	int             demorecording;
	int             demoplaying;
	int             demowaiting;
	int             firstDemoFrameSkipped;
	int             demofile;
	int             timeDemoFrames;
	int             timeDemoStart;
	int             timeDemoBaseTime;
	netchan_t       netchan;
	netProfileInfo_t *pProf;
} clientConnection_t;

extern clientConnection_t clc;

#define clc_clientNum                    clc.clientNum
#define clc_lastPacketSentTime           clc.lastPacketSentTime
#define clc_lastPacketTime               clc.lastPacketTime
#define clc_serverAddress                clc.serverAddress
#define clc_connectTime                  clc.connectTime
#define clc_connectPacketCount           clc.connectPacketCount
#define clc_serverMessage                clc.serverMessage
#define clc_challenge                    clc.challenge
#define clc_checksumFeed                 clc.checksumFeed
#define clc_onlyVisibleClients           clc.onlyVisibleClients
#define clc_reliableSequence             clc.reliableSequence
#define clc_reliableAcknowledge          clc.reliableAcknowledge
#define clc_reliableCommands             clc.reliableCommands
#define clc_serverMessageSequence        clc.serverMessageSequence
#define clc_serverCommandSequence        clc.serverCommandSequence
#define clc_lastExecutedServerCommand    clc.lastExecutedServerCommand
#define clc_serverCommands               clc.serverCommands
#define clc_download                     clc.download
#define cls_downloadTempName             clc.downloadTempName
#define cls_downloadName                 clc.downloadName
#define cls_downloadBlock                clc.downloadBlock
#define cls_downloadCount                clc.downloadCount
#define clc_downloadSize                 clc.downloadSize
#define clc_downloadList                 clc.downloadList
#define cls_downloadRestart              clc.downloadRestart
#define clc_demoName                     clc.demoName
#define clc_demorecording                clc.demorecording
#define clc_demoplaying                  clc.demoplaying
#define clc_demowaiting                  clc.demowaiting
#define clc_firstDemoFrameSkipped        clc.firstDemoFrameSkipped
#define clc_demofile                     clc.demofile
#define clc_timeDemoFrames               clc.timeDemoFrames
#define clc_timeDemoStart                clc.timeDemoStart
#define clc_timeDemoBaseTime             clc.timeDemoBaseTime

#endif /* CL_STATIC_H */
