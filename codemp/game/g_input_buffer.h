#ifndef G_INPUT_BUFFER_H
#define G_INPUT_BUFFER_H

typedef struct
{
	int command;
	int until;
	int duelInProgress;
} g_input_buffer_t;

static inline void G_InputBufferClear(g_input_buffer_t *buffer)
{
	buffer->command = 0;
	buffer->until = 0;
}

static inline int G_InputBufferNext(g_input_buffer_t *buffer, int incoming, int now, int enabled)
{
	if (!enabled || incoming || (buffer->command && now > buffer->until))
		G_InputBufferClear(buffer);
	return incoming ? incoming : buffer->command;
}

static inline void G_InputBufferQueue(g_input_buffer_t *buffer, int command,
	int now, int duration, int duelInProgress)
{
	if (duration <= 0)
		return;
	if (duration > 250)
		duration = 250;
	buffer->command = command;
	buffer->until = now + duration;
	buffer->duelInProgress = duelInProgress;
}

static inline int G_ForceThrowStarted(int oldCooldown, int newCooldown, int now)
{
	return oldCooldown <= now && newCooldown > now;
}

#endif
