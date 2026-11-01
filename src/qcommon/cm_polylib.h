#ifndef __CM_POLYLIB_H__
#define __CM_POLYLIB_H__

#include "../universal/q_shared.h"

typedef struct winding_t
{
	int numpoints;
	vec3_t p[4];
} winding_t;

#endif  /* __CM_POLYLIB_H__ */
