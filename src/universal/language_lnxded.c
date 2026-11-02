#include "../qcommon/qcommon.h"

/* the only language: index 0 */
const char *SEH_GetLanguageName( int language ) {
	(void)language;
	return "english";
}

qboolean SEH_GetLanguageIndexForName( const char *name, int *language ) {
	if ( !Q_stricmp( name, "english" ) ) {
		*language = 0;
		return qtrue;
	}
	return qfalse;
}

int SEH_GetCurrentLanguage( void ) {
	return 0;
}
