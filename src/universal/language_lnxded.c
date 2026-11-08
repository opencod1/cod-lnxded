#include "../qcommon/qcommon.h"

/* the only language: index 0 */
const char *SEH_GetLanguageName( int language ) {
	(void)language;
	return "english";
}

int SEH_GetCurrentLanguage( void ) {
	return 0;
}
