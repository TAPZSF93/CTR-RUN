#include <rogue_run.h>
#include <namespace_Characters.h>
#include <namespace_DotLights.h>
#include <namespace_LevelID.h>
#include <string.h>
#include "RogueShortcuts.h"

const struct RogueUpgrade RogueUpgrades[ROGUE_UPGRADE_COUNT] = {
    [ROGUE_UPGRADE_WUMPA] = {"HALF-IN-THE-BAG", 1, {.startingWumpa = 5}, "START EACH RACE WITH 5 EXTRA WUMPA", .rarity = ROGUE_UNCOMMON, .priceOverride = 30},
    [ROGUE_UPGRADE_TURBO] = {"START WITH A TURBO", 1, {.startingTurbo = true}},
    [ROGUE_UPGRADE_RESCUE] = {"LOSE NO WUMPA ON FALLS", 1, {.keepWumpaOnFalls = true}, "KEEP ALL WUMPA WHEN RESCUED", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_POCKET_WUMPA] = {"THREE-IN-THE-SACK", 1, {.startingWumpa = 3}, "START EACH RACE WITH 3 EXTRA WUMPA", .priceOverride = 25},
    [ROGUE_UPGRADE_EXTENDED_RESERVES] = {"EXTENDED RESERVES", 1, {.extraReservePercent = 5}, "ADDS 5% BOOST RESERVES. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_TECHNIQUE_BOOST] = {"TECHNIQUE BOOST", 1, {.extraTechniqueFire = 0x40}, "STRONGER DRIFT AND LANDING BOOSTS", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_RIVAL_BOUNTY] = {"RIVAL BOUNTY", 1, {.extraReservePercent = 15, .extraBotDifficulty = 30, .finishWumpaBonus = 5},
                                   "TOUGHER CPU, 15% MORE RESERVES AND 5 WUMPA AT THE FINISH"},
    [ROGUE_UPGRADE_FRUIT_ON_HIT] = {"WUMPA BOUNTY", 1, {.wumpaPerItemHit = 1}, "GAIN 1 WUMPA PER ITEM HIT PER COPY", .repeatable = true, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_OVERSIZED_ITEMS] = {"OVERSIZED ITEMS", 1, {.extraItemSizePercent = 50}, "BOMBS AND TRAPS ARE 50% LARGER", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_PAD_SPECIALIST] = {"PAD SPECIALIST", 1, {.padReservePercent = 15}, "ADDS 15% BOOST PAD RESERVES. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_DRIFT_BANK] = {"DRIFT BANK", 1, {.driftReservePercent = 10}, "ADDS 10% DRIFT AND LANDING BOOST RESERVES. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_LAUNCH_BANK] = {"LAUNCH BANK", 1, {.launchReservePercent = 15}, "ADDS 15% STARTING-LINE BOOST RESERVES. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_BOUNTY_BOOST] = {"BOUNTY BOOST", 1, {.reservesPerItemHit = 120}, "GAIN 120 BOOST RESERVE UNITS PER CREDITED ITEM HIT. STACKABLE.", .repeatable = true, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_BIG_HAUL] = {"BIG HAUL", 1, {.extraPickupWumpa = 1}, "EARN 1 MORE WUMPA PER LOOSE FRUIT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_SPARE_SHIELD] = {"SPARE SHIELD", 1, {.spareShieldCharges = 1}, "BLOCK ONE ITEM OR HAZARD HIT PER COPY EACH RACE", .repeatable = true,
                                   .rarity = ROGUE_UNCOMMON, .priceOverride = 5, .priceIncreasePerRank = 5},
    [ROGUE_UPGRADE_CLEAN_LAP] = {"CLEAN LAP", 1, {.cleanLapReserves = 360}, "BOOST AT HALFWAY IF YOU AVOID HITS AND FALLS", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_COMEBACK_TURBO] = {"COMEBACK TURBO", 1, {.comebackTurbo = true}, "TURBO AT HALFWAY IN BOTTOM HALF WITH EMPTY SLOT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_RECOVERY_TURBO] = {"RECOVERY TURBO", 1, {.recoveryTurbo = true}, "FIRST RESCUE FILLS EMPTY SLOT WITH TURBO", .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_TIGHT_POCKETS] = {"TIGHT POCKETS", 1, {.keepWumpaOnSpin = true}, "KEEP WUMPA WHEN SPUN OUT", .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_ACCELERATION] = {"ACCEL UP", 1, {.accelerationPercent = 10}, "ADDS 10% ENGINE ACCELERATION. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_HANDLING] = {"SHARP STEERING", 1, {.handlingPercent = 10}, "ADDS 10% OF BASE FORWARD TURN RATE. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_TOP_SPEED] = {"HIGH GEAR", 1, {.topSpeedPercent = 2, .boostSpeedPercent = 5}, "ADDS 2% BASE TOP SPEED AND 5% TO BOOST SPEED CAPS. STACKABLE.", .repeatable = true},
    [ROGUE_UPGRADE_EXTRA_LIFE] = {"EXTRA LIFE", 1, {0}, "SURVIVE ONE LOSS AND ADVANCE TO THE NEXT RACE", .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_CHANGE_CHARACTER] = {"CHANGE CHARACTER", 1, {0}, "CHOOSE A RACER AND ENGINE FOR THIS RUN", .repeatable = true, .rarity = ROGUE_RARE, .priceOverride = 30},
    [ROGUE_UPGRADE_CRATE_DIVIDEND] = {"A LITTLE BIT EXTRA", 1, {0}, "GAIN 1 WUMPA WHEN YOU BREAK AN ITEM BOX", .rarity = ROGUE_UNCOMMON, .priceOverride = 25},
    [ROGUE_UPGRADE_WALL_INSURANCE] = {"RESERVE INSURANCE", 1, {0}, "FIRST BOOSTED WALL HIT EACH RACE KEEPS FIRE AND 25% RESERVES", .rarity = ROGUE_LEGENDARY},
    [ROGUE_UPGRADE_ALL_IN] = {"ALL IN", 1, {0}, "R3 SPENDS 10 FOR MASK, FULL RESERVES, ORB AND CLOCK EVERY OTHER RACE", .rarity = ROGUE_RARE, .priceOverride = 40},
    [ROGUE_UPGRADE_LOOSE_JUICE_BOOST] = {"LOOSE JUICE BOOST", 1, {0}, "EACH LOOSE FRUIT FIRES A TURBO IMMEDIATELY.", .priceOverride = 15},
    [ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER] = {"ONE MORE IN THE CHAMBER", 1, {0}, "ADDS ONE EXTRA TIMED TURBO TO EACH POWERSLIDE. STACKABLE.", .repeatable = true, .rarity = ROGUE_UNCOMMON},
    [ROGUE_UPGRADE_MASK_UP] = {"MASK UP", 1, {0}, "ADDS 2% MASK CHANCE PER COPY, UP TO +10%.", .repeatable = true, .rarity = ROGUE_UNCOMMON, .priceOverride = 15},
    [ROGUE_UPGRADE_WUMPA_WALLET] = {"WUMPA WALLET", 1, {0}, "CARRY UP TO 15 WUMPA DURING A RACE", .rarity = ROGUE_COMMON},
    [ROGUE_UPGRADE_TRAP_UP] = {"TRAP UP", 1, {0}, "+5% TNT OR BEAKER CHANCE PER COPY, UP TO +30%.", .repeatable = true, .priceOverride = 10},
    [ROGUE_UPGRADE_BLOW_UP] = {"BLOW UP", 1, {0}, "+5% BOMB OR MISSILE CHANCE PER COPY", .repeatable = true, .rarity = ROGUE_UNCOMMON, .priceOverride = 10},
    [ROGUE_UPGRADE_SPEED_UP] = {"GET GASSY", 1, {0}, "+5% TURBO CHANCE PER COPY", .repeatable = true, .rarity = ROGUE_UNCOMMON, .priceOverride = 10},
    [ROGUE_UPGRADE_DOUBLE_WUMPA] = {"DOUBLE WUMPA", 1, {0}, "15% CHANCE TO DOUBLE WUMPA FROM CRATES OR LOOSE FRUIT", .rarity = ROGUE_RARE},
    [ROGUE_UPGRADE_WUMPA_TRAIL] = {"WUMPA TRAIL", 1, {0}, "ADD 10 LOOSE WUMPA TO EVERY TRACK PER COPY (MAX 5)", .repeatable = true},
};

void RogueRun_AdjustItemBuckets(unsigned buckets[ROGUE_ITEM_GROUP_COUNT], struct RogueItemBonuses bonuses, unsigned total)
{
	unsigned boostedBase = 0, requested = 0;
	for (unsigned group = 0; group < ROGUE_ITEM_GROUP_COUNT; group++)
	{
		if (bonuses.percent[group]) boostedBase += buckets[group];
		requested += bonuses.percent[group];
	}
	unsigned available = total - boostedBase;
	unsigned added = requested * total / 100;
	if (added > available) added = available;

	// Keep the stock odds of boosted groups and fund their bonuses from the
	// others. Share scarce slots in proportion to bonuses when stacks compete.
	unsigned boostPrefix = 0, stockPrefix = 0;
	for (unsigned group = 0; group < ROGUE_ITEM_GROUP_COUNT; group++)
	{
		unsigned bonus = bonuses.percent[group];
		if (bonus)
		{
			buckets[group] += (boostPrefix + bonus) * added / requested - boostPrefix * added / requested;
			boostPrefix += bonus;
		}
		else if (available)
		{
			unsigned next = stockPrefix + buckets[group];
			buckets[group] = next * (available - added) / available - stockPrefix * (available - added) / available;
			stockPrefix = next;
		}
	}
}

enum RogueSkin RogueSkins_BossColor(uint64_t race)
{
	switch (race)
	{
	case 2 * ROGUE_BOSS_INTERVAL: return ROGUE_SKIN_RED;
	case 3 * ROGUE_BOSS_INTERVAL: return ROGUE_SKIN_BLACK;
	case 4 * ROGUE_BOSS_INTERVAL: return ROGUE_SKIN_GOLD;
	case ROGUE_PLATINUM_OXIDE_RACE: return ROGUE_SKIN_PLATINUM;
	case ROGUE_RAINBOW_OXIDE_RACE: return ROGUE_SKIN_RAINBOW;
	default: return ROGUE_SKIN_ORIGINAL;
	}
}

bool RogueSkins_Has(const struct RogueSkins *skins, int character, enum RogueSkin skin)
{
	return (unsigned)character <= FAKE_CRASH && (unsigned)skin < ROGUE_SKIN_COUNT &&
	       (skin == ROGUE_SKIN_ORIGINAL || skin == ROGUE_SKIN_GHOST || (skins->unlocked[character] & (1u << skin)) != 0);
}

enum RogueSkin RogueSkins_Award(struct RogueSkins *skins, const struct RogueRun *result)
{
	if (result->lastRaceProtected || (result->phase != ROGUE_REWARD && result->phase != ROGUE_VICTORY) ||
	    (unsigned)result->character > FAKE_CRASH)
		return ROGUE_SKIN_ORIGINAL;
	enum RogueSkin color;
	if (result->event == ROGUE_EVENT_NITRO_VISION) color = ROGUE_SKIN_NITRO_GREEN;
	else if (result->event == ROGUE_EVENT_OLD_TIMES) color = ROGUE_SKIN_TIMELESS;
	else if (result->event == ROGUE_EVENT_BOOST_PAD_PARTY) color = ROGUE_SKIN_BOOST_PAD;
	else if (result->event == ROGUE_EVENT_OXIDE_DUEL)
	{
		uint64_t race = RogueRun_RaceNumber(result);
		if (result->campaign != (race <= ROGUE_CAMPAIGN_LENGTH)) return ROGUE_SKIN_ORIGINAL;
		color = RogueSkins_BossColor(race);
	}
	else return ROGUE_SKIN_ORIGINAL;
	if (RogueSkins_Has(skins, result->character, color)) return ROGUE_SKIN_ORIGINAL;
	skins->unlocked[result->character] |= 1u << color;
	return color;
}

unsigned RogueSkins_AwardPoints(struct RogueSkins *skins, const struct RogueRun *run, uint64_t previousPoints)
{
	if ((unsigned)run->character > FAKE_CRASH)
		return 0;
	static const struct { enum RogueSkin skin; unsigned points; } milestones[] = {
	    {ROGUE_SKIN_WIREFRAME, ROGUE_WIREFRAME_POINTS}, {ROGUE_SKIN_NEBULA, ROGUE_NEBULA_POINTS},
	    {ROGUE_SKIN_TEXTURELESS, ROGUE_TEXTURELESS_POINTS}, {ROGUE_SKIN_INVISIBLE, ROGUE_INVISIBLE_POINTS},
	};
	unsigned tiers = 0;
	for (unsigned i = 0; i < sizeof(milestones) / sizeof(*milestones); i++)
	{
		if (previousPoints < milestones[i].points && run->points >= milestones[i].points)
			tiers |= 1u << milestones[i].skin;
	}
	uint16_t *unlocked = &skins->unlocked[run->character];
	unsigned earned = tiers & ~*unlocked;
	*unlocked |= earned;
	return earned;
}

enum RogueSkin RogueSkins_Cycle(const struct RogueSkins *skins, int character, enum RogueSkin current, int direction)
{
	if ((unsigned)character > FAKE_CRASH) return ROGUE_SKIN_ORIGINAL;
	do
	{
		current = (current + (direction < 0 ? ROGUE_SKIN_COUNT - 1 : 1)) % ROGUE_SKIN_COUNT;
	} while (!RogueSkins_Has(skins, character, current));
	return current;
}

unsigned RogueSkins_CollectWumpa(struct RogueSkins *skins, int character, unsigned amount)
{
	if ((unsigned)character > FAKE_CRASH || !amount) return 0;
	uint16_t *total = &skins->wumpaCollected[character];
	unsigned remaining = ROGUE_WUMPA_SKIN_FRUIT - *total;
	*total += amount < remaining ? amount : remaining;
	if (*total != ROGUE_WUMPA_SKIN_FRUIT || RogueSkins_Has(skins, character, ROGUE_SKIN_WUMPA_FRUIT)) return 0;
	unsigned earned = 1u << ROGUE_SKIN_WUMPA_FRUIT;
	skins->unlocked[character] |= earned;
	return earned;
}

void RogueSkins_Encode(const struct RogueSkins *skins, uint8_t bytes[ROGUE_SKINS_FILE_SIZE])
{
	memcpy(bytes, "CTSK\x03", 5);
	for (unsigned i = 0; i <= FAKE_CRASH; i++)
	{
		bytes[5 + 2 * i] = (uint8_t)skins->unlocked[i];
		bytes[6 + 2 * i] = (uint8_t)(skins->unlocked[i] >> 8);
		bytes[ROGUE_SKINS_V2_SIZE + 2 * i] = (uint8_t)skins->wumpaCollected[i];
		bytes[ROGUE_SKINS_V2_SIZE + 2 * i + 1] = (uint8_t)(skins->wumpaCollected[i] >> 8);
	}
	memcpy(bytes + 5 + 2 * (FAKE_CRASH + 1), skins->equipped, sizeof(skins->equipped));
}

bool RogueSkins_Decode(struct RogueSkins *skins, const uint8_t *bytes, size_t size)
{
	bool old = size == ROGUE_SKINS_V1_SIZE && memcmp(bytes, "CTSK\x01", 5) == 0;
	bool v2 = size == ROGUE_SKINS_V2_SIZE && memcmp(bytes, "CTSK\x02", 5) == 0;
	bool v3 = size == ROGUE_SKINS_FILE_SIZE && memcmp(bytes, "CTSK\x03", 5) == 0;
	if (!old && !v2 && !v3) return false;
	struct RogueSkins saved = {0};
	memcpy(saved.equipped, bytes + (old ? 5 + FAKE_CRASH + 1 : 5 + 2 * (FAKE_CRASH + 1)), sizeof(saved.equipped));
	for (unsigned i = 0; i <= FAKE_CRASH; i++)
	{
		saved.unlocked[i] = old ? bytes[5 + i] : bytes[5 + 2 * i] | ((uint16_t)bytes[6 + 2 * i] << 8);
		if (v3)
			saved.wumpaCollected[i] = bytes[ROGUE_SKINS_V2_SIZE + 2 * i] | ((uint16_t)bytes[ROGUE_SKINS_V2_SIZE + 2 * i + 1] << 8);
		if (saved.wumpaCollected[i] > ROGUE_WUMPA_SKIN_FRUIT ||
		    ((saved.wumpaCollected[i] == ROGUE_WUMPA_SKIN_FRUIT) != RogueSkins_Has(&saved, i, ROGUE_SKIN_WUMPA_FRUIT)))
			return false;
		if ((saved.unlocked[i] & ~((1u << ROGUE_SKIN_COUNT) - 2u)) || !RogueSkins_Has(&saved, i, saved.equipped[i]))
			return false;
	}
	*skins = saved;
	return true;
}

bool RogueRun_ParseSeed(const char *text, uint32_t *seed)
{
	uint32_t value = 0;
	if (!*text) return false;
	for (; *text; text++)
	{
		unsigned digit = (unsigned)(*text - '0');
		if (digit > 9 || value > (UINT32_MAX - digit) / 10) return false;
		value = value * 10 + digit;
	}
	*seed = value;
	return true;
}

uint64_t RogueRun_RaceNumber(const struct RogueRun *run)
{
	if (run->campaign)
		return (uint64_t)run->wins + (run->phase != ROGUE_VICTORY && (run->phase != ROGUE_REWARD || run->lastRaceProtected));
	return (uint64_t)run->wins + run->protectedLosses - run->campaignRetries + (run->phase != ROGUE_REWARD);
}

void RogueRun_Reset(struct RogueRun *run)
{
	*run = (struct RogueRun){.currentTrack = -1};
}

static uint32_t RogueRun_NextRandomState(uint32_t *rng)
{
	*rng = *rng * UINT32_C(1664525) + UINT32_C(1013904223);
	uint32_t value = *rng;
	value = (value ^ (value >> 16)) * UINT32_C(0x21f0aaad);
	value = (value ^ (value >> 15)) * UINT32_C(0x735a2d97);
	return value ^ (value >> 15);
}

uint32_t RogueRun_NextRandom(struct RogueRun *run)
{
	return RogueRun_NextRandomState(&run->rng);
}

static unsigned RogueRun_RandomBelowState(uint32_t *rng, unsigned count)
{
	uint32_t threshold = (UINT32_C(0) - count) % count;
	uint32_t value;
	do
	{
		value = RogueRun_NextRandomState(rng);
	} while (value < threshold);
	return value % count;
}

static unsigned RogueRun_RandomBelow(struct RogueRun *run, unsigned count)
{
	return RogueRun_RandomBelowState(&run->rng, count);
}

unsigned RogueRun_RollWumpaPickup(const struct RogueRun *run, uint32_t *rng, unsigned amount)
{
	return run->phase == ROGUE_RACE && run->upgradeRanks[ROGUE_UPGRADE_DOUBLE_WUMPA] &&
	       RogueRun_RandomBelowState(rng, 100) < 15 ? 2 * amount : amount;
}

void RogueRun_Start(struct RogueRun *run, uint32_t seed, int character, const int *tracks, unsigned trackCount)
{
	RogueRun_Reset(run);
	run->phase = ROGUE_READY;
	run->seed = seed;
	run->rng = seed;
	run->character = character;
	for (unsigned i = 0; i < trackCount; i++)
	{
		if ((unsigned)tracks[i] < 32)
		{
			run->trackPool |= UINT32_C(1) << tracks[i];
		}
	}
	run->tracksRemaining = run->trackPool;
}

// Keep the original seed slots as the first choice when the new odds allow it.
// Each slot in an eligible range gives its event one unit of relative weight.
static const struct RogueEventRange
{
	unsigned first, count;
	enum RogueRaceEvent event;
} rogueEventRanges[] = {
    {0, 1, ROGUE_EVENT_MIRROR_MATCH}, {100, 1, ROGUE_EVENT_MIRROR_MATCH},
    {1, 1, ROGUE_EVENT_PENGUIN_YAY}, {101, 1, ROGUE_EVENT_PENGUIN_YAY},
    {2, 5, ROGUE_EVENT_DISCO_NIGHT}, {102, 5, ROGUE_EVENT_DISCO_NIGHT},
    {10, 1, ROGUE_EVENT_MIRRORED_TRACK}, {11, 10, ROGUE_EVENT_GOLDEN_CRATES},
    {21, 4, ROGUE_EVENT_NITRO_VISION}, {25, 6, ROGUE_EVENT_HOPPING_MAD},
    {31, 4, ROGUE_EVENT_THE_SWEATS}, {35, 2, ROGUE_EVENT_MASK_UP},
    {37, 2, ROGUE_EVENT_LOW_POLY_PRIX}, {43, 4, ROGUE_EVENT_OLD_TIMES},
    {47, 4, ROGUE_EVENT_BIG_HEADS}, {51, 2, ROGUE_EVENT_OXIDE_CALLING_CARD},
    {53, 6, ROGUE_EVENT_ITEM_BOX_RAIN}, {59, 4, ROGUE_EVENT_FACING_BACKWARDS},
    {63, 4, ROGUE_EVENT_NO_CUTTING_CORNERS}, {67, 6, ROGUE_EVENT_WUMPA_RAIN},
    {73, 6, ROGUE_EVENT_BOOST_PAD_PARTY}, {79, 6, ROGUE_EVENT_BRIO_STRIKES_BACK},
    {85, 1, ROGUE_EVENT_SMOOVE_OFF}, {86, 1, ROGUE_EVENT_WORLD_REVOLVING},
    {87, 1, ROGUE_EVENT_PEEK_A_BOO}, {88, 1, ROGUE_EVENT_NOT_A_GROWER},
    {89, 1, ROGUE_EVENT_ZERO_G},
    {190, 10, ROGUE_EVENT_INCREDIBLY_GASSY},
};

static bool RogueRun_EventAllowedOnTrack(enum RogueRaceEvent event, int track)
{
	switch (event)
	{
	case ROGUE_EVENT_NO_CUTTING_CORNERS: return RogueRun_ShortcutGates(track, NULL) != NULL;
	case ROGUE_EVENT_BOOST_PAD_PARTY: return track != SLIDE_COLISEUM;
	case ROGUE_EVENT_ZERO_G: return track != CORTEX_CASTLE && track != HOT_AIR_SKYWAY;
	case ROGUE_EVENT_INCREDIBLY_GASSY: return track != TURBO_TRACK;
	default: return true;
	}
}

static enum RogueRaceEvent RogueRun_RollEvent(const struct RogueRun *run, bool daily)
{
	enum { SLOT_COUNT = 200, INITIAL_REGULAR_PERCENT = 60, DROP_PER_BOSS = 15 };
	uint64_t previousRaces = (uint64_t)run->wins + run->protectedLosses - run->campaignRetries;
	struct RogueRun random = {.rng = run->seed ^ (UINT32_C(0xa511e9b3) * (uint32_t)(previousRaces + 1))};
	unsigned slot = RogueRun_RandomBelow(&random, SLOT_COUNT);
	unsigned bossWins = daily ? 0 : run->wins / ROGUE_BOSS_INTERVAL;
	bool lateEvents = (run->campaign ? run->wins : previousRaces) >= ROGUE_LATE_RACE_WINS;
	unsigned regularPercent = bossWins >= INITIAL_REGULAR_PERCENT / DROP_PER_BOSS ? 0 : INITIAL_REGULAR_PERCENT - bossWins * DROP_PER_BOSS;
	unsigned target = (100 - regularPercent) * (SLOT_COUNT / 100);
	bool wasEventSlot = false;
	enum RogueRaceEvent candidate = ROGUE_EVENT_NONE;
	enum RogueRaceEvent eligible[SLOT_COUNT];
	unsigned eventSlots = 0, eligibleCount = 0;
	for (unsigned i = 0; i < sizeof(rogueEventRanges) / sizeof(rogueEventRanges[0]); i++)
	{
		const struct RogueEventRange *range = &rogueEventRanges[i];
		if ((range->event == ROGUE_EVENT_THE_SWEATS || range->event == ROGUE_EVENT_OXIDE_CALLING_CARD) && !lateEvents)
			continue;
		eventSlots += range->count;
		bool selected = slot >= range->first && slot < range->first + range->count;
		if (selected) wasEventSlot = true;
		// Keep the original slot layout for seeded races. Endless rolls mirrors separately.
		if (range->event == ROGUE_EVENT_MIRRORED_TRACK || !RogueRun_EventAllowedOnTrack(range->event, run->currentTrack))
			continue;
		if (selected) candidate = range->event;
		for (unsigned j = 0; j < range->count; j++) eligible[eligibleCount++] = range->event;
	}

	// Thin the original event slots uniformly, or promote enough empty slots
	// to reach the target. Promoted slots use the same eligible event weights.
	if (wasEventSlot)
	{
		if (target < eventSlots && RogueRun_RandomBelow(&random, eventSlots) < eventSlots - target)
			return ROGUE_EVENT_NONE;
		if (candidate != ROGUE_EVENT_NONE) return candidate;
	}
	else if (target <= eventSlots || RogueRun_RandomBelow(&random, SLOT_COUNT - eventSlots) >= target - eventSlots)
		return ROGUE_EVENT_NONE;
	return eligible[RogueRun_RandomBelow(&random, eligibleCount)];
}

static const enum RogueRaceEvent rogueComboCosmetics[] = {
    ROGUE_EVENT_BIG_HEADS, ROGUE_EVENT_DISCO_NIGHT, ROGUE_EVENT_LOW_POLY_PRIX, ROGUE_EVENT_NOT_A_GROWER,
    ROGUE_EVENT_SMOOVE_OFF, ROGUE_EVENT_WORLD_REVOLVING, ROGUE_EVENT_FACING_BACKWARDS,
};
static const enum RogueRaceEvent rogueComboOffenses[] = {
    ROGUE_EVENT_ITEM_BOX_RAIN, ROGUE_EVENT_MASK_UP, ROGUE_EVENT_OLD_TIMES, ROGUE_EVENT_NITRO_VISION,
    ROGUE_EVENT_BRIO_STRIKES_BACK, ROGUE_EVENT_HOPPING_MAD, ROGUE_EVENT_PEEK_A_BOO, ROGUE_EVENT_PENGUIN_YAY,
    ROGUE_EVENT_THE_SWEATS, ROGUE_EVENT_OXIDE_CALLING_CARD, ROGUE_EVENT_MIRROR_MATCH,
    ROGUE_EVENT_BOOST_PAD_PARTY, ROGUE_EVENT_ZERO_G, ROGUE_EVENT_GOLDEN_CRATES, ROGUE_EVENT_WUMPA_RAIN,
    ROGUE_EVENT_NO_CUTTING_CORNERS, ROGUE_EVENT_INCREDIBLY_GASSY,
};

static void RogueRun_RollCombo(struct RogueRun *run, uint64_t race)
{
	if (race <= 15 || run->event == ROGUE_EVENT_NONE) return;
	struct RogueRun random = {.rng = run->seed ^ (UINT32_C(0x927a3d85) * (uint32_t)race)};
	unsigned chance = race > ROGUE_PLATINUM_OXIDE_RACE ? 75 : race > ROGUE_CAMPAIGN_LENGTH ? 40 : 20;
	// Only replace special events, preserving the 15% regular slot before Gold Oxide.
	if (RogueRun_RandomBelow(&random, race <= ROGUE_CAMPAIGN_LENGTH ? 85 : 100) >= chance) return;
	enum RogueRaceEvent eligible[sizeof(rogueComboOffenses) / sizeof(*rogueComboOffenses)];
	unsigned count = 0;
	for (unsigned i = 0; i < sizeof(rogueComboOffenses) / sizeof(*rogueComboOffenses); i++)
	{
		enum RogueRaceEvent event = rogueComboOffenses[i];
		if (!RogueRun_EventAllowedOnTrack(event, run->currentTrack))
			continue;
		eligible[count++] = event;
	}
	run->event = eligible[RogueRun_RandomBelow(&random, count)];
	run->cosmeticEvent = rogueComboCosmetics[RogueRun_RandomBelow(&random, sizeof(rogueComboCosmetics) / sizeof(*rogueComboCosmetics))];
}

static void RogueRun_RollRace(struct RogueRun *run, uint32_t pool, bool daily)
{
	uint32_t candidates = run->tracksRemaining & pool;
	if (candidates == 0)
	{
		run->tracksRemaining = pool;
		candidates = pool;
		if ((candidates & (candidates - 1)) != 0 && run->currentTrack >= 0)
		{
			candidates &= ~(UINT32_C(1) << run->currentTrack);
		}
	}
	int tracks[32];
	unsigned count = 0;
	for (int track = 0; track < 32; track++)
	{
		if ((candidates & (UINT32_C(1) << track)) != 0)
		{
			tracks[count++] = track;
		}
	}
	run->currentTrack = tracks[RogueRun_RandomBelow(run, count)];
	run->tracksRemaining &= ~(UINT32_C(1) << run->currentTrack);
	run->event = RogueRun_RollEvent(run, daily);
	run->cosmeticEvent = ROGUE_EVENT_NONE;
	uint64_t race = RogueRun_RaceNumber(run);
	if (!daily) RogueRun_RollCombo(run, race);
	if (!daily && !run->campaign && race > ROGUE_CAMPAIGN_LENGTH)
	{
		struct RogueRun mirror = {.rng = run->seed ^ (UINT32_C(0xf1429d6b) * (uint32_t)race)};
		if (RogueRun_RandomBelow(&mirror, 100) < 7)
			run->event = ROGUE_EVENT_MIRRORED_TRACK;
	}
}

bool RogueRun_IsEndlessBossRace(uint64_t race)
{
	return race == ROGUE_PLATINUM_OXIDE_RACE || race == ROGUE_RAINBOW_OXIDE_RACE;
}

static void RogueRun_SetOxideDuel(struct RogueRun *run)
{
	run->currentTrack = OXIDE_STATION;
	run->tracksRemaining &= ~(UINT32_C(1) << OXIDE_STATION);
	run->event = ROGUE_EVENT_OXIDE_DUEL;
	run->cosmeticEvent = ROGUE_EVENT_NONE;
}

static bool RogueRun_PrepareGrid(struct RogueRun *run, bool daily)
{
	uint32_t oxide = UINT32_C(1) << OXIDE_STATION;
	uint32_t pool = run->campaign ? run->trackPool & ~oxide : run->trackPool;
	if (run->phase != ROGUE_READY || !pool ||
	    (run->campaign && (!(run->trackPool & oxide) || run->wins >= ROGUE_CAMPAIGN_LENGTH))) return false;
	uint64_t race = RogueRun_RaceNumber(run);
	if ((run->campaign && race % ROGUE_BOSS_INTERVAL == 0) ||
	    (!daily && (pool & oxide) && RogueRun_IsEndlessBossRace(race)))
	{
		RogueRun_SetOxideDuel(run);
	}
	else if (!run->campaign || !run->lastRaceProtected)
	{
		RogueRun_RollRace(run, pool, daily);
	}
	run->lastRaceProtected = false;
	run->goldenCrates = 0;
	run->callingCard = ROGUE_CARD_PENDING;
	run->previousPlayerDistance = run->previousOxideDistance = 0;
	run->phase = ROGUE_RACE;
	return true;
}

bool RogueRun_BeginRace(struct RogueRun *run)
{
	return RogueRun_PrepareGrid(run, false);
}

bool RogueRun_BeginDailyRace(struct RogueRun *run)
{
	// Shop draws and rerolls must never change a ranked day's track schedule.
	uint32_t shopStream = run->rng;
	run->rng = run->seed ^ (UINT32_C(0x85ebca6b) * (1u + run->wins + run->protectedLosses));
	bool started = RogueRun_PrepareGrid(run, true);
	run->rng = shopStream;
	return started;
}

unsigned RogueRun_DifficultyTier(const struct RogueRun *run)
{
	if (run->event == ROGUE_EVENT_PENGUIN_YAY || run->wins >= ROGUE_MAX_DIFFICULTY_TIER)
	{
		return ROGUE_MAX_DIFFICULTY_TIER;
	}
	return run->wins + (run->upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] > 0);
}

int RogueRun_CpuDifficulty(const struct RogueRun *run, int difficulty, int maxDifficulty)
{
	if (run->phase != ROGUE_RACE || difficulty >= maxDifficulty)
	{
		return difficulty;
	}
	if (run->event == ROGUE_EVENT_PENGUIN_YAY)
	{
		return maxDifficulty;
	}

	// Increase the retail easy-to-hard blend gradually, independent of rival spawns.
	const int step = 12;
	int room = maxDifficulty - difficulty;
	if (run->wins > (unsigned)(room / step))
	{
		return maxDifficulty;
	}
	int increase = (int)run->wins * step + RogueRun_UpgradeEffects(run).extraBotDifficulty;
	return increase < room ? difficulty + increase : maxDifficulty;
}

bool RogueRun_CanTakeShortcuts(const struct RogueRun *run)
{
	return run->phase == ROGUE_RACE && run->event != ROGUE_EVENT_OXIDE_DUEL &&
	       (uint64_t)run->wins + run->protectedLosses >= ROGUE_SHORTCUT_UNLOCK_RACES;
}

unsigned RogueRun_OpponentCount(const struct RogueRun *run)
{
	return run->event == ROGUE_EVENT_PENGUIN_YAY || run->event == ROGUE_EVENT_OXIDE_DUEL ? 1 : ROGUE_OPPONENT_COUNT;
}

struct RogueBotPace RogueRun_BotPace(const struct RogueRun *run, unsigned driverID, unsigned gridSlot, int stockLeadTicks)
{
	struct RogueBotPace pace = {.startLeadTicks = stockLeadTicks};
	if (run->phase != ROGUE_RACE || !driverID || driverID > RogueRun_OpponentCount(run))
	{
		return pace;
	}
	uint64_t race = RogueRun_RaceNumber(run);
	if (run->event == ROGUE_EVENT_OXIDE_DUEL)
	{
		pace.startLeadTicks = DOT_LIGHT_TIMER_HIDE - 1;
		pace.boostStart = true;
		pace.bossBonusPercent = 10 * ((int)race / ROGUE_BOSS_INTERVAL - 1);
		if (race == ROGUE_PLATINUM_OXIDE_RACE) pace.speedCapBonusPercent = 10;
		if (race == ROGUE_RAINBOW_OXIDE_RACE) pace.speedCapBonusPercent = 20;
		return pace;
	}
	if (race < 3)
	{
		return (struct RogueBotPace){0};
	}
	pace.statBonus = 3;
	pace.startLeadTicks = DOT_LIGHT_TIMER_GREEN;
	if (gridSlot < 4)
	{
		// The intro holds at HIDE. Release on the very first tick below it.
		pace.startLeadTicks = DOT_LIGHT_TIMER_HIDE - 1;
	}
	else if (race >= 4)
	{
		pace.startLeadTicks = DOT_LIGHT_TIMER_RED1;
	}
	pace.boostStart = pace.startLeadTicks > DOT_LIGHT_TIMER_GREEN;
	return pace;
}

unsigned RogueRun_RollOpponents(const struct RogueRun *run, int opponents[ROGUE_OPPONENT_COUNT])
{
	if (run->event == ROGUE_EVENT_OXIDE_DUEL)
	{
		opponents[0] = NITROS_OXIDE;
		return 1;
	}
	if (run->event == ROGUE_EVENT_MIRROR_MATCH)
	{
		for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
		{
			opponents[i] = run->character;
		}
		return 0;
	}
	if (run->event == ROGUE_EVENT_PENGUIN_YAY)
	{
		opponents[0] = PENTA_PENGUIN;
		return 1;
	}
	if (run->event == ROGUE_EVENT_THE_SWEATS)
	{
		for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
		{
			opponents[i] = (i & 1) ? PENTA_PENGUIN : NITROS_OXIDE;
		}
		return (1u << ROGUE_OPPONENT_COUNT) - 1;
	}
	static const int rivals[] = {RIPPER_ROO, PAPU_PAPU, KOMODO_JOE, PINSTRIPE, FAKE_CRASH, PENTA_PENGUIN, N_TROPY};
	unsigned tier = RogueRun_DifficultyTier(run);
	// Derive a separate stream so grid draws leave track and reward draws alone.
	struct RogueRun grid = {.rng = run->seed ^ (UINT32_C(0x9e3779b9) * (1u + run->wins))};
	int pool[PURA - CRASH_BANDICOOT + 1];
	unsigned count = 0;
	for (int racer = CRASH_BANDICOOT; racer <= PURA; racer++)
	{
		if (racer != run->character)
		{
			pool[count++] = racer;
		}
	}
	for (unsigned i = 0; i < ROGUE_OPPONENT_COUNT; i++)
	{
		unsigned pick = RogueRun_RandomBelow(&grid, count);
		opponents[i] = pool[pick];
		pool[pick] = pool[--count];
	}
	if (run->event == ROGUE_EVENT_OXIDE_CALLING_CARD)
	{
		opponents[0] = NITROS_OXIDE;
		return 1;
	}
	if (tier == 0 || RogueRun_RandomBelow(&grid, ROGUE_MAX_DIFFICULTY_TIER) >= tier)
	{
		return 0;
	}
	if (run->wins >= ROGUE_LATE_RACE_WINS)
	{
		unsigned mask = 0;
		// Roll independently so both rivals can occupy the grid together.
		if (run->character != PENTA_PENGUIN && RogueRun_RandomBelow(&grid, 100) < 35)
		{
			unsigned slot = RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT);
			opponents[slot] = PENTA_PENGUIN;
			mask |= 1u << slot;
		}
		if (run->character != NITROS_OXIDE && RogueRun_RandomBelow(&grid, 100) < 15)
		{
			unsigned slot;
			do
			{
				slot = RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT);
			} while (mask & (1u << slot));
			opponents[slot] = NITROS_OXIDE;
			mask |= 1u << slot;
		}
		if (mask != 0)
		{
			return mask;
		}
	}
	int rival;
	if (run->wins < ROGUE_LATE_RACE_WINS && tier == ROGUE_MAX_DIFFICULTY_TIER &&
	    run->character != NITROS_OXIDE && RogueRun_RandomBelow(&grid, 32) == 0)
	{
		rival = NITROS_OXIDE;
	}
	else
	{
		do
		{
			rival = rivals[RogueRun_RandomBelow(&grid, sizeof(rivals) / sizeof(rivals[0]))];
		} while (rival == run->character || (run->wins >= ROGUE_LATE_RACE_WINS && rival == PENTA_PENGUIN));
	}
	int slot = RogueRun_RandomBelow(&grid, ROGUE_OPPONENT_COUNT);
	opponents[slot] = rival;
	return 1u << slot;
}

static unsigned RogueRun_RewardWeight(enum RogueUpgradeId id)
{
	return 8u >> RogueUpgrades[id].rarity;
}

static uint32_t RogueRun_UpgradeRankLimit(enum RogueUpgradeId id)
{
	if (id == ROGUE_UPGRADE_MASK_UP) return ROGUE_MASK_UP_MAX_RANK;
	if (id == ROGUE_UPGRADE_WUMPA_TRAIL) return ROGUE_WUMPA_TRAIL_MAX_RANK;
	if (id >= ROGUE_UPGRADE_TRAP_UP && id <= ROGUE_UPGRADE_SPEED_UP) return ROGUE_ITEM_UP_MAX_RANK;
	return RogueUpgrades[id].repeatable ? UINT32_MAX : 1;
}

static bool RogueRun_CanGainRank(const struct RogueRun *run, enum RogueUpgradeId id)
{
	if (id == ROGUE_UPGRADE_MASK_UP)
		return run->upgradeRanks[id] < ROGUE_MASK_UP_MAX_BONUS / ROGUE_MASK_UP_PERCENT_PER_RANK;
	if (id == ROGUE_UPGRADE_TRAP_UP)
		return run->upgradeRanks[id] < ROGUE_TRAP_UP_MAX_BONUS / ROGUE_ITEM_UP_PERCENT_PER_RANK;
	return run->upgradeRanks[id] < RogueRun_UpgradeRankLimit(id);
}

static void RogueRun_RollRewards(struct RogueRun *run, uint64_t previousOffers, bool append)
{
	enum { CHANCE_SCALE = 10000 };
	// Basis points for the first shop and each fresh shop thereafter.
	static const uint16_t shopChance[ROGUE_UPGRADE_COUNT][2] = {
	    [ROGUE_UPGRADE_BLOW_UP] = {901, 939},
	    [ROGUE_UPGRADE_EXTENDED_RESERVES] = {801, 839},
	    [ROGUE_UPGRADE_TOP_SPEED] = {5001, 3039},
	    [ROGUE_UPGRADE_ACCELERATION] = {5001, 3039},
	    [ROGUE_UPGRADE_HANDLING] = {5001, 3039},
	    [ROGUE_UPGRADE_SPARE_SHIELD] = {5000, 2029},
	    [ROGUE_UPGRADE_WUMPA] = {366, 234},
	    [ROGUE_UPGRADE_MASK_UP] = {1037, 520},
	};
	enum RogueUpgradeId eligible[ROGUE_UPGRADE_COUNT];
	enum RogueUpgradeId custom[ROGUE_UPGRADE_COUNT];
	unsigned count = 0, customCount = 0;
	unsigned desired = append ? run->rewardCount + 1 : ROGUE_REWARD_COUNT + run->extraShopSlots;
	if (!append) run->rewardCount = 0;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		if (run->wins < RogueUpgrades[i].minWins || !RogueRun_CanGainRank(run, i))
			continue;
		if (shopChance[i][run->wins > 1])
		{
			if (!append && !(previousOffers & (UINT64_C(1) << i)))
				custom[customCount++] = (enum RogueUpgradeId)i;
			continue;
		}
		eligible[count++] = (enum RogueUpgradeId)i;
	}
	// One point every 10,000 basis points hits shuffled intervals of the requested widths.
	// Their sum is below three slots, so a fresh shop can honor every hit.
	unsigned offset = customCount ? RogueRun_RandomBelow(run, CHANCE_SCALE) : 0;
	while (customCount)
	{
		unsigned choice = RogueRun_RandomBelow(run, customCount);
		enum RogueUpgradeId id = custom[choice];
		custom[choice] = custom[--customCount];
		unsigned chance = shopChance[id][run->wins > 1];
		if (offset < chance) run->rewards[run->rewardCount++] = id;
		offset = (offset + CHANCE_SCALE - chance) % CHANCE_SCALE;
	}
	while (count > 0 && run->rewardCount < desired)
	{
		unsigned weights[ROGUE_UPGRADE_COUNT];
		unsigned totalWeight = 0;
		for (unsigned i = 0; i < count; i++)
		{
			weights[i] = previousOffers & (UINT64_C(1) << eligible[i]) ? 0 : RogueRun_RewardWeight(eligible[i]);
			totalWeight += weights[i];
		}
		if (totalWeight == 0)
		{
			if (append) break;
			previousOffers = 0;
			continue;
		}
		unsigned roll = RogueRun_RandomBelow(run, totalWeight);
		unsigned choice = 0;
		while (roll >= weights[choice])
		{
			roll -= weights[choice++];
		}
		enum RogueUpgradeId reward = eligible[choice];
		run->rewards[run->rewardCount++] = reward;
		eligible[choice] = eligible[--count];
	}
	if (!append)
	{
		for (unsigned i = run->rewardCount; i > 1; i--)
		{
			unsigned slot = RogueRun_RandomBelow(run, i);
			enum RogueUpgradeId reward = run->rewards[i - 1];
			run->rewards[i - 1] = run->rewards[slot];
			run->rewards[slot] = reward;
		}
	}
}

unsigned RogueRun_WinWumpaBonus(uint64_t raceNumber)
{
	return raceNumber > ROGUE_LATE_RACE_WINS ? 10 : 5;
}

unsigned RogueRun_RaceWinWumpaBonus(const struct RogueRun *run)
{
	if (run->event == ROGUE_EVENT_OXIDE_DUEL) return ROGUE_OXIDE_WIN_BONUS;
	return run->event == ROGUE_EVENT_NITRO_VISION ? 0 :
	       RogueRun_WinWumpaBonus((uint64_t)run->wins + (run->campaign ? 0 : run->protectedLosses));
}

void RogueRun_CheckCallingCard(struct RogueRun *run, int trackLength, int playerDistance, int oxideDistance)
{
	if (run->phase != ROGUE_RACE || run->event != ROGUE_EVENT_OXIDE_CALLING_CARD ||
	    run->callingCard != ROGUE_CARD_PENDING || trackLength <= 0)
		return;
	int halfway = trackLength / 2;
	bool playerCrossed = playerDistance <= halfway;
	bool oxideCrossed = oxideDistance <= halfway;
	if (playerCrossed || oxideCrossed)
	{
		bool first = playerCrossed && !oxideCrossed;
		if (playerCrossed && oxideCrossed)
		{
			// Both crossed this tick. Compare the fractions of the tick each took.
			int p = run->previousPlayerDistance ? run->previousPlayerDistance : trackLength;
			int o = run->previousOxideDistance ? run->previousOxideDistance : trackLength;
			first = (int64_t)(p - halfway) * (o - oxideDistance) < (int64_t)(o - halfway) * (p - playerDistance);
		}
		run->callingCard = first ? ROGUE_CARD_WON : ROGUE_CARD_MISSED;
	}
	run->previousPlayerDistance = playerDistance;
	run->previousOxideDistance = oxideDistance;
}

unsigned RogueRun_EventWumpaBonus(const struct RogueRun *run)
{
	if (run->event == ROGUE_EVENT_OXIDE_CALLING_CARD && run->callingCard == ROGUE_CARD_WON)
		return ROGUE_CALLING_CARD_BONUS;
	if (run->event == ROGUE_EVENT_GOLDEN_CRATES)
	{
		return run->goldenCrates * 5;
	}
	return run->event == ROGUE_EVENT_THE_SWEATS ? ROGUE_SWEATS_BONUS : 0;
}

unsigned RogueRun_BountyWumpaBonus(const struct RogueRun *run)
{
	return run->upgradeRanks[ROGUE_UPGRADE_RIVAL_BOUNTY] != 0 ? RogueUpgrades[ROGUE_UPGRADE_RIVAL_BOUNTY].effects.finishWumpaBonus : 0;
}

bool RogueRun_CanUseAllIn(const struct RogueRun *run)
{
	return run->phase == ROGUE_RACE && run->event != ROGUE_EVENT_OLD_TIMES && run->upgradeRanks[ROGUE_UPGRADE_ALL_IN] &&
	       !run->allInCooldown && run->wumpaBank >= ROGUE_ALL_IN_COST;
}

bool RogueRun_UseAllIn(struct RogueRun *run)
{
	if (!RogueRun_CanUseAllIn(run))
	{
		return false;
	}
	run->wumpaBank -= ROGUE_ALL_IN_COST;
	run->allInCooldown = ROGUE_ALL_IN_INTERVAL;
	return true;
}

unsigned RogueRun_WumpaCapacity(const struct RogueRun *run)
{
	return ROGUE_BASE_WUMPA_CAPACITY + (run->upgradeRanks[ROGUE_UPGRADE_WUMPA_WALLET] ? ROGUE_WALLET_EXTRA_CAPACITY : 0);
}

void RogueRun_AddPoints(struct RogueRun *run, unsigned points)
{
	uint64_t room = UINT64_MAX - run->points;
	run->points += points > room ? room : points;
}

bool RogueRun_FinishRace(struct RogueRun *run, bool won, uint32_t raceTimeMs, unsigned finishWumpa)
{
	if (run->phase != ROGUE_RACE)
	{
		return false;
	}
	run->raceTimeMs += raceTimeMs;
	if (run->allInCooldown > 0)
	{
		run->allInCooldown--;
	}
	if (won && run->wins < UINT32_MAX)
	{
		run->wins++;
	}
	if (won) RogueRun_AddPoints(run, ROGUE_POINTS_WIN);
	unsigned capacity = RogueRun_WumpaCapacity(run);
	run->finishWumpa = finishWumpa > capacity ? capacity : finishWumpa;
	unsigned credit = run->finishWumpa + RogueRun_BountyWumpaBonus(run) +
	                  (won ? RogueRun_RaceWinWumpaBonus(run) + RogueRun_EventWumpaBonus(run) : 0);
	uint32_t room = UINT32_MAX - run->wumpaBank;
	run->wumpaBank += credit > room ? room : credit;
	if (won && run->campaign && run->wins == ROGUE_CAMPAIGN_LENGTH)
	{
		run->rewardCount = 0;
		run->phase = ROGUE_VICTORY;
	}
	else if (won)
	{
		run->phase = ROGUE_REWARD;
		run->shopRerolls = 0;
		RogueRun_RollRewards(run, 0, false);
	}
	else if (run->upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] != 0)
	{
		run->upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE]--;
		run->protectedLosses++;
		run->protectedLossTimeMs += raceTimeMs;
		run->lastRaceProtected = true;
		run->rewardCount = 0;
		run->phase = ROGUE_REWARD;
	}
	else
	{
		run->phase = ROGUE_DEFEAT;
	}
	return true;
}

bool RogueRun_ContinueEndless(struct RogueRun *run)
{
	if (run->phase != ROGUE_VICTORY || !run->campaign || run->wins != ROGUE_CAMPAIGN_LENGTH)
		return false;

	run->campaign = false;
	run->campaignRetries = (uint8_t)run->protectedLosses;
	run->tracksRemaining = 0; // Start a full Endless cycle after Oxide Station.
	run->shopRerolls = 0;
	run->phase = ROGUE_REWARD;
	RogueRun_RollRewards(run, 0, false);
	return true;
}

unsigned RogueRun_UpgradePrice(enum RogueUpgradeId id)
{
	static const unsigned prices[] = {10, 20, 35, 50};
	const struct RogueUpgrade *upgrade = &RogueUpgrades[id];
	return upgrade->priceOverride != 0 ? upgrade->priceOverride : prices[upgrade->rarity];
}

uint64_t RogueRun_ShopPrice(const struct RogueRun *run, enum RogueUpgradeId id)
{
	return RogueRun_UpgradePrice(id) + (uint64_t)run->upgradeRanks[id] * RogueUpgrades[id].priceIncreasePerRank;
}

bool RogueRun_BuyUpgrade(struct RogueRun *run, unsigned choice)
{
	if (run->phase != ROGUE_REWARD || choice >= run->rewardCount)
	{
		return false;
	}
	enum RogueUpgradeId id = run->rewards[choice];
	uint64_t price = RogueRun_ShopPrice(run, id);
	if (run->wumpaBank < price || !RogueRun_CanGainRank(run, id))
	{
		return false;
	}
	run->wumpaBank -= (uint32_t)price;
	run->upgradeRanks[id]++;
	run->rewardCount--;
	for (unsigned i = choice; i < run->rewardCount; i++)
	{
		run->rewards[i] = run->rewards[i + 1];
	}
	return true;
}

unsigned RogueRun_ExtraShopSlotPrice(const struct RogueRun *run)
{
	return run->extraShopSlots < ROGUE_MAX_EXTRA_SHOP_SLOTS ? 25 + 5 * run->extraShopSlots : 0;
}

bool RogueRun_BuyExtraShopSlot(struct RogueRun *run)
{
	unsigned price = RogueRun_ExtraShopSlotPrice(run);
	if (run->phase != ROGUE_REWARD || run->lastRaceProtected || !price || run->wumpaBank < price)
		return false;
	uint64_t shown = 0;
	for (unsigned i = 0; i < run->rewardCount; i++)
		shown |= UINT64_C(1) << run->rewards[i];
	RogueRun_RollRewards(run, shown, true);
	run->extraShopSlots++;
	run->wumpaBank -= price;
	return true;
}

uint64_t RogueRun_RerollPrice(const struct RogueRun *run)
{
	return UINT64_C(5) * ((uint64_t)run->shopRerolls + 1);
}

bool RogueRun_RerollShop(struct RogueRun *run)
{
	uint64_t price = RogueRun_RerollPrice(run);
	if (run->phase != ROGUE_REWARD || run->lastRaceProtected || price > run->wumpaBank)
	{
		return false;
	}
	uint64_t previousOffers = 0;
	for (unsigned i = 0; i < run->rewardCount; i++)
	{
		previousOffers |= UINT64_C(1) << run->rewards[i];
	}
	struct RogueRun rerolled = *run;
	RogueRun_RollRewards(&rerolled, previousOffers, false);
	for (unsigned i = 0; i < rerolled.rewardCount; i++)
	{
		if ((previousOffers & (UINT64_C(1) << rerolled.rewards[i])) == 0)
		{
			rerolled.wumpaBank -= (uint32_t)price;
			rerolled.shopRerolls++;
			*run = rerolled;
			return true;
		}
	}
	return false;
}

bool RogueRun_LeaveShop(struct RogueRun *run)
{
	if (run->phase != ROGUE_REWARD)
	{
		return false;
	}
	run->rewardCount = 0;
	run->phase = ROGUE_READY;
	return true;
}

struct RogueEffects RogueRun_UpgradeEffects(const struct RogueRun *run)
{
	struct RogueEffects effects = {.finishWumpaBonus = RogueRun_BountyWumpaBonus(run)};
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		uint32_t rank = run->upgradeRanks[i];
		if (rank == 0)
		{
			continue;
		}
		const struct RogueEffects *upgrade = &RogueUpgrades[i].effects;
		// Even a small boost fills the native reserve meter beyond this scale.
		int effectiveRank = rank > 100000 ? 100000 : (int)rank;
		effects.startingWumpa += upgrade->startingWumpa;
		effects.startingTurbo |= upgrade->startingTurbo;
		effects.keepWumpaOnFalls |= upgrade->keepWumpaOnFalls;
		effects.extraReservePercent += upgrade->extraReservePercent * effectiveRank;
		effects.extraTechniqueFire += upgrade->extraTechniqueFire;
		effects.extraBotDifficulty += upgrade->extraBotDifficulty;
		effects.wumpaPerItemHit += upgrade->wumpaPerItemHit * effectiveRank;
		effects.extraItemSizePercent += upgrade->extraItemSizePercent;
		effects.padReservePercent += upgrade->padReservePercent * effectiveRank;
		effects.driftReservePercent += upgrade->driftReservePercent * effectiveRank;
		effects.launchReservePercent += upgrade->launchReservePercent * effectiveRank;
		effects.reservesPerItemHit += upgrade->reservesPerItemHit * effectiveRank;
		effects.extraPickupWumpa += upgrade->extraPickupWumpa;
		effects.cleanLapReserves += upgrade->cleanLapReserves;
		effects.spareShieldCharges += upgrade->spareShieldCharges * rank;
		effects.comebackTurbo |= upgrade->comebackTurbo;
		effects.recoveryTurbo |= upgrade->recoveryTurbo;
		effects.keepWumpaOnSpin |= upgrade->keepWumpaOnSpin;
		effects.accelerationPercent += upgrade->accelerationPercent * effectiveRank;
		effects.handlingPercent += upgrade->handlingPercent * effectiveRank;
		effects.topSpeedPercent += upgrade->topSpeedPercent * effectiveRank;
		effects.boostSpeedPercent += upgrade->boostSpeedPercent * effectiveRank;
	}
	if (effects.startingWumpa > 10)
	{
		effects.startingWumpa = 10;
	}
	return effects;
}

static uint32_t RogueRun_ReadWord(const uint8_t *bytes)
{
	return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static void RogueRun_WriteWord(uint8_t *bytes, uint32_t word)
{
	for (unsigned i = 0; i < 4; i++)
	{
		bytes[i] = (uint8_t)(word >> (i * 8));
	}
}

static bool RogueScores_Better(const struct RogueScores *scores, const struct RogueScore *entry, const struct RogueScore *other)
{
	if (scores->byPoints)
	{
		if (entry->hasPoints != other->hasPoints) return entry->hasPoints;
		if (entry->points != other->points) return entry->points > other->points;
	}
	return entry->wins > other->wins || (entry->wins == other->wins && entry->winningTimeMs < other->winningTimeMs);
}

static bool RogueScores_Qualifies(const struct RogueScores *scores, const struct RogueScore *entry)
{
	return entry->wins || (scores->byPoints && entry->hasPoints && entry->points);
}

unsigned RogueScores_Position(const struct RogueScores *scores, const struct RogueScore *entry)
{
	if (!RogueScores_Qualifies(scores, entry))
	{
		return ROGUE_SCORE_COUNT;
	}
	unsigned index = 0;
	while (index < scores->count && !RogueScores_Better(scores, entry, &scores->entries[index]))
	{
		index++;
	}
	return index;
}

static bool RogueScores_ValidEntry(const struct RogueScores *scores, const struct RogueScore *entry)
{
	if (!RogueScores_Qualifies(scores, entry) || (unsigned)entry->character > FAKE_CRASH || entry->initials[ROGUE_INITIALS_LENGTH] != '\0')
	{
		return false;
	}
	for (unsigned i = 0; i < ROGUE_INITIALS_LENGTH; i++)
	{
		if (entry->initials[i] < 'A' || entry->initials[i] > 'Z')
		{
			return false;
		}
	}
	return true;
}

bool RogueScores_Insert(struct RogueScores *scores, const struct RogueScore *entry)
{
	if (!RogueScores_ValidEntry(scores, entry))
	{
		return false;
	}
	unsigned index = RogueScores_Position(scores, entry);
	if (index == ROGUE_SCORE_COUNT)
	{
		return false;
	}
	if (scores->count < ROGUE_SCORE_COUNT)
	{
		scores->count++;
	}
	for (unsigned i = scores->count - 1; i > index; i--)
	{
		scores->entries[i] = scores->entries[i - 1];
	}
	scores->entries[index] = *entry;
	return true;
}

void RogueScores_RankByPoints(struct RogueScores *scores)
{
	if (scores->byPoints) return;
	scores->byPoints = true;
	for (unsigned i = 1; i < scores->count; i++)
	{
		struct RogueScore entry = scores->entries[i];
		unsigned pos = i;
		while (pos && RogueScores_Better(scores, &entry, &scores->entries[pos - 1]))
		{
			scores->entries[pos] = scores->entries[pos - 1];
			pos--;
		}
		scores->entries[pos] = entry;
	}
}

size_t RogueScores_Encode(const struct RogueScores *scores, uint8_t bytes[ROGUE_SCORES_FILE_SIZE])
{
	memcpy(bytes, "CTRS", 4);
	bytes[4] = scores->byPoints ? 3 : 2;
	bytes[5] = (uint8_t)scores->count;
	for (unsigned i = 0; i < scores->count; i++)
	{
		const struct RogueScore *entry = &scores->entries[i];
		uint8_t *record = bytes + 6 + i * ROGUE_SCORE_BYTES;
		memcpy(record, entry->initials, ROGUE_INITIALS_LENGTH);
		record[3] = (uint8_t)entry->character;
		RogueRun_WriteWord(record + 4, entry->wins);
		RogueRun_WriteWord(record + 8, (uint32_t)entry->winningTimeMs);
		RogueRun_WriteWord(record + 12, (uint32_t)(entry->winningTimeMs >> 32));
		RogueRun_WriteWord(record + 16, (uint32_t)entry->points);
		RogueRun_WriteWord(record + 20, (uint32_t)(entry->points >> 32));
		record[24] = entry->hasPoints;
	}
	return 6 + scores->count * ROGUE_SCORE_BYTES;
}

bool RogueScores_Decode(struct RogueScores *scores, const uint8_t *bytes, size_t size)
{
	if (size < 6 || memcmp(bytes, "CTRS", 4) != 0 || bytes[4] < 1 || bytes[4] > 3 || bytes[5] > ROGUE_SCORE_COUNT)
	{
		return false;
	}
	unsigned recordSize = bytes[4] == 1 ? ROGUE_SCORE_V1_BYTES : ROGUE_SCORE_BYTES;
	if (size != 6 + (size_t)bytes[5] * recordSize)
		return false;
	struct RogueScores decoded = {.count = bytes[5], .byPoints = bytes[4] == 3};
	for (unsigned i = 0; i < decoded.count; i++)
	{
		const uint8_t *record = bytes + 6 + i * recordSize;
		struct RogueScore *entry = &decoded.entries[i];
		memcpy(entry->initials, record, ROGUE_INITIALS_LENGTH);
		entry->character = record[3];
		entry->wins = RogueRun_ReadWord(record + 4);
		entry->winningTimeMs = RogueRun_ReadWord(record + 8) | ((uint64_t)RogueRun_ReadWord(record + 12) << 32);
		if (recordSize == ROGUE_SCORE_BYTES)
		{
			if (record[24] > 1) return false;
			entry->hasPoints = record[24] != 0;
			entry->points = RogueRun_ReadWord(record + 16) | ((uint64_t)RogueRun_ReadWord(record + 20) << 32);
		}
		if (!RogueScores_ValidEntry(&decoded, entry) ||
		    (i > 0 && RogueScores_Better(&decoded, entry, &decoded.entries[i - 1])))
		{
			return false;
		}
	}
	*scores = decoded;
	return true;
}

enum { CHECKPOINT_FIRST_RANK = 39, CHECKPOINT_JUICED_START_SLOT = 17 };
enum { CHECKPOINT_CAMPAIGN = 1, CHECKPOINT_WALLET = 2 };

static unsigned RogueRun_OriginalRankOffset(unsigned id)
{
	unsigned slot = id + (id >= CHECKPOINT_JUICED_START_SLOT);
	return CHECKPOINT_FIRST_RANK + 4 * slot;
}

bool RogueRun_EncodeCheckpoint(const struct RogueRun *run, uint8_t bytes[ROGUE_CHECKPOINT_SIZE])
{
	if (run->phase != ROGUE_RACE)
	{
		return false;
	}
	memcpy(bytes, "CTRR", 4);
	bytes[4] = 30;
	RogueRun_WriteWord(bytes + 5, run->seed);
	RogueRun_WriteWord(bytes + 9, run->rng);
	bytes[13] = (uint8_t)run->character;
	bytes[14] = (uint8_t)run->currentTrack;
	RogueRun_WriteWord(bytes + 15, run->wins);
	RogueRun_WriteWord(bytes + 19, run->tracksRemaining);
	RogueRun_WriteWord(bytes + 23, (uint32_t)run->raceTimeMs);
	RogueRun_WriteWord(bytes + 27, (uint32_t)(run->raceTimeMs >> 32));
	RogueRun_WriteWord(bytes + 31, run->itemHits);
	RogueRun_WriteWord(bytes + 35, run->rescues);
	RogueRun_WriteWord(bytes + CHECKPOINT_FIRST_RANK + 4 * CHECKPOINT_JUICED_START_SLOT, 0);
	for (unsigned i = 0; i < ROGUE_UPGRADE_ACCELERATION; i++)
	{
		RogueRun_WriteWord(bytes + RogueRun_OriginalRankOffset(i), run->upgradeRanks[i]);
	}
	bytes[ROGUE_CHECKPOINT_V2_SIZE] = (uint8_t)run->event;
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V3_SIZE, run->wumpaBank);
	for (unsigned i = ROGUE_UPGRADE_ACCELERATION; i < ROGUE_UPGRADE_CHANGE_CHARACTER; i++)
	{
		RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V4_SIZE + (i - ROGUE_UPGRADE_ACCELERATION) * 4, run->upgradeRanks[i]);
	}
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 12, run->protectedLosses);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 8, (uint32_t)run->protectedLossTimeMs);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 4, (uint32_t)(run->protectedLossTimeMs >> 32));
	bytes[ROGUE_CHECKPOINT_V7_SIZE] = (uint8_t)run->engine;
	for (unsigned i = ROGUE_UPGRADE_CHANGE_CHARACTER; i <= ROGUE_UPGRADE_ALL_IN; i++)
	{
		RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V8_SIZE + (i - ROGUE_UPGRADE_CHANGE_CHARACTER) * 4, run->upgradeRanks[i]);
	}
	bytes[ROGUE_CHECKPOINT_V12_SIZE - 1] = run->allInCooldown;
	bytes[ROGUE_CHECKPOINT_V12_SIZE] = (run->campaignRetries << 1) | run->unranked;
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V18_SIZE, run->upgradeRanks[ROGUE_UPGRADE_LOOSE_JUICE_BOOST]);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V19_SIZE, run->upgradeRanks[ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER]);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V19_SIZE + 4, run->upgradeRanks[ROGUE_UPGRADE_MASK_UP]);
	bytes[ROGUE_CHECKPOINT_V23_SIZE] = (run->campaign ? CHECKPOINT_CAMPAIGN : 0) |
	                                   (run->upgradeRanks[ROGUE_UPGRADE_WUMPA_WALLET] ? CHECKPOINT_WALLET : 0);
	for (unsigned i = ROGUE_UPGRADE_TRAP_UP; i <= ROGUE_UPGRADE_SPEED_UP; i++)
		bytes[ROGUE_CHECKPOINT_V24_SIZE + i - ROGUE_UPGRADE_TRAP_UP] = (uint8_t)run->upgradeRanks[i];
	bytes[ROGUE_CHECKPOINT_V25_SIZE] = (uint8_t)run->cosmeticEvent;
	bytes[ROGUE_CHECKPOINT_V26_SIZE] = run->extraShopSlots;
	bytes[ROGUE_CHECKPOINT_V26_SIZE + 1] = (uint8_t)run->upgradeRanks[ROGUE_UPGRADE_DOUBLE_WUMPA];
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V27_SIZE, (uint32_t)run->points);
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V27_SIZE + 4, (uint32_t)(run->points >> 32));
	bytes[ROGUE_CHECKPOINT_V28_SIZE] = (uint8_t)run->upgradeRanks[ROGUE_UPGRADE_WUMPA_TRAIL];
	RogueRun_WriteWord(bytes + ROGUE_CHECKPOINT_V29_SIZE, run->longestCombo);
	return true;
}

bool RogueRun_DecodeCheckpoint(struct RogueRun *run, const uint8_t *bytes, size_t size, const int *tracks, unsigned trackCount)
{
	enum { LEGACY_RACES = 4, LEGACY_UPGRADES = 9, LEGACY_SIZE = 16 + LEGACY_RACES + LEGACY_UPGRADES };
	bool legacy = size == LEGACY_SIZE && bytes[4] == 1;
	bool version2 = size == ROGUE_CHECKPOINT_V2_SIZE && bytes[4] == 2;
	bool version3 = size == ROGUE_CHECKPOINT_V3_SIZE && bytes[4] == 3;
	bool version4 = size == ROGUE_CHECKPOINT_V4_SIZE && bytes[4] == 4;
	bool version30 = size == ROGUE_CHECKPOINT_SIZE && bytes[4] == 30;
	bool version29 = version30 || (size == ROGUE_CHECKPOINT_V29_SIZE && bytes[4] == 29);
	bool version28 = version29 || (size == ROGUE_CHECKPOINT_V28_SIZE && bytes[4] == 28);
	bool version27 = version28 || (size == ROGUE_CHECKPOINT_V27_SIZE && bytes[4] == 27);
	bool version26 = version27 || (size == ROGUE_CHECKPOINT_V26_SIZE && bytes[4] == 26);
	bool version25 = version26 || (size == ROGUE_CHECKPOINT_V25_SIZE && bytes[4] == 25);
	bool version24 = version25 || (size == ROGUE_CHECKPOINT_V24_SIZE && bytes[4] == 24);
	unsigned flags = version24 ? bytes[ROGUE_CHECKPOINT_V23_SIZE] : 0;
	if (flags & ~(CHECKPOINT_CAMPAIGN | CHECKPOINT_WALLET)) return false;
	bool campaign = (flags & CHECKPOINT_CAMPAIGN) != 0 ||
	                (size == ROGUE_CHECKPOINT_V23_SIZE && bytes[4] == 22 && (bytes[ROGUE_CHECKPOINT_V12_SIZE] & ~1) == 2);
	if (version24 && campaign && bytes[ROGUE_CHECKPOINT_V12_SIZE] > 1) return false;
	bool continued = (version24 && !campaign && bytes[ROGUE_CHECKPOINT_V12_SIZE] > 1) ||
	                 (size == ROGUE_CHECKPOINT_V23_SIZE && bytes[4] == 23);
	bool version21 = version24 || continued || campaign || (size == ROGUE_CHECKPOINT_V23_SIZE && bytes[4] == 21 && bytes[ROGUE_CHECKPOINT_V12_SIZE] <= 1);
	bool version20 = version21 || (size == ROGUE_CHECKPOINT_V23_SIZE && bytes[4] == 20 && bytes[ROGUE_CHECKPOINT_V12_SIZE] <= 1);
	bool version19 = version20 || (size == ROGUE_CHECKPOINT_V19_SIZE && bytes[4] == 19 && bytes[ROGUE_CHECKPOINT_V12_SIZE] <= 1);
	bool oldRankedFormat = size == ROGUE_CHECKPOINT_V18_SIZE && bytes[ROGUE_CHECKPOINT_V12_SIZE] <= 1;
	bool version18 = version19 || (oldRankedFormat && bytes[4] == 18);
	bool version17 = version18 || (oldRankedFormat && bytes[4] == 17);
	bool version16 = version17 || (oldRankedFormat && bytes[4] == 16);
	bool version15 = version16 || (oldRankedFormat && bytes[4] == 15);
	bool version14 = version15 || (oldRankedFormat && bytes[4] == 14);
	bool version13 = version14 || (oldRankedFormat && bytes[4] == 13);
	bool version12 = version13 || (size == ROGUE_CHECKPOINT_V12_SIZE && bytes[4] == 12);
	bool version11 = version12 || (size == ROGUE_CHECKPOINT_V12_SIZE && bytes[4] == 11);
	bool version10 = version11 || (size == ROGUE_CHECKPOINT_V10_SIZE && bytes[4] == 10);
	bool version9 = version10 || (size == ROGUE_CHECKPOINT_V10_SIZE && bytes[4] == 9);
	bool version8 = version9 || (size == ROGUE_CHECKPOINT_V8_SIZE && bytes[4] == 8);
	bool version7 = version8 || (size == ROGUE_CHECKPOINT_V7_SIZE && bytes[4] == 7);
	bool version6 = version7 || (size == ROGUE_CHECKPOINT_V7_SIZE && bytes[4] == 6);
	bool version5 = version6 || (size == ROGUE_CHECKPOINT_V7_SIZE && bytes[4] == 5);
	if ((!legacy && !version2 && !version3 && !version4 && !version5) ||
	    memcmp(bytes, "CTRR", 4) != 0 || bytes[13] > FAKE_CRASH)
	{
		return false;
	}
	struct RogueRun restored;
	RogueRun_Start(&restored, RogueRun_ReadWord(bytes + 5), bytes[13], tracks, trackCount);
	// Earlier checkpoints did not record whether the player entered the seed.
	restored.unranked = !version13 || (bytes[ROGUE_CHECKPOINT_V12_SIZE] & 1) != 0;
	restored.campaign = campaign;
	if (continued) restored.campaignRetries = bytes[ROGUE_CHECKPOINT_V12_SIZE] >> 1;
	if (version8)
	{
		if (bytes[ROGUE_CHECKPOINT_V7_SIZE] >= ROGUE_ENGINE_COUNT)
		{
			return false;
		}
		restored.engine = (enum RogueEngine)bytes[ROGUE_CHECKPOINT_V7_SIZE];
	}
	restored.rng = RogueRun_ReadWord(bytes + 9);
	restored.phase = ROGUE_RACE;
	if (version3 || version4 || version5)
	{
		unsigned eventCount = version25 ? ROGUE_EVENT_COUNT : version21 ? ROGUE_EVENT_SMOOVE_OFF : version18 ? ROGUE_EVENT_BOOST_PAD_PARTY : version17 ? ROGUE_EVENT_WUMPA_RAIN : version16 ? ROGUE_EVENT_NO_CUTTING_CORNERS : version15 ? ROGUE_EVENT_FACING_BACKWARDS : version14 ? ROGUE_EVENT_ITEM_BOX_RAIN :
		                      version12 ? ROGUE_EVENT_BIG_HEADS : version10 ? ROGUE_EVENT_VICTORY_LAP : version7 ? ROGUE_EVENT_LOW_POLY_PRIX :
		                      version6 ? ROGUE_EVENT_MASK_UP : version5 ? ROGUE_EVENT_GOLDEN_CRATES :
		                      version4 ? ROGUE_EVENT_INCREDIBLY_GASSY : ROGUE_EVENT_MIRRORED_TRACK;
		if (bytes[ROGUE_CHECKPOINT_V2_SIZE] >= eventCount)
		{
			return false;
		}
		restored.event = (enum RogueRaceEvent)bytes[ROGUE_CHECKPOINT_V2_SIZE];
		if (restored.event == ROGUE_EVENT_VICTORY_LAP)
			restored.event = ROGUE_EVENT_NONE;
	}
	if (version4 || version5)
	{
		restored.wumpaBank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V3_SIZE);
	}
	if (version5)
	{
		restored.protectedLosses = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 12);
		restored.protectedLossTimeMs = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 8) |
		                               ((uint64_t)RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V7_SIZE - 4) << 32);
	}
	if (legacy)
	{
		restored.wins = bytes[15];
		if (restored.wins > LEGACY_RACES || bytes[14] >= 3)
		{
			return false;
		}
		// Preserve the current course and previously played courses in the first cycle.
		uint32_t seen = 0;
		for (unsigned i = 0; i < LEGACY_RACES; i++)
		{
			unsigned track = bytes[16 + i];
			if (track >= 32 || (restored.trackPool & (UINT32_C(1) << track)) == 0)
			{
				return false;
			}
			uint32_t trackBit = UINT32_C(1) << track;
			if ((seen & trackBit) != 0)
			{
				return false;
			}
			seen |= trackBit;
			if (i <= restored.wins)
			{
				restored.tracksRemaining &= ~trackBit;
			}
		}
		if (restored.wins == LEGACY_RACES)
		{
			restored.phase = ROGUE_READY;
			if (!RogueRun_BeginRace(&restored))
			{
				return false;
			}
			restored.event = ROGUE_EVENT_NONE;
		}
		else
		{
			restored.currentTrack = bytes[16 + restored.wins];
		}
	}
	else
	{
		restored.currentTrack = bytes[14];
		restored.wins = RogueRun_ReadWord(bytes + 15);
		restored.tracksRemaining = RogueRun_ReadWord(bytes + 19);
		restored.raceTimeMs = RogueRun_ReadWord(bytes + 23) | ((uint64_t)RogueRun_ReadWord(bytes + 27) << 32);
		restored.itemHits = RogueRun_ReadWord(bytes + 31);
		restored.rescues = RogueRun_ReadWord(bytes + 35);
	}
	if (continued && (restored.wins < ROGUE_CAMPAIGN_LENGTH || restored.campaignRetries >= ROGUE_CAMPAIGN_LENGTH ||
	                  restored.campaignRetries > restored.protectedLosses)) return false;
	if (campaign)
	{
		bool boss = (restored.wins + 1) % ROGUE_BOSS_INTERVAL == 0;
		if (restored.wins >= ROGUE_CAMPAIGN_LENGTH || boss != (restored.event == ROGUE_EVENT_OXIDE_DUEL) ||
		    boss != (restored.currentTrack == OXIDE_STATION)) return false;
	}
	else if (restored.event == ROGUE_EVENT_OXIDE_DUEL &&
	         (!RogueRun_IsEndlessBossRace(RogueRun_RaceNumber(&restored)) || restored.currentTrack != OXIDE_STATION))
		return false;
	if (restored.event == ROGUE_EVENT_MIRRORED_TRACK &&
	    (restored.campaign || RogueRun_RaceNumber(&restored) <= ROGUE_CAMPAIGN_LENGTH))
		restored.event = ROGUE_EVENT_GOLDEN_CRATES;
	if (version26 && bytes[ROGUE_CHECKPOINT_V25_SIZE] != ROGUE_EVENT_NONE)
	{
		restored.cosmeticEvent = (enum RogueRaceEvent)bytes[ROGUE_CHECKPOINT_V25_SIZE];
		uint64_t race = RogueRun_RaceNumber(&restored);
		if (race <= 15 || RogueRun_IsEndlessBossRace(race)) return false;
		bool cosmetic = false, offense = restored.event == ROGUE_EVENT_MIRRORED_TRACK;
		for (unsigned i = 0; i < sizeof(rogueComboCosmetics) / sizeof(*rogueComboCosmetics); i++)
			cosmetic |= restored.cosmeticEvent == rogueComboCosmetics[i];
		for (unsigned i = 0; i < sizeof(rogueComboOffenses) / sizeof(*rogueComboOffenses); i++)
			offense |= restored.event == rogueComboOffenses[i];
		if (!cosmetic || !offense) return false;
	}
	// Old checkpoints can have a low-gravity event on a newly excluded course.
	// Keep the saved track and any cosmetic combo component when replacing it.
	if (restored.event == ROGUE_EVENT_ZERO_G && !RogueRun_EventAllowedOnTrack(restored.event, restored.currentTrack))
		restored.event = ROGUE_EVENT_INCREDIBLY_GASSY;
	if (restored.event == ROGUE_EVENT_INCREDIBLY_GASSY && !RogueRun_EventAllowedOnTrack(restored.event, restored.currentTrack))
		restored.event = ROGUE_EVENT_GOLDEN_CRATES;
	if (!RogueRun_EventAllowedOnTrack(restored.event, restored.currentTrack) ||
	    (restored.event == ROGUE_EVENT_OXIDE_CALLING_CARD && (uint64_t)restored.wins + restored.protectedLosses < ROGUE_LATE_RACE_WINS) ||
	    (unsigned)restored.currentTrack >= 32 ||
	    (restored.trackPool & (UINT32_C(1) << restored.currentTrack)) == 0 ||
	    (restored.tracksRemaining & ((UINT32_C(1) << restored.currentTrack) | ~restored.trackPool)) != 0 ||
	    restored.protectedLosses > restored.wins || restored.protectedLossTimeMs > restored.raceTimeMs ||
	    (restored.protectedLosses == 0 && restored.protectedLossTimeMs != 0))
	{
		return false;
	}
	uint32_t earlyWins = restored.wins < ROGUE_LATE_RACE_WINS ? restored.wins : ROGUE_LATE_RACE_WINS;
	uint32_t lateWins = restored.wins - earlyWins;
	restored.upgradeRanks[ROGUE_UPGRADE_WUMPA_WALLET] = (flags & CHECKPOINT_WALLET) != 0;
	unsigned capacity = RogueRun_WumpaCapacity(&restored);
	// Checkpoints from the earlier build may include a 20-Wumpa late win bonus.
	enum { LEGACY_LATE_WIN_BONUS = 20 };
	uint64_t maxWumpa = (uint64_t)earlyWins * (capacity + RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS)) +
	                    (uint64_t)lateWins * (capacity + LEGACY_LATE_WIN_BONUS);
	if (version27)
	{
		// Allow the first two boss payouts and the four later boss grids.
		uint64_t completed = (uint64_t)restored.wins + restored.protectedLosses;
		unsigned laterBosses = completed >= 30 ? 4 : completed >= 15 ? (unsigned)(completed - 10) / 5 : 0;
		maxWumpa += (ROGUE_OXIDE_WIN_BONUS - RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS)) * (earlyWins / ROGUE_BOSS_INTERVAL) +
		            (ROGUE_OXIDE_WIN_BONUS - LEGACY_LATE_WIN_BONUS) * laterBosses;
		restored.extraShopSlots = bytes[ROGUE_CHECKPOINT_V26_SIZE];
		if (restored.extraShopSlots > ROGUE_MAX_EXTRA_SHOP_SLOTS || (restored.extraShopSlots && !restored.wins))
			return false;
	}
	if (version28)
	{
		restored.points = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V27_SIZE) |
		                  ((uint64_t)RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V27_SIZE + 4) << 32);
	}
	if (version30)
	{
		restored.longestCombo = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V29_SIZE);
		if (restored.longestCombo && restored.longestCombo < 3)
			return false;
	}
	if (version5)
	{
		unsigned bounty = RogueUpgrades[ROGUE_UPGRADE_RIVAL_BOUNTY].effects.finishWumpaBonus;
		maxWumpa += (uint64_t)restored.wins * bounty + (uint64_t)restored.protectedLosses * (capacity + bounty);
		maxWumpa += (uint64_t)restored.protectedLosses *
		            (RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS + 1) - RogueRun_WinWumpaBonus(ROGUE_LATE_RACE_WINS));
	}
	if (version6)
	{
		unsigned goldenBonus = 5 * ROGUE_GOLDEN_CRATE_COUNT;
		maxWumpa += (uint64_t)restored.wins * goldenBonus;
		uint64_t racesCompleted = (uint64_t)restored.wins + restored.protectedLosses;
		if (version14 && racesCompleted > ROGUE_LATE_RACE_WINS)
		{
			uint64_t eligibleWins = racesCompleted - ROGUE_LATE_RACE_WINS;
			if (eligibleWins > restored.wins) eligibleWins = restored.wins;
			unsigned lateEventBonus = version25 ? ROGUE_SWEATS_BONUS : ROGUE_CALLING_CARD_BONUS;
			maxWumpa += eligibleWins * (lateEventBonus - goldenBonus);
		}
	}
	if (restored.wumpaBank > maxWumpa)
	{
		return false;
	}
	// Old free-reward checkpoints count the retired purchase toward their win total.
	uint32_t retiredRank = legacy ? 0 : RogueRun_ReadWord(bytes + CHECKPOINT_FIRST_RANK + 4 * CHECKPOINT_JUICED_START_SLOT);
	if (retiredRank > 1 || (retiredRank != 0 && restored.wins < 2))
	{
		return false;
	}
	uint64_t totalRanks = retiredRank;
	for (unsigned i = 0; i < ROGUE_UPGRADE_COUNT; i++)
	{
		uint32_t rank = restored.upgradeRanks[i];
		if (legacy)
		{
			rank = i < LEGACY_UPGRADES ? bytes[20 + i] : 0;
		}
		else if (i < ROGUE_UPGRADE_ACCELERATION)
		{
			rank = RogueRun_ReadWord(bytes + RogueRun_OriginalRankOffset(i));
		}
		else if (i < ROGUE_UPGRADE_CHANGE_CHARACTER && version5)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V4_SIZE + (i - ROGUE_UPGRADE_ACCELERATION) * 4);
		}
		else if (version9 && i >= ROGUE_UPGRADE_CHANGE_CHARACTER && (i < ROGUE_UPGRADE_ALL_IN || (i == ROGUE_UPGRADE_ALL_IN && version11)))
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V8_SIZE + (i - ROGUE_UPGRADE_CHANGE_CHARACTER) * 4);
		}
		else if (version19 && i == ROGUE_UPGRADE_LOOSE_JUICE_BOOST)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V18_SIZE);
		}
		else if (version20 && i >= ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER && i <= ROGUE_UPGRADE_MASK_UP)
		{
			rank = RogueRun_ReadWord(bytes + ROGUE_CHECKPOINT_V19_SIZE + 4 * (i - ROGUE_UPGRADE_ONE_MORE_IN_THE_CHAMBER));
		}
		else if (version25 && i >= ROGUE_UPGRADE_TRAP_UP && i <= ROGUE_UPGRADE_SPEED_UP)
		{
			rank = bytes[ROGUE_CHECKPOINT_V24_SIZE + i - ROGUE_UPGRADE_TRAP_UP];
		}
		else if (version27 && i == ROGUE_UPGRADE_DOUBLE_WUMPA)
		{
			rank = bytes[ROGUE_CHECKPOINT_V26_SIZE + 1];
		}
		else if (version29 && i == ROGUE_UPGRADE_WUMPA_TRAIL)
		{
			rank = bytes[ROGUE_CHECKPOINT_V28_SIZE];
		}
		// Rerolls can sell the same repeatable upgrade twice after one win.
		uint64_t maxRank = version8 && RogueUpgrades[i].repeatable ? maxWumpa / RogueRun_UpgradePrice(i) : restored.wins;
		if (rank > maxRank || rank > RogueRun_UpgradeRankLimit(i) ||
		    (rank != 0 && RogueUpgrades[i].minWins > restored.wins))
		{
			return false;
		}
		if (rank > 1 && RogueUpgrades[i].priceIncreasePerRank)
		{
			// The full stack costs rank * (first price + last price) / 2.
			uint64_t firstPrice = RogueRun_UpgradePrice(i);
			uint64_t lastPrice = firstPrice + (uint64_t)(rank - 1) * RogueUpgrades[i].priceIncreasePerRank;
			if (!version24 || firstPrice + lastPrice > 2 * maxWumpa / rank) return false;
		}
		restored.upgradeRanks[i] = rank;
		totalRanks += rank;
	}
	// The first Spare Shield can cost less than a Common reward.
	unsigned commonPrice = RogueRun_UpgradePrice(ROGUE_UPGRADE_TURBO);
	unsigned shieldPrice = RogueRun_UpgradePrice(ROGUE_UPGRADE_SPARE_SHIELD);
	uint64_t rankBudget = maxWumpa;
	if (restored.upgradeRanks[ROGUE_UPGRADE_SPARE_SHIELD] && shieldPrice < commonPrice)
		rankBudget += commonPrice - shieldPrice;
	uint64_t maxRanks = rankBudget / commonPrice;
	if ((version4 || version5 ? totalRanks > maxRanks : totalRanks != restored.wins) ||
	    restored.upgradeRanks[ROGUE_UPGRADE_EXTRA_LIFE] > restored.wins - restored.protectedLosses)
	{
		return false;
	}
	if (version11)
	{
		restored.allInCooldown = bytes[ROGUE_CHECKPOINT_V12_SIZE - 1];
		if (restored.allInCooldown > ROGUE_ALL_IN_INTERVAL ||
		    (restored.allInCooldown && !restored.upgradeRanks[ROGUE_UPGRADE_ALL_IN]))
		{
			return false;
		}
	}
	// Older Endless checkpoints may already have drawn an ordinary grid for 25 or 30.
	// Return that course to the bag before substituting the scheduled encounter.
	if (!campaign && restored.event != ROGUE_EVENT_OXIDE_DUEL && (restored.trackPool & (UINT32_C(1) << OXIDE_STATION)) &&
	    RogueRun_IsEndlessBossRace(RogueRun_RaceNumber(&restored)))
	{
		restored.tracksRemaining |= UINT32_C(1) << restored.currentTrack;
		RogueRun_SetOxideDuel(&restored);
	}
	*run = restored;
	return true;
}

