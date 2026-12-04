#ifndef BG_BACKSTAB_H
#define BG_BACKSTAB_H

static inline int BG_BackstabTargetBehind(float dx, float dy, float dz,
	float forwardX, float forwardY, float maxDistance)
{
	return dz <= 32.0f && dz >= -48.0f &&
		dx * dx + dy * dy + dz * dz < maxDistance * maxDistance &&
		dx * forwardX + dy * forwardY < 0.0f;
}

#endif
