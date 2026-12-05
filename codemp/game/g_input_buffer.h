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

/* Usercmds whose serverTime does not advance past commandTime (pmove_fixed or
 * race rounding, or the +200 ms clamp) are discarded before any input runs.
 * Keep the presses, releases and generic command they carried so the next
 * processed usercmd sees inputs that really happened. Nothing is replayed
 * after the player released it, and nothing is retried after a rejection. */
#define G_INPUT_CARRY_GENERIC_MS 250

typedef struct
{
	int genericCmd;
	int genericTime;
	int pressed;
	int released;
	int lastButtons;
	int dropped;
} g_input_carry_t;

static inline void G_InputCarryDrop(g_input_carry_t *carry, int buttons, int genericCmd,
	int now, int mask)
{
	carry->pressed |= buttons & ~carry->lastButtons & mask;
	carry->released |= carry->lastButtons & ~buttons & mask;
	carry->lastButtons = buttons;
	if (genericCmd)
	{
		carry->genericCmd = genericCmd;
		carry->genericTime = now;
	}
	carry->dropped++;
}

/* Returns the mask of buttons that were released in a discarded usercmd. */
static inline int G_InputCarryApply(g_input_carry_t *carry, int *buttons, int *genericCmd,
	int now, int mask)
{
	const int incoming = *buttons;
	int released = carry->released & mask;

	*buttons |= carry->pressed & mask;
	/* A release that the current command already shows needs no special handling. */
	released &= incoming;
	if (carry->genericCmd)
	{
		if (now - carry->genericTime > G_INPUT_CARRY_GENERIC_MS || *genericCmd == carry->genericCmd)
			carry->genericCmd = 0;
		else if (!*genericCmd)
		{
			*genericCmd = carry->genericCmd;
			carry->genericCmd = 0;
		}
	}
	carry->pressed = carry->released = 0;
	carry->lastButtons = incoming;
	carry->dropped = 0;
	return released;
}

/* Per-client line budget for the input trace, so a held button cannot flood
 * the reliable command channel. */
static inline int G_InputDebugAllow(int *windowStart, int *lines, int *suppressed,
	int now, int cap)
{
	if (now - *windowStart >= 1000 || now < *windowStart)
	{
		*windowStart = now;
		*lines = 0;
	}
	if (*lines >= cap)
	{
		(*suppressed)++;
		return 0;
	}
	(*lines)++;
	return 1;
}

#endif
