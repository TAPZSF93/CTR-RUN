#include "rogue_daily.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#endif

struct DailyJob
{
	enum DailyAction action;
	char day[11];
	char body[192];
	struct DailyReply reply;
};

static struct DailyJob current, next;
static SDL_Thread *worker;
static bool queued, ready;

#ifdef _WIN32
static enum DailyStatus ReadOrigin(wchar_t *host, size_t capacity, INTERNET_PORT *port, bool *secure)
{
	char url[512] = {0};
	const char *setting = SDL_getenv("CTR_RUN_DAILY_URL");
	if (setting && *setting)
	{
		if (strlen(setting) >= sizeof(url)) return DAILY_UNCONFIGURED;
		memcpy(url, setting, strlen(setting) + 1);
	}
	else
	{
		FILE *f = fopen("ctr-run-server.txt", "rb");
		if (!f) return DAILY_UNCONFIGURED;
		size_t n = fread(url, 1, sizeof(url) - 1, f);
		bool complete = !ferror(f) && feof(f);
		fclose(f);
		if (!complete || memchr(url, 0, n)) return DAILY_UNCONFIGURED;
		url[strcspn(url, "\r\n")] = 0;
	}
	wchar_t wide[512];
	const char *start = strncmp(url, "\xef\xbb\xbf", 3) == 0 ? url + 3 : url;
	if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, start, -1, wide, 512)) return DAILY_UNCONFIGURED;
	URL_COMPONENTS u = {.dwStructSize = sizeof(u), .dwHostNameLength = (DWORD)-1,
	                    .dwUserNameLength = (DWORD)-1, .dwPasswordLength = (DWORD)-1,
	                    .dwUrlPathLength = (DWORD)-1, .dwExtraInfoLength = (DWORD)-1};
	if (!WinHttpCrackUrl(wide, 0, 0, &u) || !u.dwHostNameLength || u.dwHostNameLength >= capacity ||
	    u.dwUserNameLength || u.dwPasswordLength || u.dwExtraInfoLength ||
	    (u.dwUrlPathLength && !(u.dwUrlPathLength == 1 && *u.lpszUrlPath == L'/'))) return DAILY_UNCONFIGURED;
	wmemcpy(host, u.lpszHostName, u.dwHostNameLength);
	host[u.dwHostNameLength] = 0;
	*port = u.nPort;
	*secure = u.nScheme == INTERNET_SCHEME_HTTPS;
	if (!*secure && (u.nScheme != INTERNET_SCHEME_HTTP ||
	    (wcscmp(host, L"127.0.0.1") && _wcsicmp(host, L"localhost")))) return DAILY_UNCONFIGURED;
	return DAILY_OK;
}

static enum DailyStatus Exchange(struct DailyJob *job, char *buffer, DWORD capacity)
{
	wchar_t host[256];
	INTERNET_PORT port;
	bool secure;
	enum DailyStatus status = ReadOrigin(host, 256, &port, &secure);
	if (status != DAILY_OK) return status;
	status = DAILY_UNAVAILABLE;
	DWORD code = 0;
	uint64_t deadline = SDL_GetTicks() + 12000;
	HINTERNET session = WinHttpOpen(L"CTR-Run-Daily/1", secure ? WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY : WINHTTP_ACCESS_TYPE_NO_PROXY,
	                                WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	HINTERNET connection = NULL, request = NULL;
	if (!session || !WinHttpSetTimeouts(session, 3000, 4000, 4000, 5000)) goto done;
	connection = WinHttpConnect(session, host, port, 0);
	if (!connection) goto done;
	const wchar_t *paths[] = {L"/v1/daily", L"/v1/start", L"/v1/score"};
	request = WinHttpOpenRequest(connection, job->action == DAILY_BOARD ? L"GET" : L"POST", paths[job->action],
	                             NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
	DWORD disable = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
	DWORD size = (DWORD)strlen(job->body);
	if (!request || !WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &disable, sizeof(disable)) ||
	    !WinHttpSendRequest(request, L"Content-Type: text/plain\r\n", (DWORD)-1, size ? job->body : NULL, size, size, 0) ||
	    !WinHttpReceiveResponse(request, NULL)) goto done;
	DWORD bytes = sizeof(code);
	if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
	                         WINHTTP_HEADER_NAME_BY_INDEX, &code, &bytes, WINHTTP_NO_HEADER_INDEX)) goto done;
	if (code != 200)
	{
		if (code == 409) status = DAILY_EXPIRED;
		if (code == 400 || code == 403) status = DAILY_REJECTED;
		goto done;
	}
	DWORD used = 0;
	while (used < capacity - 1 && SDL_GetTicks() < deadline)
	{
		DWORD n = 0;
		if (!WinHttpReadData(request, buffer + used, capacity - 1 - used, &n)) goto done;
		if (!n)
		{
			buffer[used] = 0;
			if (!memchr(buffer, 0, used)) status = DAILY_OK;
			break;
		}
		used += n;
	}
done:
	if (status == DAILY_UNAVAILABLE && code)
		fprintf(stderr, "[CTR Run] Daily request failed (HTTP %lu).\n", (unsigned long)code);
	else if (status == DAILY_UNAVAILABLE)
		fprintf(stderr, "[CTR Run] Daily request failed (Windows error %lu).\n", (unsigned long)GetLastError());
	if (request) WinHttpCloseHandle(request);
	if (connection) WinHttpCloseHandle(connection);
	if (session) WinHttpCloseHandle(session);
	return status;
}

static char *Take(char **cursor, char separator)
{
	char *s = *cursor;
	if (!s) return NULL;
	char *end = strchr(s, separator);
	if (!end || end == s) return NULL;
	*end = 0;
	*cursor = end + 1;
	return s;
}

static bool ReadNumber(char **cursor, char delimiter, uint32_t max, uint32_t *out)
{
	const char *s = Take(cursor, delimiter);
	if (!s) return false;
	uint64_t n = 0;
	while (*s)
	{
		if (*s < '0' || *s > '9') return false;
		n = n * 10 + (*s++ - '0');
		if (n > max) return false;
	}
	*out = (uint32_t)n;
	return true;
}

static bool Decode(struct DailyJob *job, char *cursor, uint64_t started)
{
	struct DailyReply *out = &job->reply;
	const char *day = Take(&cursor, ' ');
	if (!day || strlen(day) != 10 || day[4] != '-' || day[7] != '-' ||
	    strspn(day, "0123456789") != 4 || strspn(day + 5, "0123456789") != 2 ||
	    strspn(day + 8, "0123456789") != 2 || (job->action != DAILY_BOARD && strcmp(day, job->day))) return false;
	memcpy(out->day, day, sizeof(out->day));
	uint32_t ttl;
	if (!ReadNumber(&cursor, ' ', UINT32_MAX, &out->seed) || !ReadNumber(&cursor, '\n', 86400, &ttl) || !ttl) return false;
	out->expiresAtTicks = started + (uint64_t)ttl * 1000;
	if (job->action == DAILY_START)
	{
		const char *token = Take(&cursor, '\n');
		if (!token || *cursor || strlen(token) != 96 || strspn(token, "0123456789abcdef") != 96) return false;
		memcpy(out->ticket, token, sizeof(out->ticket));
		return true;
	}
	while (strcmp(cursor, "END\n") != 0)
	{
		if (out->scores.count == ROGUE_SCORE_COUNT) return false;
		struct RogueScore *row = &out->scores.entries[out->scores.count++];
		const char *name = Take(&cursor, ' ');
		uint32_t racer, ms;
		if (!name || strlen(name) != 3 || strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZ") != 3 ||
		    !ReadNumber(&cursor, ' ', 14, &racer) || !ReadNumber(&cursor, ' ', UINT32_MAX, &row->wins) ||
		    !row->wins || !ReadNumber(&cursor, '\n', 86400000, &ms) || !ms) return false;
		memcpy(row->initials, name, sizeof(row->initials));
		row->character = (int)racer;
		row->winningTimeMs = ms;
	}
	return true;
}
#endif

static int SDLCALL Fetch(void *arg)
{
	struct DailyJob *job = arg;
#ifdef _WIN32
	char buffer[1024];
	uint64_t started = SDL_GetTicks();
	job->reply.status = Exchange(job, buffer, sizeof(buffer));
	if (job->reply.status == DAILY_OK && !Decode(job, buffer, started)) job->reply.status = DAILY_UNAVAILABLE;
#else
	job->reply.status = DAILY_UNCONFIGURED;
#endif
	return 0;
}

static void StartNext(void)
{
	current = next;
	queued = false;
	worker = SDL_CreateThread(Fetch, "CTR Daily", &current);
	ready = worker == NULL;
	if (ready) current.reply.status = DAILY_UNAVAILABLE;
}

void Daily_Request(enum DailyAction action, const char *day, const char *ticket, const struct RogueScore *score)
{
	next = (struct DailyJob){.action = action};
	if (day) snprintf(next.day, sizeof(next.day), "%s", day);
	if (action == DAILY_START) snprintf(next.body, sizeof(next.body), "%s", day);
	if (action == DAILY_SUBMIT)
		snprintf(next.body, sizeof(next.body), "%s %s %s %d %lu %llu", day, ticket, score->initials, score->character,
		         (unsigned long)score->wins, (unsigned long long)score->winningTimeMs);
	queued = true;
	if (!worker) StartNext();
}

bool Daily_Poll(struct DailyReply *reply)
{
	if (worker)
	{
		if (SDL_GetThreadState(worker) != SDL_THREAD_COMPLETE) return false;
		SDL_WaitThread(worker, NULL);
		worker = NULL;
		ready = true;
		if (queued) StartNext();
	}
	if (!ready) return false;
	ready = false;
	*reply = current.reply;
	return true;
}

void Daily_Shutdown(void)
{
	if (worker) SDL_WaitThread(worker, NULL);
	worker = NULL;
	queued = ready = false;
}
