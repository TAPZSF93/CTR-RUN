#include <common.h>
#include <rogue_game.h>
#include <rogue_daily.h>
#include <platform/native_gpu.h>
#include <platform/native_input.h>

#include <SDL3/SDL.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif

static struct RogueRun rogueRun;
static bool rogueLaunchPending;
static bool rogueLaunchUnranked;
static bool rogueLaunchEventTest;
static unsigned rogueRewardChoice;
static enum RogueEngine rogueSelectedEngine;
static struct RogueSkins rogueSkins;
static uint16_t rogueWumpaPending[FAKE_CRASH + 1];
static enum RogueSkin rogueSelectedSkin;
static unsigned rogueRaceSkinUnlocks;
static int rogueSkinRacer = -1, roguePreviewModel = -1;
static bool rogueSkinsDirty, rogueSkinFileFailed;
static unsigned rogueChangedOutfits;
static char *const rogueSkinNames[ROGUE_SKIN_COUNT] = {
    "ORIGINAL", "RED", "BLACK", "GOLD", "NITRO GREEN", "PLATINUM", "RAINBOW", "TIMELESS", "WIREFRAME", "TEXTURELESS",
    "NEBULA", "INVISIBLE", "GHOST", "BOOST PAD", "WUMPA FRUIT"
};
static uint32_t rogueStartSeed;
static int rogueLaunchCharacter;
static bool rogueSaveFailed;
static bool roguePersistentRun;
static bool rogueDailyRun;
static struct DailyReply rogueDailyBoard, rogueDailyAttempt;
static enum { DAILY_FETCHING, DAILY_VIEWING, DAILY_JOINING } rogueDailyPage;
static bool rogueDailyPosting;
static enum DailyStatus rogueDailyPostStatus;
static unsigned rogueHitVictims;
static int rogueCrateFruitPending;
static uint32_t rogueWumpaPickupRng;
static uint32_t rogueExtraDriftAttempts;
static bool rogueBoxRoll;
static u32 rogueHitTime;
static uint32_t rogueRaceItemHits;
static uint32_t rogueRaceRescues;
static unsigned rogueRivalDrivers;
static bool rogueCleanLap, rogueWonCurrentRace, rogueOnBoostPad, rogueStartBoostScored;
enum
{
	ROGUE_POINT_HISTORY = 256, ROGUE_POINT_POPUPS = 12, ROGUE_POINT_POPUP_MS = 1000,
	ROGUE_POINT_COMBO_MS = 3000, ROGUE_POINT_COMBO_POPUP_MS = 2200,
};
static struct RoguePointPopup
{
	uint64_t points;
	uint32_t startMs;
} roguePointPopups[ROGUE_POINT_HISTORY];
static unsigned rogueNextPointPopup;
static unsigned rogueComboCount;
static uint64_t rogueComboTotal;
enum RogueRacePointSource
{
	RACE_POINTS_WIN, RACE_POINTS_CLEAN, RACE_POINTS_HITS, RACE_POINTS_LOOSE, RACE_POINTS_CRATES,
	RACE_POINTS_SQUASH, RACE_POINTS_PADS, RACE_POINTS_START, RACE_POINTS_SLIDE, RACE_POINTS_AIR, RACE_POINTS_COUNT
};
enum RogueRaceWumpaSource
{
	RACE_WUMPA_START, RACE_WUMPA_LOOSE, RACE_WUMPA_CRATES, RACE_WUMPA_BOXES, RACE_WUMPA_HITS,
	RACE_WUMPA_WIN, RACE_WUMPA_BOUNTY, RACE_WUMPA_EVENT, RACE_WUMPA_COUNT
};
static struct
{
	uint64_t points[RACE_POINTS_COUNT];
	uint64_t wumpa[RACE_WUMPA_COUNT];
	uint64_t pointsTotal;
	uint32_t wumpaTotal, longestCombo, revealStart;
	bool pending, revealing, revealed;
} rogueRaceEarnings;
static struct
{
	float x, y;
	uint32_t lastMs;
	bool valid;
} rogueComboAnchor;
static uint64_t rogueGridPoints;
static bool rogueShortcutTaken;
static int rogueShortcutNoticeUntil;
static bool rogueMidraceRewardsChecked;
static struct Instance *rogueGoldenCrates[ROGUE_GOLDEN_CRATE_COUNT];
static struct Instance *rogueExtraNitros[ROGUE_EXTRA_NITROS];
static struct Instance *rogueTrailFruit[ROGUE_WUMPA_TRAIL_FRUIT_PER_RANK * ROGUE_WUMPA_TRAIL_MAX_RANK];
static unsigned rogueLastTntDelivery;
static unsigned rogueBotCrateItems;
static uint32_t rogueSpareShieldCharges;
static bool rogueWallInsuranceUsed;
static u32 rogueLastProtectedContact;
static bool rogueRecovered;
static unsigned rogueResultsPage;
static unsigned rogueLastPlacement;
static enum { ROGUE_SCORE_NONE, ROGUE_SCORE_ENTRY, ROGUE_SCORE_BOARD } rogueScorePage;
static struct RogueScores rogueScores;
static struct RogueScore roguePendingScore;
static unsigned rogueInitialCursor;
static unsigned rogueScoreHighlight;
enum { ROGUE_RECORDS_PER_PAGE = 5 };
static unsigned rogueRecordPage;
static bool rogueScoresReadable;
static bool rogueScoreSaveFailed;
static s16 rogueOriginalCharacters[len(GAME_CHARACTER_IDS)];
static char rogueOriginalSpawnOrder[len(AH_KART_SPAWN_ORDER)];
static int rogueOriginalArcadeDifficulty;
static int rogueOriginalLapCount;
static int rogueOriginalPlayerCount;

static const char rogueSavePath[] = "ctr-run.dat";
static bool rogueCampaignScores;
static const char *RogueGame_ScoresPath(void)
{
	return rogueCampaignScores ? "ctr-run-campaign-scores.dat" : "ctr-run-scores.dat";
}
static const int rogueTracks[] = {
    DINGO_CANYON, DRAGON_MINES, BLIZZARD_BLUFF, CRASH_COVE, TIGER_TEMPLE, PAPU_PYRAMID,
    ROO_TUBES, HOT_AIR_SKYWAY, SEWER_SPEEDWAY, MYSTERY_CAVES, CORTEX_CASTLE, N_GIN_LABS,
    POLAR_PASS, OXIDE_STATION, COCO_PARK, TINY_ARENA, SLIDE_COLISEUM, TURBO_TRACK,
};

static bool RogueGame_WriteFile(const char *path, const uint8_t *bytes, size_t size)
{
#ifdef _WIN32
	char temporary[MAX_PATH];
	if (GetTempFileNameA(".", "ctr", 0, temporary) == 0)
	{
		return false;
	}
#else
	char temporary[64];
	snprintf(temporary, sizeof(temporary), "%s.tmp", path);
#endif
	FILE *file = fopen(temporary, "wb");
	bool written = file != NULL;
	if (written)
	{
		written = fwrite(bytes, 1, size, file) == size;
		written = fclose(file) == 0 && written;
	}
#ifdef _WIN32
	if (written && MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
	if (written && rename(temporary, path) == 0)
#endif
	{
		return true;
	}
	remove(temporary);
	return false;
}

static const char rogueSkinsPath[] = "ctr-run-skins.dat";

static bool RogueGame_ReadSkins(struct RogueSkins *skins)
{
	FILE *file = fopen(rogueSkinsPath, "rb");
	if (!file) return errno == ENOENT;
	uint8_t bytes[ROGUE_SKINS_FILE_SIZE + 1];
	size_t size = fread(bytes, 1, sizeof(bytes), file);
	bool readable = !ferror(file);
	fclose(file);
	return readable && RogueSkins_Decode(skins, bytes, size);
}

static void RogueGame_SyncSkins(void)
{
	// Merge permanent awards from other game windows before replacing the profile.
#ifdef _WIN32
	HANDLE lock = CreateMutexA(NULL, FALSE, "Local\\CTRRunSkinProfile");
	DWORD wait = lock ? WaitForSingleObject(lock, 1000) : WAIT_FAILED;
	if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED)
	{
		if (lock) CloseHandle(lock);
		rogueSkinFileFailed = true;
		return;
	}
#endif
	struct RogueSkins merged = {0};
	bool ok = RogueGame_ReadSkins(&merged);
	if (ok)
	{
		for (unsigned i = 0; i <= FAKE_CRASH; i++)
		{
			unsigned earned = RogueSkins_CollectWumpa(&merged, i, rogueWumpaPending[i]);
			if (rogueRun.character == (int)i) rogueRaceSkinUnlocks |= earned;
			merged.unlocked[i] |= rogueSkins.unlocked[i];
			if (rogueChangedOutfits & (1u << i)) merged.equipped[i] = rogueSkins.equipped[i];
		}
		rogueSkins = merged;
		if (rogueSkinsDirty)
		{
			uint8_t bytes[ROGUE_SKINS_FILE_SIZE];
			RogueSkins_Encode(&merged, bytes);
			ok = RogueGame_WriteFile(rogueSkinsPath, bytes, sizeof(bytes));
			if (ok)
			{
				rogueSkinsDirty = false;
				rogueChangedOutfits = 0;
				memset(rogueWumpaPending, 0, sizeof(rogueWumpaPending));
			}
		}
	}
#ifdef _WIN32
	ReleaseMutex(lock);
	CloseHandle(lock);
#endif
	if (!ok && !rogueSkinFileFailed) fprintf(stderr, "[CTR Run] Could not read or save %s\n", rogueSkinsPath);
	rogueSkinFileFailed = !ok;
}

static bool RogueGame_Save(const struct RogueRun *run)
{
	if (rogueDailyRun) return false;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	if (!RogueRun_EncodeCheckpoint(run, bytes) || !RogueGame_WriteFile(rogueSavePath, bytes, sizeof(bytes)))
	{
		return false;
	}
	roguePersistentRun = true;
	return true;
}

static bool RogueGame_SaveNextGrid(void)
{
	struct RogueRun next = rogueRun;
	if (next.phase == ROGUE_VICTORY && !RogueRun_ContinueEndless(&next)) return false;
	return RogueRun_LeaveShop(&next) && RogueRun_BeginRace(&next) && RogueGame_Save(&next);
}

static bool RogueGame_SaveCurrentGrid(const struct RogueRun *run)
{
	struct RogueRun checkpoint = *run;
	checkpoint.points = rogueGridPoints;
	return RogueGame_Save(&checkpoint);
}

static bool RogueGame_LoadSave(struct RogueRun *run)
{
	FILE *file = fopen(rogueSavePath, "rb");
	if (file == NULL)
	{
		return false;
	}
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE + 1];
	size_t size = fread(bytes, 1, sizeof(bytes), file);
	bool read = !ferror(file);
	fclose(file);
	return read && RogueRun_DecodeCheckpoint(run, bytes, size, rogueTracks, len(rogueTracks));
}

static bool RogueGame_LoadScores(void)
{
	rogueScores.count = 0;
	rogueScores.byPoints = rogueCampaignScores;
	FILE *file = fopen(RogueGame_ScoresPath(), "rb");
	if (file == NULL)
	{
		return errno == ENOENT;
	}
	uint8_t bytes[ROGUE_SCORES_FILE_SIZE + 1];
	size_t size = fread(bytes, 1, sizeof(bytes), file);
	bool read = !ferror(file);
	fclose(file);
	if (!read || !RogueScores_Decode(&rogueScores, bytes, size)) return false;
	if (rogueCampaignScores) RogueScores_RankByPoints(&rogueScores);
	return true;
}

static void RogueGame_PrepareScore(uint32_t finalRaceTime)
{
	rogueScorePage = ROGUE_SCORE_NONE;
	rogueCampaignScores = rogueRun.campaign;
	if (rogueRun.unranked || (!rogueRun.wins && (!rogueRun.campaign || !rogueRun.points)))
	{
		return;
	}
	roguePendingScore = (struct RogueScore){
	    .initials = "AAA",
	    .character = rogueRun.character,
	    .wins = rogueRun.wins,
	    .winningTimeMs = rogueRun.raceTimeMs - rogueRun.protectedLossTimeMs - finalRaceTime,
	    .points = rogueRun.points,
	    .hasPoints = true,
	};
	if (rogueDailyRun)
	{
		rogueInitialCursor = 0;
		rogueDailyPosting = false;
		rogueDailyPostStatus = DAILY_OK;
		rogueScorePage = ROGUE_SCORE_ENTRY;
		return;
	}
	rogueScoresReadable = RogueGame_LoadScores();
	rogueScoreHighlight = RogueScores_Position(&rogueScores, &roguePendingScore);
	if (rogueScoreHighlight < ROGUE_SCORE_COUNT)
	{
		rogueInitialCursor = 0;
		rogueScoreSaveFailed = false;
		rogueScorePage = ROGUE_SCORE_ENTRY;
	}
}

static void RogueGame_SubmitScore(void)
{
	rogueScoresReadable = RogueGame_LoadScores();
	if (!rogueScoresReadable)
	{
		rogueScoreSaveFailed = true;
		return;
	}
	rogueScoreHighlight = RogueScores_Position(&rogueScores, &roguePendingScore);
	if (RogueScores_Insert(&rogueScores, &roguePendingScore))
	{
		uint8_t bytes[ROGUE_SCORES_FILE_SIZE];
		size_t size = RogueScores_Encode(&rogueScores, bytes);
		if (!RogueGame_WriteFile(RogueGame_ScoresPath(), bytes, size))
		{
			rogueScoreSaveFailed = true;
			return;
		}
	}
	rogueRecordPage = rogueScoreHighlight < rogueScores.count ? rogueScoreHighlight / ROGUE_RECORDS_PER_PAGE : 0;
	rogueScorePage = ROGUE_SCORE_BOARD;
}

static void RogueGame_CaptureRaceSettings(void)
{
	memcpy(rogueOriginalCharacters, GAME_CHARACTER_IDS, sizeof(rogueOriginalCharacters));
	memcpy(rogueOriginalSpawnOrder, AH_KART_SPAWN_ORDER, sizeof(rogueOriginalSpawnOrder));
	rogueOriginalArcadeDifficulty = GAME_TRACKER->arcadeDifficulty;
	rogueOriginalLapCount = GAME_TRACKER->numLaps;
	rogueOriginalPlayerCount = GAME_TRACKER->numPlyrNextGame;
}

static void RogueGame_LoadRace(bool checkpoint)
{
	int track = rogueRun.currentTrack;
	rogueRaceSkinUnlocks = 0;
	rogueWonCurrentRace = false;
	RogueGame_SyncSkins();
	rogueShortcutTaken = false;
	rogueShortcutNoticeUntil = 0;
	rogueLastTntDelivery = 0;
	rogueBotCrateItems = 0;
	if (checkpoint && roguePersistentRun)
	{
		rogueSaveFailed = !RogueGame_Save(&rogueRun);
	}
	GAME_CHARACTER_IDS[0] = rogueRun.character;
	GAME_TRACKER->podiumRewardID = NOFUNC;
	GAME_TRACKER->numPlyrNextGame = 1;
	GAME_TRACKER->numLaps = 1;
	GAME_TRACKER->arcadeDifficulty = 80;
	GAME_TRACKER->gameMode1 &= ~PAUSE_1;
	GAME_ADD_CONFIG_0 |= ARCADE_MODE;
	GAME_REMOVE_CONFIG_0 |= MAIN_MENU | ADVENTURE_MODE | ADVENTURE_ARENA | BATTLE_MODE | TIME_TRIAL |
	                       ADVENTURE_CUP | RELIC_RACE | CRYSTAL_CHALLENGE | POINT_LIMIT | LIFE_LIMIT | TIME_LIMIT | ADVENTURE_BOSS;
	GAME_REMOVE_CONFIG_8 |= CUP_ANY_KIND | TOKEN_RACE | SPAWN_AT_BOSS | CHEAT_WUMPA | CHEAT_TURBO |
	                       CHEAT_MASK | CHEAT_ENGINE | CHEAT_BOMBS | CHEAT_SUPERHARD;
	MainRaceTrack_RequestLoad(track);
	printf("[CTR Run] Race %llu, track %d, seed %lu\n", (unsigned long long)RogueRun_RaceNumber(&rogueRun),
	       track, (unsigned long)rogueRun.seed);
	char *event = RogueGame_RaceEventName();
	if (event != NULL)
	{
		char *cosmetic = RogueGame_ComboCosmeticName();
		if (cosmetic) printf("[CTR Run] Combo event: %s + %s\n", cosmetic, event);
		else printf("[CTR Run] Event: %s\n", event);
	}
	fflush(stdout);
}

static void RogueGame_NextRace(void)
{
	if (rogueDailyRun ? RogueRun_BeginDailyRace(&rogueRun) : RogueRun_BeginRace(&rogueRun))
	{
		RogueGame_LoadRace(true);
	}
}

static void RogueGame_Start(uint32_t seed, int character, enum RogueEngine engine, bool checkpoint, bool unranked, bool campaign)
{
	RogueRun_Start(&rogueRun, seed, character, rogueTracks, len(rogueTracks));
	rogueRun.engine = engine;
	rogueRun.campaign = campaign;
	rogueRun.unranked = unranked;
	rogueScorePage = ROGUE_SCORE_NONE;
	rogueRewardChoice = 0;
	rogueSaveFailed = false;
	roguePersistentRun = checkpoint;
	RogueGame_NextRace();
}

void RogueGame_QueueLaunch(uint32_t seed, int character, bool explicitSeed, bool eventTest)
{
	rogueStartSeed = seed;
	rogueLaunchCharacter = character;
	rogueLaunchPending = true;
	rogueLaunchUnranked = explicitSeed;
	rogueLaunchEventTest = eventTest;
}

bool RogueGame_IsActive(void)
{
	return rogueRun.phase != ROGUE_INACTIVE;
}

bool RogueGame_TryLaunch(void)
{
	if (!rogueLaunchPending || GAME_LOADING_STAGE != LOAD_IDLE || GAME_TRACKER->levelID != MAIN_MENU_LEVEL)
	{
		return false;
	}
	rogueLaunchPending = false;
	sdata->ptrActiveMenu = NULL;
	sdata->ptrDesiredMenu = NULL;
	RogueGame_CaptureRaceSettings();
	RogueGame_Start(rogueStartSeed, rogueLaunchCharacter, ROGUE_ENGINE_STOCK, false, rogueLaunchUnranked, !rogueLaunchEventTest);
	return true;
}

static void RogueGame_ShowPointPopup(uint64_t points)
{
	uint32_t now = GAME_TRACKER->msInThisLEV;
	unsigned latest = (rogueNextPointPopup + ROGUE_POINT_HISTORY - 1) % ROGUE_POINT_HISTORY;
	const struct RoguePointPopup *previous = &roguePointPopups[latest];
	if (rogueComboCount >= 3 && previous->points && now - previous->startMs < ROGUE_POINT_COMBO_MS)
	{
		if (rogueComboCount < UINT_MAX) rogueComboCount++;
		uint64_t room = UINT64_MAX - rogueComboTotal;
		rogueComboTotal += SDL_min(points, room);
	}
	else
	{
		// Start a combo once three awards fit in the window. After that, the
		// latest award keeps the entire streak alive.
		rogueComboCount = 1;
		rogueComboTotal = points;
		for (unsigned i = 0; i < 2; i++)
		{
			const struct RoguePointPopup *award = &roguePointPopups[(latest + ROGUE_POINT_HISTORY - i) % ROGUE_POINT_HISTORY];
			if (!award->points || now - award->startMs >= ROGUE_POINT_COMBO_MS) break;
			rogueComboCount++;
			rogueComboTotal += award->points;
		}
	}
	if (rogueComboCount >= 3 && rogueComboCount > rogueRun.longestCombo)
		rogueRun.longestCombo = rogueComboCount;
	if (rogueComboCount >= 3 && rogueComboCount > rogueRaceEarnings.longestCombo)
		rogueRaceEarnings.longestCombo = rogueComboCount;
	roguePointPopups[rogueNextPointPopup] = (struct RoguePointPopup){points, now};
	rogueNextPointPopup = (rogueNextPointPopup + 1) % ROGUE_POINT_HISTORY;
}

static void RogueGame_SaveSkinAwards(unsigned earned)
{
	if (!earned) return;
	rogueRaceSkinUnlocks |= earned;
	rogueSkinsDirty = true;
	RogueGame_SyncSkins();
}

static void RogueGame_RecordWumpaPickup(unsigned fruit)
{
	int character = rogueRun.character;
	if ((unsigned)character > FAKE_CRASH) return;
	unsigned before = rogueSkins.wumpaCollected[character];
	unsigned earned = RogueSkins_CollectWumpa(&rogueSkins, character, fruit);
	unsigned added = rogueSkins.wumpaCollected[character] - before;
	if (!added) return;
	rogueWumpaPending[character] += added;
	rogueSkinsDirty = true;
	RogueGame_SaveSkinAwards(earned);
}

static void RogueGame_AddPoints(enum RogueRacePointSource source, unsigned points)
{
	uint64_t previousPoints = rogueRun.points;
	RogueRun_AddPoints(&rogueRun, points);
	rogueRaceEarnings.points[source] += rogueRun.points - previousPoints;
	RogueGame_SaveSkinAwards(RogueSkins_AwardPoints(&rogueSkins, &rogueRun, previousPoints));
	RogueGame_ShowPointPopup(points);
}

void RogueGame_RecordResult(bool won)
{
	uint32_t raceTime = GAME_TRACKER->elapsedEventTime;
	uint64_t previousPoints = rogueRun.points;
	uint32_t previousBank = rogueRun.wumpaBank;
	if (!RogueRun_FinishRace(&rogueRun, won, raceTime, GAME_TRACKER->drivers[0]->numWumpas))
	{
		return;
	}
	unsigned earned = RogueSkins_AwardPoints(&rogueSkins, &rogueRun, previousPoints);
	rogueWonCurrentRace = won;
	if (won)
	{
		rogueRaceEarnings.points[RACE_POINTS_WIN] = rogueRun.points - previousPoints;
		enum RogueSkin eventSkin = RogueSkins_Award(&rogueSkins, &rogueRun);
		if (eventSkin != ROGUE_SKIN_ORIGINAL) earned |= 1u << eventSkin;
		RogueGame_ShowPointPopup(ROGUE_POINTS_WIN);
	}
	RogueGame_SaveSkinAwards(earned);
	if (rogueCleanLap) RogueGame_AddPoints(RACE_POINTS_CLEAN, ROGUE_POINTS_CLEAN);
	rogueRaceEarnings.wumpa[RACE_WUMPA_WIN] = won ? RogueRun_RaceWinWumpaBonus(&rogueRun) : 0;
	rogueRaceEarnings.wumpa[RACE_WUMPA_BOUNTY] = RogueRun_BountyWumpaBonus(&rogueRun);
	rogueRaceEarnings.wumpa[RACE_WUMPA_EVENT] = won ? RogueRun_EventWumpaBonus(&rogueRun) : 0;
	rogueRaceEarnings.wumpaTotal = rogueRun.wumpaBank - previousBank;
	rogueRaceEarnings.pointsTotal = rogueRun.points - rogueGridPoints;
	rogueRaceEarnings.pending = rogueRun.phase == ROGUE_REWARD;
	if (rogueSkinsDirty) RogueGame_SyncSkins();
	rogueRun.itemHits += rogueRaceItemHits;
	rogueRun.rescues += rogueRaceRescues;
	rogueSaveFailed = false;
	if (rogueRun.phase == ROGUE_DEFEAT || rogueRun.phase == ROGUE_VICTORY)
	{
		if (roguePersistentRun)
		{
			if (won) rogueSaveFailed = !RogueGame_SaveNextGrid();
			else remove(rogueSavePath);
		}
		RogueGame_PrepareScore(won ? 0 : raceTime);
	}
	rogueRewardChoice = 0;
	rogueResultsPage = 0;
	rogueLastPlacement = (unsigned)GAME_TRACKER->drivers[0]->driverRank + 1;
	printf("[CTR Run] %s, %lu wins, %u finish Wumpa, %u win bonus, %u rival bounty, %lu available\n",
	       won ? "Won" : rogueRun.lastRaceProtected ? "Extra Life used" : "Lost", (unsigned long)rogueRun.wins,
	       rogueRun.finishWumpa, won ? RogueRun_RaceWinWumpaBonus(&rogueRun) : 0,
	       RogueRun_BountyWumpaBonus(&rogueRun),
	       (unsigned long)rogueRun.wumpaBank);
	fflush(stdout);
}

static bool RogueGame_IsPlayerRacing(const struct Driver *driver)
{
	return rogueRun.phase == ROGUE_RACE && driver->driverID == 0 && (GAME_TRACKER->gameMode1 & ADVENTURE_ARENA) == 0;
}

static void RogueGame_AddRaceWumpa(struct Driver *driver, enum RogueRaceWumpaSource source, int amount)
{
	int before = driver->numWumpas;
	RB_Player_ModifyWumpa(driver, amount);
	if (driver->numWumpas > before)
		rogueRaceEarnings.wumpa[source] += driver->numWumpas - before;
}

static bool RogueGame_CanScore(const struct Driver *driver)
{
	return driver && driver == GAME_TRACKER->drivers[0] && RogueGame_IsPlayerRacing(driver) &&
	       !(driver->actionsFlagSet & ACTION_RACE_FINISHED);
}

void RogueGame_OnBoostPadContact(const struct Driver *driver, bool onPad)
{
	if (!RogueGame_CanScore(driver) || GAME_TRACKER->trafficLightsTimer > 0 ||
	    (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE)) != 0)
		return;
	if (onPad && !rogueOnBoostPad)
		RogueGame_AddPoints(RACE_POINTS_PADS, ROGUE_POINTS_BOOST_PAD);
	rogueOnBoostPad = onPad;
}

void RogueGame_ScoreStartBoost(const struct Driver *driver, bool fullBoost)
{
	if (!RogueGame_CanScore(driver) || rogueStartBoostScored || driver->KartStates.RevEngine.boolMaskGrab ||
	    GAME_TRACKER->trafficLightsTimer > 0)
		return;
	rogueStartBoostScored = true;
	RogueGame_AddPoints(RACE_POINTS_START, fullBoost ? ROGUE_POINTS_START_FULL : ROGUE_POINTS_START_BASIC);
}

void RogueGame_ScorePowerslideBoost(const struct Driver *driver)
{
	if (RogueGame_CanScore(driver))
		RogueGame_AddPoints(RACE_POINTS_SLIDE, ROGUE_POINTS_POWERSLIDE_BOOST);
}

void RogueGame_ScoreLanding(const struct Driver *driver)
{
	if (!RogueGame_CanScore(driver) || GAME_TRACKER->trafficLightsTimer > 0 ||
	    (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE)) != 0 ||
	    driver->kartState == KS_MASK_GRABBED || driver->kartState == KS_ENGINE_REVVING ||
	    driver->kartState == KS_BLASTED || driver->kartState == KS_SPINNING)
		return;
	int ms = driver->jump_LandingBoost;
	if (ms < UI_JUMP_METER_HANG_TIME_SMALL)
		return;
	unsigned points = 50;
	if (ms >= UI_JUMP_METER_HANG_TIME_LARGE) points = 100;
	else if (ms >= UI_JUMP_METER_HANG_TIME_MEDIUM) points = 75;
	RogueGame_AddPoints(RACE_POINTS_AIR, points);
}

static bool RogueGame_CanScoreHit(const struct Driver *attacker, const struct Driver *victim)
{
	return RogueGame_CanScore(attacker) && attacker != victim && !(victim->actionsFlagSet & ACTION_RACE_FINISHED);
}

void RogueGame_ScoreItemHit(const struct Driver *attacker, const struct Driver *victim)
{
	if (RogueGame_CanScoreHit(attacker, victim))
		RogueGame_AddPoints(RACE_POINTS_HITS, ROGUE_POINTS_ITEM_HIT);
}

void RogueGame_AwardSquash(const struct Driver *attacker, const struct Driver *victim)
{
	if (RogueGame_CanScoreHit(attacker, victim))
		RogueGame_AddPoints(RACE_POINTS_SQUASH, ROGUE_POINTS_SQUASH);
}

int RogueGame_EngineClass(const struct Driver *driver, int stockEngine)
{
	static const int classes[ROGUE_ENGINE_COUNT] = {
	    [ROGUE_ENGINE_SPEED] = SPEED,
	    [ROGUE_ENGINE_BALANCED] = BALANCED,
	    [ROGUE_ENGINE_TURNING] = TURN,
	};
	return RogueGame_IsPlayerRacing(driver) && rogueRun.engine != ROGUE_ENGINE_STOCK ? classes[rogueRun.engine] : stockEngine;
}

bool RogueGame_IsNitroVision(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_NITRO_VISION;
}

bool RogueGame_IsBeakerRain(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_BRIO_STRIKES_BACK;
}

static bool RogueGame_IsRainEvent(enum RogueRaceEvent event)
{
	return event == ROGUE_EVENT_ITEM_BOX_RAIN || event == ROGUE_EVENT_WUMPA_RAIN || event == ROGUE_EVENT_BRIO_STRIKES_BACK;
}

static unsigned RogueGame_TrailFruitCount(void)
{
	return rogueRun.phase == ROGUE_RACE ? rogueRun.upgradeRanks[ROGUE_UPGRADE_WUMPA_TRAIL] * ROGUE_WUMPA_TRAIL_FRUIT_PER_RANK : 0;
}

unsigned RogueGame_ExtraCrateSlots(void)
{
	unsigned fruit = RogueGame_TrailFruitCount();
	if (RogueGame_IsNitroVision())
		return ROGUE_EXTRA_NITROS + fruit;
	return fruit + (rogueRun.phase == ROGUE_RACE && RogueGame_IsRainEvent(rogueRun.event) ? ROGUE_RAIN_BOX_COUNT : 0);
}

bool RogueGame_IsMaskUp(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_MASK_UP;
}

bool RogueGame_IsOldTimes(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_OLD_TIMES && rogueRun.currentTrack == GAME_TRACKER->levelID;
}

void RogueGame_QueueBotCrateItem(const struct Driver *bot)
{
	rogueBotCrateItems |= 1u << bot->driverID;
}

bool RogueGame_BotMaskProtects(const struct Driver *bot)
{
	if (!RogueGame_IsMaskUp())
	{
		return false;
	}
	for (const struct Thread *thread = bot->instSelf->thread->childThread; thread != NULL; thread = thread->siblingThread)
	{
		if (thread->funcThTick == RB_MaskWeapon_ThTick && (thread->flags & THREAD_FLAG_DEAD) == 0 &&
		    ((const struct MaskHeadWeapon *)thread->object)->duration > 0)
		{
			return true;
		}
	}
	return false;
}

int64_t RogueGame_CrateDistanceSquared(const SVec3 *a, const SVec3 *b)
{
	int64_t x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
	return x * x + y * y + z * z;
}

bool RogueGame_FindCrateGround(const SVec3 *pos, struct ScratchpadStruct *surface)
{
	*surface = (struct ScratchpadStruct){0};
	surface->ptr_mesh_info = GAME_TRACKER->level1->ptr_mesh_info;
	surface->Union.QuadBlockColl.quadFlagsWanted = QUADBLOCK_FLAG_GROUND;
	surface->Union.QuadBlockColl.quadFlagsIgnored = QUADBLOCK_FLAG_KILL_PLANE;
	surface->Union.QuadBlockColl.searchFlags = COLL_SEARCH_HIGH_LOD;
	SVec3 bottom = *pos, top = *pos;
	bottom.y -= 0x80;
	top.y += 0x80;
	COLL_SearchBSP_CallbackQUADBLK(&bottom, &top, surface, 0);
	return surface->boolDidTouchQuadblock != 0;
}

static bool RogueGame_PickupPositionClear(const SVec3 *pos, const struct InstDef *definitions, int count,
                                         struct Instance *const *placed, unsigned total, bool fruit)
{
	for (unsigned i = 0; i < len(GAME_TRACKER->level1->DriverSpawn); i++)
		if (RogueGame_CrateDistanceSquared(pos, &GAME_TRACKER->level1->DriverSpawn[i].pos) < 0x400 * 0x400)
			return false;
	for (int i = 0; i < count; i++)
		if ((definitions[i].model->id == PU_RANDOM_CRATE || definitions[i].model->id == PU_FRUIT_CRATE ||
		     (fruit && definitions[i].model->id == PU_WUMPA_FRUIT)) &&
		    RogueGame_CrateDistanceSquared(pos, &definitions[i].pos) < 0x180 * 0x180)
			return false;
	for (unsigned i = 0; i < total; i++)
	{
		SVec3 other = {placed[i]->matrix.t[0], placed[i]->matrix.t[1], placed[i]->matrix.t[2]};
		if (RogueGame_CrateDistanceSquared(pos, &other) < 0x180 * 0x180)
			return false;
	}
	if (fruit)
	{
		for (unsigned i = 0; i < len(rogueExtraNitros) && rogueExtraNitros[i]; i++)
		{
			const struct Instance *nitro = rogueExtraNitros[i];
			SVec3 other = {nitro->matrix.t[0], nitro->matrix.t[1], nitro->matrix.t[2]};
			if (RogueGame_CrateDistanceSquared(pos, &other) < 0x180 * 0x180)
				return false;
		}
	}
	return true;
}

static void RogueGame_ScatterPickups(const struct InstDef *definitions, int count, struct Model *model,
                                    struct Instance **placed, unsigned target, bool fruit)
{
	const struct Level *level = GAME_TRACKER->level1;
	if (model == NULL || level->LevNavTable == NULL)
		return;
	unsigned total = 0;
	// Backfill fruit skipped at the grid or unsafe terrain using smaller sections.
	unsigned attempts = fruit ? target * 3 : target;
	for (unsigned i = 0; i < attempts && total < target; i++)
	{
		unsigned sector = i < target ? i : i - target;
		unsigned sections = i < target ? target : target * 2;
		unsigned before = total;
		// Try the middle of each section first, rotating through the three CPU lines.
		for (unsigned lane = 0; lane < BOTS_NAV_PATH_COUNT; lane++)
		{
			const struct NavHeader *path = level->LevNavTable[(sector + lane) % BOTS_NAV_PATH_COUNT];
			if (path == NULL || path->numPoints <= 0)
				continue;
			int first = sector * path->numPoints / sections;
			int length = (sector + 1) * path->numPoints / sections - first;
			const struct NavFrame *frames = NAVHEADER_GETFRAME(path);
			for (int step = 0; step < length; step++)
			{
				const struct NavFrame *frame = &frames[first + (length / 2 + step) % length];
				if (frame->flags & (BOTS_NAV_FLAG_KILLPLANE | BOTS_NAV_FLAG_JUMP))
					continue;
				SVec3 pos = frame->pos;
				if (!RogueGame_PickupPositionClear(&pos, definitions, count, placed, total, fruit))
					continue;
				struct ScratchpadStruct surface;
				if (!RogueGame_FindCrateGround(&pos, &surface))
					continue;
				pos.y = surface.Union.QuadBlockColl.hitPos.y + (fruit ? 0x28 : 0);
				struct Instance *pickup = INSTANCE_Birth3D(model, fruit ? "wumpa_trail" : "track_nitro", NULL);
				if (pickup == NULL)
					return;
				if (fruit)
					pickup->flags |= ANIM_LOOP;
				VehPhysForce_RotAxisAngle(&pickup->matrix, CTR_VECTOR_DATA(&surface.hit.plane.normal), 0);
				pickup->matrix.t[0] = pos.x;
				pickup->matrix.t[1] = pos.y;
				pickup->matrix.t[2] = pos.z;
				RB_MakeInstanceReflective(&surface, pickup);
				placed[total++] = pickup;
				break;
			}
			if (total != before)
				break;
		}
	}
}

void RogueGame_ApplyTrackCrates(struct InstDef *definitions, int count)
{
	memset(rogueExtraNitros, 0, sizeof(rogueExtraNitros));
	memset(rogueTrailFruit, 0, sizeof(rogueTrailFruit));
	RogueCrateRain_Init(definitions, count, rogueRun.phase == ROGUE_RACE ? rogueRun.event : ROGUE_EVENT_NONE);
	if (rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_PEEK_A_BOO)
	{
		for (int i = 0; i < count; i++)
		{
			struct Instance *crate = definitions[i].ptrInstance;
			if (crate && (crate->model->id == PU_RANDOM_CRATE || crate->model->id == PU_FRUIT_CRATE))
				crate->flags |= HIDE_MODEL;
		}
	}
	if (!RoguePads_Init(GAME_TRACKER->level1, rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_BOOST_PAD_PARTY))
	{
		rogueRun.event = rogueRun.currentTrack == TURBO_TRACK ? ROGUE_EVENT_GOLDEN_CRATES : ROGUE_EVENT_INCREDIBLY_GASSY;
		printf("[CTR Run] Extra pads unavailable on track %d, using %s\n", rogueRun.currentTrack, RogueGame_RaceEventName());
		if (roguePersistentRun) rogueSaveFailed = !RogueGame_Save(&rogueRun);
	}
	if (RogueGame_IsNitroVision())
	{
		struct Model *nitro = GAME_TRACKER->modelPtr[PU_EXPLOSIVE_CRATE];
		for (int i = 0; i < count && nitro != NULL; i++)
		{
			struct Instance *crate = definitions[i].ptrInstance;
			int model = definitions[i].model->id;
			if (crate != NULL && (model == PU_FRUIT_CRATE || model == PU_RANDOM_CRATE))
			{
				crate->model = nitro;
			}
		}
		RogueGame_ScatterPickups(definitions, count, nitro, rogueExtraNitros, len(rogueExtraNitros), false);
	}
	unsigned fruit = RogueGame_TrailFruitCount();
	if (fruit)
	{
		// The HUD model is available even on boss grids and tracks without native loose fruit.
		struct Model *model = GAME_TRACKER->modelPtr[STATIC_FRUITDISP];
		for (int i = 0; i < count; i++)
		{
			if (definitions[i].model->id != PU_WUMPA_FRUIT)
				continue;
			model = definitions[i].model;
			break;
		}
		RogueGame_ScatterPickups(definitions, count, model, rogueTrailFruit, fruit, true);
	}
	if (rogueRun.phase != ROGUE_RACE || rogueRun.event != ROGUE_EVENT_GOLDEN_CRATES)
	{
		return;
	}
	memset(rogueGoldenCrates, 0, sizeof(rogueGoldenCrates));
	unsigned fruitCrates = 0;
	for (int i = 0; i < count; i++)
	{
		if (definitions[i].model->id == PU_FRUIT_CRATE && definitions[i].ptrInstance != NULL)
		{
			fruitCrates++;
		}
	}
	if (fruitCrates == 0)
	{
		return;
	}
	unsigned picks = fruitCrates < ROGUE_GOLDEN_CRATE_COUNT ? fruitCrates : ROGUE_GOLDEN_CRATE_COUNT;
	unsigned offset = (rogueRun.seed ^ rogueRun.rng) % fruitCrates;
	unsigned index = 0;
	for (int i = 0; i < count; i++)
	{
		struct Instance *crate = definitions[i].ptrInstance;
		if (definitions[i].model->id == PU_FRUIT_CRATE && crate != NULL)
		{
			for (unsigned pick = 0; pick < picks; pick++)
			{
				if (index == (offset + pick * fruitCrates / picks) % fruitCrates)
				{
					rogueGoldenCrates[pick] = crate;
					crate->flags |= USE_SPECULAR_LIGHT;
					crate->colorRGBA = INST_COLOR_KEY;
					break;
				}
			}
			index++;
		}
	}
}

void RogueGame_ClaimGoldenCrate(struct Instance *crate, const struct Driver *driver)
{
	if (driver == NULL || !RogueGame_IsPlayerRacing(driver) || rogueRun.event != ROGUE_EVENT_GOLDEN_CRATES)
	{
		return;
	}
	for (unsigned i = 0; i < len(rogueGoldenCrates); i++)
	{
		if (rogueGoldenCrates[i] == crate)
		{
			rogueGoldenCrates[i] = NULL;
			rogueRun.goldenCrates++;
			crate->flags = (crate->flags & ~USE_SPECULAR_LIGHT) | (crate->instDef->flags & USE_SPECULAR_LIGHT);
			crate->colorRGBA = crate->instDef->colorRGBA;
			return;
		}
	}
}

static void RogueGame_UseBotCrateItem(struct Driver *bot)
{
	u8 heldItem = bot->heldItemID;
	u8 heldCount = bot->numHeldItems;
	VehPhysGeneral_SetHeldItem(bot);
	bot->actionsFlagSet |= ACTION_WEAPON_FIRE_REQUEST;
	VehPickupItem_ShootOnCirclePress(bot);
	bot->heldItemID = heldItem;
	bot->numHeldItems = heldCount;
}

static void RogueGame_ResolveNitroCrate(struct Thread *thread)
{
	struct Instance *crate = thread->inst;
	struct Driver *driver = ((struct MineWeapon *)thread->object)->driverTarget;
	if (driver != NULL && driver->instSelf->thread->modelIndex == DYNAMIC_ROBOT_CAR)
	{
		PlaySound3D(0x3c, crate);
		if (RogueGame_IsNitroVision() && !(driver->actionsFlagSet & ACTION_RACE_FINISHED))
		{
			driver->numTimesHitWeaponBox++;
			RogueGame_UseBotCrateItem(driver);
		}
	}
	else
	{
		if (driver != NULL && !VehPickState_TrySpareShield(driver) && RB_Hazard_HurtDriver(driver, 2, NULL, 2))
		{
			driver->damageColorTimer = -0x1e;
		}
		PlaySound3D(0x3f, crate);
		RB_Blowup_Init(crate);
	}
	crate->thread = NULL;
	thread->flags |= THREAD_FLAG_DEAD;
}

bool RogueGame_IsNitroVisionBlast(const struct Instance *source)
{
	return source->thread != NULL && source->thread->funcThTick == RogueGame_ResolveNitroCrate;
}

void RogueGame_TriggerNitroCrate(struct Instance *crate, const struct Thread *collider)
{
	if ((crate->flags & DRAW_COLLISION_MASK) == 0)
	{
		return;
	}
	// Both item use and blasts need the scratchpad after the collision query returns.
	struct Thread *thread = PROC_BirthWithObject(SIZE_RELATIVE_POOL_BUCKET(sizeof(struct MineWeapon), NONE, SMALL, STATIC),
	                                            RogueGame_ResolveNitroCrate, "track_nitro", NULL);
	if (thread == NULL)
	{
		return;
	}
	struct MineWeapon *mine = thread->object;
	*mine = (struct MineWeapon){0};
	if (collider != NULL && (collider->modelIndex == DYNAMIC_PLAYER || collider->modelIndex == DYNAMIC_ROBOT_CAR))
	{
		mine->driverTarget = collider->object;
	}
	thread->inst = crate;
	thread->modelIndex = PU_EXPLOSIVE_CRATE;
	if (crate->instDef == NULL)
		thread->funcThDestroy = PROC_DestroyInstance;
	crate->thread = thread;
	crate->flags = (crate->flags & ~DRAW_COLLISION_MASK) | HIDE_MODEL;
}

static int RogueGame_CallingCardDistance(const struct Driver *driver, int trackLength)
{
	if (driver->actionsFlagSet & ACTION_RACE_FINISHED)
		return 0;
	int distance = driver->distanceToFinish_checkpoint;
	if ((driver->actionsFlagSet & ACTION_BEHIND_START_LINE) || distance <= 0 || distance > trackLength)
		return trackLength;
	return distance;
}

void RogueGame_UpdateRaceEvent(void)
{
	if (RogueGame_TrailFruitCount() && !(GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)))
	{
		for (unsigned i = 0; i < len(rogueTrailFruit) && rogueTrailFruit[i]; i++)
		{
			struct Instance *fruit = rogueTrailFruit[i];
			SVec3 pos = {fruit->matrix.t[0], fruit->matrix.t[1], fruit->matrix.t[2]};
			RogueGame_CollectLooseFruit(fruit, &pos);
		}
	}
	if (!rogueShortcutTaken && RogueGame_RacingEvent(ROGUE_EVENT_NO_CUTTING_CORNERS) &&
	    !(GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)))
	{
		const struct Driver *p = GAME_TRACKER->drivers[0];
		if (p && p->kartState != KS_MASK_GRABBED && !(p->actionsFlagSet & ACTION_RACE_FINISHED))
		{
			int from[] = {p->posPrev.x >> 8, p->posPrev.y >> 8, p->posPrev.z >> 8};
			int to[] = {p->posCurr.x >> 8, p->posCurr.y >> 8, p->posCurr.z >> 8};
			if (RogueRun_CheckShortcut(&rogueRun, p->checkpoint.currentIndex, from, to))
			{
				rogueShortcutTaken = true;
				rogueShortcutNoticeUntil = GAME_TRACKER->elapsedEventTime + 2400;
				if (roguePersistentRun)
					rogueSaveFailed = !RogueGame_SaveCurrentGrid(&rogueRun);
			}
		}
	}
	if (RogueGame_IsRainEvent(rogueRun.event) && RogueGame_RacingEvent(rogueRun.event))
		RogueCrateRain_Update(rogueRun.seed);
	if (RogueGame_RacingEvent(ROGUE_EVENT_NITRO_VISION))
	{
		for (unsigned i = 0; i < len(rogueExtraNitros); i++)
		{
			struct Instance *crate = rogueExtraNitros[i];
			if (crate == NULL)
				continue;
			// Same three-dimensional contact radius as a dropped Nitro.
			struct Instance *kart = RB_Hazard_CollideWithDrivers(crate, 0, 0x3840, NULL);
			if (kart != NULL)
			{
				RogueGame_TriggerNitroCrate(crate, kart->thread);
				if (crate->thread != NULL)
					rogueExtraNitros[i] = NULL;
			}
		}
	}
	if (RogueGame_RacingEvent(ROGUE_EVENT_OXIDE_CALLING_CARD) && rogueRun.callingCard == ROGUE_CARD_PENDING)
	{
		// The calling-card grid reserves the first CPU slot for Oxide.
		const struct Driver *player = GAME_TRACKER->drivers[0], *oxide = GAME_TRACKER->drivers[1];
		int length = GAME_TRACKER->trackLength_x_numLaps_x_8;
		if (player && oxide && GAME_CHARACTER_IDS[1] == NITROS_OXIDE)
			RogueRun_CheckCallingCard(&rogueRun, length, RogueGame_CallingCardDistance(player, length), RogueGame_CallingCardDistance(oxide, length));
	}
	if (RogueGame_IsMaskUp() && rogueBotCrateItems != 0)
	{
		unsigned pickedUp = rogueBotCrateItems;
		rogueBotCrateItems = 0;
		for (unsigned i = 1; i <= RogueGame_OpponentCount(); i++)
		{
			struct Driver *bot = GAME_TRACKER->drivers[i];
			if ((pickedUp & (1u << i)) != 0 && bot != NULL && (bot->actionsFlagSet & ACTION_RACE_FINISHED) == 0)
			{
				RogueGame_UseBotCrateItem(bot);
			}
		}
	}
	enum { DELIVERY_INTERVAL_MS = 8000 };
	if (!RogueGame_RacingEvent(ROGUE_EVENT_HOPPING_MAD) ||
	    (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)) != 0 ||
	    GAME_TRACKER->elapsedEventTime < DELIVERY_INTERVAL_MS)
	{
		return;
	}
	unsigned interval = GAME_TRACKER->elapsedEventTime / DELIVERY_INTERVAL_MS;
	struct Driver *player = GAME_TRACKER->drivers[0];
	if (interval != rogueLastTntDelivery && player != NULL && player->instTntRecv == NULL &&
	    !(player->actionsFlagSet & ACTION_RACE_FINISHED) &&
	    (player->kartState == KS_NORMAL || player->kartState == KS_DRIFTING) &&
	    (VehPickState_TrySpareShield(player) || RB_TNT_AttachForDelivery(player)))
	{
		rogueLastTntDelivery = interval;
	}
}

void RogueGame_ApplyDriverStats(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return;
	}
	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	int64_t accel = (int64_t)driver->const_Accel_ClassStat * (100 + effects.accelerationPercent) / 100;
	driver->const_Accel_ClassStat = (s16)SDL_min(accel, INT16_MAX);
	int turnGain = (driver->const_TurnRate * effects.handlingPercent + 50) / 100;
	driver->const_TurnRate = (u8)SDL_min(driver->const_TurnRate + turnGain, UINT8_MAX);
	// Preserve the stock gap between the two speed stats when either reaches its limit.
	int headroom = INT16_MAX - SDL_max(driver->const_Speed_ClassStat, driver->const_AccelSpeed_ClassStat);
	int speedGain = (int)SDL_min((int64_t)driver->const_Speed_ClassStat * effects.topSpeedPercent / 100, headroom);
	driver->const_Speed_ClassStat += speedGain;
	driver->const_AccelSpeed_ClassStat += speedGain;
	int64_t boostScale = 100 + effects.boostSpeedPercent;
	driver->const_SingleTurboSpeed = (s16)SDL_min(driver->const_SingleTurboSpeed * boostScale / 100, INT16_MAX);
	driver->const_SacredFireSpeed = (s16)SDL_min(driver->const_SacredFireSpeed * boostScale / 100, INT16_MAX);
}

bool RogueGame_HasUnlimitedBoost(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_INCREDIBLY_GASSY;
}

void RogueGame_SustainBoost(struct Driver *driver)
{
	enum { RESERVE_FLOOR = 3000, SACRED_FIRE_LEVEL = 0x100 };
	if (!RogueGame_HasUnlimitedBoost() || (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE)) != 0 ||
	    (driver->actionsFlagSet & (ACTION_RACE_FINISHED | ACTION_ACCEL_PREVENTION)) != 0 ||
	    driver->kartState == KS_SPINNING || driver->kartState == KS_BLASTED || driver->kartState == KS_MASK_GRABBED)
	{
		return;
	}
	if (driver->reserves <= GAME_TRACKER->elapsedTimeMS || driver->fireSpeedCap < driver->const_SacredFireSpeed)
	{
		VehFire_Increment(driver, RESERVE_FLOOR, SUPER_ENGINE, SACRED_FIRE_LEVEL);
	}
	else if (driver->reserves < RESERVE_FLOOR)
	{
		driver->reserves = RESERVE_FLOOR;
	}
}

void RogueGame_AwardItemHit(struct Driver *attacker, const struct Driver *victim)
{
	if (attacker == NULL || attacker == victim || !RogueGame_IsPlayerRacing(attacker) ||
	    attacker != GAME_TRACKER->drivers[0] || (victim->actionsFlagSet & ACTION_RACE_FINISHED) != 0)
	{
		return;
	}
	// Attached TNT can hit the same kart directly and through its blast in one tick.
	u32 time = GAME_TRACKER->elapsedEventTime;
	if (rogueHitTime != time)
	{
		rogueHitTime = time;
		rogueHitVictims = 0;
	}
	unsigned victimBit = 1u << victim->driverID;
	if ((rogueHitVictims & victimBit) == 0)
	{
		rogueHitVictims |= victimBit;
		rogueRaceItemHits++;
		RogueGame_ScoreItemHit(attacker, victim);
		struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
		int wumpa = SDL_min(effects.wumpaPerItemHit, RogueGame_WumpaCapacity(attacker) - attacker->numWumpas);
		if (wumpa > 0)
		{
			RogueGame_AddRaceWumpa(attacker, RACE_WUMPA_HITS, wumpa);
		}
		if (effects.reservesPerItemHit > 0)
		{
			int headroom = INT16_MAX - attacker->reserves;
			int reserves = effects.reservesPerItemHit < headroom ? effects.reservesPerItemHit : headroom;
			if (reserves > 0)
			{
				VehFire_Increment(attacker, reserves, 0, 0x180);
			}
		}
	}
}

int RogueGame_ItemSizePercent(const struct Instance *inst)
{
	if (rogueRun.phase != ROGUE_RACE ||
	    (GAME_TRACKER->gameMode1 & ADVENTURE_ARENA) != 0 || inst->instDef != NULL ||
	    inst->thread == NULL || inst->thread->inst != inst || inst->thread->object == NULL)
	{
		return 100;
	}
	const struct Instance *owner;
	switch (inst->thread->modelIndex)
	{
	case STATIC_CRATE_TNT:
	case PU_EXPLOSIVE_CRATE:
	case STATIC_BEAKER_RED:
	case STATIC_BEAKER_GREEN:
		owner = ((const struct MineWeapon *)inst->thread->object)->instParent;
		break;
	case DYNAMIC_BOMB:
		owner = ((const struct TrackerWeapon *)inst->thread->object)->instParent;
		break;
	default:
		return 100;
	}
	const struct Driver *player = GAME_TRACKER->drivers[0];
	return player != NULL && owner == player->instSelf ? 100 + RogueRun_UpgradeEffects(&rogueRun).extraItemSizePercent : 100;
}

int RogueGame_ItemContactRadiusSquared(const struct Instance *inst, int radiusSquared)
{
	int percent = RogueGame_ItemSizePercent(inst);
	// Only the supported items use this bonus, and their squared contact radii fit in an int.
	return percent == 100 ? radiusSquared : (int)((int64_t)radiusSquared * percent * percent / 10000);
}

void RogueGame_AdjustItemBlast(const struct Instance *inst, struct ScratchpadStruct *collision)
{
	int percent = RogueGame_ItemSizePercent(inst);
	if (percent != 100)
	{
		int radius = collision->Input1.hitRadius * percent / 100;
		collision->Input1.hitRadius = radius;
		collision->Input1.hitRadiusSquared = radius * radius;
	}
}

void RogueGame_AdjustBoost(const struct Driver *driver, unsigned type, int *reserves, int *fireLevel, int sacredFireLevel)
{
	if (!RogueGame_IsPlayerRacing(driver) || driver != GAME_TRACKER->drivers[0])
	{
		return;
	}

	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (effects.extraTechniqueFire > 0 && (type & POWER_SLIDE_HANG_TIME) != 0 && *fireLevel < sacredFireLevel)
	{
		int strongerFire = *fireLevel + effects.extraTechniqueFire;
		*fireLevel = strongerFire < sacredFireLevel ? strongerFire : sacredFireLevel;
	}
	int reservePercent = effects.extraReservePercent;
	if ((type & TURBO_PAD) != 0)
	{
		reservePercent += effects.padReservePercent;
	}
	if ((type & POWER_SLIDE_HANG_TIME) != 0)
	{
		reservePercent += effects.driftReservePercent;
	}
	// ALL IN can fill the signed reserve timer even without a reserve multiplier.
	if ((reservePercent > 0 || rogueRun.upgradeRanks[ROGUE_UPGRADE_ALL_IN] || rogueRun.upgradeRanks[ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER]) &&
	    *reserves > 0 && (type & SUPER_ENGINE) == 0)
	{
		int headroom = INT16_MAX - driver->reserves;
		// Pads replenish only the difference from the existing outside boost timer.
		if ((type & FREEZE_RESERVES_ON_TURBO_PAD) != 0)
		{
			headroom += (u16)driver->turbo_outsideTimer;
			if (headroom > INT16_MAX)
			{
				headroom = INT16_MAX;
			}
		}
		int64_t increasedReserves = *reserves + (int64_t)*reserves * reservePercent / 100;
		*reserves = increasedReserves < headroom ? (int)increasedReserves : headroom;
	}
}

int RogueGame_AdjustBotDifficulty(int difficulty, int maxDifficulty)
{
	return RogueRun_CpuDifficulty(&rogueRun, difficulty, maxDifficulty);
}

struct RogueBotPace RogueGame_BotPace(unsigned driverID, int stockLeadTicks)
{
	return RogueRun_BotPace(&rogueRun, driverID, AH_KART_SPAWN_ORDER[driverID], stockLeadTicks);
}

bool RogueGame_LoadOpponents(void)
{
	if (rogueRun.phase != ROGUE_RACE)
	{
		return false;
	}
	int opponents[ROGUE_OPPONENT_COUNT];
	rogueRivalDrivers = RogueRun_RollOpponents(&rogueRun, opponents) << 1;
	for (unsigned i = 0; i < RogueGame_OpponentCount(); i++)
	{
		GAME_CHARACTER_IDS[i + 1] = opponents[i];
		if (RogueGame_IsRivalDriver(i + 1))
		{
			printf("[CTR Run] Featured rival: %s\n", GAME_CHARACTER_METADATA[opponents[i]].name_Debug);
		}
	}
	fflush(stdout);
	return true;
}

unsigned RogueGame_OpponentCount(void)
{
	return RogueRun_OpponentCount(&rogueRun);
}

bool RogueGame_IsCampaignBoss(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_OXIDE_DUEL;
}

unsigned RogueGame_OxideDuelRace(void)
{
	return RogueGame_RacingEvent(ROGUE_EVENT_OXIDE_DUEL) ? (unsigned)RogueRun_RaceNumber(&rogueRun) : 0;
}

bool RogueGame_IsPenguinDuel(void)
{
	return rogueRun.phase == ROGUE_RACE && rogueRun.event == ROGUE_EVENT_PENGUIN_YAY;
}

bool RogueGame_IsMirroredTrack(void)
{
	return RogueGame_IsActive() && GAME_TRACKER->levelID != MAIN_MENU_LEVEL && rogueRun.event == ROGUE_EVENT_MIRRORED_TRACK;
}

bool RogueGame_HasAdvancedBots(void)
{
	return rogueRun.phase == ROGUE_RACE && !RogueGame_IsCampaignBoss() && rogueRun.wins >= ROGUE_LATE_RACE_WINS;
}

bool RogueGame_CanTakeShortcuts(void)
{
	return RogueRun_CanTakeShortcuts(&rogueRun);
}

bool RogueGame_RacingEvent(enum RogueRaceEvent event)
{
	return rogueRun.phase == ROGUE_RACE &&
	       (rogueRun.event == event || (event != ROGUE_EVENT_NONE && rogueRun.cosmeticEvent == event)) &&
	       rogueRun.currentTrack == GAME_TRACKER->levelID &&
	       GAME_LOADING_STAGE == LOAD_IDLE;
}

bool RogueGame_PresentsEvent(enum RogueRaceEvent event)
{
	return RogueGame_RacingEvent(event) ||
	       (rogueWonCurrentRace && (rogueRun.phase == ROGUE_REWARD || rogueRun.phase == ROGUE_VICTORY) &&
	        (rogueRun.event == event || (event != ROGUE_EVENT_NONE && rogueRun.cosmeticEvent == event)) &&
	        rogueRun.currentTrack == GAME_TRACKER->levelID && GAME_LOADING_STAGE == LOAD_IDLE);
}

void RogueGame_ApplyGridInvisibility(struct GameTracker *gt)
{
	if (rogueRun.phase != ROGUE_RACE || rogueRun.event != ROGUE_EVENT_PEEK_A_BOO ||
	    rogueRun.currentTrack != gt->levelID) return;
	for (unsigned i = 0; i <= RogueGame_OpponentCount(); i++)
	{
		struct Driver *driver = gt->drivers[i];
		if (driver && driver->instSelf)
			VehPickupItem_ShootNow(driver, HELD_ITEM_INVISIBILITY, 0);
	}
}

enum RogueRaceEvent RogueGame_SceneryEvent(void)
{
	if ((rogueRun.event == ROGUE_EVENT_DISCO_NIGHT ||
	     rogueRun.event == ROGUE_EVENT_NITRO_VISION || rogueRun.event == ROGUE_EVENT_HOPPING_MAD ||
	     rogueRun.event == ROGUE_EVENT_BRIO_STRIKES_BACK) &&
	    RogueGame_PresentsEvent(rogueRun.event))
		return rogueRun.event;
	if (RogueGame_PresentsEvent(ROGUE_EVENT_DISCO_NIGHT)) return ROGUE_EVENT_DISCO_NIGHT;
	return ROGUE_EVENT_NONE;
}

static char *const rogueEventNames[ROGUE_EVENT_COUNT] = {
	    [ROGUE_EVENT_NONE] = "REGULAR RACE",
	    [ROGUE_EVENT_MIRROR_MATCH] = "MIRROR MATCH",
	    [ROGUE_EVENT_PENGUIN_YAY] = "PENGUIN YAY ONE",
	    [ROGUE_EVENT_DISCO_NIGHT] = "DISCO NIGHT",
	    [ROGUE_EVENT_MIRRORED_TRACK] = "MIRRORED TRACK",
	    [ROGUE_EVENT_INCREDIBLY_GASSY] = "INCREDIBLY GASSY",
	    [ROGUE_EVENT_GOLDEN_CRATES] = "GOLDEN CRATES",
	    [ROGUE_EVENT_NITRO_VISION] = "NITR-O-VISION",
	    [ROGUE_EVENT_HOPPING_MAD] = "HOPPING MAD!",
	    [ROGUE_EVENT_THE_SWEATS] = "THE SWEATS",
	    [ROGUE_EVENT_MASK_UP] = "MASK-OFF",
	    [ROGUE_EVENT_LOW_POLY_PRIX] = "LOW POLY PRIX",
	    [ROGUE_EVENT_VICTORY_LAP] = "VICTORY LAP",
	    [ROGUE_EVENT_OLD_TIMES] = "OLD TIMES",
	    [ROGUE_EVENT_BIG_HEADS] = "BIG HEADS, TINY KARTS",
	    [ROGUE_EVENT_OXIDE_CALLING_CARD] = "OXIDE'S CALLING CARD",
	    [ROGUE_EVENT_ITEM_BOX_RAIN] = "ITEM BOX RAIN",
	    [ROGUE_EVENT_WUMPA_RAIN] = "IT'S RAINING WUMPA",
	    [ROGUE_EVENT_BRIO_STRIKES_BACK] = "N. BRIO STRIKES BACK",
	    [ROGUE_EVENT_BOOST_PAD_PARTY] = "BOOST PAD PARTY",
	    [ROGUE_EVENT_NO_CUTTING_CORNERS] = "NO CUTTING CORNERS",
	    [ROGUE_EVENT_FACING_BACKWARDS] = "WHAT ARE YOU LOOKING AT?",
	    [ROGUE_EVENT_SMOOVE_OFF] = "SMOOVE OFF",
	    [ROGUE_EVENT_WORLD_REVOLVING] = "THE WORLD IS REVOLVING",
	    [ROGUE_EVENT_PEEK_A_BOO] = "PEEK-A-BOO",
	    [ROGUE_EVENT_NOT_A_GROWER] = "NOT A GROWER",
	    [ROGUE_EVENT_ZERO_G] = "ZERO-G",
};

char *RogueGame_ComboCosmeticName(void)
{
	return RogueGame_IsActive() && rogueRun.cosmeticEvent != ROGUE_EVENT_NONE ? rogueEventNames[rogueRun.cosmeticEvent] : NULL;
}

void RogueGame_DrawComboNames(int center, int y, int color)
{
	char offense[48];
	snprintf(offense, sizeof(offense), "+ %s", RogueGame_RaceEventName());
	DecalFont_DrawLine(RogueGame_ComboCosmeticName(), center, y, FONT_SMALL, JUSTIFY_CENTER | color);
	DecalFont_DrawLine(offense, center, y + 10, FONT_SMALL, JUSTIFY_CENTER | color);
}

char *RogueGame_RaceEventName(void)
{
	if (rogueRun.event == ROGUE_EVENT_OXIDE_DUEL)
	{
		static char *const titles[] = {"OXIDE DUEL", "RED OXIDE", "OXIDE REMATCH", "FINAL OXIDE", "PLATINUM OXIDE", "RAINBOW OXIDE"};
		unsigned stage = (unsigned)RogueRun_RaceNumber(&rogueRun);
		return titles[SDL_clamp((int)(stage / ROGUE_BOSS_INTERVAL) - 1, 0, (int)len(titles) - 1)];
	}
	return RogueGame_IsActive() ? rogueEventNames[rogueRun.event] : NULL;
}

static int RogueGame_DriverSlot(const struct Instance *inst)
{
	if (inst->thread == NULL ||
	    (inst->thread->modelIndex != DYNAMIC_PLAYER && inst->thread->modelIndex != DYNAMIC_ROBOT_CAR))
	{
		return -1;
	}
	const struct Driver *driver = inst->thread->object;
	if (driver == NULL || driver->instSelf != inst || (unsigned)driver->driverID >= len(GAME_TRACKER->drivers) ||
	    GAME_TRACKER->drivers[driver->driverID] != driver)
	{
		return -1;
	}
	return driver->driverID;
}

uint16_t RogueGame_KartPaintTag(const struct Instance *inst)
{
	bool disco = RogueGame_PresentsEvent(ROGUE_EVENT_DISCO_NIGHT);
	if (!disco && !RogueGame_PresentsEvent(ROGUE_EVENT_NITRO_VISION))
		return 0;
	int slot = RogueGame_DriverSlot(inst);
	if (slot < 0)
		return 0;
	return disco ? NATIVE_KART_PAINT_TAG | (slot << NATIVE_KART_PAINT_SLOT_SHIFT) : NATIVE_NITRO_PAINT_TAG;
}

int RogueGame_RacerScale(const struct Instance *inst, int *headScale)
{
	int kart = ROGUE_DRAW_SCALE_ONE, head = ROGUE_DRAW_SCALE_ONE;
	if (RogueGame_PresentsEvent(rogueRun.event) && RogueGame_DriverSlot(inst) >= 0)
	{
		switch (rogueRun.cosmeticEvent != ROGUE_EVENT_NONE ? rogueRun.cosmeticEvent : rogueRun.event)
		{
		case ROGUE_EVENT_BIG_HEADS: kart = 144; head = 480; break;
		case ROGUE_EVENT_SMOOVE_OFF: kart = 480; head = 144; break;
		case ROGUE_EVENT_NOT_A_GROWER: kart = head = ROGUE_DRAW_SCALE_ONE / 4; break;
		default: break;
		}
	}
	if (headScale) *headScale = head;
	return kart;
}

const MATRIX *RogueGame_RacerDrawMatrix(const struct Instance *inst, MATRIX *turned)
{
	bool spinning = RogueGame_PresentsEvent(ROGUE_EVENT_WORLD_REVOLVING);
	if ((!spinning && !RogueGame_PresentsEvent(ROGUE_EVENT_FACING_BACKWARDS)) || RogueGame_DriverSlot(inst) < 0)
		return &inst->matrix;

	// Turn around the kart's local up axis, preserving its lean and world position.
	*turned = inst->matrix;
	unsigned ms = (unsigned)GAME_TRACKER->msInThisLEV;
	int angle = spinning ? ((ms % 1000) * 3 % 1000) * ANG_TWO_PI / 1000 : ANG_TWO_PI / 2;
	int cosine = MATH_Cos(angle), sine = MATH_Sin(angle);
	for (int row = 0; row < 3; row++)
	{
		int x = inst->matrix.m[row][0], z = inst->matrix.m[row][2];
		turned->m[row][0] = (x * cosine - z * sine) / FP_ONE;
		turned->m[row][2] = (x * sine + z * cosine) / FP_ONE;
	}
	return turned;
}

bool RogueGame_IsLowPolyPrix(void)
{
	return (rogueRun.phase == ROGUE_RACE &&
	        (rogueRun.event == ROGUE_EVENT_LOW_POLY_PRIX || rogueRun.cosmeticEvent == ROGUE_EVENT_LOW_POLY_PRIX)) ||
	       RogueGame_PresentsEvent(ROGUE_EVENT_LOW_POLY_PRIX);
}

struct ModelHeader *RogueGame_RacerDrawHeader(const struct Instance *inst, struct ModelHeader *selected, int *lodIndex)
{
	if (!RogueGame_IsLowPolyPrix())
	{
		return selected;
	}
	int slot = RogueGame_DriverSlot(inst);
	if (slot < 0)
	{
		return selected;
	}
	const struct Model *model = slot == 0 ? LOAD_RogueLowPolyPlayerModel() : inst->model;
	if (model != NULL && model->headers != NULL)
	{
		for (int i = 0; i < model->numHeaders; i++)
		{
			struct ModelHeader *header = &model->headers[i];
			// Retail racer packs name the animated mesh <racer>_low. The final header can be a box.
			const char *suffix = memchr(header->name, '_', sizeof(header->name) - sizeof("_low") + 1);
			if (suffix != NULL && memcmp(suffix, "_low", sizeof("_low")) == 0)
			{
				*lodIndex = i;
				return header;
			}
		}
	}
	return selected;
}

bool RogueGame_IsRivalDriver(unsigned id)
{
	return rogueRun.phase == ROGUE_RACE && id <= ROGUE_OPPONENT_COUNT && (rogueRivalDrivers & (1u << id)) != 0;
}

static void RogueGame_GiveTurbo(struct Driver *driver)
{
	if (driver->heldItemID == HELD_ITEM_NONE)
	{
		if (RogueGame_IsOldTimes())
		{
			VehPhysGeneral_SetHeldItem(driver);
			return;
		}
		driver->heldItemID = HELD_ITEM_TURBO;
		driver->numHeldItems = 1;
	}
}

bool RogueGame_OnRescue(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return false;
	}
	rogueRaceRescues++;
	rogueCleanLap = false;
	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (!rogueRecovered && effects.recoveryTurbo)
	{
		RogueGame_GiveTurbo(driver);
	}
	rogueRecovered = true;
	return effects.keepWumpaOnFalls;
}

bool RogueGame_KeepWumpaOnSpin(const struct Driver *driver)
{
	return RogueGame_IsPlayerRacing(driver) && RogueRun_UpgradeEffects(&rogueRun).keepWumpaOnSpin;
}

int RogueGame_WumpaCapacity(const struct Driver *driver)
{
	return RogueGame_IsPlayerRacing(driver) ? (int)RogueRun_WumpaCapacity(&rogueRun) : DRIVER_WUMPA_MAX_COUNT;
}

void RogueGame_FruitPickup(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		RB_Player_ModifyWumpa(driver, 1);
		return;
	}
	if (rogueCrateFruitPending > 0)
	{
		rogueCrateFruitPending--;
		RogueGame_AddRaceWumpa(driver, RACE_WUMPA_CRATES, 1);
		return;
	}
	RogueGame_AddRaceWumpa(driver, RACE_WUMPA_LOOSE, 1 + RogueRun_UpgradeEffects(&rogueRun).extraPickupWumpa);
}

int RogueGame_LooseFruitCount(const struct Driver *driver)
{
	return RogueGame_IsPlayerRacing(driver) ? (int)RogueRun_RollWumpaPickup(&rogueRun, &rogueWumpaPickupRng, 1) : 1;
}

void RogueGame_OnLooseFruitPickup(struct Driver *driver, int fruit)
{
	if (!RogueGame_CanScore(driver))
		return;
	RogueGame_AddPoints(RACE_POINTS_LOOSE, ROGUE_POINTS_LOOSE_WUMPA);
	RogueGame_RecordWumpaPickup(fruit);
	if (rogueRun.upgradeRanks[ROGUE_UPGRADE_LOOSE_JUICE_BOOST])
	{
		VehPickupItem_ShootNow(driver, HELD_ITEM_TURBO, 0);
	}
}

void RogueGame_AwardItemBox(struct Driver *driver)
{
	if (RogueGame_IsPlayerRacing(driver) && rogueRun.upgradeRanks[ROGUE_UPGRADE_CRATE_DIVIDEND])
	{
		RogueGame_AddRaceWumpa(driver, RACE_WUMPA_BOXES, 1);
	}
}

void RogueGame_BeginDrift(const struct Driver *driver)
{
	if (RogueGame_IsPlayerRacing(driver))
		rogueExtraDriftAttempts = rogueRun.upgradeRanks[ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER];
}

bool RogueGame_UseExtraDriftAttempt(const struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver) || !rogueExtraDriftAttempts)
		return false;
	rogueExtraDriftAttempts--;
	return true;
}

void RogueGame_SetBoxRoll(const struct Driver *driver, bool fromBox)
{
	if (RogueGame_IsPlayerRacing(driver))
		rogueBoxRoll = fromBox;
}

struct RogueItemBonuses RogueGame_TakeBoxItemBonuses(const struct Driver *driver)
{
	if (!rogueBoxRoll || !RogueGame_IsPlayerRacing(driver))
		return (struct RogueItemBonuses){0};
	rogueBoxRoll = false;
	return (struct RogueItemBonuses){.percent = {
	    [ROGUE_ITEM_MASK] = SDL_min(rogueRun.upgradeRanks[ROGUE_UPGRADE_MASK_UP] * ROGUE_MASK_UP_PERCENT_PER_RANK, ROGUE_MASK_UP_MAX_BONUS),
	    [ROGUE_ITEM_TRAP] = SDL_min(rogueRun.upgradeRanks[ROGUE_UPGRADE_TRAP_UP] * ROGUE_ITEM_UP_PERCENT_PER_RANK, ROGUE_TRAP_UP_MAX_BONUS),
	    [ROGUE_ITEM_EXPLOSIVE] = rogueRun.upgradeRanks[ROGUE_UPGRADE_BLOW_UP] * ROGUE_ITEM_UP_PERCENT_PER_RANK,
	    [ROGUE_ITEM_TURBO] = rogueRun.upgradeRanks[ROGUE_UPGRADE_SPEED_UP] * ROGUE_ITEM_UP_PERCENT_PER_RANK,
	}};
}

bool RogueGame_ProtectWallBoost(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver) || !rogueRun.upgradeRanks[ROGUE_UPGRADE_WALL_INSURANCE] || driver->reserves <= 0)
	{
		return false;
	}
	u32 time = GAME_TRACKER->elapsedEventTime;
	if (rogueWallInsuranceUsed)
	{
		// Multiple collision callbacks, including consecutive frames of scraping, are one hit.
		if (time - rogueLastProtectedContact > (u32)GAME_TRACKER->elapsedTimeMS)
		{
			return false;
		}
	}
	else
	{
		rogueWallInsuranceUsed = true;
		driver->reserves = (driver->reserves + 3) / 4;
		driver->turbo_outsideTimer = SDL_min(driver->turbo_outsideTimer, driver->reserves);
	}
	rogueLastProtectedContact = time;
	return true;
}

int RogueGame_QueueCrateFruit(const struct Driver *driver, int fruit)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return fruit;
	}
	// The crate replaces the HUD queue. Loose fruit picked up afterward are appended.
	rogueCrateFruitPending = RogueRun_RollWumpaPickup(&rogueRun, &rogueWumpaPickupRng, SDL_min(fruit, 3));
	if (RogueGame_CanScore(driver))
	{
		RogueGame_AddPoints(RACE_POINTS_CRATES, ROGUE_POINTS_WUMPA_CRATE);
		RogueGame_RecordWumpaPickup(rogueCrateFruitPending);
	}
	return rogueCrateFruitPending;
}

int RogueGame_LaunchReserves(const struct Driver *driver, int reserves)
{
	if (!RogueGame_IsPlayerRacing(driver) || driver->KartStates.RevEngine.boolMaskGrab)
	{
		return reserves;
	}
	int64_t boosted = reserves + (int64_t)reserves * RogueRun_UpgradeEffects(&rogueRun).launchReservePercent / 100;
	int headroom = INT16_MAX - driver->reserves;
	return boosted < headroom ? (int)boosted : headroom;
}

struct RogueSpareBubble
{
	uint32_t chargesAtBirth;
	unsigned popFrame;
};

static bool RogueGame_SpareShieldReady(const struct Driver *driver)
{
	return RogueGame_IsPlayerRacing(driver) && rogueSpareShieldCharges > 0 &&
	       driver->kartState != KS_MASK_GRABBED && !(driver->actionsFlagSet & (ACTION_MASK_WEAPON | ACTION_RACE_FINISHED)) &&
	       driver->invincibleTimer == 0 && driver->instBubbleHold == NULL;
}

static void RogueGame_TickSpareBubble(struct Thread *th)
{
	struct Driver *driver = th->parentThread->object;
	struct Instance *bubble = th->inst;
	if (!RogueGame_IsPlayerRacing(driver) || (driver->actionsFlagSet & ACTION_RACE_FINISHED))
	{
		bubble->flags |= HIDE_MODEL;
		th->flags |= THREAD_FLAG_DEAD;
		return;
	}

	const s16 *scale;
	struct RogueSpareBubble *visual = th->object;
	if (visual->chargesAtBirth != rogueSpareShieldCharges)
	{
		if (visual->popFrame >= len(R231.shieldPopScale))
		{
			bubble->flags |= HIDE_MODEL;
			th->flags |= THREAD_FLAG_DEAD;
			return;
		}
		scale = R231.shieldPopScale[visual->popFrame++];
	}
	else
	{
		if (!RogueGame_SpareShieldReady(driver))
		{
			bubble->flags |= HIDE_MODEL;
			return;
		}
		scale = R231.shieldPulseScale[(u32)GAME_TRACKER->timer % len(R231.shieldPulseScale)];
	}
	bubble->flags &= ~HIDE_MODEL;
	bubble->matrix = driver->instSelf->matrix;
	CTR_MatrixSetRotIdentity(&bubble->matrix);
	bubble->scale.x = bubble->scale.z = scale[0];
	bubble->scale.y = scale[1];
}

static void RogueGame_AttachSpareBubble(struct Driver *driver)
{
	if (!rogueSpareShieldCharges || !LOAD_IsOpen_RacingOrBattle())
	{
		return;
	}
	struct Thread *kart = driver->instSelf->thread;
	for (struct Thread *child = kart->childThread; child; child = child->siblingThread)
	{
		if (child->funcThTick == RogueGame_TickSpareBubble && !(child->flags & THREAD_FLAG_DEAD))
		{
			return;
		}
	}
	// Only a held shield belongs in instBubbleHold. This child owns the visual.
	struct Instance *bubble = INSTANCE_BirthWithThread(DYNAMIC_SHIELD_GREEN, "spare_shield", SMALL, OTHER,
	                                                  RogueGame_TickSpareBubble, sizeof(struct RogueSpareBubble), kart);
	if (bubble)
	{
		bubble->thread->flags |= THREAD_FLAG_DISABLE_COLLISION;
		bubble->thread->funcThDestroy = PROC_DestroyInstance;
		struct RogueSpareBubble *visual = bubble->thread->object;
		*visual = (struct RogueSpareBubble){.chargesAtBirth = rogueSpareShieldCharges};
		RogueGame_TickSpareBubble(bubble->thread);
	}
}

bool RogueGame_BlockItemHit(const struct Driver *driver)
{
	if (!RogueGame_SpareShieldReady(driver))
	{
		return false;
	}
	rogueSpareShieldCharges--;
	return true;
}

void RogueGame_OnDamage(const struct Driver *driver)
{
	if (RogueGame_IsPlayerRacing(driver))
	{
		rogueCleanLap = false;
	}
}

static bool RogueGame_AllInResourcesReady(struct Driver *driver)
{
	struct GameTracker *gt = GAME_TRACKER;
	bool good = VehPickupItem_MaskBoolGoodGuy(driver);
	// Reserve room for a fresh mask, its beam and the orb before charging the bank.
	return driver->instSelf && LOAD_IsOpen_RacingOrBattle() && gt->modelPtr[good ? STATIC_AKUAKU : STATIC_UKAUKA] &&
	       gt->modelPtr[good ? STATIC_AKUBEAM : STATIC_UKABEAM] && gt->modelPtr[DYNAMIC_WARPBALL] &&
	       gt->JitPools.instance.free.count >= 3 && gt->JitPools.thread.free.count >= 2 &&
	       gt->JitPools.smallStack.free.first && gt->JitPools.mediumStack.free.first;
}

static void RogueGame_ActivateAllIn(struct Driver *driver)
{
	struct RogueRun next = rogueRun;
	if (!RogueRun_UseAllIn(&next) || !RogueGame_AllInResourcesReady(driver))
	{
		return;
	}
	if (roguePersistentRun)
	{
		rogueSaveFailed = !RogueGame_SaveCurrentGrid(&next);
		if (rogueSaveFailed)
		{
			return;
		}
	}
	rogueRun = next;
	struct MaskHeadWeapon *mask = VehPickupItem_MaskUseWeapon(driver, true);
	if (mask != NULL)
	{
		mask->rot.z &= ~MASK_HEAD_ROT_WORLD_SPACE;
		driver->actionsFlagSet |= ACTION_MASK_WEAPON;
	}
	VehPickupItem_ShootNow(driver, HELD_ITEM_WARPBALL, TRACKER_FLAG_ALL_IN_ORB);
	VehPickupItem_ShootNow(driver, HELD_ITEM_CLOCK, 0);
	if (driver->reserves <= 0 || driver->fireSpeedCap < driver->const_SingleTurboSpeed)
	{
		driver->fireSpeedCap = driver->const_SingleTurboSpeed;
	}
	driver->reserves = INT16_MAX;
}

void RogueGame_UpdateMidraceRewards(struct Driver *driver)
{
	if (driver == NULL || !RogueGame_IsPlayerRacing(driver) || GAME_TRACKER->trafficLightsTimer > 0 ||
	    (driver->actionsFlagSet & ACTION_RACE_FINISHED) != 0)
	{
		return;
	}
	RogueGame_AttachSpareBubble(driver);
	if ((GAMEPADS->gamepad[0].buttonsTapped & BTN_R3) != 0 &&
	    (GAME_TRACKER->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)) == 0)
	{
		RogueGame_ActivateAllIn(driver);
	}
	if (rogueMidraceRewardsChecked || (driver->actionsFlagSet & ACTION_BEHIND_START_LINE) != 0)
	{
		return;
	}

	// Lap progress is stored in eighth-units. Use the validated checkpoint
	// distance so a start-line wrap does not count as reaching halfway.
	s32 distance = driver->distanceToFinish_checkpoint;
	if (distance <= 0 || distance > GAME_TRACKER->trackLength_x_numLaps_x_8 / 2)
	{
		return;
	}
	rogueMidraceRewardsChecked = true;

	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (rogueCleanLap && effects.cleanLapReserves > 0)
	{
		int headroom = INT16_MAX - driver->reserves;
		int reserves = effects.cleanLapReserves < headroom ? effects.cleanLapReserves : headroom;
		if (reserves > 0)
		{
			VehFire_Increment(driver, reserves, 0, 0x180);
		}
	}
	unsigned racers = RogueGame_OpponentCount() + 1;
	if (effects.comebackTurbo && driver->driverRank >= (int)(racers / 2) && driver->driverRank < (int)racers)
	{
		RogueGame_GiveTurbo(driver);
	}
}

void RogueGame_ApplyStart(struct Driver *driver)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return;
	}
	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	rogueHitVictims = 0;
	rogueCrateFruitPending = 0;
	rogueWumpaPickupRng = rogueRun.seed ^ (UINT32_C(0x78a53e29) * (uint32_t)RogueRun_RaceNumber(&rogueRun));
	rogueExtraDriftAttempts = 0;
	rogueBoxRoll = false;
	rogueRaceItemHits = 0;
	rogueRaceRescues = 0;
	rogueCleanLap = true;
	rogueGridPoints = rogueRun.points;
	memset(&rogueRaceEarnings, 0, sizeof(rogueRaceEarnings));
	memset(roguePointPopups, 0, sizeof(roguePointPopups));
	rogueNextPointPopup = 0;
	rogueComboCount = 0;
	rogueComboTotal = 0;
	rogueComboAnchor.valid = false;
	rogueOnBoostPad = false;
	rogueStartBoostScored = false;
	rogueMidraceRewardsChecked = false;
	rogueSpareShieldCharges = effects.spareShieldCharges;
	RogueGame_AttachSpareBubble(driver);
	rogueWallInsuranceUsed = false;
	rogueRecovered = false;
	driver->numWumpas = effects.startingWumpa;
	rogueRaceEarnings.wumpa[RACE_WUMPA_START] = driver->numWumpas;
	if (effects.startingTurbo)
	{
		RogueGame_GiveTurbo(driver);
	}
	printf("[CTR Run] Race %d start, %d Wumpa\n", GAME_TRACKER->levelID, driver->numWumpas);
	fflush(stdout);
}

static void RogueGame_Exit(void)
{
	if (rogueSkinsDirty) RogueGame_SyncSkins();
	rogueDailyRun = false;
	rogueDailyAttempt = (struct DailyReply){0};
	RogueRun_Reset(&rogueRun);
	GhostTape_Destroy();
	memcpy(GAME_CHARACTER_IDS, rogueOriginalCharacters, sizeof(rogueOriginalCharacters));
	memcpy(AH_KART_SPAWN_ORDER, rogueOriginalSpawnOrder, sizeof(rogueOriginalSpawnOrder));
	GAME_TRACKER->arcadeDifficulty = rogueOriginalArcadeDifficulty;
	GAME_TRACKER->numLaps = rogueOriginalLapCount;
	GAME_TRACKER->numPlyrNextGame = rogueOriginalPlayerCount;
	GAME_TRACKER->gameMode1 &= ~PAUSE_1;
	GAME_MAIN_MENU_STATE = MAIN_MENU_TITLE;
	GAME_ADD_CONFIG_0 |= MAIN_MENU;
	GAME_REMOVE_CONFIG_0 |= ARCADE_MODE | ADVENTURE_BOSS;
	MainRaceTrack_RequestLoad(MAIN_MENU_LEVEL);
}

static void RogueGame_DrawLine(char *text, int y, int font, int color)
{
	DecalFont_DrawLine(text, SCREEN_WIDTH / 2, y, font, JUSTIFY_CENTER | color);
}

static void RogueGame_DrawUnlock(int y)
{
	if (!rogueRaceSkinUnlocks) return;
	unsigned count = 0;
	for (unsigned skin = 1; skin < ROGUE_SKIN_COUNT; skin++)
		count += (rogueRaceSkinUnlocks >> skin) & 1u;
	unsigned index = (GAME_TRACKER->msInThisLEV / 1500u) % count;
	unsigned skin;
	for (skin = 1; skin < ROGUE_SKIN_COUNT; skin++)
	{
		if ((rogueRaceSkinUnlocks & (1u << skin)) && index-- == 0) break;
	}
	char text[48];
	snprintf(text, sizeof(text), "%s SKIN %s", rogueSkinNames[skin], rogueSkinFileFailed ? "- SAVE FAILED" : "UNLOCKED!!");
	int color = !rogueSkinFileFailed && (GAME_TRACKER->timer & 4) ? WHITE : ORANGE;
	RogueGame_DrawLine(text, y, FONT_SMALL, color);
}

static int RogueGame_ComboColor(unsigned count, uint32_t now)
{
	static const int rainbow[] = {RED, ORANGE, PLAYER_YELLOW, LIME_GREEN, POLAR_CYAN, BLUE, PURA_VIOLET};
	if (count >= 50) return rainbow[(now / 80) % len(rainbow)];
	if (count >= 40) return LIME_GREEN;
	if (count >= 30) return N_GIN_PURPLE;
	if (count >= 20) return PINK;
	if (count >= 10) return RED;
	return ORANGE;
}

static int RogueGame_ComboExhaustColor(void)
{
	if (rogueRun.phase != ROGUE_RACE || rogueComboCount < 3) return -1;
	unsigned latest = (rogueNextPointPopup + ROGUE_POINT_HISTORY - 1) % ROGUE_POINT_HISTORY;
	uint32_t now = GAME_TRACKER->msInThisLEV;
	if (!roguePointPopups[latest].points || now - roguePointPopups[latest].startMs >= ROGUE_POINT_COMBO_POPUP_MS)
		return -1;
	return RogueGame_ComboColor(rogueComboCount, now);
}

static void RogueGame_DrawComboPopup(int x, int y, uint32_t now, unsigned count, uint64_t points)
{
	uint32_t elapsed = now - rogueComboAnchor.lastMs;
	float dx = x - rogueComboAnchor.x, dy = y - rogueComboAnchor.y;
	if (!rogueComboAnchor.valid || elapsed > 120 || dx * dx + dy * dy > 64 * 64)
	{
		rogueComboAnchor.x = (float)x;
		rogueComboAnchor.y = (float)y;
	}
	else
	{
		// Ignore tiny camera and kart motion while following larger movement.
		float weight = elapsed / (elapsed + 65.0f);
		if (dx < -2.0f || dx > 2.0f) rogueComboAnchor.x += dx * weight;
		if (dy < -2.0f || dy > 2.0f) rogueComboAnchor.y += dy * weight;
	}
	rogueComboAnchor.lastMs = now;
	rogueComboAnchor.valid = true;

	char label[20], value[24];
	snprintf(label, sizeof(label), "COMBO: %u", count);
	snprintf(value, sizeof(value), "+%llu", (unsigned long long)points);
	// Keep the separator fixed when the count or score gains or loses digits.
	enum { GAP = 8, LEFT_MARGIN = 144, RIGHT_MARGIN = 116 };
	int leftMargin = SDL_max(LEFT_MARGIN, DecalFont_GetLineWidth(label, FONT_SMALL) + GAP + 2);
	int rightMargin = SDL_max(RIGHT_MARGIN, DecalFont_GetLineWidth(value, FONT_SMALL) + GAP + 2);
	int center = SDL_clamp((int)(rogueComboAnchor.x + 0.5f), leftMargin, SCREEN_WIDTH - rightMargin);
	int baseline = SDL_clamp((int)(rogueComboAnchor.y + 0.5f), 2, SCREEN_HEIGHT - 10);
	int color = RogueGame_ComboColor(count, now);
	DecalFont_DrawLine(label, center - GAP, baseline, FONT_SMALL, JUSTIFY_RIGHT | color);
	DecalFont_DrawLine(value, center + GAP, baseline, FONT_SMALL, color);
}

void RogueGame_DrawPointPopups(bool mirrored)
{
	struct GameTracker *gt = GAME_TRACKER;
	const struct Driver *player = gt->drivers[0];
	if (!RogueGame_IsActive() || GAME_LOADING_STAGE != LOAD_IDLE || (gt->gameMode1 & PAUSE_ALL) ||
	    rogueRun.phase == ROGUE_REWARD || !player || !player->instSelf || !gt->pushBuffer_UI.ptrOT)
		return;

	unsigned latest = (rogueNextPointPopup + ROGUE_POINT_HISTORY - 1) % ROGUE_POINT_HISTORY;
	uint32_t now = gt->msInThisLEV;
	unsigned latestAge = now - roguePointPopups[latest].startMs;
	if (!roguePointPopups[latest].points || latestAge >= ROGUE_POINT_COMBO_POPUP_MS)
	{
		rogueComboAnchor.valid = false;
		return;
	}

	bool combo = rogueComboCount >= 3;
	if (!combo) rogueComboAnchor.valid = false;
	unsigned lifetime = combo ? ROGUE_POINT_COMBO_POPUP_MS : ROGUE_POINT_POPUP_MS;
	if (latestAge >= lifetime)
		return;

	struct PushBuffer *pb = &gt->pushBuffer[0];
	SVec4 pos = {
	    player->instSelf->matrix.t[0], player->instSelf->matrix.t[1] + 104, player->instSelf->matrix.t[2], 0
	};
	union { u32 packed; s16 coords[2]; } screen;
	int depth;
	PushBuffer_SetPsyqGeom(pb);
	CTR_GteSetRotMatrix(&pb->matrix_ViewProj);
	CTR_GteSetTransMatrix(&pb->matrix_ViewProj);
	CTR_GteLoadPositionV0(&pos);
	gte_rtps();
	CTR_GteStorePositionXY(screen.coords);
	gte_stsz(&depth);
	if (depth < 72)
		return;

	int x = pb->rect.x + (mirrored ? pb->rect.w - 1 - screen.coords[0] : screen.coords[0]);
	int y = pb->rect.y + screen.coords[1] - 6;
	if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT)
		return;

	if (combo)
	{
		RogueGame_DrawComboPopup(x, y, now, rogueComboCount, rogueComboTotal);
		return;
	}

	for (unsigned i = 0; i < ROGUE_POINT_POPUPS; i++)
	{
		const struct RoguePointPopup *popup = &roguePointPopups[(latest + ROGUE_POINT_HISTORY - i) % ROGUE_POINT_HISTORY];
		uint32_t age = now - popup->startMs;
		if (!popup->points || age >= lifetime)
			break;
		int textY = y - (int)i * 10 - (int)(age / 250);
		if (textY < 2)
			break;
		char text[24];
		snprintf(text, sizeof(text), "+%llu", (unsigned long long)popup->points);
		int halfWidth = (DecalFont_GetLineWidth(text, FONT_SMALL) + 1) / 2;
		int textX = SDL_clamp(x, halfWidth + 2, SCREEN_WIDTH - halfWidth - 2);
		DecalFont_DrawLine(text, textX, textY, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
	}
}

void RogueGame_DrawRaceHUD(struct Driver *driver, int x, int y)
{
	if (!RogueGame_IsPlayerRacing(driver))
	{
		return;
	}
	enum { METER_WIDTH = 55, METER_HEIGHT = 7, FULL_MS = 5000 };
	bool unlimited = RogueGame_HasUnlimitedBoost();
	int reserves = driver->reserves > 0 ? driver->reserves : 0;
	int fill = unlimited || reserves >= FULL_MS ? METER_WIDTH : METER_WIDTH * reserves / FULL_MS;
	int left = x - 49 - 8 - METER_WIDTH;
	RECT box = {left, y - METER_HEIGHT, METER_WIDTH, METER_HEIGHT};
	RECT bar = {left, y - METER_HEIGHT, fill, METER_HEIGHT};
	Color border = {0, 0, 0, 0};
	Color background = {50, 55, 63, 0};
	Color active = {71, 206, 255, 0};
	struct PrimMem *prim = &GAME_TRACKER->backBuffer->primMem;
	u32 *ot = GAME_TRACKER->pushBuffer_UI.ptrOT;
	CTR_Box_DrawWireBox(&box, &border, ot, prim);
	if (fill > 0)
	{
		CTR_Box_DrawSolidBox(&bar, &active, ot, prim);
	}
	CTR_Box_DrawSolidBox(&box, &background, ot, prim);

	struct GameTracker *gt = GAME_TRACKER;
	if (GAME_LOADING_STAGE != LOAD_IDLE || gt->trafficLightsTimer > 0 || (gt->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)))
	{
		return;
	}
	if (RogueGame_RacingEvent(ROGUE_EVENT_NO_CUTTING_CORNERS) && gt->elapsedEventTime < rogueShortcutNoticeUntil)
		DecalFont_DrawLine("SHORTCUT TAKEN - BANK EMPTIED", SCREEN_WIDTH / 2, 42, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
	const int labelY = SCREEN_HEIGHT - 9;
	if (rogueRun.upgradeRanks[ROGUE_UPGRADE_ALL_IN])
	{
		bool ready = RogueRun_CanUseAllIn(&rogueRun) && RogueGame_AllInResourcesReady(driver);
		char *prompt = Platform_InputHasGamepad(0) ? "R3: ALL IN" : "R BRACKET: ALL IN";
		int color = ready ? ((gt->msInThisLEV / 180) & 1 ? WHITE : ORANGE) : GRAY;
		DecalFont_DrawLine(prompt, 88, labelY, FONT_SMALL, color);
	}
}

enum { ROGUE_PAUSE_RESUME, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_SAVE };
static struct MenuRow roguePauseRows[] = {
    {LNG_RESUME, ROGUE_PAUSE_SAVE, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_RESUME, ROGUE_PAUSE_RESUME},
    {0, ROGUE_PAUSE_RESUME, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_STATUS},
    {LNG_OPTIONS, ROGUE_PAUSE_STATUS, ROGUE_PAUSE_SAVE, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_OPTIONS},
    {0, ROGUE_PAUSE_OPTIONS, ROGUE_PAUSE_RESUME, ROGUE_PAUSE_SAVE, ROGUE_PAUSE_SAVE},
    {RECTMENU_STRING_NONE},
};
static struct RectMenu roguePauseMenu;
static struct MenuRow rogueUpgradePanelRows[] = {{0, 0, 0, 0, 0}, {-1, 0, 0, 0, 0}};

static void RogueGame_DrawStatusEffect(char *label, char *value, int y, int color)
{
	DecalFont_DrawLine(label, 38, y, FONT_SMALL, WHITE);
	DecalFont_DrawLine(value, SCREEN_WIDTH - 38, y, FONT_SMALL, JUSTIFY_RIGHT | color);
}

enum { ROGUE_UPGRADES_PER_PAGE = 9 };
static unsigned rogueStatusPage;

static unsigned RogueGame_UpgradePageCount(void)
{
	unsigned active = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		active += rogueRun.upgradeRanks[i] != 0;
	}
	return active == 0 ? 1 : (active + ROGUE_UPGRADES_PER_PAGE - 1) / ROGUE_UPGRADES_PER_PAGE;
}

static unsigned RogueGame_SwitchPage(unsigned page, unsigned pages, u32 pressed)
{
	if (pressed & BTN_LEFT)
	{
		return (page + pages - 1) % pages;
	}
	if (pressed & BTN_RIGHT)
	{
		return (page + 1) % pages;
	}
	return page;
}

static void RogueGame_DrawUpgradePage(unsigned page)
{
	unsigned skip = page * ROGUE_UPGRADES_PER_PAGE;
	unsigned shown = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT && shown < ROGUE_UPGRADES_PER_PAGE; i++)
	{
		uint32_t rank = rogueRun.upgradeRanks[i];
		if (rank == 0)
		{
			continue;
		}
		if (skip > 0)
		{
			skip--;
			continue;
		}
		char label[56];
		snprintf(label, sizeof(label), "%s", RogueUpgrades[i].name);
		if (RogueUpgrades[i].repeatable)
		{
			snprintf(label, sizeof(label), "%s X%lu", RogueUpgrades[i].name, (unsigned long)rank);
		}
		RogueGame_DrawLine(label, 57 + 13 * shown++, FONT_SMALL, WHITE);
	}
	if (shown == 0)
	{
		RogueGame_DrawLine("NO REWARDS EARNED", 99, FONT_SMALL, WHITE);
	}
}

static void RogueGame_StatusNumber(char *label, int64_t amount, char *suffix, int y)
{
	char value[32];
	snprintf(value, sizeof(value), "%lld%s", (long long)amount, suffix);
	RogueGame_DrawStatusEffect(label, value, y, amount > 0 ? ORANGE : WHITE);
}

static void RogueGame_UpgradePanelMenu(struct RectMenu *menu)
{
	if (menu->funcState == RECTMENU_FUNC_STATE_INPUT)
	{
		GAME_DESIRED_MENU = &roguePauseMenu;
		return;
	}
	unsigned pages = 3 + RogueGame_UpgradePageCount();
	rogueStatusPage = RogueGame_SwitchPage(rogueStatusPage, pages, GAMEPADS->gamepad[0].buttonsTapped);
	char *cosmetic = RogueGame_ComboCosmeticName();
	RogueGame_DrawLine(cosmetic ? "COMBO EVENT STATUS" : "STATUS", 15, FONT_BIG, ORANGE);
	char *event = RogueGame_RaceEventName();
	if (cosmetic)
	{
		RogueGame_DrawComboNames(SCREEN_WIDTH / 2, 30, ORANGE);
	}
	else if (event != NULL)
	{
		RogueGame_DrawLine(event, 33, FONT_SMALL, ORANGE);
	}
	char pageLabel[30];
	snprintf(pageLabel, sizeof(pageLabel), "%u / %u", rogueStatusPage + 1, pages);
	DecalFont_DrawLine(pageLabel, SCREEN_WIDTH - 38, 20, FONT_SMALL, JUSTIFY_RIGHT | WHITE);

	struct RogueEffects effects = RogueRun_UpgradeEffects(&rogueRun);
	if (rogueStatusPage == 0)
	{
		RogueGame_DrawLine("BOOST AND DIFFICULTY", cosmetic ? 52 : 43, FONT_SMALL, ORANGE);
		RogueGame_StatusNumber("RIVAL TIER", RogueRun_DifficultyTier(&rogueRun) + 1, " / 4", 64);
		char rivals[64] = "";
		size_t rivalTextLength = 0;
		if (rogueRun.event == ROGUE_EVENT_THE_SWEATS)
		{
			snprintf(rivals, sizeof(rivals), "3 PENTA / 4 OXIDE");
		}
		else
		{
			for (unsigned id = 1; id <= RogueGame_OpponentCount(); id++)
			{
				if (!RogueGame_IsRivalDriver(id) || rivalTextLength >= sizeof(rivals))
					continue;
				int name = GAME_CHARACTER_METADATA[GAME_CHARACTER_IDS[id]].name_LNG_long;
				rivalTextLength += snprintf(rivals + rivalTextLength, sizeof(rivals) - rivalTextLength,
				                            "%s%s", rivalTextLength == 0 ? "" : " / ", GAME_LANGUAGE_STRINGS[name]);
			}
		}
		RogueGame_DrawStatusEffect("RIVALS", rivals[0] != '\0' ? rivals : "NONE", 78, WHITE);
		RogueGame_DrawStatusEffect("RIVAL BOUNTY", effects.extraBotDifficulty > 0 ? "ACTIVE" : "OFF", 92,
		                           effects.extraBotDifficulty > 0 ? ORANGE : WHITE);
		RogueGame_StatusNumber("BOOST RESERVES", effects.extraReservePercent, "% EXTRA", 106);
		RogueGame_StatusNumber("BOOST PADS", effects.extraReservePercent + effects.padReservePercent, "% EXTRA", 120);
		RogueGame_StatusNumber("DRIFT AND LANDING", effects.extraReservePercent + effects.driftReservePercent, "% EXTRA", 134);
		int64_t launchTotal = effects.extraReservePercent + effects.launchReservePercent +
		                      (int64_t)effects.extraReservePercent * effects.launchReservePercent / 100;
		RogueGame_StatusNumber("STARTING LINE BOOST", launchTotal, "% EXTRA", 148);
		if (effects.extraTechniqueFire > 0)
		{
			RogueGame_DrawStatusEffect("DRIFT AND LANDING FIRE", "STRONGER", 162, ORANGE);
		}
		if (rogueRun.upgradeRanks[ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER])
			RogueGame_StatusNumber("EXTRA TURBOS PER SLIDE", rogueRun.upgradeRanks[ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER], "", 175);
	}
	else if (rogueStatusPage == 1)
	{
		RogueGame_DrawLine("WUMPA AND ITEMS", cosmetic ? 52 : 43, FONT_SMALL, ORANGE);
		char fruit[24];
		snprintf(fruit, sizeof(fruit), "%d / %u", effects.startingWumpa, RogueRun_WumpaCapacity(&rogueRun));
		RogueGame_DrawStatusEffect("STARTING WUMPA / CAPACITY", fruit, 64, WHITE);
		RogueGame_DrawStatusEffect("STARTING TURBO", effects.startingTurbo ? "ACTIVE" : "OFF", 78, effects.startingTurbo ? ORANGE : WHITE);
		RogueGame_StatusNumber("EXTRA WUMPA PER PICKUP", effects.extraPickupWumpa, "", 92);
		RogueGame_StatusNumber("WUMPA PER ITEM HIT", effects.wumpaPerItemHit, "", 106);
		RogueGame_StatusNumber("RESERVES PER ITEM HIT", effects.reservesPerItemHit, "", 120);
		RogueGame_StatusNumber("BOMB AND TRAP SIZE", effects.extraItemSizePercent, "% LARGER", 134);
		RogueGame_DrawStatusEffect("WUMPA ON FALLS", effects.keepWumpaOnFalls ? "NO LOSS" : "STOCK PENALTY", 148,
		                           effects.keepWumpaOnFalls ? ORANGE : WHITE);
		RogueGame_StatusNumber("WUMPA BANK", rogueRun.wumpaBank, "", 162);
		if (rogueRun.upgradeRanks[ROGUE_UPGRADE_MASK_UP])
			RogueGame_StatusNumber("BONUS MASK CHANCE", SDL_min(rogueRun.upgradeRanks[ROGUE_UPGRADE_MASK_UP] * ROGUE_MASK_UP_PERCENT_PER_RANK,
			                                                 ROGUE_MASK_UP_MAX_BONUS), "%", 175);
	}
	else if (rogueStatusPage == 2)
	{
		RogueGame_DrawLine("KART STATS AND PERKS", cosmetic ? 52 : 43, FONT_SMALL, ORANGE);
		RogueGame_StatusNumber("ACCELERATION", effects.accelerationPercent, "% EXTRA", 64);
		RogueGame_StatusNumber("HANDLING", effects.handlingPercent, "% EXTRA", 78);
		char speedBonuses[32];
		snprintf(speedBonuses, sizeof(speedBonuses), "+%d%% / +%d%%", effects.topSpeedPercent, effects.boostSpeedPercent);
		RogueGame_DrawStatusEffect("TOP SPEED / BOOST CAPS", speedBonuses, 92, effects.topSpeedPercent > 0 ? ORANGE : WHITE);
		RogueGame_StatusNumber("RIVAL BOUNTY WUMPA", effects.finishWumpaBonus, " PER FINISH", 106);
		RogueGame_StatusNumber("EXTRA LIFE", rogueRun.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE], "", 120);
		RogueGame_StatusNumber("WUMPA PER ITEM BOX", rogueRun.upgradeRanks[ROGUE_UPGRADE_CRATE_DIVIDEND], "", 134);
		if (rogueRun.upgradeRanks[ROGUE_UPGRADE_WALL_INSURANCE])
		{
			RogueGame_DrawStatusEffect(RogueUpgrades[ROGUE_UPGRADE_WALL_INSURANCE].name, rogueWallInsuranceUsed ? "USED" : "READY", 148, rogueWallInsuranceUsed ? WHITE : ORANGE);
		}
		if (rogueRun.upgradeRanks[ROGUE_UPGRADE_ALL_IN])
		{
			char *state = "R3   10 WUMPA";
			if (RogueGame_IsOldTimes())
			{
				state = "BOMBS ONLY";
			}
			else if (rogueRun.allInCooldown == ROGUE_ALL_IN_INTERVAL)
			{
				state = "USED THIS RACE";
			}
			else if (rogueRun.allInCooldown)
			{
				state = "READY NEXT RACE";
			}
			else if (rogueRun.wumpaBank < ROGUE_ALL_IN_COST)
			{
				state = "NEED 10 WUMPA";
			}
			else if (rogueSaveFailed)
			{
				state = "SAVE FAILED   R3 TO RETRY";
			}
			RogueGame_DrawStatusEffect("ALL IN", state, 162, ORANGE);
		}
		if (effects.spareShieldCharges)
		{
			char charges[32];
			snprintf(charges, sizeof(charges), "%u / %u", rogueSpareShieldCharges, effects.spareShieldCharges);
			RogueGame_DrawStatusEffect("SPARE SHIELD CHARGES", charges, 175, rogueSpareShieldCharges ? ORANGE : WHITE);
		}
	}
	else
	{
		if (!cosmetic) RogueGame_DrawLine("ACTIVE UPGRADES", 43, FONT_SMALL, ORANGE);
		RogueGame_DrawUpgradePage(rogueStatusPage - 3);
	}
	RogueGame_DrawLine("LEFT / RIGHT FOR PAGES   CONFIRM OR BACK TO RETURN", 185, FONT_SMALL, WHITE);
	RECT panel = {24, 10, SCREEN_WIDTH - 48, SCREEN_HEIGHT - 20};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
}

static struct RectMenu rogueUpgradePanel = {
    .stringIndexTitle = RECTMENU_STRING_NONE,
    .state = EXECUTE_FUNCPTR | INVISIBLE,
    .rows = rogueUpgradePanelRows,
    .funcPtr = RogueGame_UpgradePanelMenu,
};

static void RogueGame_PauseMenuProc(struct RectMenu *menu)
{
	if (menu->funcState == RECTMENU_FUNC_STATE_INPUT && GAME_TRACKER->cooldownfromPauseUntilUnpause == 0)
	{
		if (menu->rowSelected == ROGUE_PAUSE_STATUS)
		{
			rogueStatusPage = 0;
			GAME_DESIRED_MENU = &rogueUpgradePanel;
			return;
		}
		if (menu->rowSelected == ROGUE_PAUSE_SAVE)
		{
			rogueSaveFailed = !rogueDailyRun && !RogueGame_SaveCurrentGrid(&rogueRun);
			if (!rogueSaveFailed)
			{
				RECTMENU_Hide(menu);
				RogueGame_Exit();
			}
			return;
		}
	}
	MainFreeze_MenuPtrDefault(menu);
}

struct RectMenu *RogueGame_PauseMenu(void)
{
	roguePauseMenu = data.menuArcadeRace;
	roguePauseMenu.rows = roguePauseRows;
	roguePauseMenu.funcPtr = RogueGame_PauseMenuProc;
	return &roguePauseMenu;
}

static struct MenuRow rogueTitleRows[len(D230.rowsMainMenuWithScrapbook) + 1];
static unsigned rogueTitleRowIndex;
static enum { ROGUE_TITLE_CLOSED, ROGUE_TITLE_RUNS, ROGUE_TITLE_SEED, ROGUE_TITLE_RACERS, ROGUE_TITLE_SCORES, ROGUE_TITLE_DAILY } rogueTitlePage;
enum { RUN_MENU_NEW, RUN_MENU_SEED, RUN_MENU_RESUME, RUN_MENU_SCORES, RUN_MENU_DAILY, RUN_MENU_COUNT };
static struct MenuRow rogueRunRows[RUN_MENU_COUNT + 1] = {[RUN_MENU_COUNT] = {RECTMENU_STRING_NONE}};
static char *const rogueRunLabels[] = {"NEW RUN", "ENTER SEED", "RESUME RUN", "HIGH SCORES", "DAILY RUN"};
static unsigned rogueTitleChoice;
static bool rogueHasSave;
static struct RogueRun rogueSavedRun;
// One extra digit lets an out-of-range entry stay visible until corrected.
static char rogueSeedDigits[12];
static unsigned rogueSeedKey;
static bool rogueSeedSubmit;

static int RogueGame_ScoreInitialsColor(unsigned character, bool highlighted)
{
	return highlighted && (GAME_TRACKER->timer & 2) ? WHITE : CRASH_BLUE + character;
}

static void RogueGame_DrawScoreBoard(struct RogueScores *scores, char *title, bool readable, unsigned highlight, char *footer, u32 pressed, bool showPoints)
{
	RogueGame_DrawLine(title, 23, FONT_BIG, ORANGE);
	if (!readable || scores->count == 0)
	{
		RogueGame_DrawLine(readable ? "NO SCORES YET" : "COULD NOT LOAD HIGH SCORES", 103, FONT_SMALL, WHITE);
	}
	else
	{
		unsigned pages = (scores->count + ROGUE_RECORDS_PER_PAGE - 1) / ROGUE_RECORDS_PER_PAGE;
		rogueRecordPage = RogueGame_SwitchPage(rogueRecordPage % pages, pages, pressed);
		if (pages > 1)
		{
			char page[16];
			snprintf(page, sizeof(page), "L/R %u/%u", rogueRecordPage + 1, pages);
			DecalFont_DrawLine(page, 461, 26, FONT_SMALL, JUSTIFY_RIGHT | PERIWINKLE);
		}
		DecalFont_DrawLine("RK", 73, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		if (!showPoints) DecalFont_DrawLine("RACER", 124, 48, FONT_SMALL, ORANGE);
		int winsX = showPoints ? 219 : 297;
		int timeX = showPoints ? 350 : 461;
		DecalFont_DrawLine("WINS", winsX, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		DecalFont_DrawLine("TIME", timeX, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		if (showPoints) DecalFont_DrawLine("POINTS", 461, 48, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		unsigned first = rogueRecordPage * ROGUE_RECORDS_PER_PAGE;
		Color tint = {128, 128, 128, 0};
		Color shade = {0, 0, 0, 0};
		for (unsigned i = first; i < scores->count && i < first + ROGUE_RECORDS_PER_PAGE; i++)
		{
			struct RogueScore *entry = &scores->entries[i];
			int y = 58 + 23 * (i - first);
			int color = i == highlight ? ORANGE : WHITE;
			char value[32];
			snprintf(value, sizeof(value), "%u", i + 1);
			DecalFont_DrawLine(value, 73, y + 3, FONT_CREDITS, JUSTIFY_RIGHT | color);
			struct Icon *portrait = GAME_TRACKER->ptrIcons[GAME_CHARACTER_METADATA[entry->character].iconID];
			RECTMENU_DrawPolyGT4(portrait, 85, y + 1, &GAME_TRACKER->backBuffer->primMem, GAME_TRACKER->pushBuffer_UI.ptrOT,
			                     tint, tint, tint, tint, TRANS_50_DECAL, FP(0.875));
			int nameColor = RogueGame_ScoreInitialsColor(entry->character, i == highlight);
			DecalFont_DrawLine(entry->initials, 124, y, FONT_CREDITS, nameColor);
			int name = GAME_CHARACTER_METADATA[entry->character].name_LNG_short;
			DecalFont_DrawLine(GAME_LANGUAGE_STRINGS[name], 124, y + 14, FONT_SMALL, WHITE);
			bool widePoints = false;
			if (showPoints)
			{
				if (entry->hasPoints) snprintf(value, sizeof(value), "%llu", (unsigned long long)entry->points);
				else snprintf(value, sizeof(value), "-");
				widePoints = DecalFont_GetLineWidth(value, FONT_SMALL) > 461 - timeX - 6;
				DecalFont_DrawLine(value, 461, y + 2, FONT_SMALL, JUSTIFY_RIGHT | color);
			}
			// A wide score uses the first line on its own; keep the full value visible.
			int statsY = y + (widePoints ? 14 : 2);
			snprintf(value, sizeof(value), "%lu", (unsigned long)entry->wins);
			DecalFont_DrawLine(value, widePoints ? 325 : winsX, statsY, FONT_SMALL, JUSTIFY_RIGHT | color);
			uint64_t time = entry->winningTimeMs / 1000;
			snprintf(value, sizeof(value), "%llu:%02u.%03u", (unsigned long long)(time / 60), (unsigned)(time % 60),
			         (unsigned)(entry->winningTimeMs % 1000));
			DecalFont_DrawLine(value, widePoints ? 461 : timeX, statsY, FONT_SMALL, JUSTIFY_RIGHT | color);
			RECT row = {44, y, SCREEN_WIDTH - 88, 22};
			CTR_Box_DrawClearBox(&row, i == highlight ? &GAME_MENU_HIGHLIGHT : &shade, i == highlight ? TRANS_50_DECAL : 0,
			                     GAME_TRACKER->pushBuffer_UI.ptrOT, &GAME_TRACKER->backBuffer->primMem);
		}
	}
	RogueGame_DrawLine(footer, 186, FONT_SMALL, WHITE);
}

static char *RogueGame_DailyError(enum DailyStatus status)
{
	switch (status)
	{
	case DAILY_UNCONFIGURED: return "SET THE HOST IN CTR-RUN-SERVER.TXT";
	case DAILY_EXPIRED: return "THIS UTC DAY HAS ENDED";
	case DAILY_REJECTED: return "THE SERVER DECLINED THIS SCORE";
	default: return "COULD NOT REACH THE DAILY BOARD";
	}
}

static void RogueGame_FetchDaily(void)
{
	rogueRecordPage = 0;
	rogueDailyPage = DAILY_FETCHING;
	Daily_Request(DAILY_BOARD, NULL, NULL, NULL);
}

static void RogueGame_SelectNewRacer(void)
{
	RogueGame_SyncSkins();
	rogueSkinRacer = roguePreviewModel = -1;
	RogueGame_CaptureRaceSettings();
	GAME_TRACKER->numPlyrNextGame = 1;
	rogueSelectedEngine = ROGUE_ENGINE_STOCK;
	rogueTitlePage = ROGUE_TITLE_RACERS;
}

static void RogueGame_EditSeed(int digit)
{
	size_t n = strlen(rogueSeedDigits);
	if (digit < 0)
	{
		if (n) rogueSeedDigits[n - 1] = '\0';
		return;
	}
	if (n == 1 && rogueSeedDigits[0] == '0') n = 0;
	if (n < sizeof(rogueSeedDigits) - 1)
	{
		rogueSeedDigits[n] = (char)('0' + digit);
		rogueSeedDigits[n + 1] = '\0';
	}
}

bool RogueGame_HandleSeedKey(int key)
{
	if (rogueTitlePage != ROGUE_TITLE_SEED) return false;
	if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_9) RogueGame_EditSeed(1 + key - SDL_SCANCODE_1);
	else if (key >= SDL_SCANCODE_KP_1 && key <= SDL_SCANCODE_KP_9) RogueGame_EditSeed(1 + key - SDL_SCANCODE_KP_1);
	else if (key == SDL_SCANCODE_0 || key == SDL_SCANCODE_KP_0) RogueGame_EditSeed(0);
	else if (key == SDL_SCANCODE_BACKSPACE) RogueGame_EditSeed(-1);
	else if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER) rogueSeedSubmit = true;
	else return false;
	return true;
}

static void RogueGame_SeedMenu(u32 pressed)
{
	static char *const keys[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "DEL", "0", "OK"};
	enum { COLUMNS = 3, DELETE_KEY = 9, OK_KEY = 11 };
	unsigned row = rogueSeedKey / COLUMNS;
	unsigned col = rogueSeedKey % COLUMNS;
	if (pressed & BTN_LEFT) col = (col + 2) % COLUMNS;
	if (pressed & BTN_RIGHT) col = (col + 1) % COLUMNS;
	if (pressed & BTN_UP) row = (row + 3) % 4;
	if (pressed & BTN_DOWN) row = (row + 1) % 4;
	rogueSeedKey = row * COLUMNS + col;
	bool pick = (pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0;
	if ((pressed & BTN_SQUARE_one) || (pick && rogueSeedKey == DELETE_KEY)) RogueGame_EditSeed(-1);
	else if (pick && rogueSeedKey != OK_KEY) RogueGame_EditSeed(keys[rogueSeedKey][0] - '0');

	uint32_t seed;
	bool valid = RogueRun_ParseSeed(rogueSeedDigits, &seed);
	bool submit = rogueSeedSubmit || (pressed & BTN_START) || (pick && rogueSeedKey == OK_KEY);
	rogueSeedSubmit = false;
	if (submit && valid)
	{
		OtherFX_Play(1, 1);
		rogueStartSeed = seed;
		RogueGame_SelectNewRacer();
		return;
	}
	RogueGame_DrawLine("ENTER SEED", 27, FONT_BIG, ORANGE);
	RogueGame_DrawLine(rogueSeedDigits[0] ? rogueSeedDigits : "-", 54, FONT_BIG, WHITE);
	for (unsigned i = 0; i < len(keys); i++)
	{
		int x = SCREEN_WIDTH / 2 + ((int)(i % COLUMNS) - 1) * 62;
		int y = 83 + (i / COLUMNS) * 18;
		DecalFont_DrawLine(keys[i], x, y, FONT_SMALL, JUSTIFY_CENTER | (i == rogueSeedKey ? ORANGE : WHITE));
	}
	char *hint = rogueSeedDigits[0] && !valid ? "MAX SEED 4294967295" : "TYPE DIGITS OR USE D-PAD + CROSS";
	RogueGame_DrawLine(hint, 161, FONT_SMALL, WHITE);
	RogueGame_DrawLine("CAMPAIGN   UNRANKED", 175, FONT_SMALL, ORANGE);
	RogueGame_DrawLine("OK TO START   TRIANGLE TO BACK", 190, FONT_SMALL, WHITE);
}

static void RogueGame_DrawFinishedSeed(int y)
{
	char label[32];
	snprintf(label, sizeof(label), "RUN SEED  %lu%s", (unsigned long)rogueRun.seed, rogueRun.unranked ? "   UNRANKED" : "");
	RogueGame_DrawLine(label, y, FONT_SMALL, ORANGE);
}

static void RogueGame_DrawDailyBoard(char *footer, u32 pressed)
{
	char detail[72];
	snprintf(detail, sizeof(detail), "%s UTC   SEED %lu", rogueDailyBoard.day, (unsigned long)rogueDailyBoard.seed);
	RogueGame_DrawScoreBoard(&rogueDailyBoard.scores, "DAILY TOP TEN", true, ROGUE_SCORE_COUNT, footer, pressed, false);
	RogueGame_DrawLine(detail, 173, FONT_SMALL, ORANGE);
}

static void RogueGame_DailyMenu(u32 pressed)
{
	if (rogueDailyPage != DAILY_VIEWING)
	{
		struct DailyReply reply;
		if (!Daily_Poll(&reply))
		{
			RogueGame_DrawLine("DAILY RUN", 43, FONT_BIG, ORANGE);
			RogueGame_DrawLine("CONTACTING LEADERBOARD", 105, FONT_SMALL, WHITE);
			RogueGame_DrawLine("TRIANGLE / SQUARE TO BACK", 186, FONT_SMALL, WHITE);
			return;
		}
		if (rogueDailyPage == DAILY_JOINING && reply.status == DAILY_OK && SDL_GetTicks() < reply.expiresAtTicks)
		{
			rogueDailyAttempt = reply;
			RogueGame_SelectNewRacer();
			return;
		}
		rogueDailyBoard = reply;
		rogueDailyPage = DAILY_VIEWING;
		pressed = 0;
	}
	if (rogueDailyBoard.status != DAILY_OK)
	{
		RogueGame_DrawLine("DAILY RUN", 43, FONT_BIG, ORANGE);
		RogueGame_DrawLine(RogueGame_DailyError(rogueDailyBoard.status), 105, FONT_SMALL, WHITE);
		RogueGame_DrawLine("CONFIRM TO RETRY   TRIANGLE TO BACK", 186, FONT_SMALL, WHITE);
		if (pressed & (BTN_CROSS_one | BTN_CIRCLE)) RogueGame_FetchDaily();
		return;
	}
	if (SDL_GetTicks() >= rogueDailyBoard.expiresAtTicks || (pressed & BTN_SELECT))
	{
		RogueGame_FetchDaily();
		return;
	}
	RogueGame_DrawDailyBoard("CONFIRM TO RACE   SELECT TO REFRESH", pressed);
	RogueGame_DrawLine("SINGLE SESSION   RESETS 00:00 UTC", 39, FONT_SMALL, WHITE);
	RogueGame_DrawLine("TRIANGLE TO BACK", 197, FONT_SMALL, WHITE);
	if (pressed & (BTN_CROSS_one | BTN_CIRCLE))
	{
		rogueDailyPage = DAILY_JOINING;
		Daily_Request(DAILY_START, rogueDailyBoard.day, NULL, NULL);
	}
}

static void RogueGame_DrawInitials(u32 pressed)
{
	if (rogueDailyRun && rogueDailyPosting)
	{
		struct DailyReply reply;
		if (!Daily_Poll(&reply))
		{
			RogueGame_DrawLine("POSTING DAILY SCORE", 101, FONT_SMALL, ORANGE);
			return;
		}
		rogueDailyPosting = false;
		rogueDailyPostStatus = reply.status;
		if (reply.status == DAILY_OK)
		{
			rogueDailyBoard = reply;
			rogueRecordPage = 0;
			rogueScorePage = ROGUE_SCORE_BOARD;
			return;
		}
		pressed = 0;
	}
	if (pressed & BTN_TRIANGLE)
	{
		rogueScorePage = ROGUE_SCORE_NONE;
		return;
	}
	if (rogueDailyRun && (rogueDailyPostStatus == DAILY_EXPIRED || rogueDailyPostStatus == DAILY_REJECTED))
	{
		RogueGame_DrawLine(RogueGame_DailyError(rogueDailyPostStatus), 95, FONT_SMALL, ORANGE);
		RogueGame_DrawLine("TRIANGLE TO CONTINUE", 183, FONT_SMALL, WHITE);
		return;
	}
	if (pressed & (BTN_LEFT | BTN_RIGHT))
	{
		unsigned step = pressed & BTN_LEFT ? ROGUE_INITIALS_LENGTH - 1 : 1;
		rogueInitialCursor = (rogueInitialCursor + step) % ROGUE_INITIALS_LENGTH;
		OtherFX_Play(0, 1);
	}
	if (pressed & (BTN_UP | BTN_DOWN))
	{
		int offset = pressed & BTN_UP ? 1 : 25;
		char *letter = &roguePendingScore.initials[rogueInitialCursor];
		*letter = (char)('A' + (*letter - 'A' + offset) % 26);
		OtherFX_Play(0, 1);
	}
	if (pressed & (BTN_CROSS_one | BTN_CIRCLE))
	{
		if (rogueDailyRun)
		{
			Daily_Request(DAILY_SUBMIT, rogueDailyAttempt.day, rogueDailyAttempt.ticket, &roguePendingScore);
			rogueDailyPosting = true;
			return;
		}
		RogueGame_SubmitScore();
		if (rogueScorePage == ROGUE_SCORE_BOARD)
		{
			OtherFX_Play(1, 1);
			return;
		}
	}
	RogueGame_DrawLine(rogueDailyRun ? "DAILY RUN SCORE" : rogueRun.phase == ROGUE_VICTORY ? "CAMPAIGN CLEAR" : "NEW HIGH SCORE", 22, FONT_BIG, ORANGE);
	char result[40];
	int flashColor = (GAME_TRACKER->timer & 1) ? ORANGE : WHITE;
	snprintf(result, sizeof(result), "TOTAL POINTS %llu", (unsigned long long)rogueRun.points);
	RogueGame_DrawLine(result, 44, DecalFont_GetLineWidth(result, FONT_CREDITS) < SCREEN_WIDTH - 80 ? FONT_CREDITS : FONT_SMALL, flashColor);
	snprintf(result, sizeof(result), "%lu WINS", (unsigned long)roguePendingScore.wins);
	RogueGame_DrawLine(result, 65, FONT_CREDITS, flashColor);
	RogueGame_DrawFinishedSeed(86);
	RogueGame_DrawLine("ENTER YOUR INITIALS", 100, FONT_SMALL, WHITE);
	for (unsigned i = 0; i < ROGUE_INITIALS_LENGTH; i++)
	{
		char letter[] = {roguePendingScore.initials[i], '\0'};
		int x = SCREEN_WIDTH / 2 + ((int)i - 1) * 48;
		DecalFont_DrawLine(letter, x, 118, FONT_BIG, JUSTIFY_CENTER | (i == rogueInitialCursor ? ORANGE : WHITE));
	}
	RogueGame_DrawLine("LEFT / RIGHT TO SELECT", 144, FONT_SMALL, WHITE);
	RogueGame_DrawLine("UP / DOWN TO CHANGE LETTER", 159, FONT_SMALL, WHITE);
	RogueGame_DrawUnlock(172);
	if (rogueDailyRun && rogueDailyPostStatus != DAILY_OK)
		RogueGame_DrawLine(RogueGame_DailyError(rogueDailyPostStatus), 172, FONT_SMALL, ORANGE);
	char *prompt = rogueDailyRun ? "CONFIRM TO POST   TRIANGLE TO SKIP" :
	               rogueScoreSaveFailed ? "SAVE FAILED   CONFIRM TO RETRY" : "CONFIRM TO SAVE   TRIANGLE TO SKIP";
	RogueGame_DrawLine(prompt, 183, FONT_SMALL, WHITE);
}

char *RogueGame_MenuRowLabel(const struct MenuRow *row)
{
	for (unsigned i = 0; i < RUN_MENU_COUNT; i++)
	{
		if (row == &rogueRunRows[i]) return rogueRunLabels[i];
	}
	if (row == &rogueTitleRows[rogueTitleRowIndex])
	{
		return "CTR RUN";
	}
	if (row == &roguePauseRows[ROGUE_PAUSE_STATUS])
	{
		return "STATUS";
	}
	if (row == &roguePauseRows[ROGUE_PAUSE_SAVE])
	{
		if (rogueDailyRun) return "ABANDON DAILY RUN";
		return rogueSaveFailed ? "SAVE FAILED - RETRY" : "SAVE AND QUIT";
	}
	return NULL;
}

bool RogueGame_IsCharacterSelect(void)
{
	return rogueTitlePage == ROGUE_TITLE_RACERS;
}

bool RogueGame_CanConfirmCharacterSelect(void)
{
	return rogueRun.phase == ROGUE_REWARD || !rogueDailyAttempt.ticket[0] || SDL_GetTicks() < rogueDailyAttempt.expiresAtTicks;
}

int RogueGame_InitialCharacter(void)
{
	return rogueRun.phase == ROGUE_REWARD ? rogueRun.character : CRASH_BANDICOOT;
}

static void RogueGame_ReturnedShopMenu(struct RectMenu *menu)
{
	RogueGame_DrawResults();
	if (rogueRun.phase != ROGUE_REWARD || GAME_LOADING_STAGE != LOAD_IDLE)
	{
		RECTMENU_Hide(menu);
	}
}

static struct RectMenu rogueReturnedShop = {
    .stringIndexTitle = RECTMENU_STRING_NONE,
    .state = DISABLE_INPUT_ALLOW_FUNCPTRS | INVISIBLE,
    .funcPtr = RogueGame_ReturnedShopMenu,
};

static void RogueGame_OpenShopCharacterSelect(void)
{
	RogueGame_SyncSkins();
	rogueSkinRacer = roguePreviewModel = -1;
	rogueSelectedEngine = rogueRun.engine;
	rogueTitlePage = ROGUE_TITLE_RACERS;
	GAME_TRACKER->numPlyrNextGame = 1;
	if (GAME_TRACKER->levelID == MAIN_MENU_LEVEL)
	{
		MM_JumpTo_Characters();
		return;
	}
	GhostTape_Destroy();
	GAME_MAIN_MENU_STATE = MAIN_MENU_CHARACTERS;
	GAME_ADD_CONFIG_0 |= MAIN_MENU;
	GAME_REMOVE_CONFIG_0 |= ARCADE_MODE;
	MainRaceTrack_RequestLoad(MAIN_MENU_LEVEL);
}

void RogueGame_SetPreviewModel(int character)
{
	roguePreviewModel = character;
}

enum RogueSkin RogueGame_PlayerSkin(void)
{
	if (RogueGame_IsCharacterSelect() && GAME_TRACKER->levelID == MAIN_MENU_LEVEL)
	{
		if ((unsigned)roguePreviewModel > FAKE_CRASH) return ROGUE_SKIN_ORIGINAL;
		return rogueSkinRacer == roguePreviewModel ? rogueSelectedSkin : rogueSkins.equipped[roguePreviewModel];
	}
	if (RogueGame_IsActive() && GAME_TRACKER->levelID == rogueRun.currentTrack && (unsigned)rogueRun.character <= FAKE_CRASH)
		return rogueSkins.equipped[rogueRun.character];
	return ROGUE_SKIN_ORIGINAL;
}

void RogueGame_CharacterSelectOptions(unsigned pressed, int character)
{
	static char *const names[ROGUE_ENGINE_COUNT] = {"STOCK", "SPEED", "BALANCED", "TURNING"};
	if ((pressed & (BTN_L1 | BTN_R1)) != 0)
	{
		unsigned step = pressed & BTN_R1 ? 1 : ROGUE_ENGINE_COUNT - 1;
		rogueSelectedEngine = (rogueSelectedEngine + step) % ROGUE_ENGINE_COUNT;
		OtherFX_Play(0, 1);
	}
	RECT panel = {8, 24, 112, 54};
	int center = panel.x + panel.w / 2;
	DecalFont_DrawLine("ENGINE", center, 33, FONT_SMALL, JUSTIFY_CENTER | WHITE);
	DecalFont_DrawLine(names[rogueSelectedEngine], center, 47, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
	DecalFont_DrawLine("L1 / R1", center, 62, FONT_SMALL, JUSTIFY_CENTER | WHITE);
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	if ((unsigned)character > FAKE_CRASH) return;
	if (rogueSkinRacer != character)
	{
		rogueSkinRacer = character;
		rogueSelectedSkin = rogueSkins.equipped[character];
	}
	if (pressed & (BTN_L2 | BTN_R2))
	{
		enum RogueSkin next = RogueSkins_Cycle(&rogueSkins, character, rogueSelectedSkin, pressed & BTN_R2 ? 1 : -1);
		if (next != rogueSelectedSkin) OtherFX_Play(0, 1);
		rogueSelectedSkin = next;
	}
	panel.w = SDL_max(panel.w, DecalFont_GetLineWidth(rogueSkinNames[rogueSelectedSkin], FONT_SMALL) + 8);
	char wumpa[24];
	bool showProgress = !RogueSkins_Has(&rogueSkins, character, ROGUE_SKIN_WUMPA_FRUIT);
	if (showProgress)
	{
		snprintf(wumpa, sizeof(wumpa), "WUMPA %u/%u", rogueSkins.wumpaCollected[character], ROGUE_WUMPA_SKIN_FRUIT);
		panel.w = SDL_max(panel.w, DecalFont_GetLineWidth(wumpa, FONT_SMALL) + 8);
	}
	panel.x = SCREEN_WIDTH - 8 - panel.w;
	center = panel.x + panel.w / 2;
	DecalFont_DrawLine("SKIN", center, 33, FONT_SMALL, JUSTIFY_CENTER | WHITE);
	int nameHeight = DecalFont_DrawMultiLine(rogueSkinNames[rogueSelectedSkin], center, 47, panel.w - 4,
	                                        FONT_SMALL, JUSTIFY_CENTER | ORANGE);
	int extraHeight = nameHeight - data.font_charPixHeight[FONT_SMALL];
	panel.h += extraHeight;
	char *hint = rogueSkinFileFailed ? "FILE ERR" : "L2 / R2";
	DecalFont_DrawLine(hint, center, 62 + extraHeight, FONT_SMALL, JUSTIFY_CENTER | WHITE);
	if (showProgress)
	{
		DecalFont_DrawLine(wumpa, center, 77 + extraHeight, FONT_SMALL, JUSTIFY_CENTER | ORANGE);
		panel.h += 15;
	}
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
}

static void RogueGame_EquipSelectedSkin(int character)
{
	if (character != rogueSkinRacer || !RogueSkins_Has(&rogueSkins, character, rogueSelectedSkin) ||
	    rogueSkins.equipped[character] == rogueSelectedSkin) return;
	rogueSkins.equipped[character] = rogueSelectedSkin;
	rogueChangedOutfits |= 1u << character;
	rogueSkinsDirty = true;
	RogueGame_SyncSkins();
}

void RogueGame_FinishCharacterSelect(bool confirmed, int character)
{
	if (rogueRun.phase == ROGUE_REWARD)
	{
		if (confirmed && RogueRun_BuyUpgrade(&rogueRun, rogueRewardChoice))
		{
			RogueGame_EquipSelectedSkin(character);
			rogueRun.character = character;
			rogueRun.engine = rogueSelectedEngine;
		}
		GAME_CHARACTER_IDS[0] = rogueRun.character;
		rogueTitlePage = ROGUE_TITLE_CLOSED;
		GAME_DESIRED_MENU = &rogueReturnedShop;
		return;
	}
	bool daily = rogueDailyAttempt.ticket[0] != 0;
	if (confirmed)
	{
		RogueGame_EquipSelectedSkin(character);
		rogueTitlePage = ROGUE_TITLE_CLOSED;
		rogueDailyRun = daily;
		RogueGame_Start(daily ? rogueDailyAttempt.seed : rogueStartSeed, character, rogueSelectedEngine, !daily,
		                !daily && rogueTitleChoice == RUN_MENU_SEED, !daily);
	}
	else
	{
		memcpy(GAME_CHARACTER_IDS, rogueOriginalCharacters, sizeof(rogueOriginalCharacters));
		GAME_TRACKER->numPlyrNextGame = rogueOriginalPlayerCount;
		rogueTitlePage = daily ? ROGUE_TITLE_DAILY :
		                 rogueTitleChoice == RUN_MENU_SEED ? ROGUE_TITLE_SEED : ROGUE_TITLE_RUNS;
		rogueDailyAttempt = (struct DailyReply){0};
		if (daily) RogueGame_FetchDaily();
	}
}

static void RogueGame_DrawRunMenu(void)
{
	struct RectMenu heading = {
	    .stringIndexTitle = RECTMENU_STRING_NONE, .state = CENTER_MENU_TEXT | HIDE_ROW_HIGHLIGHT,
	    .rows = &rogueTitleRows[rogueTitleRowIndex],
	};
	struct RectMenu choices = {
	    .stringIndexTitle = RECTMENU_STRING_NONE, .state = CENTER_MENU_TEXT,
	    .rows = rogueRunRows, .rowSelected = (s16)rogueTitleChoice,
	};
	rogueRunRows[RUN_MENU_RESUME].stringIndex = rogueHasSave ? 0 : (s16)MENU_ROW_LOCKED;
	// Use the same frames, fonts and selection bar as Arcade's Race Type menu.
	s16 width = 172;
	RECTMENU_GetWidth(&choices, &width, false);
	s16 height = 0;
	RECTMENU_GetHeight(&choices, &height, false);
	int x = SCREEN_WIDTH - 40 - width;
	int y = (SCREEN_HEIGHT - height - data.font_charPixHeight[FONT_BIG] - 61) / 2;
	RECTMENU_DrawSelf(&heading, x, y, width);
	y += heading.height + 12;
	RECTMENU_DrawSelf(&choices, x, y, width);

	char race[48];
	char *detail[3];
	unsigned lines = 0;
	if (rogueTitleChoice == RUN_MENU_RESUME && rogueHasSave)
	{
		detail[lines++] = GAME_LANGUAGE_STRINGS[GAME_CHARACTER_METADATA[rogueSavedRun.character].name_LNG_short];
		if (rogueSavedRun.campaign)
			snprintf(race, sizeof(race), "CAMPAIGN %llu / %u", (unsigned long long)RogueRun_RaceNumber(&rogueSavedRun), ROGUE_CAMPAIGN_LENGTH);
		else
			snprintf(race, sizeof(race), "ENDLESS  RACE %llu", (unsigned long long)RogueRun_RaceNumber(&rogueSavedRun));
		detail[lines++] = race;
		if (rogueSavedRun.unranked) detail[lines++] = "UNRANKED";
	}
	else
	{
		if (rogueTitleChoice == RUN_MENU_SEED) detail[lines++] = "UNRANKED";
		if (rogueTitleChoice == RUN_MENU_NEW) detail[lines++] = "CLEAR 20 FOR ENDLESS";
		if (rogueHasSave && (rogueTitleChoice == RUN_MENU_NEW || rogueTitleChoice == RUN_MENU_SEED))
			detail[lines++] = "REPLACES SAVE";
	}
	if (lines)
	{
		y += choices.height + 12;
		s16 detailWidth = width;
		for (unsigned i = 0; i < lines; i++)
			detailWidth = SDL_max(detailWidth, DecalFont_GetLineWidth(detail[i], FONT_SMALL) + 4);
		RECT panel = {SCREEN_WIDTH - 46 - detailWidth, y - 4, detailWidth + 12, 8 + 12 * lines};
		for (unsigned i = 0; i < lines; i++)
			DecalFont_DrawLine(detail[i], panel.x + panel.w / 2, y + 1 + 12 * i, FONT_SMALL, JUSTIFY_CENTER | WHITE);
		RECTMENU_DrawInnerRect(&panel, 0, GAME_TRACKER->pushBuffer_UI.ptrOT);
	}
}

bool RogueGame_TitleMenu(struct RectMenu *menu, const struct MenuRow *stockRows, unsigned count)
{
	if (RogueGame_IsCharacterSelect())
	{
		return true;
	}
	if (menu->funcState == RECTMENU_FUNC_STATE_INPUT)
	{
		if (menu->rowSelected != (int)rogueTitleRowIndex)
		{
			return false;
		}
		rogueHasSave = RogueGame_LoadSave(&rogueSavedRun);
		rogueTitleChoice = rogueHasSave ? RUN_MENU_RESUME : RUN_MENU_NEW;
		rogueTitlePage = ROGUE_TITLE_RUNS;
		menu->state |= INVISIBLE | ONLY_DRAW_TITLE;
		return true;
	}

	memcpy(rogueTitleRows, stockRows, sizeof(*rogueTitleRows) * count);
	rogueTitleRowIndex = count;
	rogueTitleRows[count - 1].rowOnPressDown = count;
	rogueTitleRows[count] = (struct MenuRow){0, count - 1, count, count, count};
	rogueTitleRows[count + 1] = (struct MenuRow){RECTMENU_STRING_NONE};
	menu->rows = rogueTitleRows;
	if (rogueTitlePage == ROGUE_TITLE_CLOSED)
	{
		return false;
	}

	u32 pressed = GAMEPADS->gamepad[0].buttonsTapped;
	if ((pressed & BTN_TRIANGLE) || (rogueTitlePage != ROGUE_TITLE_SEED && (pressed & BTN_SQUARE_one)))
	{
		OtherFX_Play(2, 1);
		if (rogueTitlePage != ROGUE_TITLE_RUNS)
		{
			rogueTitlePage = ROGUE_TITLE_RUNS;
		}
		else
		{
			rogueTitlePage = ROGUE_TITLE_CLOSED;
			menu->state &= ~(INVISIBLE | ONLY_DRAW_TITLE);
			RECTMENU_ClearInput();
			return true;
		}
		pressed = 0;
	}

	if (rogueTitlePage == ROGUE_TITLE_RUNS)
	{
		if ((pressed & (BTN_UP | BTN_DOWN)) != 0)
		{
			unsigned step = pressed & BTN_UP ? RUN_MENU_COUNT - 1 : 1;
			do
			{
				rogueTitleChoice = (rogueTitleChoice + step) % RUN_MENU_COUNT;
			} while (!rogueHasSave && rogueTitleChoice == RUN_MENU_RESUME);
			OtherFX_Play(0, 1);
		}
		if ((pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0)
		{
			OtherFX_Play(1, 1);
			if (rogueTitleChoice == RUN_MENU_RESUME)
			{
				rogueRun = rogueSavedRun;
				roguePersistentRun = true;
				rogueSaveFailed = false;
				RogueGame_CaptureRaceSettings();
				rogueTitlePage = ROGUE_TITLE_CLOSED;
				menu->state &= ~INVISIBLE;
				RECTMENU_Hide(menu);
				RogueGame_LoadRace(false);
				return true;
			}
			if (rogueTitleChoice == RUN_MENU_SEED)
			{
				rogueSeedDigits[0] = '\0';
				rogueSeedKey = 0;
				rogueSeedSubmit = false;
				rogueTitlePage = ROGUE_TITLE_SEED;
			}
			else if (rogueTitleChoice == RUN_MENU_SCORES)
			{
				rogueCampaignScores = true;
				rogueScoresReadable = RogueGame_LoadScores();
				rogueRecordPage = 0;
				rogueTitlePage = ROGUE_TITLE_SCORES;
			}
			else if (rogueTitleChoice == RUN_MENU_DAILY)
			{
				rogueTitlePage = ROGUE_TITLE_DAILY;
				RogueGame_FetchDaily();
			}
			else
			{
				rogueStartSeed = (uint32_t)SDL_GetPerformanceCounter();
				RogueGame_SelectNewRacer();
				return true;
			}
		}
		else
		{
			RogueGame_DrawRunMenu();
			return true;
		}
	}
	else if (rogueTitlePage == ROGUE_TITLE_SEED) RogueGame_SeedMenu(pressed);
	else if (rogueTitlePage == ROGUE_TITLE_SCORES)
	{
		if (pressed & (BTN_L1 | BTN_R1))
		{
			rogueCampaignScores = !rogueCampaignScores;
			rogueScoresReadable = RogueGame_LoadScores();
			rogueRecordPage = 0;
		}
		RogueGame_DrawScoreBoard(&rogueScores, rogueCampaignScores ? "HI-SCORES" : "ENDLESS SCORES",
		                         rogueScoresReadable, ROGUE_SCORE_COUNT, "L1/R1 BOARD   TRIANGLE BACK", pressed, true);
	}
	else if (rogueTitlePage == ROGUE_TITLE_DAILY) RogueGame_DailyMenu(pressed);
	RECT panel = {34, 17, SCREEN_WIDTH - 68, SCREEN_HEIGHT - 30};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	return true;
}

static void RogueGame_DrawTerminal(u32 pressed)
{
	bool cleared = rogueRun.phase == ROGUE_VICTORY;
	unsigned pages = 1 + RogueGame_UpgradePageCount();
	rogueResultsPage = RogueGame_SwitchPage(rogueResultsPage, pages, pressed);
	char value[80];
	RogueGame_DrawLine(cleared ? "CAMPAIGN CLEAR" : "GAME OVER", 19, FONT_BIG, ORANGE);
	RogueGame_DrawFinishedSeed(37);
	snprintf(value, sizeof(value), "%u / %u", rogueResultsPage + 1, pages);
	DecalFont_DrawLine(value, SCREEN_WIDTH - 38, 24, FONT_SMALL, JUSTIFY_RIGHT | WHITE);
	if (rogueResultsPage == 0)
	{
		int spacing = cleared ? 14 : 12;
		int name = GAME_CHARACTER_METADATA[rogueRun.character].name_LNG_long;
		RogueGame_DrawStatusEffect("RACER", GAME_LANGUAGE_STRINGS[name], 50, WHITE);
		snprintf(value, sizeof(value), "%llu", (unsigned long long)rogueRun.wins + rogueRun.protectedLosses + (rogueRun.phase == ROGUE_DEFEAT));
		RogueGame_DrawStatusEffect("RACES RACED", value, 50 + spacing, ORANGE);
		snprintf(value, sizeof(value), "%lu", (unsigned long)rogueRun.wins);
		RogueGame_DrawStatusEffect("RACES WON", value, 50 + 2 * spacing, ORANGE);
		name = GAME_LEVEL_METADATA[rogueRun.currentTrack].name_LNG;
		RogueGame_DrawStatusEffect("LAST TRACK", GAME_LANGUAGE_STRINGS[name], 50 + 3 * spacing, WHITE);
		snprintf(value, sizeof(value), "%u OF %u", rogueLastPlacement,
		         RogueRun_OpponentCount(&rogueRun) + 1);
		RogueGame_DrawStatusEffect("FINAL PLACEMENT", value, 50 + 4 * spacing, WHITE);
		uint64_t seconds = rogueRun.raceTimeMs / 1000;
		snprintf(value, sizeof(value), "%llu:%02u", (unsigned long long)(seconds / 60), (unsigned)(seconds % 60));
		RogueGame_DrawStatusEffect("RECORDED RACE TIME", value, 50 + 5 * spacing, WHITE);
		if (!cleared)
		{
			snprintf(value, sizeof(value), "%lu", (unsigned long)rogueRun.longestCombo);
			RogueGame_DrawStatusEffect("LONGEST COMBO", value, 50 + 6 * spacing, ORANGE);
		}
		int eventOffset = cleared ? 0 : -14;
		char *event = RogueGame_RaceEventName();
		char *cosmetic = RogueGame_ComboCosmeticName();
		if (cosmetic)
		{
			RogueGame_DrawLine("COMBO EVENT", 145 + eventOffset, FONT_SMALL, ORANGE);
			RogueGame_DrawComboNames(SCREEN_WIDTH / 2, 155 + eventOffset, WHITE);
		}
		else if (event != NULL)
		{
			RogueGame_DrawStatusEffect("RACE EVENT", event, 148 + eventOffset, ORANGE);
		}
		int totalY = (cosmetic ? 175 : 162) + eventOffset;
		snprintf(value, sizeof(value), "POINTS %llu", (unsigned long long)rogueRun.points);
		DecalFont_DrawLine(value, 38, totalY, FONT_SMALL, ORANGE);
		int scoreWidth = DecalFont_GetLineWidth(value, FONT_SMALL);
		snprintf(value, sizeof(value), "%lu WUMPA", (unsigned long)rogueRun.wumpaBank);
		if (scoreWidth + DecalFont_GetLineWidth(value, FONT_SMALL) < SCREEN_WIDTH - 84)
			DecalFont_DrawLine(value, SCREEN_WIDTH - 38, totalY, FONT_SMALL, JUSTIFY_RIGHT | WHITE);
	}
	else
	{
		RogueGame_DrawLine("UPGRADES EARNED", 47, FONT_SMALL, WHITE);
		RogueGame_DrawUpgradePage(rogueResultsPage - 1);
	}
	RogueGame_DrawUnlock(cleared && rogueResultsPage == 0 && RogueGame_ComboCosmeticName() ? 204 : 174);
	RogueGame_DrawLine(cleared ? "CROSS: CONTINUE TO ENDLESS" : "LEFT / RIGHT FOR PAGES", 185, FONT_SMALL, WHITE);
	char *footer = cleared ? (rogueSaveFailed ? "SAVE FAILED   TRIANGLE TO RETRY" : "TRIANGLE: SAVE AND QUIT") :
	               rogueDailyRun ? "CONFIRM TO RETURN TO TITLE" : "CONFIRM: NEW RUN   TRIANGLE: TITLE";
	RogueGame_DrawLine(footer, 195, FONT_SMALL, WHITE);
	RECT panel = {24, 10, SCREEN_WIDTH - 48, SCREEN_HEIGHT - 11};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	if ((pressed & (BTN_TRIANGLE | BTN_SQUARE_one)) != 0 || (cleared && (pressed & BTN_SELECT)) ||
	    (rogueDailyRun && (pressed & (BTN_CROSS_one | BTN_CIRCLE))))
	{
		if (cleared && !RogueGame_SaveNextGrid()) rogueSaveFailed = true;
		else RogueGame_Exit();
	}
	else if ((pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0)
	{
		if (cleared) RogueRun_ContinueEndless(&rogueRun);
		else RogueGame_Start(rogueRun.seed + 1, rogueRun.character, rogueRun.engine, roguePersistentRun, rogueRun.unranked, true);
	}
}

static void RogueGame_DrawWumpaIcon(int x, int y)
{
	struct GameTracker *gt = GAME_TRACKER;
	// The race HUD uses this icon group for loose fruit flying to the counter.
	struct IconGroup *wumpa = gt->iconGroup[0xB];
	if (wumpa && wumpa->numIcons > 0)
		DecalHUD_DrawPolyFT4((ICONGROUP_GETICONS(wumpa))[0], x, y, &gt->backBuffer->primMem, gt->pushBuffer_UI.ptrOT, 0, FP_ONE / 2);
}

enum { RESULTS_ROW_START = 57, RESULTS_ROW_SPACING = 10 };

static unsigned RogueGame_DrawEarningsColumn(char *const labels[], const uint64_t amounts[], unsigned count,
                                            unsigned visible, int left, int right)
{
	unsigned row = 0;
	for (unsigned i = 0; i < count; i++)
	{
		if (!amounts[i]) continue;
		if (row < visible)
		{
			int y = RESULTS_ROW_START + RESULTS_ROW_SPACING * row;
			char value[24];
			snprintf(value, sizeof(value), "+%llu", (unsigned long long)amounts[i]);
			DecalFont_DrawLine(labels[i], left, y, FONT_SMALL, WHITE);
			DecalFont_DrawLine(value, right, y, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		}
		row++;
	}
	return row;
}

static void RogueGame_DrawRaceEarnings(u32 pressed)
{
	char *const wumpaLabels[RACE_WUMPA_COUNT] = {
	    "STARTING FRUIT", "LOOSE FRUIT", "CRATES", "ITEM BOXES", "ITEM HITS",
	    "WIN BONUS", "RIVAL BOUNTY",
	    rogueRun.event == ROGUE_EVENT_GOLDEN_CRATES ? "GOLDEN CRATES" :
	    rogueRun.event == ROGUE_EVENT_OXIDE_CALLING_CARD ? "OXIDE BONUS" :
	    rogueRun.event == ROGUE_EVENT_THE_SWEATS ? "THE SWEATS" : "EVENT BONUS",
	};
	static char *const pointLabels[RACE_POINTS_COUNT] = {
	    "RACE WIN", "CLEAN RACE", "ITEM HITS", "LOOSE FRUIT", "CRATES",
	    "SQUASHES", "BOOST PADS", "START BOOST", "SLIDE BOOSTS", "HANG TIME",
	};
	enum { REVEAL_MS = 165 };
	uint32_t now = GAME_TRACKER->msInThisLEV;
	if (!rogueRaceEarnings.revealing)
	{
		rogueRaceEarnings.revealStart = now;
		rogueRaceEarnings.revealing = true;
		pressed = 0;
	}
	unsigned visible = rogueRaceEarnings.revealed ? UINT_MAX : 1 + (now - rogueRaceEarnings.revealStart) / REVEAL_MS;
	const int center = SCREEN_WIDTH / 2;
	const int left = 39, right = SCREEN_WIDTH - 39;
	RogueGame_DrawLine("RESULTS", 17, FONT_BIG, ORANGE);
	DecalFont_DrawLine("WUMPA", left, 41, FONT_SMALL, ORANGE);
	DecalFont_DrawLine("POINTS", center + 10, 41, FONT_SMALL, ORANGE);
	unsigned fruitRows = RogueGame_DrawEarningsColumn(wumpaLabels, rogueRaceEarnings.wumpa, RACE_WUMPA_COUNT,
	                                                  visible, left, center - 10);
	unsigned pointRows = RogueGame_DrawEarningsColumn(pointLabels, rogueRaceEarnings.points, RACE_POINTS_COUNT,
	                                                  visible, center + 10, right);
	unsigned rows = SDL_max(fruitRows, pointRows);
	bool complete = visible > rows;
	if (complete)
	{
		char value[24];
		int totalY = RESULTS_ROW_START + RESULTS_ROW_SPACING * rows + 9;
		struct GameTracker *gt = GAME_TRACKER;
		u32 *ot = gt->pushBuffer_UI.ptrOT;
		struct PrimMem *mem = &gt->backBuffer->primMem;
		CTR_Box_DrawWirePrims(left, totalY - 5, center - 10, totalY - 5, 255, 128, 32, ot, mem);
		CTR_Box_DrawWirePrims(center + 10, totalY - 5, right, totalY - 5, 255, 128, 32, ot, mem);
		RogueGame_DrawWumpaIcon(left, totalY);
		snprintf(value, sizeof(value), "+%lu", (unsigned long)rogueRaceEarnings.wumpaTotal);
		DecalFont_DrawLine(value, center - 10, totalY, FONT_SMALL, JUSTIFY_RIGHT | ORANGE);
		DecalFont_DrawLine("EARNED", center + 10, totalY, FONT_SMALL, WHITE);
		snprintf(value, sizeof(value), "+%llu", (unsigned long long)rogueRaceEarnings.pointsTotal);
		int earnedWidth = right - center - 16 - DecalFont_GetLineWidth("EARNED", FONT_SMALL);
		DecalFont_DrawLine(value, right, totalY, DecalFont_GetLineWidth(value, FONT_SMALL) <= earnedWidth ? FONT_SMALL : FONT_DEBUG,
		                   JUSTIFY_RIGHT | ORANGE);
		snprintf(value, sizeof(value), "BEST COMBO  %lu", (unsigned long)rogueRaceEarnings.longestCombo);
		DecalFont_DrawLine(value, left, totalY + 18, FONT_SMALL, RogueGame_ComboColor(rogueRaceEarnings.longestCombo, now));
		DecalFont_DrawLine("RUN TOTAL", center + 10, totalY + 18, FONT_SMALL, WHITE);
		snprintf(value, sizeof(value), "%llu", (unsigned long long)rogueRun.points);
		int totalWidth = right - center - 16 - DecalFont_GetLineWidth("RUN TOTAL", FONT_SMALL);
		DecalFont_DrawLine(value, right, totalY + 18, DecalFont_GetLineWidth(value, FONT_SMALL) <= totalWidth ? FONT_SMALL : FONT_DEBUG,
		                   JUSTIFY_RIGHT | ORANGE);
	}
	DecalFont_DrawLine(complete ? "X TO CONTINUE" : "X TO REVEAL ALL", right, 200, FONT_SMALL, JUSTIFY_RIGHT | WHITE);
	RECT panel = {24, 10, SCREEN_WIDTH - 48, SCREEN_HEIGHT - 12};
	RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	if (pressed & (BTN_CROSS_one | BTN_CIRCLE))
	{
		if (complete) rogueRaceEarnings.pending = false;
		else rogueRaceEarnings.revealed = true;
	}
}

void RogueGame_DrawResults(void)
{
	if (GAME_LOADING_STAGE != LOAD_IDLE || RogueGame_IsCharacterSelect() || (GAME_TRACKER->gameMode1 & PAUSE_ALL) != 0)
	{
		return;
	}
	u32 pressed = GAMEPADS->gamepad[0].buttonsTapped;
	if (rogueRun.phase == ROGUE_DEFEAT || rogueRun.phase == ROGUE_VICTORY)
	{
		if (rogueScorePage == ROGUE_SCORE_ENTRY)
		{
			RogueGame_DrawInitials(pressed);
		}
		else if (rogueScorePage == ROGUE_SCORE_BOARD)
		{
			if (pressed & (BTN_CROSS_one | BTN_CIRCLE | BTN_TRIANGLE | BTN_SQUARE_one))
			{
				rogueScorePage = ROGUE_SCORE_NONE;
			}
			else
			{
				if (rogueDailyRun) RogueGame_DrawDailyBoard("SCORE POSTED   CONFIRM TO RETURN", pressed);
				else
				{
					RogueGame_DrawScoreBoard(&rogueScores, rogueCampaignScores ? "HI-SCORES" : "ENDLESS SCORES",
					                         rogueScoresReadable, rogueScoreHighlight, "CONFIRM TO RETURN", pressed, true);
					RogueGame_DrawFinishedSeed(173);
				}
			}
		}
		else
		{
			RogueGame_DrawTerminal(pressed);
			return;
		}
		RECT panel = {34, 17, SCREEN_WIDTH - 68, SCREEN_HEIGHT - 30};
		RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
		return;
	}
	if (rogueRun.phase == ROGUE_REWARD)
	{
		if (rogueRaceEarnings.pending)
		{
			RogueGame_DrawRaceEarnings(pressed);
			return;
		}
		if (!rogueDailyRun && (pressed & BTN_SELECT) != 0)
		{
			// Save the next grid without changing the shop if writing fails.
			rogueSaveFailed = !RogueGame_SaveNextGrid();
			if (!rogueSaveFailed)
			{
				RogueGame_Exit();
				return;
			}
			pressed = 0;
		}
		enum { SHOP_ROW_START = 77, SHOP_ROW_SPACING = 11 };
		unsigned slotPrice = rogueRun.lastRaceProtected ? 0 : RogueRun_ExtraShopSlotPrice(&rogueRun);
		unsigned rerollRow = rogueRun.rewardCount;
		unsigned slotRow = rerollRow + !rogueRun.lastRaceProtected;
		unsigned nextRaceRow = slotRow + (slotPrice != 0);
		unsigned rows = nextRaceRow + 1;
		if ((pressed & BTN_UP) != 0)
		{
			rogueRewardChoice = (rogueRewardChoice + rows - 1) % rows;
		}
		if ((pressed & BTN_DOWN) != 0)
		{
			rogueRewardChoice = (rogueRewardChoice + 1) % rows;
		}
		if ((pressed & (BTN_CROSS_one | BTN_CIRCLE)) != 0)
		{
			if (rogueRewardChoice == nextRaceRow && RogueRun_LeaveShop(&rogueRun))
			{
				RogueGame_NextRace();
				return;
			}
			if (slotPrice && rogueRewardChoice == slotRow)
			{
				unsigned newOffer = rogueRun.rewardCount;
				if (RogueRun_BuyExtraShopSlot(&rogueRun))
				{
					rogueRewardChoice = newOffer;
					OtherFX_Play(1, 1);
				}
			}
			else if (rogueRewardChoice == rerollRow)
			{
				if (RogueRun_RerollShop(&rogueRun))
				{
					rogueRewardChoice = 0;
					OtherFX_Play(1, 1);
				}
			}
			else
			{
				if (rogueRewardChoice < rogueRun.rewardCount && rogueRun.rewards[rogueRewardChoice] == ROGUE_UPGRADE_CHANGE_CHARACTER)
				{
					if (rogueRun.wumpaBank >= RogueRun_ShopPrice(&rogueRun, ROGUE_UPGRADE_CHANGE_CHARACTER))
					{
						RogueGame_OpenShopCharacterSelect();
						return;
					}
				}
				else
				{
					RogueRun_BuyUpgrade(&rogueRun, rogueRewardChoice);
				}
			}
		}
		slotPrice = rogueRun.lastRaceProtected ? 0 : RogueRun_ExtraShopSlotPrice(&rogueRun);
		rerollRow = rogueRun.rewardCount;
		slotRow = rerollRow + !rogueRun.lastRaceProtected;
		nextRaceRow = slotRow + (slotPrice != 0);
		RECT panel = {24, 15, SCREEN_WIDTH - 48, 196};
		int left = panel.x + 16;
		int right = panel.x + panel.w - 16;
		RogueGame_DrawLine(rogueRun.lastRaceProtected ? "EXTRA LIFE USED" : "WUMPA SHOP", 19, FONT_BIG, ORANGE);
		char label[64];
		RogueGame_DrawWumpaIcon(left, 39);
		snprintf(label, sizeof(label), "%lu", (unsigned long)rogueRun.wumpaBank);
		DecalFont_DrawLine(label, left + 23, 43, FONT_SMALL, ORANGE);
		if (rogueRaceSkinUnlocks) RogueGame_DrawUnlock(63);
		for (unsigned i = 0; i < rogueRun.rewardCount; i++)
		{
			enum RogueUpgradeId id = rogueRun.rewards[i];
			int y = SHOP_ROW_START + SHOP_ROW_SPACING * i;
			int color = i == rogueRewardChoice ? ORANGE : WHITE;
			DecalFont_DrawLine(RogueUpgrades[id].name, left, y, FONT_SMALL, color);
			snprintf(label, sizeof(label), "%llu WUMPA", (unsigned long long)RogueRun_ShopPrice(&rogueRun, id));
			DecalFont_DrawLine(label, right, y, FONT_SMALL, JUSTIFY_RIGHT | color);
		}
		uint64_t rerollPrice = RogueRun_RerollPrice(&rogueRun);
		if (!rogueRun.lastRaceProtected)
		{
			int color = rogueRewardChoice == rerollRow ? ORANGE : WHITE;
			int y = SHOP_ROW_START + SHOP_ROW_SPACING * rerollRow;
			DecalFont_DrawLine("REROLL SHOP", left, y, FONT_SMALL, color);
			snprintf(label, sizeof(label), "%llu WUMPA", (unsigned long long)rerollPrice);
			DecalFont_DrawLine(label, right, y, FONT_SMALL, JUSTIFY_RIGHT | color);
		}
		if (slotPrice)
		{
			int color = rogueRewardChoice == slotRow ? ORANGE : WHITE;
			int y = SHOP_ROW_START + SHOP_ROW_SPACING * slotRow;
			snprintf(label, sizeof(label), "ADD REWARD SLOT  %u / %u", rogueRun.extraShopSlots, ROGUE_MAX_EXTRA_SHOP_SLOTS);
			DecalFont_DrawLine(label, left, y, FONT_SMALL, color);
			snprintf(label, sizeof(label), "%u WUMPA", slotPrice);
			DecalFont_DrawLine(label, right, y, FONT_SMALL, JUSTIFY_RIGHT | color);
		}
		if (rogueRun.campaign)
		{
			unsigned next = rogueRun.wins + 1;
			snprintf(label, sizeof(label), "%s  %u / %u", rogueRun.lastRaceProtected ? "RETRY" :
			         next % ROGUE_BOSS_INTERVAL == 0 ? "BOSS" : "NEXT RACE", next, ROGUE_CAMPAIGN_LENGTH);
		}
		else
		{
			uint64_t next = RogueRun_RaceNumber(&rogueRun) + 1;
			snprintf(label, sizeof(label), "%s  %llu", !rogueDailyRun && RogueRun_IsEndlessBossRace(next) ? "BOSS" : "NEXT RACE",
			         (unsigned long long)next);
		}
		DecalFont_DrawLine(label, right, 43, FONT_SMALL, JUSTIFY_RIGHT | (rogueRewardChoice == nextRaceRow ? ORANGE : WHITE));
		bool affordable = true;
		if (rogueRewardChoice < rogueRun.rewardCount)
		{
			enum RogueUpgradeId id = rogueRun.rewards[rogueRewardChoice];
			if (RogueUpgrades[id].description != NULL)
			{
				DecalFont_DrawMultiLine(RogueUpgrades[id].description, SCREEN_WIDTH / 2, 174, right - left,
				                        FONT_SMALL, JUSTIFY_CENTER | ORANGE);
			}
			affordable = rogueRun.wumpaBank >= RogueRun_ShopPrice(&rogueRun, id);
		}
		else if (!rogueRun.lastRaceProtected && rogueRewardChoice == rerollRow)
		{
			affordable = rogueRun.wumpaBank >= rerollPrice;
		}
		else if (slotPrice && rogueRewardChoice == slotRow)
		{
			RogueGame_DrawLine("ADDS ONE OFFER PER SHOP THIS RUN", 174, FONT_SMALL, ORANGE);
			affordable = rogueRun.wumpaBank >= slotPrice;
		}
		if (!affordable)
		{
			int warningY = SDL_max(132, SHOP_ROW_START + SHOP_ROW_SPACING * (int)nextRaceRow + 2);
			RogueGame_DrawLine("NOT ENOUGH WUMPA", warningY, FONT_SMALL, RED);
		}
		RogueGame_DrawLine(rogueDailyRun ? "DAILY RUN   SINGLE SESSION" : rogueSaveFailed ? "SAVE FAILED   SELECT TO RETRY" : "SELECT TO SAVE AND QUIT",
		                   199, FONT_SMALL, rogueSaveFailed ? ORANGE : WHITE);
		RECTMENU_DrawInnerRect(&panel, 4, GAME_TRACKER->pushBuffer_UI.ptrOT);
	}
}
