/* what setBfree takes from POSIX's strings.h, for MSVC */
#pragma once
#include <string.h>
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
