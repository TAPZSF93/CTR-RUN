#ifndef ROGUE_DAILY_H
#define ROGUE_DAILY_H

#include "rogue_run.h"

enum DailyAction { DAILY_BOARD, DAILY_START, DAILY_SUBMIT };
enum DailyStatus { DAILY_OK, DAILY_UNCONFIGURED, DAILY_UNAVAILABLE, DAILY_EXPIRED, DAILY_REJECTED };

struct DailyReply
{
	enum DailyStatus status;
	char day[11];
	char ticket[97];
	uint32_t seed;
	uint64_t expiresAtTicks;
	struct RogueScores scores;
};

// Invoke from the main thread. A new request supersedes any unread result.
void Daily_Request(enum DailyAction action, const char *day, const char *ticket, const struct RogueScore *score);
bool Daily_Poll(struct DailyReply *reply);
void Daily_Shutdown(void);

#endif
