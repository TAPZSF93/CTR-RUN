#include "rogue_daily.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "daily client line %d: %s\n", __LINE__, #expr); exit(1); } } while (0)

static struct DailyReply receive(enum DailyStatus expected)
{
	struct DailyReply reply;
	uint64_t deadline = SDL_GetTicks() + 15000;
	while (!Daily_Poll(&reply))
	{
		CHECK(SDL_GetTicks() < deadline);
		SDL_Delay(5);
	}
	if (reply.status != expected) fprintf(stderr, "daily status %d, expected %d\n", reply.status, expected);
	CHECK(reply.status == expected);
	return reply;
}

int main(int argc, char **argv)
{
	CHECK(argc == 2);
	Daily_Request(DAILY_BOARD, NULL, NULL, NULL);
	if (!strcmp(argv[1], "invalid") || !strcmp(argv[1], "unavailable"))
	{
		receive(!strcmp(argv[1], "invalid") ? DAILY_UNCONFIGURED : DAILY_UNAVAILABLE);
	}
	else
	{
		struct DailyReply board = receive(DAILY_OK);
		CHECK(board.expiresAtTicks > SDL_GetTicks());
		if (!strcmp(argv[1], "post"))
		{
			CHECK(board.scores.count == 0);
			Daily_Request(DAILY_START, "1999-12-31", NULL, NULL);
			receive(DAILY_EXPIRED);
			Daily_Request(DAILY_BOARD, NULL, NULL, NULL);
			Daily_Request(DAILY_START, board.day, NULL, NULL);
			struct DailyReply attempt = receive(DAILY_OK);
			CHECK(board.seed == attempt.seed && !strcmp(board.day, attempt.day) && strlen(attempt.ticket) == 96);
			struct RogueScore entry = {.initials = "CPU", .character = 14, .wins = 3, .winningTimeMs = 127001};
			for (int retry = 0; retry < 2; retry++)
			{
				Daily_Request(DAILY_SUBMIT, board.day, attempt.ticket, &entry);
				CHECK(receive(DAILY_OK).scores.count == 1);
			}
		}
		else
		{
			CHECK(board.scores.count == 1 && !strcmp(board.scores.entries[0].initials, "CPU"));
			CHECK(board.scores.entries[0].winningTimeMs == 127001 && board.scores.entries[0].character == 14);
		}
		printf("Daily client %s: %s seed %lu\n", argv[1], board.day, (unsigned long)board.seed);
	}
	Daily_Shutdown();
	return 0;
}
