#ifndef ROGUE_RUN_H
#define ROGUE_RUN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <namespace_Characters.h>

enum
{
	ROGUE_REWARD_COUNT = 3,
	ROGUE_MAX_EXTRA_SHOP_SLOTS = 3,
	ROGUE_MAX_REWARD_COUNT = ROGUE_REWARD_COUNT + ROGUE_MAX_EXTRA_SHOP_SLOTS,
	ROGUE_OPPONENT_COUNT = 7,
	ROGUE_MAX_DIFFICULTY_TIER = 3,
	ROGUE_LATE_RACE_WINS = 10,
	ROGUE_CAMPAIGN_LENGTH = 20,
	ROGUE_BOSS_INTERVAL = 5,
	ROGUE_PLATINUM_OXIDE_RACE = 25,
	ROGUE_RAINBOW_OXIDE_RACE = 30,
	ROGUE_SHORTCUT_UNLOCK_RACES = 10,
	ROGUE_BASE_WUMPA_CAPACITY = 10,
	ROGUE_WALLET_EXTRA_CAPACITY = 5,
	ROGUE_GOLDEN_CRATE_COUNT = 3,
	ROGUE_CALLING_CARD_BONUS = 20,
	ROGUE_SWEATS_BONUS = 25,
	ROGUE_OXIDE_WIN_BONUS = 30,
	ROGUE_ALL_IN_COST = 10,
	ROGUE_ALL_IN_INTERVAL = 2,
	ROGUE_SCORE_COUNT = 10,
	ROGUE_INITIALS_LENGTH = 3,
};

enum RoguePhase
{
	ROGUE_INACTIVE,
	ROGUE_READY,
	ROGUE_RACE,
	ROGUE_REWARD,
	ROGUE_DEFEAT,
	ROGUE_VICTORY,
};

enum RogueRaceEvent
{
	ROGUE_EVENT_NONE,
	ROGUE_EVENT_MIRROR_MATCH,
	ROGUE_EVENT_PENGUIN_YAY,
	ROGUE_EVENT_DISCO_NIGHT,
	ROGUE_EVENT_MIRRORED_TRACK,
	ROGUE_EVENT_INCREDIBLY_GASSY,
	ROGUE_EVENT_GOLDEN_CRATES,
	ROGUE_EVENT_NITRO_VISION,
	ROGUE_EVENT_HOPPING_MAD,
	ROGUE_EVENT_THE_SWEATS,
	ROGUE_EVENT_MASK_UP,
	ROGUE_EVENT_LOW_POLY_PRIX,
	ROGUE_EVENT_VICTORY_LAP, // Retired. Preserve its checkpoint ID.
	ROGUE_EVENT_OLD_TIMES,
	ROGUE_EVENT_BIG_HEADS,
	ROGUE_EVENT_OXIDE_CALLING_CARD,
	ROGUE_EVENT_ITEM_BOX_RAIN,
	ROGUE_EVENT_FACING_BACKWARDS,
	ROGUE_EVENT_NO_CUTTING_CORNERS,
	ROGUE_EVENT_WUMPA_RAIN,
	ROGUE_EVENT_BOOST_PAD_PARTY,
	ROGUE_EVENT_OXIDE_DUEL, // Scheduled campaign encounter.
	ROGUE_EVENT_BRIO_STRIKES_BACK,
	ROGUE_EVENT_SMOOVE_OFF,
	ROGUE_EVENT_WORLD_REVOLVING,
	ROGUE_EVENT_PEEK_A_BOO,
	ROGUE_EVENT_NOT_A_GROWER,
	ROGUE_EVENT_ZERO_G,
	ROGUE_EVENT_COUNT
};

enum RogueCallingCardResult { ROGUE_CARD_PENDING, ROGUE_CARD_WON, ROGUE_CARD_MISSED };

enum RogueUpgradeId
{
	ROGUE_UPGRADE_WUMPA,
	ROGUE_UPGRADE_TURBO,
	ROGUE_UPGRADE_RESCUE,
	ROGUE_UPGRADE_POCKET_WUMPA,
	ROGUE_UPGRADE_EXTENDED_RESERVES,
	ROGUE_UPGRADE_TECHNIQUE_BOOST,
	ROGUE_UPGRADE_RIVAL_BOUNTY,
	ROGUE_UPGRADE_FRUIT_ON_HIT,
	ROGUE_UPGRADE_OVERSIZED_ITEMS,
	ROGUE_UPGRADE_PAD_SPECIALIST,
	ROGUE_UPGRADE_DRIFT_BANK,
	ROGUE_UPGRADE_LAUNCH_BANK,
	ROGUE_UPGRADE_BOUNTY_BOOST,
	ROGUE_UPGRADE_BIG_HAUL,
	ROGUE_UPGRADE_SPARE_SHIELD,
	ROGUE_UPGRADE_CLEAN_LAP,
	ROGUE_UPGRADE_COMEBACK_TURBO,
	ROGUE_UPGRADE_RECOVERY_TURBO,
	ROGUE_UPGRADE_TIGHT_POCKETS,
	ROGUE_UPGRADE_ACCELERATION,
	ROGUE_UPGRADE_HANDLING,
	ROGUE_UPGRADE_TOP_SPEED,
	ROGUE_UPGRADE_EXTRA_LIFE,
	ROGUE_UPGRADE_CHANGE_CHARACTER,
	ROGUE_UPGRADE_CRATE_DIVIDEND,
	ROGUE_UPGRADE_WALL_INSURANCE,
	ROGUE_UPGRADE_ALL_IN,
	ROGUE_UPGRADE_LOOSE_JUICE_BOOST,
	ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER,
	ROGUE_UPGRADE_MASK_UP,
	ROGUE_UPGRADE_WUMPA_WALLET,
	ROGUE_UPGRADE_TRAP_UP,
	ROGUE_UPGRADE_BLOW_UP,
	ROGUE_UPGRADE_SPEED_UP,
	ROGUE_UPGRADE_DOUBLE_WUMPA,
	ROGUE_UPGRADE_WUMPA_TRAIL,
	ROGUE_UPGRADE_COUNT,
};

enum RogueEngine
{
	ROGUE_ENGINE_STOCK,
	ROGUE_ENGINE_SPEED,
	ROGUE_ENGINE_BALANCED,
	ROGUE_ENGINE_TURNING,
	ROGUE_ENGINE_COUNT,
};

enum
{
	ROGUE_CHECKPOINT_V2_SIZE = 39 + 4 * 20, // Original 20 rank slots, including the retired Juiced Start slot.
	ROGUE_CHECKPOINT_V3_SIZE = ROGUE_CHECKPOINT_V2_SIZE + 1,
	ROGUE_CHECKPOINT_V4_SIZE = ROGUE_CHECKPOINT_V3_SIZE + 4,
	ROGUE_CHECKPOINT_V7_SIZE = ROGUE_CHECKPOINT_V4_SIZE + 4 * (ROGUE_UPGRADE_CHANGE_CHARACTER - ROGUE_UPGRADE_ACCELERATION) + 12,
	ROGUE_CHECKPOINT_V8_SIZE = ROGUE_CHECKPOINT_V7_SIZE + 1,
	ROGUE_CHECKPOINT_V10_SIZE = ROGUE_CHECKPOINT_V8_SIZE + 4 * (ROGUE_UPGRADE_ALL_IN - ROGUE_UPGRADE_CHANGE_CHARACTER),
	ROGUE_CHECKPOINT_V12_SIZE = ROGUE_CHECKPOINT_V10_SIZE + 4 + 1,
	ROGUE_CHECKPOINT_V18_SIZE = ROGUE_CHECKPOINT_V12_SIZE + 1,
	ROGUE_CHECKPOINT_V19_SIZE = ROGUE_CHECKPOINT_V18_SIZE + 4,
	ROGUE_CHECKPOINT_V23_SIZE = ROGUE_CHECKPOINT_V19_SIZE + 8,
	ROGUE_CHECKPOINT_V24_SIZE = ROGUE_CHECKPOINT_V23_SIZE + 1,
	ROGUE_CHECKPOINT_V25_SIZE = ROGUE_CHECKPOINT_V24_SIZE + 3,
	ROGUE_CHECKPOINT_V26_SIZE = ROGUE_CHECKPOINT_V25_SIZE + 1,
	ROGUE_CHECKPOINT_V27_SIZE = ROGUE_CHECKPOINT_V26_SIZE + 2,
	ROGUE_CHECKPOINT_V28_SIZE = ROGUE_CHECKPOINT_V27_SIZE + 8,
	ROGUE_CHECKPOINT_V29_SIZE = ROGUE_CHECKPOINT_V28_SIZE + 1,
	ROGUE_CHECKPOINT_SIZE = ROGUE_CHECKPOINT_V29_SIZE + 4,
	ROGUE_WUMPA_TRAIL_FRUIT_PER_RANK = 10,
	ROGUE_WUMPA_TRAIL_MAX_RANK = 5,
	ROGUE_MASK_UP_PERCENT_PER_RANK = 2,
	ROGUE_MASK_UP_MAX_RANK = 100 / ROGUE_MASK_UP_PERCENT_PER_RANK,
	ROGUE_MASK_UP_MAX_BONUS = 10,
	ROGUE_ITEM_UP_PERCENT_PER_RANK = 5,
	ROGUE_ITEM_UP_MAX_RANK = 100 / ROGUE_ITEM_UP_PERCENT_PER_RANK,
	ROGUE_TRAP_UP_MAX_BONUS = 30,
};

enum RogueItemGroup
{
	ROGUE_ITEM_OTHER,
	ROGUE_ITEM_MASK,
	ROGUE_ITEM_TRAP,
	ROGUE_ITEM_EXPLOSIVE,
	ROGUE_ITEM_TURBO,
	ROGUE_ITEM_GROUP_COUNT,
};

struct RogueItemBonuses
{
	unsigned percent[ROGUE_ITEM_GROUP_COUNT];
};

void RogueRun_AdjustItemBuckets(unsigned buckets[ROGUE_ITEM_GROUP_COUNT], struct RogueItemBonuses bonuses, unsigned total);

enum RogueRarity { ROGUE_COMMON, ROGUE_UNCOMMON, ROGUE_RARE, ROGUE_LEGENDARY };

struct RogueEffects
{
	int startingWumpa;
	bool startingTurbo;
	bool keepWumpaOnFalls;
	int extraReservePercent;
	int extraTechniqueFire;
	int extraBotDifficulty;
	int wumpaPerItemHit;
	int extraItemSizePercent;
	int padReservePercent;
	int driftReservePercent;
	int launchReservePercent;
	int reservesPerItemHit;
	int extraPickupWumpa;
	int cleanLapReserves;
	uint32_t spareShieldCharges;
	bool comebackTurbo;
	bool recoveryTurbo;
	bool keepWumpaOnSpin;
	int finishWumpaBonus;
	int accelerationPercent;
	int handlingPercent;
	int topSpeedPercent;
	int boostSpeedPercent;
};

struct RogueUpgrade
{
	char *name;
	unsigned minWins;
	struct RogueEffects effects;
	char *description;
	bool repeatable;
	enum RogueRarity rarity;
	unsigned priceOverride;
	unsigned priceIncreasePerRank;
};

struct RogueRun
{
	uint32_t seed;
	uint32_t rng;
	enum RoguePhase phase;
	int character;
	enum RogueEngine engine;
	uint32_t trackPool;
	uint32_t tracksRemaining;
	int currentTrack;
	enum RogueRaceEvent event;
	enum RogueRaceEvent cosmeticEvent; // A second event only on combo grids.
	uint32_t wins;
	uint64_t raceTimeMs;
	uint64_t protectedLossTimeMs;
	uint32_t protectedLosses;
	uint8_t campaignRetries; // Protected losses before entering Endless, already included in protectedLosses.
	bool lastRaceProtected;
	bool unranked;
	bool campaign;
	uint32_t itemHits;
	uint32_t rescues;
	uint32_t wumpaBank;
	uint64_t points;
	uint32_t longestCombo;
	uint8_t allInCooldown;
	unsigned finishWumpa;
	unsigned goldenCrates;
	enum RogueCallingCardResult callingCard;
	int previousPlayerDistance, previousOxideDistance;
	enum RogueUpgradeId rewards[ROGUE_MAX_REWARD_COUNT];
	unsigned rewardCount;
	unsigned shopRerolls;
	uint8_t extraShopSlots;
	uint32_t upgradeRanks[ROGUE_UPGRADE_COUNT];
};

struct RogueShortcutGate
{
	int16_t ax, az, bx, bz; // Line across the shortcut interior, in LEV world units.
	int16_t minY, maxY;
	int16_t signX, signY, signZ;
	uint8_t signCount; // Zero uses a single sign. A row spans the gate parallel to its endpoints.
};

const struct RogueShortcutGate *RogueRun_ShortcutGates(int track, unsigned *count);
bool RogueRun_OnShortcutApproach(int track, unsigned checkpoint);
bool RogueRun_CheckShortcut(struct RogueRun *run, unsigned checkpoint, const int previous[3], const int current[3]);

struct RogueScore
{
	char initials[ROGUE_INITIALS_LENGTH + 1];
	int character;
	uint32_t wins;
	uint64_t winningTimeMs;
	uint64_t points;
	bool hasPoints;
};

struct RogueScores
{
	unsigned count;
	struct RogueScore entries[ROGUE_SCORE_COUNT];
	bool byPoints;
};

enum RogueSkin
{
	// IDs are stored in the per-racer collection. Append new colors after existing ones.
	ROGUE_SKIN_ORIGINAL, ROGUE_SKIN_RED, ROGUE_SKIN_BLACK, ROGUE_SKIN_GOLD, ROGUE_SKIN_NITRO_GREEN,
	ROGUE_SKIN_PLATINUM, ROGUE_SKIN_RAINBOW, ROGUE_SKIN_TIMELESS,
	ROGUE_SKIN_WIREFRAME, ROGUE_SKIN_TEXTURELESS, ROGUE_SKIN_NEBULA, ROGUE_SKIN_INVISIBLE, ROGUE_SKIN_GHOST,
	ROGUE_SKIN_BOOST_PAD, ROGUE_SKIN_WUMPA_FRUIT, ROGUE_SKIN_COUNT
};
struct RogueSkins
{
	uint16_t unlocked[FAKE_CRASH + 1];
	uint16_t wumpaCollected[FAKE_CRASH + 1];
	uint8_t equipped[FAKE_CRASH + 1];
};
enum
{
	ROGUE_SKINS_V1_SIZE = 5 + 2 * (FAKE_CRASH + 1),
	ROGUE_SKINS_V2_SIZE = 5 + 3 * (FAKE_CRASH + 1),
	ROGUE_SKINS_FILE_SIZE = ROGUE_SKINS_V2_SIZE + 2 * (FAKE_CRASH + 1),
	ROGUE_WUMPA_SKIN_FRUIT = 1000,
	ROGUE_WIREFRAME_POINTS = 100000,
	ROGUE_TEXTURELESS_POINTS = 200000,
	ROGUE_NEBULA_POINTS = 150000,
	ROGUE_INVISIBLE_POINTS = 300000,
};
enum RogueSkin RogueSkins_BossColor(uint64_t race);
enum RogueSkin RogueSkins_Award(struct RogueSkins *skins, const struct RogueRun *result);
unsigned RogueSkins_AwardPoints(struct RogueSkins *skins, const struct RogueRun *run, uint64_t previousPoints);
unsigned RogueSkins_CollectWumpa(struct RogueSkins *skins, int character, unsigned amount);
bool RogueSkins_Has(const struct RogueSkins *skins, int character, enum RogueSkin skin);
enum RogueSkin RogueSkins_Cycle(const struct RogueSkins *skins, int character, enum RogueSkin current, int direction);
void RogueSkins_Encode(const struct RogueSkins *skins, uint8_t bytes[ROGUE_SKINS_FILE_SIZE]);
bool RogueSkins_Decode(struct RogueSkins *skins, const uint8_t *bytes, size_t size);

enum { ROGUE_SCORE_V1_BYTES = 16, ROGUE_SCORE_BYTES = 25, ROGUE_SCORES_FILE_SIZE = 6 + ROGUE_SCORE_BYTES * ROGUE_SCORE_COUNT };

// Returns the insertion index, or ROGUE_SCORE_COUNT when the run does not qualify.
unsigned RogueScores_Position(const struct RogueScores *scores, const struct RogueScore *entry);
bool RogueScores_Insert(struct RogueScores *scores, const struct RogueScore *entry);
void RogueScores_RankByPoints(struct RogueScores *scores);
size_t RogueScores_Encode(const struct RogueScores *scores, uint8_t bytes[ROGUE_SCORES_FILE_SIZE]);
bool RogueScores_Decode(struct RogueScores *scores, const uint8_t *bytes, size_t size);

extern const struct RogueUpgrade RogueUpgrades[ROGUE_UPGRADE_COUNT];

bool RogueRun_ParseSeed(const char *text, uint32_t *seed);
uint64_t RogueRun_RaceNumber(const struct RogueRun *run);
void RogueRun_Reset(struct RogueRun *run);
// Tracks are distinct race IDs in the range 0 through 31.
void RogueRun_Start(struct RogueRun *run, uint32_t seed, int character, const int *tracks, unsigned trackCount);
bool RogueRun_EncodeCheckpoint(const struct RogueRun *run, uint8_t bytes[ROGUE_CHECKPOINT_SIZE]);
bool RogueRun_DecodeCheckpoint(struct RogueRun *run, const uint8_t *bytes, size_t size, const int *tracks, unsigned trackCount);
uint32_t RogueRun_NextRandom(struct RogueRun *run);
unsigned RogueRun_DifficultyTier(const struct RogueRun *run);
int RogueRun_CpuDifficulty(const struct RogueRun *run, int difficulty, int maxDifficulty);
bool RogueRun_CanTakeShortcuts(const struct RogueRun *run);
unsigned RogueRun_OpponentCount(const struct RogueRun *run);
bool RogueRun_IsEndlessBossRace(uint64_t race);
struct RogueBotPace
{
	int startLeadTicks;
	int statBonus;
	int bossBonusPercent;
	int speedCapBonusPercent;
	bool boostStart;
};
struct RogueBotPace RogueRun_BotPace(const struct RogueRun *run, unsigned driverID, unsigned gridSlot, int stockLeadTicks);
// Each set bit identifies a featured rival's index in opponents.
unsigned RogueRun_RollOpponents(const struct RogueRun *run, int opponents[ROGUE_OPPONENT_COUNT]);
bool RogueRun_BeginRace(struct RogueRun *run);
bool RogueRun_BeginDailyRace(struct RogueRun *run);
enum
{
	ROGUE_POINTS_WIN = 10000,
	ROGUE_POINTS_CLEAN = 3000,
	ROGUE_POINTS_ITEM_HIT = 1000,
	ROGUE_POINTS_LOOSE_WUMPA = 200,
	ROGUE_POINTS_WUMPA_CRATE = 600,
	ROGUE_POINTS_SQUASH = 250,
	ROGUE_POINTS_BOOST_PAD = 50,
	ROGUE_POINTS_START_BASIC = 50,
	ROGUE_POINTS_START_FULL = 100,
	ROGUE_POINTS_POWERSLIDE_BOOST = 50,
};
void RogueRun_AddPoints(struct RogueRun *run, unsigned points);
bool RogueRun_FinishRace(struct RogueRun *run, bool won, uint32_t raceTimeMs, unsigned finishWumpa);
unsigned RogueRun_WumpaCapacity(const struct RogueRun *run);
unsigned RogueRun_RollWumpaPickup(const struct RogueRun *run, uint32_t *rng, unsigned amount);
bool RogueRun_ContinueEndless(struct RogueRun *run);
bool RogueRun_CanUseAllIn(const struct RogueRun *run);
bool RogueRun_UseAllIn(struct RogueRun *run);
unsigned RogueRun_WinWumpaBonus(uint64_t raceNumber);
unsigned RogueRun_RaceWinWumpaBonus(const struct RogueRun *run);
unsigned RogueRun_EventWumpaBonus(const struct RogueRun *run);
void RogueRun_CheckCallingCard(struct RogueRun *run, int trackLength, int playerDistance, int oxideDistance);
unsigned RogueRun_BountyWumpaBonus(const struct RogueRun *run);
unsigned RogueRun_UpgradePrice(enum RogueUpgradeId id);
uint64_t RogueRun_ShopPrice(const struct RogueRun *run, enum RogueUpgradeId id);
bool RogueRun_BuyUpgrade(struct RogueRun *run, unsigned choice);
unsigned RogueRun_ExtraShopSlotPrice(const struct RogueRun *run);
bool RogueRun_BuyExtraShopSlot(struct RogueRun *run);
uint64_t RogueRun_RerollPrice(const struct RogueRun *run);
bool RogueRun_RerollShop(struct RogueRun *run);
bool RogueRun_LeaveShop(struct RogueRun *run);
struct RogueEffects RogueRun_UpgradeEffects(const struct RogueRun *run);

#endif
