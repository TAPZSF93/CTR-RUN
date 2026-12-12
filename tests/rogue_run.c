#include <rogue_run.h>
#include <namespace_Characters.h>
#include <namespace_DotLights.h>
#include <namespace_LevelID.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } } while (0)
#define COUNT(values) (sizeof(values) / sizeof((values)[0]))

static const int tracks[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};

static void test_racer_skins(void)
{
	struct RogueSkins skins = {0}, restored = {0};
	struct RogueRun run = {.campaign = true, .event = ROGUE_EVENT_OXIDE_DUEL, .phase = ROGUE_REWARD};
	uint8_t bytes[ROGUE_SKINS_FILE_SIZE];
	for (int character = CRASH_BANDICOOT; character <= FAKE_CRASH; character++)
	{
		run.character = character;
		run.campaign = true;
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_ORIGINAL, 1) == ROGUE_SKIN_GHOST);
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_GHOST, 1) == ROGUE_SKIN_ORIGINAL);
		for (unsigned race = 1; race <= ROGUE_CAMPAIGN_LENGTH; race++)
		{
			run.wins = race;
			run.phase = race == 20 ? ROGUE_VICTORY : ROGUE_REWARD;
			enum RogueSkin expected = race == 10 ? ROGUE_SKIN_RED : race == 15 ? ROGUE_SKIN_BLACK :
			                          race == 20 ? ROGUE_SKIN_GOLD : ROGUE_SKIN_ORIGINAL;
			CHECK(RogueSkins_Award(&skins, &run) == expected);
			CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
			CHECK(RogueSkins_Has(&skins, character, expected));
		}
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_GHOST, -1) == ROGUE_SKIN_GOLD);
		run.event = ROGUE_EVENT_NITRO_VISION;
		run.phase = ROGUE_REWARD;
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_NITRO_GREEN);
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_GOLD, 1) == ROGUE_SKIN_NITRO_GREEN);
		run.event = ROGUE_EVENT_OXIDE_DUEL;
		run.campaign = false;
		run.wins = 25;
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_PLATINUM);
		run.wins = 30;
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_RAINBOW);
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_NITRO_GREEN, 1) == ROGUE_SKIN_PLATINUM);
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_GHOST, -1) == ROGUE_SKIN_RAINBOW);
		run.event = ROGUE_EVENT_OLD_TIMES;
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_TIMELESS);
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
		CHECK(RogueSkins_Cycle(&skins, character, ROGUE_SKIN_GHOST, -1) == ROGUE_SKIN_TIMELESS);
		run.event = ROGUE_EVENT_OXIDE_DUEL;
		skins.equipped[character] = character % (ROGUE_SKIN_TIMELESS + 1);
	}
	RogueSkins_Encode(&skins, bytes);
	CHECK(RogueSkins_Decode(&restored, bytes, sizeof(bytes)) && !memcmp(&skins, &restored, sizeof(skins)));
	CHECK(!RogueSkins_Decode(&restored, bytes, sizeof(bytes) - 1));
	bytes[5 + 2 * (FAKE_CRASH + 1)] = 255;
	CHECK(!RogueSkins_Decode(&restored, bytes, sizeof(bytes)) && !memcmp(&skins, &restored, sizeof(skins)));
	memset(&skins, 0, sizeof(skins));
	run.campaign = true;
	run.wins = 10;
	run.phase = ROGUE_DEFEAT;
	CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
	run.phase = ROGUE_REWARD;
	run.lastRaceProtected = true;
	CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
	run.lastRaceProtected = false;
	run.campaign = false;
	CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
	run.campaign = true;
	run.event = ROGUE_EVENT_OXIDE_CALLING_CARD;
	CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
	run.event = ROGUE_EVENT_OXIDE_DUEL;
	run.character = NITROS_OXIDE;
	CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
	run.character = COCO_BANDICOOT;
	run.wins = 15;
	CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_BLACK);
	CHECK(RogueSkins_Cycle(&skins, COCO_BANDICOOT, ROGUE_SKIN_ORIGINAL, 1) == ROGUE_SKIN_BLACK);
	CHECK(RogueSkins_Cycle(&skins, CRASH_BANDICOOT, ROGUE_SKIN_ORIGINAL, -1) == ROGUE_SKIN_GHOST);
	skins.equipped[CRASH_BANDICOOT] = ROGUE_SKIN_GHOST;
	RogueSkins_Encode(&skins, bytes);
	CHECK(RogueSkins_Decode(&restored, bytes, sizeof(bytes)) &&
	      restored.equipped[CRASH_BANDICOOT] == ROGUE_SKIN_GHOST && restored.unlocked[CRASH_BANDICOOT] == 0);
	bytes[5 + 2 * (FAKE_CRASH + 1) + COCO_BANDICOOT] = ROGUE_SKIN_RED;
	CHECK(!RogueSkins_Decode(&restored, bytes, sizeof(bytes)));
}

static void test_event_skin_finish(unsigned seed, enum RogueRaceEvent event, enum RogueSkin skin)
{
	// A collection from before NITRO GREEN already has red equipped on Crash.
	uint8_t old[ROGUE_SKINS_V1_SIZE] = {'C', 'T', 'S', 'K', 1, 2};
	old[5 + FAKE_CRASH + 1] = ROGUE_SKIN_RED;
	struct RogueSkins skins;
	CHECK(RogueSkins_Decode(&skins, old, sizeof(old)));
	for (int mode = 0; mode < 3; mode++)
	{
		const int racer = COCO_BANDICOOT + mode;
		struct RogueRun run;
		RogueRun_Start(&run, seed, racer, tracks, COUNT(tracks));
		run.campaign = mode == 0;
		CHECK(mode == 2 ? RogueRun_BeginDailyRace(&run) : RogueRun_BeginRace(&run));
		CHECK(run.event == event);
		CHECK(RogueSkins_Award(&skins, &run) == ROGUE_SKIN_ORIGINAL);
		struct RogueRun loss = run, extraLife = run;
		extraLife.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
		CHECK(RogueRun_FinishRace(&loss, false, 50000, 7) && loss.phase == ROGUE_DEFEAT);
		CHECK(RogueRun_FinishRace(&extraLife, false, 50000, 7) && extraLife.lastRaceProtected);
		CHECK(RogueSkins_Award(&skins, &loss) == ROGUE_SKIN_ORIGINAL);
		CHECK(RogueSkins_Award(&skins, &extraLife) == ROGUE_SKIN_ORIGINAL);
		CHECK(RogueRun_FinishRace(&run, true, 50000, 7));
		CHECK(run.wumpaBank == (event == ROGUE_EVENT_NITRO_VISION ? 7u : 12u));
		CHECK(RogueSkins_Award(&skins, &run) == skin);
		CHECK(skins.equipped[racer] == ROGUE_SKIN_ORIGINAL);
	}
	CHECK(skins.equipped[CRASH_BANDICOOT] == ROGUE_SKIN_RED && !RogueSkins_Has(&skins, CRASH_BANDICOOT, skin));
	uint8_t saved[ROGUE_SKINS_FILE_SIZE];
	struct RogueSkins restored;
	RogueSkins_Encode(&skins, saved);
	CHECK(RogueSkins_Decode(&restored, saved, sizeof(saved)) && !memcmp(&restored, &skins, sizeof(skins)));
}

static void test_wumpa_skin(void)
{
	struct RogueSkins skins = {0};
	uint8_t bytes[ROGUE_SKINS_FILE_SIZE];
	unsigned reward = 1u << ROGUE_SKIN_WUMPA_FRUIT;
	skins.unlocked[COCO_BANDICOOT] = 1u << ROGUE_SKIN_BOOST_PAD;
	skins.equipped[COCO_BANDICOOT] = ROGUE_SKIN_BOOST_PAD;
	CHECK(!RogueSkins_CollectWumpa(&skins, NITROS_OXIDE, 1000));
	CHECK(!RogueSkins_CollectWumpa(&skins, CRASH_BANDICOOT, 999));
	CHECK(!RogueSkins_Has(&skins, CRASH_BANDICOOT, ROGUE_SKIN_WUMPA_FRUIT));
	RogueSkins_Encode(&skins, bytes);
	struct RogueSkins restored;
	CHECK(RogueSkins_Decode(&restored, bytes, sizeof(bytes)) && restored.wumpaCollected[CRASH_BANDICOOT] == 999);
	bytes[4] = 2;
	CHECK(RogueSkins_Decode(&restored, bytes, ROGUE_SKINS_V2_SIZE) && restored.wumpaCollected[CRASH_BANDICOOT] == 0);
	CHECK(restored.equipped[COCO_BANDICOOT] == ROGUE_SKIN_BOOST_PAD);
	CHECK(RogueSkins_CollectWumpa(&skins, CRASH_BANDICOOT, 3) == reward && skins.wumpaCollected[CRASH_BANDICOOT] == 1000);
	CHECK(!RogueSkins_CollectWumpa(&skins, CRASH_BANDICOOT, 1));
	CHECK(!RogueSkins_Has(&skins, COCO_BANDICOOT, ROGUE_SKIN_WUMPA_FRUIT));
	skins.equipped[CRASH_BANDICOOT] = ROGUE_SKIN_WUMPA_FRUIT;
	RogueSkins_Encode(&skins, bytes);
	CHECK(RogueSkins_Decode(&restored, bytes, sizeof(bytes)) && restored.equipped[CRASH_BANDICOOT] == ROGUE_SKIN_WUMPA_FRUIT);
	bytes[ROGUE_SKINS_V2_SIZE]++; // 1,001 is outside the saved range.
	CHECK(!RogueSkins_Decode(&restored, bytes, sizeof(bytes)));
}

static void test_campaign(void)
{
	struct RogueRun run, saved;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&run, 12345, CRASH_BANDICOOT, tracks, COUNT(tracks));
	run.campaign = true;
	unsigned seen = 0;
	for (unsigned stage = 1; stage <= ROGUE_CAMPAIGN_LENGTH; stage++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_RaceNumber(&run) == stage);
		bool boss = stage % ROGUE_BOSS_INTERVAL == 0;
		CHECK((run.event == ROGUE_EVENT_OXIDE_DUEL) == boss);
		CHECK((run.currentTrack == OXIDE_STATION) == boss);
		if (boss)
		{
			int opponents[ROGUE_OPPONENT_COUNT];
			CHECK(RogueRun_OpponentCount(&run) == 1 && RogueRun_RollOpponents(&run, opponents) == 1);
			CHECK(opponents[0] == NITROS_OXIDE && !RogueRun_CanTakeShortcuts(&run));
			struct RogueBotPace pace = RogueRun_BotPace(&run, 1, 0, 0);
			CHECK(pace.boostStart && pace.startLeadTicks == DOT_LIGHT_TIMER_HIDE - 1);
			CHECK(pace.bossBonusPercent == 10 * (int)(stage / ROGUE_BOSS_INTERVAL - 1));
			CHECK(pace.speedCapBonusPercent == 0);
		}
		else
		{
			CHECK(!(seen & (1u << run.currentTrack)));
			seen |= 1u << run.currentTrack;
		}
		if (stage == 3 || stage == 5 || stage == 20)
		{
			int track = run.currentTrack;
			enum RogueRaceEvent event = run.event;
			run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
			CHECK(RogueRun_FinishRace(&run, false, 60, 0) && run.lastRaceProtected);
			CHECK(RogueRun_RaceNumber(&run) == stage && RogueRun_LeaveShop(&run));
			CHECK(RogueRun_BeginRace(&run) && run.currentTrack == track && run.event == event);
		}
		CHECK(RogueRun_EncodeCheckpoint(&run, bytes) && bytes[4] == 30);
		CHECK(RogueRun_DecodeCheckpoint(&saved, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		CHECK(saved.campaign && saved.event == run.event && saved.currentTrack == run.currentTrack);
		CHECK(RogueRun_RaceNumber(&saved) == stage && saved.wumpaBank == run.wumpaBank);
		if (boss)
		{
			CHECK(RogueRun_FinishRace(&saved, false, 90, 0));
			CHECK(saved.phase == ROGUE_DEFEAT && !RogueRun_BeginRace(&saved));
			bytes[15] = (uint8_t)(stage - 2);
			CHECK(!RogueRun_DecodeCheckpoint(&saved, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		}
		CHECK(RogueRun_FinishRace(&run, true, 100, 2));
		CHECK(!RogueRun_FinishRace(&run, true, 100, 2));
		if (stage < ROGUE_CAMPAIGN_LENGTH) CHECK(RogueRun_LeaveShop(&run));
	}
	CHECK(run.phase == ROGUE_VICTORY && run.wins == 20 && run.protectedLosses == 3);
	CHECK(!RogueRun_LeaveShop(&run) && !RogueRun_BeginRace(&run) && !RogueRun_EncodeCheckpoint(&run, bytes));
	// Campaign retries still count in the statistics, but Endless starts on grid 21.
	run.character = COCO_BANDICOOT;
	run.engine = ROGUE_ENGINE_SPEED;
	run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] = 2;
	run.upgradeRanks[ROGUE_UPGRADE_ALL_IN] = 1;
	run.allInCooldown = 1;
	run.unranked = true;
	run.itemHits = 7;
	run.rescues = 3;
	uint32_t bank = run.wumpaBank;
	struct RogueRun preview = run;
	CHECK(RogueRun_ContinueEndless(&preview) && RogueRun_LeaveShop(&preview) && RogueRun_BeginRace(&preview));
	CHECK(RogueRun_ContinueEndless(&run) && !RogueRun_ContinueEndless(&run));
	CHECK(run.rewardCount == ROGUE_REWARD_COUNT && run.shopRerolls == 0);
	CHECK(!run.campaign && run.phase == ROGUE_REWARD && RogueRun_RaceNumber(&run) == 20);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(run.currentTrack == preview.currentTrack && run.event == preview.event && run.rng == preview.rng);
	CHECK(run.currentTrack != OXIDE_STATION && run.event != ROGUE_EVENT_OXIDE_DUEL && RogueRun_RaceNumber(&run) == 21);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes) && bytes[4] == 30);
	CHECK(RogueRun_DecodeCheckpoint(&saved, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(saved.seed == 12345 && saved.rng == run.rng && saved.unranked && !saved.campaign);
	CHECK(saved.wins == 20 && saved.wumpaBank == bank && saved.engine == ROGUE_ENGINE_SPEED && saved.character == COCO_BANDICOOT);
	CHECK(saved.protectedLosses == 3 && saved.protectedLossTimeMs == 180 && saved.raceTimeMs == 2180);
	CHECK(saved.itemHits == 7 && saved.rescues == 3 && saved.allInCooldown == 1);
	CHECK(memcmp(saved.upgradeRanks, run.upgradeRanks, sizeof(run.upgradeRanks)) == 0 && RogueRun_RaceNumber(&saved) == 21);
	bytes[ROGUE_CHECKPOINT_V12_SIZE] = (saved.protectedLosses + 1) << 1;
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	saved.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
	CHECK(RogueRun_FinishRace(&saved, false, 90, 2) && RogueRun_LeaveShop(&saved));
	struct RogueSkins collection = {0};
	for (unsigned stage = 22; stage <= 40; stage++)
	{
		if (stage == 30) saved.character = PINSTRIPE;
		CHECK(RogueRun_BeginRace(&saved) && RogueRun_RaceNumber(&saved) == stage);
		bool boss = stage == 25 || stage == 30;
		CHECK((saved.event == ROGUE_EVENT_OXIDE_DUEL) == boss);
		if (boss)
		{
			CHECK(RogueSkins_Award(&collection, &saved) == ROGUE_SKIN_ORIGINAL);
			CHECK(saved.currentTrack == OXIDE_STATION && RogueRun_OpponentCount(&saved) == 1);
			int grid[ROGUE_OPPONENT_COUNT];
			CHECK(RogueRun_RollOpponents(&saved, grid) == 1 && grid[0] == NITROS_OXIDE);
			struct RogueBotPace pace = RogueRun_BotPace(&saved, 1, 0, 0);
			CHECK(pace.boostStart && pace.startLeadTicks == DOT_LIGHT_TIMER_HIDE - 1);
			CHECK(pace.speedCapBonusPercent == (stage == 25 ? 10 : 20));
			CHECK(pace.bossBonusPercent == (stage == 25 ? 40 : 50));
			CHECK(RogueRun_EncodeCheckpoint(&saved, bytes) && RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
			CHECK(!run.campaign && RogueRun_RaceNumber(&run) == stage && run.event == ROGUE_EVENT_OXIDE_DUEL);
			CHECK(RogueRun_FinishRace(&run, false, 200, 0) && run.phase == ROGUE_DEFEAT);
			CHECK(RogueSkins_Award(&collection, &run) == ROGUE_SKIN_ORIGINAL);
			run = saved;
			run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
			CHECK(RogueRun_FinishRace(&run, false, 200, 0) && run.lastRaceProtected);
			CHECK(RogueSkins_Award(&collection, &run) == ROGUE_SKIN_ORIGINAL);
			// A pre-update checkpoint could have already drawn a normal race for this grid.
			struct RogueRun old = saved;
			old.currentTrack = COCO_PARK;
			old.tracksRemaining &= ~(1u << COCO_PARK);
			old.event = ROGUE_EVENT_DISCO_NIGHT;
			CHECK(RogueRun_EncodeCheckpoint(&old, bytes) && RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
			CHECK(run.currentTrack == OXIDE_STATION && run.event == ROGUE_EVENT_OXIDE_DUEL);
			CHECK(run.rng == saved.rng && run.wumpaBank == saved.wumpaBank && (run.tracksRemaining & (1u << COCO_PARK)));
			old.phase = ROGUE_READY;
			CHECK(RogueRun_BeginDailyRace(&old) && old.event != ROGUE_EVENT_OXIDE_DUEL);
		}
		CHECK(RogueRun_FinishRace(&saved, true, 90, 2) && saved.phase == ROGUE_REWARD);
		if (boss)
		{
			enum RogueSkin expected = stage == 25 ? ROGUE_SKIN_PLATINUM : ROGUE_SKIN_RAINBOW;
			CHECK(RogueSkins_Award(&collection, &saved) == expected);
			CHECK(RogueSkins_Award(&collection, &saved) == ROGUE_SKIN_ORIGINAL);
		}
		CHECK(RogueRun_LeaveShop(&saved));
	}
	CHECK(collection.unlocked[COCO_BANDICOOT] == (1u << ROGUE_SKIN_PLATINUM));
	CHECK(collection.unlocked[PINSTRIPE] == (1u << ROGUE_SKIN_RAINBOW));
	RogueRun_Start(&run, 12345, CRASH_BANDICOOT, tracks, COUNT(tracks));
	run.campaign = run.unranked = true;
	CHECK(RogueRun_BeginRace(&run) && RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&saved, bytes, sizeof(bytes), tracks, COUNT(tracks)) && saved.campaign && saved.unranked);
}

static void test_rng(void)
{
	struct RogueRun run;
	RogueRun_Reset(&run);
	CHECK(RogueRun_NextRandom(&run) == UINT32_C(0xf12bfe00));
	CHECK(RogueRun_NextRandom(&run) == UINT32_C(0x20108b62));
	CHECK(RogueRun_NextRandom(&run) == UINT32_C(0x83e5dbf4));
}

static void check_offers(struct RogueRun *run)
{
	CHECK(run->rewardCount == ROGUE_REWARD_COUNT);
	for (unsigned i = 0; i < run->rewardCount; i++)
	{
		enum RogueUpgradeId reward = run->rewards[i];
		CHECK(run->upgradeRanks[reward] == 0 || RogueUpgrades[reward].repeatable);
		for (unsigned j = 0; j < i; j++)
		{
			CHECK(reward != run->rewards[j]);
		}
	}
}

static void test_endless_and_resume(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, FAKE_CRASH, tracks, COUNT(tracks));
	int previous = -1;
	for (unsigned race = 0; race < 1024; race++)
	{
		unsigned available = run.tracksRemaining;
		CHECK(RogueRun_BeginRace(&run));
		CHECK(!RogueRun_BeginRace(&run));
		unsigned chosen = 1u << run.currentTrack;
		if (race + 1 == 25 || race + 1 == 30)
		{
			CHECK(run.currentTrack == OXIDE_STATION && run.event == ROGUE_EVENT_OXIDE_DUEL);
		}
		else
		{
			if (!available) available = run.trackPool;
			CHECK(run.currentTrack != previous && (available & chosen));
		}
		CHECK(run.tracksRemaining == (available & ~chosen));
		previous = run.currentTrack;
		uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
		CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		CHECK(restored.wins == race && restored.rng == run.rng && restored.raceTimeMs == (uint64_t)race * 1234);
		CHECK(restored.character == FAKE_CRASH && restored.currentTrack == run.currentTrack && restored.tracksRemaining == run.tracksRemaining);
		CHECK(restored.event == run.event && restored.wumpaBank == run.wumpaBank);
		CHECK(memcmp(restored.upgradeRanks, run.upgradeRanks, sizeof(run.upgradeRanks)) == 0);
		CHECK(RogueRun_FinishRace(&run, true, 1234, 8));
		CHECK(RogueRun_FinishRace(&restored, true, 1234, 8));
		CHECK(!RogueRun_FinishRace(&run, false, 0, 8));
		CHECK(!RogueRun_EncodeCheckpoint(&run, bytes));
		check_offers(&run);
		CHECK(memcmp(restored.rewards, run.rewards, sizeof(run.rewards)) == 0);
		if (run.rewards[0] != ROGUE_UPGRADE_EXTRA_LIFE && run.wumpaBank >= RogueRun_ShopPrice(&run, run.rewards[0]))
		{
			CHECK(RogueRun_BuyUpgrade(&run, 0));
		}
		CHECK(RogueRun_LeaveShop(&run));
		CHECK(!RogueRun_BuyUpgrade(&run, 0));
	}
	CHECK(RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, false, 777, 8));
	CHECK(run.phase == ROGUE_DEFEAT && run.wins == 1024 && run.raceTimeMs == UINT64_C(1024) * 1234 + 777);
	CHECK(!RogueRun_BeginRace(&run) && !RogueRun_FinishRace(&run, true, 0, 8));

	RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, false, 1, 8));
	CHECK(run.phase == ROGUE_DEFEAT && run.wins == 0 && run.wumpaBank == 8);
}

static void test_legacy_and_corrupt_save(void)
{
	uint8_t legacy[29] = {'C', 'T', 'R', 'R', 1, 42, 0, 0, 0, 12, 0, 0, 0, COCO_BANDICOOT, 2, 2, 4, 5, 6, 7};
	legacy[20 + ROGUE_UPGRADE_EXTENDED_RESERVES] = 2;
	struct RogueRun run;
	CHECK(RogueRun_DecodeCheckpoint(&run, legacy, sizeof(legacy), tracks, COUNT(tracks)));
	CHECK(run.unranked);
	CHECK(run.phase == ROGUE_RACE && run.currentTrack == 6 && run.wins == 2 && run.character == COCO_BANDICOOT);
	CHECK(RogueRun_UpgradeEffects(&run).extraReservePercent == 10);
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes) - 1, tracks, COUNT(tracks)));
	bytes[14] = 99;
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 2;
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, ROGUE_CHECKPOINT_V2_SIZE, tracks, COUNT(tracks)));
	CHECK(run.event == ROGUE_EVENT_NONE);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 3;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_DISCO_NIGHT;
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, ROGUE_CHECKPOINT_V3_SIZE, tracks, COUNT(tracks)));
	CHECK(run.wumpaBank == 0 && run.event == ROGUE_EVENT_DISCO_NIGHT);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[4] = 4;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_MIRRORED_TRACK;
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, ROGUE_CHECKPOINT_V4_SIZE, tracks, COUNT(tracks)));
	CHECK(run.event == ROGUE_EVENT_GOLDEN_CRATES && run.protectedLosses == 0);
	CHECK(run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] == 0);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_COUNT;
	CHECK(!RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	legacy[15] = 4;
	legacy[20 + ROGUE_UPGRADE_EXTENDED_RESERVES] = 4;
	CHECK(RogueRun_DecodeCheckpoint(&run, legacy, sizeof(legacy), tracks, COUNT(tracks)));
	CHECK(run.wins == 4 && run.currentTrack != 4 && run.currentTrack != 5 && run.currentTrack != 6 && run.currentTrack != 7);
}

static void test_retired_reward_checkpoint(void)
{
	uint8_t old[119] = {'C', 'T', 'R', 'R', 2};
	old[15] = 3;  // Three wins and three free rewards in the v2 format.
	old[107] = 1; // Juiced Start
	old[111] = 1; // Recovery Turbo
	old[115] = 1; // Tight Pockets
	struct RogueRun run;
	CHECK(RogueRun_DecodeCheckpoint(&run, old, sizeof(old), tracks, COUNT(tracks)));
	struct RogueEffects effects = RogueRun_UpgradeEffects(&run);
	CHECK(run.wins == 3 && effects.startingWumpa == 0 && effects.recoveryTurbo && effects.keepWumpaOnSpin);
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(ROGUE_CHECKPOINT_V18_SIZE == 171 && bytes[107] == 0 && bytes[111] == 1 && bytes[115] == 1);
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
}

static void test_stackable_rewards(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, COCO_BANDICOOT, tracks, COUNT(tracks));
	for (unsigned race = 0; race < 512; race++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 1000, 10));
		for (unsigned i = run.rewardCount; i > 0; i--)
		{
			enum RogueUpgradeId id = run.rewards[i - 1];
			if ((id == ROGUE_UPGRADE_HANDLING || id == ROGUE_UPGRADE_TOP_SPEED || id == ROGUE_UPGRADE_FRUIT_ON_HIT) &&
			    run.upgradeRanks[id] < 3 && run.wumpaBank >= RogueRun_UpgradePrice(id))
			{
				uint32_t oldBank = run.wumpaBank;
				CHECK(RogueRun_BuyUpgrade(&run, i - 1));
				CHECK(oldBank - run.wumpaBank == (id == ROGUE_UPGRADE_FRUIT_ON_HIT ? 20 : 10));
				if (id == ROGUE_UPGRADE_FRUIT_ON_HIT)
					CHECK((unsigned)RogueRun_UpgradeEffects(&run).wumpaPerItemHit == run.upgradeRanks[id]);
			}
		}
		CHECK(RogueRun_LeaveShop(&run));
		if (run.upgradeRanks[ROGUE_UPGRADE_HANDLING] == 3 && run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] == 3 &&
		    run.upgradeRanks[ROGUE_UPGRADE_FRUIT_ON_HIT] == 3)
			break;
	}
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_BeginRace(&run) && RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	struct RogueEffects effects = RogueRun_UpgradeEffects(&restored);
	CHECK(effects.handlingPercent == 30 && effects.topSpeedPercent == 6 && effects.boostSpeedPercent == 15);
	CHECK(effects.wumpaPerItemHit == 3);
}

static void test_rewards(void)
{
	enum { SAMPLES = 4096 };
	unsigned offers[ROGUE_UPGRADE_COUNT] = {0};
	for (unsigned seed = 0; seed < SAMPLES; seed++)
	{
		struct RogueRun run;
		RogueRun_Start(&run, seed, 0, tracks, COUNT(tracks));
		run.wins = 1;
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 0, 8));
		check_offers(&run);
		for (unsigned i = 0; i < run.rewardCount; i++)
		{
			offers[run.rewards[i]]++;
		}
	}
	CHECK(ROGUE_UPGRADE_COUNT == 36);
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		CHECK(offers[i] > 0);
	}
	CHECK(offers[ROGUE_UPGRADE_EXTENDED_RESERVES] > offers[ROGUE_UPGRADE_WUMPA]);
	for (enum RogueUpgradeId id = ROGUE_UPGRADE_ACCELERATION; id <= ROGUE_UPGRADE_TOP_SPEED; id++)
		CHECK(RogueUpgrades[id].rarity == ROGUE_COMMON && RogueRun_UpgradePrice(id) == 10);
	CHECK(RogueUpgrades[ROGUE_UPGRADE_RIVAL_BOUNTY].rarity == ROGUE_COMMON);
	CHECK(offers[ROGUE_UPGRADE_RIVAL_BOUNTY] > offers[ROGUE_UPGRADE_WUMPA]);
	CHECK(RogueUpgrades[ROGUE_UPGRADE_SPARE_SHIELD].rarity == ROGUE_UNCOMMON);
	CHECK(offers[ROGUE_UPGRADE_SPARE_SHIELD] > offers[ROGUE_UPGRADE_RESCUE]);
	struct RogueRun run;
	RogueRun_Reset(&run);
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		run.upgradeRanks[i] = RogueUpgrades[i].repeatable ? 2 : 1;
	}
	struct RogueEffects e = RogueRun_UpgradeEffects(&run);
	CHECK(e.startingWumpa == 8 && e.startingTurbo && e.keepWumpaOnFalls && e.keepWumpaOnSpin);
	CHECK(e.accelerationPercent == 20 && e.handlingPercent == 20 && e.topSpeedPercent == 4 && e.boostSpeedPercent == 10);
	CHECK(e.extraReservePercent == 25 && e.padReservePercent == 30 && e.driftReservePercent == 20 && e.launchReservePercent == 30);
	CHECK(e.spareShieldCharges == 2 && e.cleanLapReserves == 360 && e.comebackTurbo && e.recoveryTurbo);
	CHECK(e.reservesPerItemHit == 240 && e.extraPickupWumpa == 1 && e.extraItemSizePercent == 50 && e.wumpaPerItemHit == 2);
	RogueRun_Start(&run, 0, 0, tracks, COUNT(tracks));
	e = RogueRun_UpgradeEffects(&run);
	CHECK(!e.spareShieldCharges && !e.recoveryTurbo && e.extraReservePercent == 0);
}

static bool shop_offers(const struct RogueRun *run, enum RogueUpgradeId id)
{
	for (unsigned i = 0; i < run->rewardCount; i++)
		if (run->rewards[i] == id) return true;
	return false;
}

static void test_custom_shop_chances(void)
{
	enum { SHOPS = 100000 };
	static const struct { enum RogueUpgradeId id; int first, later; } chances[] = {
	    {ROGUE_UPGRADE_BLOW_UP, 901, 939}, {ROGUE_UPGRADE_EXTENDED_RESERVES, 801, 839},
	    {ROGUE_UPGRADE_TOP_SPEED, 5001, 3039}, {ROGUE_UPGRADE_ACCELERATION, 5001, 3039},
	    {ROGUE_UPGRADE_HANDLING, 5001, 3039}, {ROGUE_UPGRADE_SPARE_SHIELD, 5000, 2029},
	    {ROGUE_UPGRADE_WUMPA, 366, 234}, {ROGUE_UPGRADE_MASK_UP, 1037, 520},
	};
	int first[COUNT(chances)] = {0}, later[COUNT(chances)] = {0};
	for (unsigned seed = 0; seed < SHOPS; seed++)
	{
		struct RogueRun race = {.phase = ROGUE_RACE, .rng = seed};
		struct RogueRun shop = race;
		CHECK(RogueRun_FinishRace(&shop, true, 100, 10));
		check_offers(&shop);
		for (unsigned i = 0; i < COUNT(chances); i++) first[i] += shop_offers(&shop, chances[i].id);
		race.wins = 1;
		shop = race;
		CHECK(RogueRun_FinishRace(&shop, true, 100, 10));
		check_offers(&shop);
		for (unsigned i = 0; i < COUNT(chances); i++) later[i] += shop_offers(&shop, chances[i].id);
		bool offered = shop_offers(&shop, ROGUE_UPGRADE_SPARE_SHIELD);
		CHECK(RogueRun_RerollShop(&shop));
		if (offered)
			CHECK(!shop_offers(&shop, ROGUE_UPGRADE_SPARE_SHIELD));

		// Owning other one-time upgrades removes them from the pool without changing the shield roll.
		race.upgradeRanks[ROGUE_UPGRADE_WUMPA_WALLET] = 1;
		race.upgradeRanks[ROGUE_UPGRADE_TURBO] = 1;
		shop = race;
		CHECK(RogueRun_FinishRace(&shop, true, 100, 10) && shop_offers(&shop, ROGUE_UPGRADE_SPARE_SHIELD) == offered);
		race.upgradeRanks[ROGUE_UPGRADE_SPARE_SHIELD] = 1;
		CHECK(RogueRun_FinishRace(&race, true, 100, 10) && shop_offers(&race, ROGUE_UPGRADE_SPARE_SHIELD) == offered);
	}
	for (unsigned i = 0; i < COUNT(chances); i++)
	{
		CHECK(abs(first[i] - chances[i].first * (SHOPS / 10000)) < SHOPS / 160);
		CHECK(abs(later[i] - chances[i].later * (SHOPS / 10000)) < SHOPS / 160);
	}
}

static void test_spare_shield_stacks(void)
{
	const enum RogueUpgradeId shield = ROGUE_UPGRADE_SPARE_SHIELD;
	struct RogueRun run, restored;
	RogueRun_Start(&run, 1, COCO_BANDICOOT, tracks, COUNT(tracks));
	run.wins = 1;
	for (unsigned copies = 0; copies < 3; copies++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
		run.rewards[0] = shield;
		unsigned price = 5 + 5 * copies;
		CHECK(RogueRun_ShopPrice(&run, shield) == price);
		run.wumpaBank = price - 1;
		CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.rewards[0] == shield && run.wumpaBank == price - 1);
		run.wumpaBank = price;
		CHECK(RogueRun_BuyUpgrade(&run, 0) && !run.wumpaBank);
		CHECK(RogueRun_UpgradeEffects(&run).spareShieldCharges == copies + 1);
		CHECK(RogueRun_LeaveShop(&run));
	}
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_BeginRace(&run) && RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(RogueRun_ShopPrice(&restored, shield) == 20 && RogueRun_UpgradeEffects(&restored).spareShieldCharges == 3);
	run.upgradeRanks[shield] = UINT32_MAX - 1;
	CHECK(RogueRun_ShopPrice(&run, shield) > UINT32_MAX);
	RogueRun_Reset(&run);
	CHECK(RogueRun_ShopPrice(&run, shield) == 5 && !RogueRun_UpgradeEffects(&run).spareShieldCharges);
}

static void test_wumpa_wallet(void)
{
	const enum RogueUpgradeId wallet = ROGUE_UPGRADE_WUMPA_WALLET;
	CHECK(RogueUpgrades[wallet].rarity == ROGUE_COMMON && RogueRun_UpgradePrice(wallet) == 10 && !RogueUpgrades[wallet].repeatable);
	struct RogueRun run, restored;
	RogueRun_Start(&run, 1, COCO_BANDICOOT, tracks, COUNT(tracks));
	run.campaign = true;
	CHECK(RogueRun_WumpaCapacity(&run) == 10 && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, true, 100, 15) && run.finishWumpa == 10);
	run.rewards[0] = wallet;
	uint32_t bank = run.wumpaBank;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == bank - 10 && RogueRun_WumpaCapacity(&run) == 15);
	run.rewards[0] = wallet;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.upgradeRanks[wallet] == 1);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes) && RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.campaign && restored.upgradeRanks[wallet] == 1 && RogueRun_WumpaCapacity(&restored) == 15);
	for (unsigned fruit = 10; fruit <= 16; fruit++)
	{
		struct RogueRun race = restored;
		CHECK(RogueRun_FinishRace(&race, true, 100, fruit) && race.finishWumpa == (fruit > 15 ? 15 : fruit));
		CHECK(race.wumpaBank == restored.wumpaBank + race.finishWumpa + RogueRun_RaceWinWumpaBonus(&race));
		for (unsigned i = 0; i < race.rewardCount; i++) CHECK(race.rewards[i] != wallet);
	}
	CHECK(RogueRun_FinishRace(&restored, false, 100, 15) && restored.wumpaBank == run.wumpaBank + 15);
	// Pre-wallet checkpoints used the version to distinguish campaign and continued runs.
	for (unsigned version = 21; version <= 23; version++)
	{
		bytes[4] = version;
		bytes[ROGUE_CHECKPOINT_V12_SIZE] = version == 21 ? 0 : 2;
		if (version == 23)
		{
			bytes[15] = 20;
			bytes[ROGUE_CHECKPOINT_V7_SIZE - 12] = 1;
		}
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V23_SIZE, tracks, COUNT(tracks)));
		CHECK(restored.campaign == (version == 22) && restored.campaignRetries == (version == 23));
		CHECK(RogueRun_WumpaCapacity(&restored) == 10 && !restored.upgradeRanks[wallet]);
	}
	RogueRun_Start(&restored, 1, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_WumpaCapacity(&restored) == 10);
}

static void test_wumpa_shop(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 1, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 3));
	CHECK(!RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(run.finishWumpa == 3 && run.wumpaBank == 8);
	CHECK(!RogueRun_BuyUpgrade(&run, 0));
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.event = ROGUE_EVENT_MIRRORED_TRACK;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 8 && restored.event == ROGUE_EVENT_GOLDEN_CRATES);
	CHECK(RogueRun_FinishRace(&restored, true, 100, 2));
	restored.rewards[0] = ROGUE_UPGRADE_TURBO;
	restored.rewards[1] = ROGUE_UPGRADE_SPARE_SHIELD;
	restored.rewardCount = 2;
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_TURBO) == 10);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_POCKET_WUMPA) == 25);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_WUMPA) == 30);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_RESCUE) == 35);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_SPARE_SHIELD) == 5);
	CHECK(RogueRun_BuyUpgrade(&restored, 0) && restored.wumpaBank == 5 && restored.rewardCount == 1);
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_TURBO] == 1 && restored.rewards[0] == ROGUE_UPGRADE_SPARE_SHIELD);
	CHECK(RogueRun_BuyUpgrade(&restored, 0) && restored.wumpaBank == 0);
	CHECK(RogueRun_LeaveShop(&restored) && RogueRun_BeginRace(&restored));
	CHECK(RogueRun_FinishRace(&restored, true, 100, 5));
	restored.rewards[0] = ROGUE_UPGRADE_SPARE_SHIELD;
	CHECK(restored.wumpaBank == 10 && RogueRun_BuyUpgrade(&restored, 0));
	CHECK(restored.wumpaBank == 0 && restored.upgradeRanks[ROGUE_UPGRADE_SPARE_SHIELD] == 2);

	RogueRun_Start(&run, 2, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 0));
	CHECK(run.wumpaBank == 5 && run.finishWumpa == 0);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, true, 100, 12));
	CHECK(run.wumpaBank == 20 && run.finishWumpa == 10);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 20);

	RogueRun_Start(&run, 2, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, true, 100, 10) && run.wumpaBank == 30);
	run.rewards[0] = ROGUE_UPGRADE_TURBO;
	run.rewards[1] = ROGUE_UPGRADE_EXTENDED_RESERVES;
	run.rewards[2] = ROGUE_UPGRADE_PAD_SPECIALIST;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && RogueRun_BuyUpgrade(&run, 0) && RogueRun_BuyUpgrade(&run, 0));
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wins == 2 && restored.wumpaBank == 0 && restored.upgradeRanks[ROGUE_UPGRADE_PAD_SPECIALIST] == 1);

	restored.event = ROGUE_EVENT_NONE;
	CHECK(RogueRun_FinishRace(&restored, true, 100, 10));
	restored.rewards[0] = ROGUE_UPGRADE_WUMPA;
	restored.rewards[1] = ROGUE_UPGRADE_POCKET_WUMPA;
	CHECK(restored.wumpaBank == 15 && !RogueRun_BuyUpgrade(&restored, 0));
	CHECK(!RogueRun_BuyUpgrade(&restored, 1));
	restored.wumpaBank = 25;
	CHECK(RogueRun_BuyUpgrade(&restored, 1) && restored.wumpaBank == 0);
	CHECK(RogueRun_UpgradeEffects(&restored).startingWumpa == 3);
	for (unsigned race = 0; race < 2; race++)
	{
		CHECK(RogueRun_LeaveShop(&restored) && RogueRun_BeginRace(&restored));
		restored.event = ROGUE_EVENT_NONE;
		CHECK(RogueRun_FinishRace(&restored, true, 100, 10));
	}
	restored.rewards[0] = ROGUE_UPGRADE_WUMPA;
	CHECK(restored.wumpaBank == 30 && RogueRun_BuyUpgrade(&restored, 0) && restored.wumpaBank == 0);
	CHECK(RogueRun_UpgradeEffects(&restored).startingWumpa == 8);
}

static void test_late_win_bonus(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 20, COCO_BANDICOOT, tracks, COUNT(tracks));
	for (unsigned race = 1; race <= 10; race++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
		CHECK(run.wins == race && run.wumpaBank == race * 15);
		CHECK(RogueRun_LeaveShop(&run));
	}
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 8));
	CHECK(run.wins == 11 && run.finishWumpa == 8 && run.wumpaBank == 168);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wins == 11 && restored.wumpaBank == 168);
	restored.wumpaBank = 178;
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 178);
	CHECK(RogueRun_FinishRace(&run, false, 100, 8));
	CHECK(run.wins == 11 && run.wumpaBank == 176 && run.phase == ROGUE_DEFEAT);
}

static void test_cpu_difficulty(void)
{
	enum { MEDIUM = 80, HARD = 240 };
	struct RogueRun run;
	RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == MEDIUM);
	CHECK(RogueRun_BeginRace(&run));
	run.event = ROGUE_EVENT_NONE;
	for (unsigned wins = 0; wins <= 15; wins++)
	{
		run.wins = wins;
		CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == (wins < 14 ? MEDIUM + (int)wins * 12 : HARD));
		CHECK(RogueRun_CanTakeShortcuts(&run) == (wins >= 10));
	}
	run.wins = 3;
	run.upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] = 1;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == 146);
	run.wins = UINT32_MAX;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == HARD);
	CHECK(RogueRun_CpuDifficulty(&run, 320, HARD) == 320);
	run.wins = 0;
	run.event = ROGUE_EVENT_PENGUIN_YAY;
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == HARD);
	RogueRun_Reset(&run);
	CHECK(RogueRun_CpuDifficulty(&run, MEDIUM, HARD) == MEDIUM);
}

static void test_opponents(void)
{
	unsigned seen = 0;
	unsigned oxideCount = 0;
	for (unsigned seed = 0; seed < 2048; seed++)
	{
		struct RogueRun run;
		RogueRun_Start(&run, seed, seed % (FAKE_CRASH + 1), tracks, COUNT(tracks));
		CHECK(RogueRun_BeginRace(&run));
		run.event = ROGUE_EVENT_NONE;
		uint32_t rng = run.rng;
		for (unsigned tier = 0; tier <= ROGUE_MAX_DIFFICULTY_TIER; tier++)
		{
			run.wins = tier;
			int opponents[ROGUE_OPPONENT_COUNT], replay[ROGUE_OPPONENT_COUNT];
			unsigned rival = RogueRun_RollOpponents(&run, opponents);
			CHECK(rival == RogueRun_RollOpponents(&run, replay));
			CHECK(memcmp(opponents, replay, sizeof(opponents)) == 0 && run.rng == rng);
			CHECK(tier != 0 || rival == 0);
			CHECK(tier != ROGUE_MAX_DIFFICULTY_TIER || rival != 0);
			unsigned members = 1u << run.character;
			for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
			{
				int racer = opponents[i];
				CHECK(racer >= CRASH_BANDICOOT && racer <= NITROS_OXIDE && (members & (1u << racer)) == 0);
				CHECK((racer > PURA) == ((rival & (1u << i)) != 0));
				members |= 1u << racer;
				seen |= 1u << racer;
				if (racer == NITROS_OXIDE)
				{
					CHECK(tier == ROGUE_MAX_DIFFICULTY_TIER);
					oxideCount++;
				}
			}
		}
	}
	CHECK(seen == (1u << (NITROS_OXIDE + 1)) - 1u && oxideCount > 16 && oxideCount < 128);
}

static void test_late_rivals(void)
{
	unsigned penta = 0, oxide = 0, both = 0;
	for (unsigned seed = 0; seed < 4096; seed++)
	{
		struct RogueRun run;
		RogueRun_Start(&run, seed, FAKE_CRASH, tracks, COUNT(tracks));
		run.wins = ROGUE_LATE_RACE_WINS;
		int opponents[ROGUE_OPPONENT_COUNT], replay[ROGUE_OPPONENT_COUNT];
		unsigned rivals = RogueRun_RollOpponents(&run, opponents);
		CHECK(rivals == RogueRun_RollOpponents(&run, replay));
		CHECK(memcmp(opponents, replay, sizeof(opponents)) == 0);
		unsigned seen = 1u << run.character;
		unsigned guests = 0;
		for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
		{
			int racer = opponents[i];
			CHECK((seen & (1u << racer)) == 0);
			seen |= 1u << racer;
			guests += racer >= PURA;
			CHECK((racer > PURA) == ((rivals & (1u << i)) != 0));
		}
		CHECK(guests <= 3);
		penta += (seen & (1u << PENTA_PENGUIN)) != 0;
		oxide += (seen & (1u << NITROS_OXIDE)) != 0;
		if ((rivals & (rivals - 1)) != 0)
		{
			CHECK((seen & ((1u << PENTA_PENGUIN) | (1u << NITROS_OXIDE))) == ((1u << PENTA_PENGUIN) | (1u << NITROS_OXIDE)));
			both++;
		}
	}
	CHECK(penta > 1300 && penta < 1550 && oxide > 510 && oxide < 720 && both > 150 && both < 280);
}

static void test_shortcut_bank(void)
{
	struct RogueRun run, restored;
	unsigned total = 0;
	for (unsigned track = 0; track < COUNT(tracks); track++)
	{
		unsigned count;
		const struct RogueShortcutGate *gates = RogueRun_ShortcutGates(track, &count);
		for (unsigned i = 0; i < count; i++)
		{
			const struct RogueShortcutGate *g = &gates[i];
			unsigned checkpoint = track == OXIDE_STATION ? 83 : 0;
			int mid[] = {(g->ax + g->bx)/2, (g->minY + g->maxY)/2, (g->az + g->bz)/2};
			int from[] = {mid[0] + (g->signX - mid[0])/16, mid[1], mid[2] + (g->signZ - mid[2])/16};
			int to[] = {2*mid[0]-from[0], mid[1], 2*mid[2]-from[2]};
			RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
			CHECK(RogueRun_BeginRace(&run));
			run.currentTrack = track;
			run.wumpaBank = 62;
			run.event = ROGUE_EVENT_NONE;
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, from, to));
			run.event = ROGUE_EVENT_NO_CUTTING_CORNERS;
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, to, from));
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, from, from));
			from[1] = to[1] = g->minY - 1;
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, from, to));
			from[1] = to[1] = g->maxY + 1;
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, from, to));
			from[1] = to[1] = mid[1];
			int warp[] = {from[0], mid[1] + 2048, from[2]};
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, warp, to));
			int outsideFrom[] = {from[0] + 2*(g->bx-g->ax), mid[1], from[2] + 2*(g->bz-g->az)};
			int outsideTo[] = {to[0] + 2*(g->bx-g->ax), mid[1], to[2] + 2*(g->bz-g->az)};
			CHECK(!RogueRun_CheckShortcut(&run, checkpoint, outsideFrom, outsideTo));
			CHECK(run.wumpaBank == 62 && RogueRun_CheckShortcut(&run, checkpoint, from, to) && run.wumpaBank == 0);
			CHECK(RogueRun_FinishRace(&run, true, 100, 7) && run.wumpaBank == 12);
			total++;
		}
	}
	CHECK(total == 26);
	RogueRun_Start(&run, 324, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && run.currentTrack == OXIDE_STATION && run.event == ROGUE_EVENT_NO_CUTTING_CORNERS);
	run.wumpaBank = 30;
	// Follow the approach around the uphill bend, then jump the rail before the big pad.
	int uphillFrom[] = {6002, -812, 12024}, uphillTo[] = {6622, -502, 12302};
	CHECK(!RogueRun_CheckShortcut(&run, 82, uphillFrom, uphillTo));
	int railFrom[] = {6620, -475, 11890}, railTo[] = {6730, -400, 11685};
	CHECK(RogueRun_CheckShortcut(&run, 82, railFrom, railTo) && run.wumpaBank == 0);
	run.wumpaBank = 30;
	// The later space jump descends through the same line between restart nodes 123 and 124.
	// Its last road quad carries checkpoint 119 until the kart lands.
	int crossFrom[] = {7200, -180, 12040}, crossTo[] = {7200, -530, 11720};
	CHECK(!RogueRun_CheckShortcut(&run, 119, crossFrom, crossTo));
	CHECK(RogueRun_CheckShortcut(&run, 83, crossFrom, crossTo) && run.wumpaBank == 0);
	run.wumpaBank = 30;
	int padFrom[] = {9662, 400, 12300}, padTo[] = {9755, 600, 11555};
	CHECK(!RogueRun_CheckShortcut(&run, 86, padFrom, padTo) && run.wumpaBank == 30);
	RogueRun_Start(&run, 75, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && run.currentTrack == BLIZZARD_BLUFF && run.event == ROGUE_EVENT_NO_CUTTING_CORNERS);
	RogueRun_Start(&run, 957, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && run.currentTrack == POLAR_PASS && run.event == ROGUE_EVENT_NO_CUTTING_CORNERS);
	RogueRun_Start(&run, 774, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, true, 100, 6) && RogueRun_LeaveShop(&run));
	CHECK(RogueRun_BeginRace(&run) && run.currentTrack == 6 && run.wumpaBank == 11 && run.event == ROGUE_EVENT_NO_CUTTING_CORNERS);
	uint8_t checkpoint[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.currentTrack = 8;
	run.tracksRemaining = run.trackPool & ~(1u << 8);
	run.event = ROGUE_EVENT_NO_CUTTING_CORNERS;
	CHECK(RogueRun_EncodeCheckpoint(&run, checkpoint));
	CHECK(RogueRun_DecodeCheckpoint(&restored, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
	CHECK(restored.event == run.event && restored.wumpaBank == 0);
	checkpoint[4] = 16;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
	checkpoint[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_FACING_BACKWARDS;
	CHECK(RogueRun_DecodeCheckpoint(&restored, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
}

static void test_event_odds(void)
{
	enum { SAMPLES = 32768 };
	static const struct { unsigned wins, regular, combo; bool daily; } stages[] = {
	    {0, 60, 0}, {3, 60, 0}, {5, 45, 0}, {8, 45, 0}, {10, 30, 0}, {15, 15, 20},
	    {20, 0, 40}, {25, 0, 75}, {30, 0, 75}, {30, 60, 0, true},
	};
	static const int courses[] = {CRASH_COVE, DINGO_CANYON, SLIDE_COLISEUM, CORTEX_CASTLE, HOT_AIR_SKYWAY, TURBO_TRACK};
	for (unsigned stage = 0; stage < COUNT(stages); stage++)
	{
		for (unsigned course = 0; course < COUNT(courses); course++)
		{
			unsigned counts[ROGUE_EVENT_COUNT] = {0};
			unsigned comboCount = 0;
			unsigned mirrorCount = 0;
			bool mirrorEligible = !stages[stage].daily && stages[stage].wins >= ROGUE_CAMPAIGN_LENGTH;
			bool pairs[ROGUE_EVENT_COUNT][ROGUE_EVENT_COUNT] = {0};
			unsigned uniquePairs = 0;
			int track = courses[course];
			bool shortcuts = RogueRun_ShortcutGates(track, NULL) != NULL;
			bool moonKarts = track != CORTEX_CASTLE && track != HOT_AIR_SKYWAY;
			bool gassy = track != TURBO_TRACK;
			int pool[] = {track, OXIDE_STATION};
			for (unsigned seed = 0; seed < SAMPLES; seed++)
			{
				struct RogueRun run;
				RogueRun_Start(&run, seed, 0, pool, COUNT(pool));
				run.wins = stages[stage].wins;
				run.campaign = !stages[stage].daily && run.wins < ROGUE_CAMPAIGN_LENGTH;
				run.tracksRemaining = 1u << track;
				CHECK(stages[stage].daily ? RogueRun_BeginDailyRace(&run) : RogueRun_BeginRace(&run));
				CHECK(run.currentTrack == track);
				CHECK(moonKarts || run.event != ROGUE_EVENT_ZERO_G);
				CHECK(gassy || run.event != ROGUE_EVENT_INCREDIBLY_GASSY);
				mirrorCount += run.event == ROGUE_EVENT_MIRRORED_TRACK;
				if (run.cosmeticEvent != ROGUE_EVENT_NONE)
				{
					comboCount++;
					uniquePairs += !pairs[run.cosmeticEvent][run.event];
					pairs[run.cosmeticEvent][run.event] = true;
					CHECK(shortcuts || run.event != ROGUE_EVENT_NO_CUTTING_CORNERS);
					CHECK(track != SLIDE_COLISEUM || run.event != ROGUE_EVENT_BOOST_PAD_PARTY);
					if (comboCount == 1)
					{
						struct RogueRun restored;
						uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
						CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
						CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), pool, COUNT(pool)));
						CHECK(restored.event == run.event && restored.cosmeticEvent == run.cosmeticEvent);
						bytes[ROGUE_CHECKPOINT_V25_SIZE] = ROGUE_EVENT_PEEK_A_BOO;
						CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), pool, COUNT(pool)));
						bytes[4] = 25;
						CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V25_SIZE, pool, COUNT(pool)));
						CHECK(restored.cosmeticEvent == ROGUE_EVENT_NONE);
					}
				}
				else counts[run.event]++;
			}
			unsigned expectedCombos = SAMPLES * stages[stage].combo / 100;
			if (mirrorEligible)
				CHECK(mirrorCount > SAMPLES * 65 / 1000 && mirrorCount < SAMPLES * 75 / 1000);
			else CHECK(mirrorCount == 0);
			if (expectedCombos)
			{
				CHECK(comboCount > expectedCombos - SAMPLES / 50 && comboCount < expectedCombos + SAMPLES / 50);
				CHECK(uniquePairs == 7 * (17 + mirrorEligible - !shortcuts - (track == SLIDE_COLISEUM) - !moonKarts - !gassy));
			}
			else CHECK(comboCount == 0);
			unsigned weights[ROGUE_EVENT_COUNT] = {
			    [ROGUE_EVENT_MIRROR_MATCH] = 2, [ROGUE_EVENT_PENGUIN_YAY] = 2, [ROGUE_EVENT_DISCO_NIGHT] = 10,
			    [ROGUE_EVENT_INCREDIBLY_GASSY] = gassy ? 10 : 0, [ROGUE_EVENT_GOLDEN_CRATES] = 10,
			    [ROGUE_EVENT_NITRO_VISION] = 4, [ROGUE_EVENT_HOPPING_MAD] = 6, [ROGUE_EVENT_MASK_UP] = 2,
			    [ROGUE_EVENT_LOW_POLY_PRIX] = 2, [ROGUE_EVENT_OLD_TIMES] = 4, [ROGUE_EVENT_BIG_HEADS] = 4,
			    [ROGUE_EVENT_ITEM_BOX_RAIN] = 6, [ROGUE_EVENT_FACING_BACKWARDS] = 4, [ROGUE_EVENT_WUMPA_RAIN] = 6,
			    [ROGUE_EVENT_BRIO_STRIKES_BACK] = 6,
			    [ROGUE_EVENT_SMOOVE_OFF] = 1, [ROGUE_EVENT_WORLD_REVOLVING] = 1, [ROGUE_EVENT_PEEK_A_BOO] = 1,
			    [ROGUE_EVENT_NOT_A_GROWER] = 1, [ROGUE_EVENT_ZERO_G] = moonKarts,
			};
			weights[ROGUE_EVENT_NO_CUTTING_CORNERS] = shortcuts ? 4 : 0;
			weights[ROGUE_EVENT_BOOST_PAD_PARTY] = track == SLIDE_COLISEUM ? 0 : 6;
			if (stages[stage].wins >= 10)
			{
				weights[ROGUE_EVENT_THE_SWEATS] = 4;
				weights[ROGUE_EVENT_OXIDE_CALLING_CARD] = 2;
			}
			unsigned total = 0;
			for (unsigned event = 0; event < COUNT(weights); event++) total += weights[event];
			double regular = stages[stage].regular / 100.0;
			for (unsigned event = 0; event < COUNT(weights); event++)
			{
				double single = 1 - regular - stages[stage].combo / 100.0;
				double probability = event == ROGUE_EVENT_NONE ? regular : single * weights[event] / total;
				if (mirrorEligible)
					probability = event == ROGUE_EVENT_MIRRORED_TRACK ? single * 0.07 : probability * 0.93;
				double expected = SAMPLES * probability;
				double delta = counts[event] - expected;
				CHECK(delta * delta <= 36 * expected * (1 - probability));
			}
		}
	}
}

static void test_race_events(void)
{
	const unsigned newEventSeeds[] = {106, 100, 16, 96, 901};
	for (unsigned i = 0; i < COUNT(newEventSeeds); i++)
	{
		struct RogueRun run, restored;
		uint8_t checkpoint[ROGUE_CHECKPOINT_SIZE];
		RogueRun_Start(&run, newEventSeeds[i], CRASH_BANDICOOT, tracks, COUNT(tracks));
		run.campaign = true;
		CHECK(RogueRun_BeginRace(&run) && run.event == ROGUE_EVENT_SMOOVE_OFF + i);
		CHECK(RogueRun_EncodeCheckpoint(&run, checkpoint));
		CHECK(RogueRun_DecodeCheckpoint(&restored, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
		CHECK(restored.event == run.event && restored.currentTrack == run.currentTrack);
	}
	for (unsigned seed = 0; seed < 1024; seed++)
	{
		struct RogueRun run, replay;
		RogueRun_Start(&run, seed, PENTA_PENGUIN, tracks, COUNT(tracks));
		RogueRun_Start(&replay, seed, PENTA_PENGUIN, tracks, COUNT(tracks));
		CHECK(RogueRun_BeginRace(&run) && RogueRun_BeginRace(&replay));
		CHECK(run.event == replay.event);
		CHECK(run.event != ROGUE_EVENT_MIRRORED_TRACK);
		if (seed == 146 || seed == 523)
		{
			CHECK(run.event == ROGUE_EVENT_LOW_POLY_PRIX);
		}
		if (run.event == ROGUE_EVENT_BOOST_PAD_PARTY)
			CHECK(run.currentTrack != SLIDE_COLISEUM);
		if (!RogueRun_ShortcutGates(run.currentTrack, NULL))
			CHECK(run.event != ROGUE_EVENT_NO_CUTTING_CORNERS);
		if (seed == 185 || seed == 113 || seed == 68 || seed == 83)
		{
			CHECK(run.event == ROGUE_EVENT_NONE);
			struct RogueRun daily;
			RogueRun_Start(&daily, seed, PENTA_PENGUIN, tracks, COUNT(tracks));
			CHECK(RogueRun_BeginDailyRace(&daily) && daily.event == ROGUE_EVENT_NONE);
		}
		if (seed == 131 || seed == 23 || seed == 89 || seed == 793)
		{
			CHECK(run.event == ROGUE_EVENT_OLD_TIMES);
		}
		RogueRun_Start(&replay, seed, FAKE_CRASH, tracks, COUNT(tracks));
		replay.wins = ROGUE_LATE_RACE_WINS;
		CHECK(RogueRun_BeginRace(&replay));
		CHECK(replay.event != ROGUE_EVENT_VICTORY_LAP);
		if (seed == 18) CHECK(run.event == ROGUE_EVENT_BIG_HEADS);
		if (seed == 147) CHECK(replay.event == ROGUE_EVENT_OXIDE_CALLING_CARD);
		if (replay.event == ROGUE_EVENT_OXIDE_CALLING_CARD)
		{
			int rivals[ROGUE_OPPONENT_COUNT];
			CHECK(RogueRun_RollOpponents(&replay, rivals) == 1 && rivals[0] == NITROS_OXIDE);
		}
		if (replay.event == ROGUE_EVENT_THE_SWEATS)
		{
			int rivals[ROGUE_OPPONENT_COUNT];
			CHECK(RogueRun_RollOpponents(&replay, rivals) == (1u << ROGUE_OPPONENT_COUNT) - 1);
			unsigned pentas = 0, oxides = 0;
			for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
			{
				pentas += rivals[i] == PENTA_PENGUIN;
				oxides += rivals[i] == NITROS_OXIDE;
			}
			CHECK(pentas == 3 && oxides == 4);
		}
		int opponents[ROGUE_OPPONENT_COUNT];
		unsigned rival = RogueRun_RollOpponents(&run, opponents);
		if (run.event == ROGUE_EVENT_MIRROR_MATCH)
		{
			CHECK(rival == 0 && RogueRun_OpponentCount(&run) == ROGUE_OPPONENT_COUNT);
			for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
			{
				CHECK(opponents[i] == run.character);
			}
		}
		else if (run.event == ROGUE_EVENT_PENGUIN_YAY)
		{
			CHECK(RogueRun_OpponentCount(&run) == 1 && rival == 1 && opponents[0] == PENTA_PENGUIN);
			CHECK(RogueRun_DifficultyTier(&run) == ROGUE_MAX_DIFFICULTY_TIER);
		}
		else
		{
			CHECK(RogueRun_OpponentCount(&run) == ROGUE_OPPONENT_COUNT && rival == 0);
		}
	}
	struct RogueRun rain, resumed;
	uint8_t checkpoint[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&rain, 141, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&rain) && rain.currentTrack == SLIDE_COLISEUM && rain.event == ROGUE_EVENT_HOPPING_MAD);
	RogueRun_Start(&rain, 111, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&rain) && rain.currentTrack == COCO_PARK && rain.event == ROGUE_EVENT_BOOST_PAD_PARTY);
	CHECK(RogueRun_EncodeCheckpoint(&rain, checkpoint));
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
	CHECK(resumed.event == rain.event && resumed.currentTrack == rain.currentTrack && resumed.rng == rain.rng);
	checkpoint[4] = 20;
	CHECK(!RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V23_SIZE, tracks, COUNT(tracks)));
	checkpoint[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_WUMPA_RAIN;
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V23_SIZE, tracks, COUNT(tracks)));
	RogueRun_Start(&rain, 12, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&rain) && rain.currentTrack == SLIDE_COLISEUM);
	CHECK(RogueRun_EncodeCheckpoint(&rain, checkpoint));
	checkpoint[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_BOOST_PAD_PARTY;
	CHECK(!RogueRun_DecodeCheckpoint(&resumed, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
	RogueRun_Start(&rain, 109, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&rain) && rain.currentTrack == 8 && rain.event == ROGUE_EVENT_ITEM_BOX_RAIN);
	CHECK(RogueRun_EncodeCheckpoint(&rain, checkpoint) && checkpoint[4] == 30);
	checkpoint[4] = 15;
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
	CHECK(resumed.currentTrack == rain.currentTrack && resumed.event == rain.event && resumed.rng == rain.rng);
	checkpoint[4] = 14;
	CHECK(!RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
	checkpoint[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_NITRO_VISION;
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)) && resumed.event == ROGUE_EVENT_NITRO_VISION);

	RogueRun_Start(&rain, 17, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&rain) && rain.currentTrack == COCO_PARK && rain.event == ROGUE_EVENT_WUMPA_RAIN);
	CHECK(RogueRun_EncodeCheckpoint(&rain, checkpoint));
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
	CHECK(resumed.event == ROGUE_EVENT_WUMPA_RAIN && resumed.currentTrack == rain.currentTrack && resumed.rng == rain.rng);
	checkpoint[4] = 17;
	CHECK(!RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
	checkpoint[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_ITEM_BOX_RAIN;
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)) && resumed.event == ROGUE_EVENT_ITEM_BOX_RAIN);

	for (int mode = 0; mode < 3; mode++)
	{
		RogueRun_Start(&rain, 13, CRASH_BANDICOOT, tracks, COUNT(tracks));
		rain.campaign = mode == 0;
		CHECK(mode == 2 ? RogueRun_BeginDailyRace(&rain) : RogueRun_BeginRace(&rain));
		CHECK(rain.event == ROGUE_EVENT_BRIO_STRIKES_BACK);
		if (rain.campaign) CHECK(rain.currentTrack == BLIZZARD_BLUFF);
		CHECK(RogueRun_EncodeCheckpoint(&rain, checkpoint));
		CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
		CHECK(resumed.event == rain.event && resumed.currentTrack == rain.currentTrack && resumed.rng == rain.rng);
	}

	struct RogueRun backwards;
	RogueRun_Start(&backwards, 72, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&backwards) && backwards.currentTrack == 5 && backwards.event == ROGUE_EVENT_FACING_BACKWARDS);
	CHECK(RogueRun_EncodeCheckpoint(&backwards, checkpoint));
	CHECK(RogueRun_DecodeCheckpoint(&resumed, checkpoint, sizeof(checkpoint), tracks, COUNT(tracks)));
	CHECK(resumed.currentTrack == backwards.currentTrack && resumed.event == backwards.event && resumed.rng == backwards.rng);
	checkpoint[4] = 15;
	CHECK(!RogueRun_DecodeCheckpoint(&resumed, checkpoint, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
}

static void test_calling_card(void)
{
	enum { PLAYER_FIRST, OXIDE_FIRST, SAME_TICK_WIN, TIE, LOSE_RACE, EXTRA_LIFE };
	for (int scenario = PLAYER_FIRST; scenario <= EXTRA_LIFE; scenario++)
	{
		struct RogueRun run, restored;
		RogueRun_Start(&run, 147, CRASH_BANDICOOT, tracks, COUNT(tracks));
		run.wins = 10;
		CHECK(RogueRun_BeginRace(&run) && run.event == ROGUE_EVENT_OXIDE_CALLING_CARD);
		bool first = scenario != OXIDE_FIRST && scenario != TIE;
		RogueRun_CheckCallingCard(&run, 1000, 505, 510);
		CHECK(run.callingCard == ROGUE_CARD_PENDING);
		if (scenario == TIE) RogueRun_CheckCallingCard(&run, 1000, 495, 490);
		else if (scenario == SAME_TICK_WIN) RogueRun_CheckCallingCard(&run, 1000, 490, 490);
		else RogueRun_CheckCallingCard(&run, 1000, first ? 499 : 501, first ? 501 : 499);
		RogueRun_CheckCallingCard(&run, 1000, 400, 600);
		CHECK(run.callingCard == (first ? ROGUE_CARD_WON : ROGUE_CARD_MISSED));
		uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
		CHECK(RogueRun_EncodeCheckpoint(&run, bytes) && RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		CHECK(restored.event == ROGUE_EVENT_OXIDE_CALLING_CARD && restored.callingCard == ROGUE_CARD_PENDING);
		bytes[4] = 13;
		CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
		if (scenario == EXTRA_LIFE) run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
		bool win = scenario < LOSE_RACE;
		CHECK(RogueRun_FinishRace(&run, win, 1000, 3));
		CHECK(run.wumpaBank == 3 + (win ? 10 : 0) + (win && first ? 20 : 0));
		CHECK(!RogueRun_FinishRace(&run, win, 1000, 3));
		if (run.phase == ROGUE_REWARD)
			CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && run.callingCard == ROGUE_CARD_PENDING);
	}
}

static void test_event_payouts_and_checkpoint(void)
{
	struct RogueRun run, restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&run, 12345, PENTA_PENGUIN, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.event = ROGUE_EVENT_GOLDEN_CRATES;
	run.goldenCrates = 3;
	CHECK(RogueRun_FinishRace(&run, true, 100, 10) && run.wumpaBank == 30);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && run.goldenCrates == 0);
	run.event = ROGUE_EVENT_NITRO_VISION;
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.event == ROGUE_EVENT_NITRO_VISION && restored.wumpaBank == 30);
	bytes[4] = 5;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_INCREDIBLY_GASSY;
	bytes[ROGUE_CHECKPOINT_V3_SIZE] = 15;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.event == ROGUE_EVENT_INCREDIBLY_GASSY && restored.wumpaBank == 15);
	restored.event = ROGUE_EVENT_MASK_UP;
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.event == ROGUE_EVENT_MASK_UP);
	bytes[4] = 6;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	restored.event = ROGUE_EVENT_LOW_POLY_PRIX;
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.event == ROGUE_EVENT_LOW_POLY_PRIX);
	bytes[4] = 10;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V10_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.event == ROGUE_EVENT_LOW_POLY_PRIX && restored.allInCooldown == 0);
	bytes[4] = 9;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V10_SIZE, tracks, COUNT(tracks)));
	for (int event = ROGUE_EVENT_VICTORY_LAP; event <= ROGUE_EVENT_OLD_TIMES; event++)
	{
		enum RogueRaceEvent expected = event == ROGUE_EVENT_VICTORY_LAP ? ROGUE_EVENT_NONE : ROGUE_EVENT_OLD_TIMES;
		restored.event = ROGUE_EVENT_NONE;
		CHECK(RogueRun_EncodeCheckpoint(&restored, bytes) && bytes[4] == 30);
		bytes[ROGUE_CHECKPOINT_V2_SIZE] = (uint8_t)event;
		struct RogueRun original = restored;
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)) && restored.event == expected);
		CHECK(restored.currentTrack == original.currentTrack && restored.wumpaBank == original.wumpaBank && restored.rng == original.rng);
		bytes[4] = 13;
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)) && restored.event == expected);
		bytes[4] = 12;
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V12_SIZE, tracks, COUNT(tracks)) && restored.unranked && restored.event == expected);
		bytes[4] = 11;
		CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V12_SIZE, tracks, COUNT(tracks)));
	}
	CHECK(RogueRun_FinishRace(&run, true, 100, 2) && run.wumpaBank == 32);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.event = ROGUE_EVENT_THE_SWEATS;
	int opponents[ROGUE_OPPONENT_COUNT];
	CHECK(RogueRun_RollOpponents(&run, opponents) == (1u << ROGUE_OPPONENT_COUNT) - 1);
	struct RogueRun lostSweats = run;
	CHECK(RogueRun_FinishRace(&lostSweats, false, 100, 2) && lostSweats.wumpaBank == 34);
	CHECK(RogueRun_FinishRace(&run, true, 100, 0) && run.wumpaBank == 62);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.event = ROGUE_EVENT_GOLDEN_CRATES;
	run.goldenCrates = 1;
	CHECK(RogueRun_FinishRace(&run, false, 100, 2) && run.wumpaBank == 64);

	RogueRun_Start(&run, 37, PENTA_PENGUIN, tracks, COUNT(tracks));
	run.wins = 10;
	CHECK(RogueRun_BeginRace(&run));
	run.event = ROGUE_EVENT_NITRO_VISION;
	run.upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] = 1;
	CHECK(RogueRun_FinishRace(&run, true, 100, 8) && run.wumpaBank == 13);
}

static void test_bounty_stats_and_extra_life(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, COCO_BANDICOOT, tracks, COUNT(tracks));
	for (unsigned i = 0; i < 8; i++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 1000, 10));
		CHECK(RogueRun_LeaveShop(&run));
	}
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 1000, 10));
	for (enum RogueUpgradeId id = ROGUE_UPGRADE_ACCELERATION; id <= ROGUE_UPGRADE_EXTRA_LIFE; id++)
	{
		run.rewardCount = 1;
		run.rewards[0] = id;
		CHECK(RogueRun_BuyUpgrade(&run, 0));
	}
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_RIVAL_BOUNTY;
	CHECK(RogueRun_BuyUpgrade(&run, 0));
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_EXTRA_LIFE) == 30);
	CHECK(RogueRun_BountyWumpaBonus(&run) == 5);
	struct RogueEffects effects = RogueRun_UpgradeEffects(&run);
	CHECK(effects.accelerationPercent == 10 && effects.handlingPercent == 10 && effects.topSpeedPercent == 2 && effects.boostSpeedPercent == 5);
	CHECK(effects.finishWumpaBonus == 5);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	run.event = ROGUE_EVENT_INCREDIBLY_GASSY;
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.event == ROGUE_EVENT_INCREDIBLY_GASSY && restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] == 1);
	CHECK(!RogueRun_CanTakeShortcuts(&restored));
	uint32_t bank = restored.wumpaBank;
	CHECK(RogueRun_FinishRace(&restored, false, 1500, 8));
	CHECK(restored.phase == ROGUE_REWARD && restored.lastRaceProtected && restored.rewardCount == 0);
	CHECK(restored.wumpaBank == bank + 13 && restored.wins == 9 && restored.protectedLosses == 1);
	CHECK(!RogueRun_CanTakeShortcuts(&restored));
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] == 0 && restored.protectedLossTimeMs == 1500);
	CHECK(!RogueRun_FinishRace(&restored, false, 1500, 8));
	CHECK(RogueRun_LeaveShop(&restored) && RogueRun_BeginRace(&restored));
	CHECK(RogueRun_CanTakeShortcuts(&restored));
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(run.protectedLosses == 1 && run.protectedLossTimeMs == 1500 && !run.lastRaceProtected);
	CHECK(RogueRun_CanTakeShortcuts(&run));
	CHECK(run.upgradeRanks[ROGUE_UPGRADE_TOP_SPEED] == 1);
	CHECK(RogueRun_FinishRace(&run, true, 1000, 8));
	CHECK(run.wumpaBank == bank + 13 + 8 + 10 + 5);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_FinishRace(&run, false, 500, 0) && run.phase == ROGUE_DEFEAT);
}

static void test_shop_rerolls_and_engine(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 12345, TINY_TIGER, tracks, COUNT(tracks));
	run.engine = ROGUE_ENGINE_TURNING;
	CHECK(!RogueRun_RerollShop(&run));
	CHECK(RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.engine == ROGUE_ENGINE_TURNING && restored.character == TINY_TIGER);
	bytes[ROGUE_CHECKPOINT_V7_SIZE] = ROGUE_ENGINE_COUNT;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 7;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_NONE;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V7_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.engine == ROGUE_ENGINE_STOCK);

	CHECK(RogueRun_FinishRace(&run, true, 100, 10));
	run.wumpaBank = 35;
	struct RogueRun replay = run;
	for (unsigned price = 5; price <= 15; price += 5)
	{
		uint64_t before = 0;
		for (unsigned i = 0; i < run.rewardCount; i++)
			before |= UINT64_C(1) << run.rewards[i];
		uint32_t bank = run.wumpaBank;
		CHECK(RogueRun_RerollPrice(&run) == price && RogueRun_RerollShop(&run) && RogueRun_RerollShop(&replay));
		CHECK(run.wumpaBank == bank - price && run.rng == replay.rng);
		CHECK(memcmp(run.rewards, replay.rewards, sizeof(run.rewards)) == 0);
		check_offers(&run);
		for (unsigned i = 0; i < run.rewardCount; i++)
			CHECK((before & (UINT64_C(1) << run.rewards[i])) == 0);
	}
	uint32_t rng = run.rng;
	CHECK(!RogueRun_RerollShop(&run) && run.rng == rng && run.wumpaBank == 5 && RogueRun_RerollPrice(&run) == 20);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
	CHECK(RogueRun_RerollPrice(&run) == 5);
}

static void test_new_shop_prices_and_saves(void)
{
	struct RogueRun run, restored;
	RogueRun_Start(&run, 42, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.wins = 12;
	CHECK(RogueRun_FinishRace(&run, true, 2500, 8));
	run.rewardCount = 3;
	run.rewards[0] = ROGUE_UPGRADE_CHANGE_CHARACTER;
	run.rewards[1] = ROGUE_UPGRADE_CRATE_DIVIDEND;
	run.rewards[2] = ROGUE_UPGRADE_WALL_INSURANCE;
	CHECK(RogueUpgrades[ROGUE_UPGRADE_CHANGE_CHARACTER].rarity == ROGUE_RARE);
	run.wumpaBank = 29;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 29 && run.rewardCount == 3);
	run.wumpaBank = 105;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 75);
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 50);
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 0);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.engine = ROGUE_ENGINE_SPEED;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(memcmp(run.upgradeRanks, restored.upgradeRanks, sizeof(run.upgradeRanks)) == 0);
	bytes[4] = 9;
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = ROGUE_EVENT_NONE; // This grid had no event in v9.
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V10_SIZE, tracks, COUNT(tracks)));
	CHECK(memcmp(run.upgradeRanks, restored.upgradeRanks, sizeof(run.upgradeRanks)) == 0 && restored.allInCooldown == 0);
	bytes[4] = 8;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V8_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.engine == ROGUE_ENGINE_SPEED && restored.character == COCO_BANDICOOT && restored.wins == 13);
	for (unsigned i = ROGUE_UPGRADE_CHANGE_CHARACTER; i < ROGUE_UPGRADE_COUNT; i++)
	{
		CHECK(restored.upgradeRanks[i] == 0);
	}
}

static void test_loose_juice_boost(void)
{
	const enum RogueUpgradeId id = ROGUE_UPGRADE_LOOSE_JUICE_BOOST;
	struct RogueRun run, restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_UpgradePrice(id) == 15 && RogueUpgrades[id].rarity == ROGUE_COMMON && !RogueUpgrades[id].repeatable);
	RogueRun_Start(&run, 17, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 5000, 10));
	run.rewards[0] = id;
	run.wumpaBank = 14;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 14 && !run.upgradeRanks[id]);
	run.wumpaBank = 15;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 0 && run.upgradeRanks[id] == 1);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)) && restored.upgradeRanks[id] == 1);
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
	bytes[ROGUE_CHECKPOINT_V18_SIZE] = 2;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 18;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V18_SIZE, tracks, COUNT(tracks)));
	CHECK(!restored.upgradeRanks[id] && restored.wins == run.wins && restored.currentTrack == run.currentTrack);
	RogueRun_Start(&run, 17, CRASH_BANDICOOT, tracks, COUNT(tracks));
	CHECK(!run.upgradeRanks[id]);
}

static void test_chamber_and_mask_rewards(void)
{
	const enum RogueUpgradeId chamber = ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER;
	const enum RogueUpgradeId mask = ROGUE_UPGRADE_MASK_UP;
	CHECK(RogueRun_UpgradePrice(chamber) == 20 && RogueUpgrades[chamber].rarity == ROGUE_UNCOMMON && RogueUpgrades[chamber].repeatable);
	CHECK(RogueRun_UpgradePrice(mask) == 15 && RogueUpgrades[mask].rarity == ROGUE_UNCOMMON && RogueUpgrades[mask].repeatable);
	struct RogueRun run, restored;
	RogueRun_Start(&run, 72, PENTA_PENGUIN, tracks, COUNT(tracks));
	run.wins = 9;
	run.wumpaBank = 70;
	for (unsigned rank = 1; rank <= 2; rank++)
	{
		CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 3000, 5));
		run.rewards[0] = chamber;
		run.rewards[1] = mask;
		uint32_t bank = run.wumpaBank;
		CHECK(RogueRun_BuyUpgrade(&run, 0) && RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == bank - 35);
		CHECK(run.upgradeRanks[chamber] == rank && run.upgradeRanks[mask] == rank);
		CHECK(RogueRun_LeaveShop(&run));
	}
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_BeginRace(&run));
	run.upgradeRanks[ROGUE_UPGRADE_POCKET_WUMPA] = 1;
	run.upgradeRanks[ROGUE_UPGRADE_LOOSE_JUICE_BOOST] = 1;
	run.event = ROGUE_EVENT_THE_SWEATS;
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(!memcmp(restored.upgradeRanks, run.upgradeRanks, sizeof(run.upgradeRanks)));
	bytes[ROGUE_CHECKPOINT_V19_SIZE + 4] = ROGUE_MASK_UP_MAX_RANK + 1;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 19;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V19_SIZE, tracks, COUNT(tracks)));
	CHECK(!restored.upgradeRanks[chamber] && !restored.upgradeRanks[mask] && restored.event == ROGUE_EVENT_THE_SWEATS);
	CHECK(restored.upgradeRanks[ROGUE_UPGRADE_LOOSE_JUICE_BOOST] && RogueRun_UpgradeEffects(&restored).startingWumpa == 3);
	run.upgradeRanks[mask] = ROGUE_MASK_UP_MAX_BONUS / ROGUE_MASK_UP_PERCENT_PER_RANK;
	CHECK(RogueRun_FinishRace(&run, true, 3000, 5));
	run.rewards[0] = mask;
	CHECK(!RogueRun_BuyUpgrade(&run, 0));
}

static void test_all_in(void)
{
	struct RogueRun run, restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&run, 104, COCO_BANDICOOT, tracks, COUNT(tracks));
	CHECK(RogueRun_BeginRace(&run));
	run.wins = 5;
	run.wumpaBank = 70;
	CHECK(!RogueRun_UseAllIn(&run) && run.wumpaBank == 70);
	CHECK(RogueRun_FinishRace(&run, true, 100, 0));
	run.rewards[0] = ROGUE_UPGRADE_ALL_IN;
	CHECK(RogueUpgrades[ROGUE_UPGRADE_ALL_IN].rarity == ROGUE_RARE && !RogueUpgrades[ROGUE_UPGRADE_ALL_IN].repeatable);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_ALL_IN) == 40);
	run.wumpaBank = 39;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 39);
	run.wumpaBank = 50;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 10);
	CHECK(!RogueRun_UseAllIn(&run) && run.allInCooldown == 0);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	run.wumpaBank = 9;
	CHECK(!RogueRun_CanUseAllIn(&run));
	CHECK(!RogueRun_UseAllIn(&run) && run.wumpaBank == 9 && run.allInCooldown == 0);
	run.wumpaBank = 10;
	CHECK(RogueRun_CanUseAllIn(&run) && run.wumpaBank == 10 && run.allInCooldown == 0);
	struct RogueRun oldTimes = run;
	oldTimes.event = ROGUE_EVENT_OLD_TIMES;
	CHECK(!RogueRun_UseAllIn(&oldTimes) && oldTimes.wumpaBank == 10 && oldTimes.allInCooldown == 0);
	CHECK(RogueRun_UseAllIn(&run) && run.wumpaBank == 0 && run.allInCooldown == 2);
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.wumpaBank == 0 && restored.allInCooldown == 2 && restored.upgradeRanks[ROGUE_UPGRADE_ALL_IN] == 1);
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes) - 1, tracks, COUNT(tracks)));
	bytes[ROGUE_CHECKPOINT_V12_SIZE - 1] = 3;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[ROGUE_CHECKPOINT_V12_SIZE - 1] = 2;
	bytes[ROGUE_CHECKPOINT_V10_SIZE] = 0;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	restored.wumpaBank = 70;
	CHECK(!RogueRun_CanUseAllIn(&restored));
	CHECK(!RogueRun_UseAllIn(&restored) && restored.wumpaBank == 70);
	CHECK(RogueRun_FinishRace(&restored, true, 100, 0) && restored.allInCooldown == 1);
	check_offers(&restored);
	CHECK(!RogueRun_FinishRace(&restored, true, 100, 0) && restored.allInCooldown == 1);
	CHECK(RogueRun_LeaveShop(&restored) && RogueRun_BeginRace(&restored));
	CHECK(RogueRun_EncodeCheckpoint(&restored, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&run, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(run.allInCooldown == 1 && !RogueRun_UseAllIn(&run) && run.wumpaBank == 75);
	run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
	CHECK(RogueRun_FinishRace(&run, false, 100, 0) && run.lastRaceProtected && run.allInCooldown == 0);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_UseAllIn(&run) && run.wumpaBank == 65);
	RogueRun_Reset(&run);
	CHECK(!run.upgradeRanks[ROGUE_UPGRADE_ALL_IN] && !run.allInCooldown && !RogueRun_UseAllIn(&run));
}

static void test_high_scores(void)
{
	struct RogueScores scores = {0}, restored;
	struct RogueScore entry = {.initials = "ABC", .character = COCO_BANDICOOT, .winningTimeMs = 60000};
	CHECK(!RogueScores_Insert(&scores, &entry));
	for (unsigned wins = 1; wins <= 12; wins++)
	{
		entry.wins = wins;
		CHECK(RogueScores_Insert(&scores, &entry));
	}
	CHECK(scores.count == 10 && scores.entries[0].wins == 12 && scores.entries[9].wins == 3);
	entry.wins = 3;
	CHECK(!RogueScores_Insert(&scores, &entry));
	entry.wins = 12;
	entry.winningTimeMs = 59500;
	entry.points = UINT64_C(1) << 40;
	entry.hasPoints = true;
	memcpy(entry.initials, "XYZ", sizeof(entry.initials));
	CHECK(RogueScores_Position(&scores, &entry) == 0 && RogueScores_Insert(&scores, &entry));
	CHECK(strcmp(scores.entries[0].initials, "XYZ") == 0 && scores.entries[1].winningTimeMs == 60000);
	CHECK(RogueScores_Position(&scores, &entry) == 1);
	entry.initials[0] = '?';
	CHECK(!RogueScores_Insert(&scores, &entry));

	uint8_t bytes[ROGUE_SCORES_FILE_SIZE], replay[ROGUE_SCORES_FILE_SIZE];
	size_t size = RogueScores_Encode(&scores, bytes);
	CHECK(size == sizeof(bytes) && RogueScores_Decode(&restored, bytes, size));
	CHECK(restored.entries[0].hasPoints && restored.entries[0].points == entry.points);
	CHECK(!restored.entries[1].hasPoints);
	CHECK(RogueScores_Encode(&restored, replay) == size && memcmp(bytes, replay, size) == 0);
	CHECK(!RogueScores_Decode(&restored, bytes, size - 1));
	bytes[6] = '?';
	CHECK(!RogueScores_Decode(&restored, bytes, size));
	CHECK(strcmp(restored.entries[0].initials, "XYZ") == 0);

	uint8_t legacy[6 + ROGUE_SCORE_V1_BYTES];
	memcpy(legacy, replay, sizeof(legacy));
	legacy[4] = 1;
	legacy[5] = 1;
	CHECK(RogueScores_Decode(&restored, legacy, sizeof(legacy)));
	CHECK(restored.count == 1 && restored.entries[0].wins == 12 && restored.entries[0].winningTimeMs == 59500);
	CHECK(!restored.entries[0].hasPoints && restored.entries[0].points == 0);

	RogueScores_RankByPoints(&restored);
	entry = (struct RogueScore){.initials = "NEW", .character = COCO_BANDICOOT, .hasPoints = true};
	CHECK(!RogueScores_Insert(&restored, &entry));
	for (unsigned points = 100; points <= 1100; points += 100)
	{
		entry.points = points;
		CHECK(RogueScores_Insert(&restored, &entry));
	}
	CHECK(restored.count == 10 && restored.entries[0].points == 1100 && restored.entries[9].points == 200);
	entry.points = 150;
	entry.wins = 20;
	CHECK(!RogueScores_Insert(&restored, &entry));
	size = RogueScores_Encode(&restored, bytes);
	CHECK(bytes[4] == 3 && RogueScores_Decode(&scores, bytes, size));
	CHECK(scores.byPoints && scores.entries[0].hasPoints && scores.entries[0].points == 1100);
}

static void test_daily_schedule(void)
{
	struct RogueRun a, b;
	RogueRun_Start(&a, 31415, CRASH_BANDICOOT, tracks, COUNT(tracks));
	RogueRun_Start(&b, 31415, PENTA_PENGUIN, tracks, COUNT(tracks));
	for (unsigned race = 0; race < 50; race++)
	{
		CHECK(RogueRun_BeginDailyRace(&a) && RogueRun_BeginDailyRace(&b));
		CHECK(a.currentTrack == b.currentTrack && a.event == b.event);
		CHECK(RogueRun_FinishRace(&a, true, 40000, 10) && RogueRun_FinishRace(&b, true, 39000, 8));
		CHECK(RogueRun_RerollShop(&b));
		CHECK(RogueRun_LeaveShop(&a) && RogueRun_LeaveShop(&b));
	}
}

static void test_progress_and_ranking_checkpoint(void)
{
	struct RogueRun run, restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	for (int unranked = 0; unranked <= 1; unranked++)
	{
		RogueRun_Start(&run, 23, COCO_BANDICOOT, tracks, COUNT(tracks));
		run.unranked = unranked;
		CHECK(RogueRun_BeginRace(&run) && RogueRun_RaceNumber(&run) == 1);
		CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
		CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		CHECK(restored.unranked == run.unranked && RogueRun_RaceNumber(&restored) == 1);
		bytes[ROGUE_CHECKPOINT_V12_SIZE] = 2;
		CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
		CHECK(RogueRun_FinishRace(&run, true, 100, 0) && RogueRun_RaceNumber(&run) == 1);
		CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && RogueRun_RaceNumber(&run) == 2);
		run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
		CHECK(RogueRun_FinishRace(&run, false, 100, 0) && run.lastRaceProtected && RogueRun_RaceNumber(&run) == 2);
		CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run) && RogueRun_RaceNumber(&run) == 3);
		CHECK(RogueRun_FinishRace(&run, false, 100, 0) && run.phase == ROGUE_DEFEAT && RogueRun_RaceNumber(&run) == 3);
	}
}

static void test_bot_start_grid(void)
{
	for (unsigned seed = 0; seed < ROGUE_OPPONENT_COUNT; seed++)
	{
		struct RogueRun run;
		RogueRun_Start(&run, seed, CRASH_BANDICOOT, tracks, COUNT(tracks));
		struct RogueBotPace stock = RogueRun_BotPace(&run, 1, 0, 480);
		CHECK(stock.startLeadTicks == 480 && !stock.boostStart && stock.statBonus == 0);
		for (unsigned race = 1; race <= 5; race++)
		{
			CHECK(RogueRun_BeginRace(&run));
			run.event = ROGUE_EVENT_NONE;
			uint32_t rng = run.rng;
			for (unsigned id = 1; id <= ROGUE_OPPONENT_COUNT; id++)
			{
				// Give each driver every physical slot over the seven test runs.
				unsigned slot = (seed + id - 1) % ROGUE_OPPONENT_COUNT;
				struct RogueBotPace pace = RogueRun_BotPace(&run, id, slot, id == 1 ? 480 : 0);
				int expected = DOT_LIGHT_TIMER_GREEN;
				if (race >= 3 && slot < 4) expected = DOT_LIGHT_TIMER_HIDE - 1;
				if (race >= 4 && slot >= 4) expected = DOT_LIGHT_TIMER_RED1;
				CHECK(pace.statBonus == (race >= 3 ? 3 : 0));
				CHECK(pace.startLeadTicks == expected && pace.boostStart == (expected > 0));
			}
			struct RogueBotPace player = RogueRun_BotPace(&run, 0, 7, 0);
			CHECK(player.startLeadTicks == 0 && !player.boostStart && player.statBonus == 0);
			run.event = ROGUE_EVENT_PENGUIN_YAY;
			struct RogueBotPace penta = RogueRun_BotPace(&run, 1, 0, 0);
			CHECK(penta.startLeadTicks == (race >= 3 ? DOT_LIGHT_TIMER_HIDE - 1 : 0) && penta.boostStart == (race >= 3));
			CHECK(RogueRun_BotPace(&run, 2, 0, 0).statBonus == 0 && rng == run.rng);
			if (race == 2) run.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] = 1;
			CHECK(RogueRun_FinishRace(&run, race != 2, 10000, 0));
			stock = RogueRun_BotPace(&run, 1, 0, 480);
			CHECK(stock.startLeadTicks == 480 && !stock.boostStart && stock.statBonus == 0);
			CHECK(RogueRun_LeaveShop(&run));
		}
	}
}

static void test_seed_entry(void)
{
	uint32_t seed;
	CHECK(RogueRun_ParseSeed("0", &seed) && seed == 0);
	CHECK(RogueRun_ParseSeed("00023", &seed) && seed == 23);
	CHECK(RogueRun_ParseSeed("4294967295", &seed) && seed == UINT32_MAX);
	const char *invalid[] = {"", "4294967296", "99999999999", "-1", "+23", "23 ", "2a"};
	for (unsigned i = 0; i < COUNT(invalid); i++)
	{
		CHECK(!RogueRun_ParseSeed(invalid[i], &seed) && seed == UINT32_MAX);
	}
}

static void test_crate_item_upgrades(void)
{
	struct RogueRun run = {.phase = ROGUE_REWARD, .wins = 10, .wumpaBank = 60};
	for (unsigned id = ROGUE_UPGRADE_TRAP_UP; id <= ROGUE_UPGRADE_SPEED_UP; id++)
	{
		CHECK(RogueUpgrades[id].rarity == (id == ROGUE_UPGRADE_TRAP_UP ? ROGUE_COMMON : ROGUE_UNCOMMON) && RogueRun_UpgradePrice(id) == 10);
		for (unsigned rank = 1; rank <= 2; rank++)
		{
			run.rewardCount = 1;
			run.rewards[0] = id;
			CHECK(RogueRun_BuyUpgrade(&run, 0) && run.upgradeRanks[id] == rank);
		}
	}
	CHECK(run.wumpaBank == 0);
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_TRAP_UP;
	run.wumpaBank = 20;
	run.upgradeRanks[ROGUE_UPGRADE_TRAP_UP] = 5;
	CHECK(RogueRun_BuyUpgrade(&run, 0) && run.upgradeRanks[ROGUE_UPGRADE_TRAP_UP] == 6);
	run.rewardCount = 1;
	run.rewards[0] = ROGUE_UPGRADE_TRAP_UP;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 10);
	RogueRun_Start(&run, 1, 0, tracks, COUNT(tracks));
	run.wins = 10;
	CHECK(RogueRun_BeginRace(&run));
	for (unsigned id = ROGUE_UPGRADE_TRAP_UP; id <= ROGUE_UPGRADE_SPEED_UP; id++)
		run.upgradeRanks[id] = 2;
	struct RogueRun restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(!memcmp(restored.upgradeRanks, run.upgradeRanks, sizeof(run.upgradeRanks)));
	bytes[ROGUE_CHECKPOINT_V24_SIZE] = ROGUE_ITEM_UP_MAX_RANK + 1;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 24;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V24_SIZE, tracks, COUNT(tracks)));
	for (unsigned id = ROGUE_UPGRADE_TRAP_UP; id <= ROGUE_UPGRADE_SPEED_UP; id++)
		CHECK(restored.upgradeRanks[id] == 0);

	unsigned buckets[] = {80, 10, 40, 70, 0};
	struct RogueItemBonuses bonuses = {.percent = {0, 2, 10, 5, 5}};
	RogueRun_AdjustItemBuckets(buckets, bonuses, 200);
	CHECK(buckets[0] == 36 && buckets[1] == 14 && buckets[2] == 60 && buckets[3] == 80 && buckets[4] == 10);
	unsigned crowded[] = {10, 0, 40, 100, 50};
	bonuses = (struct RogueItemBonuses){.percent = {0, 0, 10, 5, 5}};
	RogueRun_AdjustItemBuckets(crowded, bonuses, 200);
	CHECK(crowded[0] == 0 && crowded[1] == 0 && crowded[2] == 45 && crowded[3] == 102 && crowded[4] == 53);
}

static void test_boss_payout_wumpa_and_shop_slots(void)
{
	const unsigned bosses[] = {5, 10, 15, 20, 25, 30};
	for (unsigned i = 0; i < COUNT(bosses); i++)
	{
		struct RogueRun race = {.phase = ROGUE_RACE, .event = ROGUE_EVENT_OXIDE_DUEL, .wins = bosses[i] - 1,
		                        .campaign = bosses[i] <= ROGUE_CAMPAIGN_LENGTH};
		struct RogueRun lost = race;
		CHECK(RogueRun_FinishRace(&race, true, 100, 2) && race.wumpaBank == 32);
		CHECK(RogueRun_FinishRace(&lost, false, 100, 2) && lost.wumpaBank == 2);
	}

	struct RogueRun run, restored;
	RogueRun_Start(&run, 1, CRASH_BANDICOOT, tracks, COUNT(tracks));
	run.wins = 10;
	CHECK(RogueRun_BeginRace(&run) && RogueRun_FinishRace(&run, true, 100, 10));
	run.wumpaBank = 24;
	CHECK(!RogueRun_BuyExtraShopSlot(&run) && run.wumpaBank == 24 && run.rewardCount == 3);
	run.wumpaBank = 120;
	for (unsigned i = 0; i < 3; i++)
	{
		struct RogueRun previous = run;
		CHECK(RogueRun_ExtraShopSlotPrice(&run) == 25 + 5 * i && RogueRun_BuyExtraShopSlot(&run));
		CHECK(run.wumpaBank == previous.wumpaBank - (25 + 5 * i) && run.rewardCount == 4 + i);
		CHECK(!memcmp(run.rewards, previous.rewards, previous.rewardCount * sizeof(*run.rewards)));
		for (unsigned j = 0; j < previous.rewardCount; j++) CHECK(run.rewards[run.rewardCount - 1] != previous.rewards[j]);
	}
	CHECK(run.wumpaBank == 30 && !RogueRun_BuyExtraShopSlot(&run));
	CHECK(RogueRun_RerollShop(&run) && run.rewardCount == 6);
	run.upgradeRanks[ROGUE_UPGRADE_DOUBLE_WUMPA] = 1;
	const enum RogueUpgradeId trail = ROGUE_UPGRADE_WUMPA_TRAIL;
	CHECK(RogueRun_UpgradePrice(trail) == 10 && RogueUpgrades[trail].repeatable);
	run.wumpaBank = 50;
	for (unsigned i = 0; i < ROGUE_WUMPA_TRAIL_MAX_RANK; i++)
	{
		run.rewards[0] = trail;
		run.rewardCount = 1;
		CHECK(RogueRun_BuyUpgrade(&run, 0) && run.upgradeRanks[trail] == i + 1);
	}
	run.rewards[0] = trail;
	run.rewardCount = 1;
	run.wumpaBank = 10;
	CHECK(!RogueRun_BuyUpgrade(&run, 0) && run.wumpaBank == 10);
	CHECK(RogueRun_UpgradePrice(ROGUE_UPGRADE_DOUBLE_WUMPA) == 35 && !RogueUpgrades[ROGUE_UPGRADE_DOUBLE_WUMPA].repeatable);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.extraShopSlots == 3 && restored.upgradeRanks[ROGUE_UPGRADE_DOUBLE_WUMPA] == 1);
	CHECK(restored.upgradeRanks[trail] == ROGUE_WUMPA_TRAIL_MAX_RANK);
	CHECK(RogueRun_FinishRace(&restored, true, 100, 0) && restored.rewardCount == 6);
	for (unsigned i = 0; i < restored.rewardCount; i++) CHECK(restored.rewards[i] != trail);
	bytes[ROGUE_CHECKPOINT_V28_SIZE]++;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 28;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V28_SIZE, tracks, COUNT(tracks)));
	CHECK(!restored.upgradeRanks[trail]);
	bytes[4] = 30;
	bytes[ROGUE_CHECKPOINT_V26_SIZE] = 4;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 26;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V26_SIZE, tracks, COUNT(tracks)));
	CHECK(!restored.extraShopSlots && !restored.upgradeRanks[ROGUE_UPGRADE_DOUBLE_WUMPA]);

	uint32_t rng = 1;
	CHECK(RogueRun_RollWumpaPickup(&restored, &rng, 3) == 3 && rng == 1);
	unsigned doubles = 0;
	for (unsigned i = 0; i < 10000; i++)
	{
		unsigned amount = i % 2 ? 1 : 3;
		unsigned result = RogueRun_RollWumpaPickup(&run, &rng, amount);
		CHECK(result == amount || result == amount * 2);
		doubles += result == amount * 2;
	}
	CHECK(doubles > 1400 && doubles < 1600);
}

static void test_point_skins(void)
{
	struct RogueSkins skins = {0}, restored = {0};
	struct RogueRun run = {.character = COCO_BANDICOOT, .points = ROGUE_WIREFRAME_POINTS - 1};
	CHECK(!RogueSkins_AwardPoints(&skins, &run, run.points - 1));
	run.points++;
	CHECK(RogueSkins_AwardPoints(&skins, &run, run.points - 1) == (1u << ROGUE_SKIN_WIREFRAME));
	CHECK(!RogueSkins_AwardPoints(&skins, &run, run.points - 1));
	run.points = ROGUE_NEBULA_POINTS;
	CHECK(RogueSkins_AwardPoints(&skins, &run, run.points - 1) == (1u << ROGUE_SKIN_NEBULA));
	run.points = ROGUE_TEXTURELESS_POINTS;
	CHECK(RogueSkins_AwardPoints(&skins, &run, run.points - 1) == (1u << ROGUE_SKIN_TEXTURELESS));
	run.points = ROGUE_INVISIBLE_POINTS;
	CHECK(RogueSkins_AwardPoints(&skins, &run, run.points - 1) == (1u << ROGUE_SKIN_INVISIBLE));
	CHECK(!RogueSkins_Has(&skins, CRASH_BANDICOOT, ROGUE_SKIN_WIREFRAME));
	CHECK(RogueSkins_Cycle(&skins, COCO_BANDICOOT, ROGUE_SKIN_WIREFRAME, 1) == ROGUE_SKIN_TEXTURELESS);
	skins.equipped[COCO_BANDICOOT] = ROGUE_SKIN_TEXTURELESS;
	uint8_t bytes[ROGUE_SKINS_FILE_SIZE];
	RogueSkins_Encode(&skins, bytes);
	CHECK(RogueSkins_Decode(&restored, bytes, sizeof(bytes)));
	CHECK(RogueSkins_Has(&restored, COCO_BANDICOOT, ROGUE_SKIN_WIREFRAME));
	CHECK(RogueSkins_Has(&restored, COCO_BANDICOOT, ROGUE_SKIN_NEBULA));
	CHECK(RogueSkins_Has(&restored, COCO_BANDICOOT, ROGUE_SKIN_INVISIBLE));
	CHECK(restored.equipped[COCO_BANDICOOT] == ROGUE_SKIN_TEXTURELESS);
	run.character = CRASH_BANDICOOT;
	CHECK(!RogueSkins_AwardPoints(&restored, &run, run.points));
	CHECK(RogueSkins_AwardPoints(&restored, &run, 0) == ((1u << ROGUE_SKIN_WIREFRAME) | (1u << ROGUE_SKIN_TEXTURELESS) |
	                                                   (1u << ROGUE_SKIN_NEBULA) | (1u << ROGUE_SKIN_INVISIBLE)));
}

static void test_run_points(void)
{
	struct RogueRun run, restored;
	uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
	RogueRun_Start(&run, 12345, 0, tracks, COUNT(tracks));
	CHECK(run.points == 0 && run.longestCombo == 0 && RogueRun_BeginRace(&run));
	run.longestCombo = 42;
	RogueRun_AddPoints(&run, ROGUE_POINTS_ITEM_HIT);
	CHECK(RogueRun_FinishRace(&run, true, 100, 0) && run.points == 11000);
	CHECK(!RogueRun_FinishRace(&run, true, 100, 0) && run.points == 11000);
	run.points = UINT64_C(1) << 40;
	RogueRun_AddPoints(&run, ROGUE_POINTS_CLEAN);
	CHECK(RogueRun_LeaveShop(&run) && RogueRun_BeginRace(&run));
	CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	CHECK(restored.points == run.points && restored.longestCombo == 42);
	bytes[ROGUE_CHECKPOINT_V29_SIZE] = 2;
	CHECK(!RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
	bytes[4] = 29;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V29_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.points == run.points && restored.longestCombo == 0);
	bytes[4] = 27;
	CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, ROGUE_CHECKPOINT_V27_SIZE, tracks, COUNT(tracks)));
	CHECK(restored.points == 0 && restored.wins == run.wins);
	restored.points = UINT64_MAX - 1;
	RogueRun_AddPoints(&restored, ROGUE_POINTS_LOOSE_WUMPA);
	CHECK(restored.points == UINT64_MAX);
}

static void test_excluded_event_checkpoints(void)
{
	static const int courses[] = {CORTEX_CASTLE, HOT_AIR_SKYWAY, CRASH_COVE, TURBO_TRACK};
	for (unsigned i = 0; i < COUNT(courses); i++)
	{
		struct RogueRun run, restored;
		uint8_t bytes[ROGUE_CHECKPOINT_SIZE];
		RogueRun_Start(&run, 901, CRASH_BANDICOOT, tracks, COUNT(tracks));
		run.wins = 15;
		run.tracksRemaining = 1u << courses[i];
		CHECK(RogueRun_BeginRace(&run) && run.currentTrack == courses[i]);
		run.event = courses[i] == TURBO_TRACK ? ROGUE_EVENT_INCREDIBLY_GASSY : ROGUE_EVENT_ZERO_G;
		for (unsigned combo = 0; combo <= 1; combo++)
		{
			run.cosmeticEvent = combo ? ROGUE_EVENT_DISCO_NIGHT : ROGUE_EVENT_NONE;
			CHECK(RogueRun_EncodeCheckpoint(&run, bytes));
			CHECK(RogueRun_DecodeCheckpoint(&restored, bytes, sizeof(bytes), tracks, COUNT(tracks)));
			CHECK(restored.currentTrack == run.currentTrack && restored.cosmeticEvent == run.cosmeticEvent);
			enum RogueRaceEvent expected = courses[i] == CRASH_COVE ? ROGUE_EVENT_ZERO_G :
			                               courses[i] == TURBO_TRACK ? ROGUE_EVENT_GOLDEN_CRATES : ROGUE_EVENT_INCREDIBLY_GASSY;
			CHECK(restored.event == expected);
		}
	}
}

int main(void)
{
	test_point_skins();
	test_run_points();
	test_racer_skins();
	test_event_skin_finish(37, ROGUE_EVENT_NITRO_VISION, ROGUE_SKIN_NITRO_GREEN);
	test_event_skin_finish(23, ROGUE_EVENT_OLD_TIMES, ROGUE_SKIN_TIMELESS);
	test_event_skin_finish(111, ROGUE_EVENT_BOOST_PAD_PARTY, ROGUE_SKIN_BOOST_PAD);
	test_wumpa_skin();
	test_campaign();
	test_progress_and_ranking_checkpoint();
	test_seed_entry();
	test_rng();
	test_endless_and_resume();
	test_legacy_and_corrupt_save();
	test_cpu_difficulty();
	test_bot_start_grid();
	test_rewards();
	test_custom_shop_chances();
	test_spare_shield_stacks();
	test_retired_reward_checkpoint();
	test_stackable_rewards();
	test_wumpa_shop();
	test_wumpa_wallet();
	test_late_win_bonus();
	test_opponents();
	test_late_rivals();
	test_shortcut_bank();
	test_race_events();
	test_event_odds();
	test_excluded_event_checkpoints();
	test_calling_card();
	test_event_payouts_and_checkpoint();
	test_shop_rerolls_and_engine();
	test_new_shop_prices_and_saves();
	test_all_in();
	test_loose_juice_boost();
	test_chamber_and_mask_rewards();
	test_crate_item_upgrades();
	test_boss_payout_wumpa_and_shop_slots();
	test_bounty_stats_and_extra_life();
	test_high_scores();
	test_daily_schedule();
	puts("CTR Run tests passed");
	return 0;
}

