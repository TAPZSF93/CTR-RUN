// Included by RogueRun.c so both the game and the standalone rules tests use the same gates.
#include <namespace_LevelID.h>

// Endpoints cross the committed route. Sign positions are the visible centers of the
// shortcut mouths, on the approach side. Elevated jumps use the height of the opening.
static const struct RogueShortcutGate mineGates[] = {
    {399,-8941,883,-9424, -580,320, 1112,-55,-8483},             // Minecart tunnel
    {-6064,1187,-4028,856, 1280,2400, -5555,1850,271},           // Ore bend
    {-1942,2866,-1942,4596, 1300,2350, -3290,2110,3069},         // Final dirt bend
};
static const struct RogueShortcutGate blizzardGates[] = {
    {-4215, 2331, -3692, 2331, 270, 1500, -3837, 864, 994},     // Snow passage inside the opening bend
    {6397, 7187, 9944, 7187, -230, 1800, 7792, 785, 8612},       // River jump from the frozen lake
    {9653, 8815, 10235, 9542, 140, 1500, 9246, 722, 10443},      // Snow passage behind the lakeside rock
    {9391, 1081, 9828, 674, 650, 2200, 9769, 1190, 1139},        // First fence beyond the bridge
    {10729, -198, 11281, -518, 590, 2200, 11049, 1150, -111},    // Second fence beyond the bridge
};
static const struct RogueShortcutGate coveGates[] = {
    {-7588,1987,-7588,3850, 275,1400, -8359,525,2356},           // Pond ledge above the beach
};
static const struct RogueShortcutGate templeGates[] = {
    {-4010,-168,5386,-168, -230,1300, -3531,450,72},             // Wall jump between the two flame tunnels
    {11824,5310,11824,7069, -790,250, 10424,-295,5710},          // Opening behind the stone door
    {-10700,32,-8329,32, -690,650, -9528,-459,-2807},            // Grass across the first hairpin
};
static const struct RogueShortcutGate tubesGates[] = {
    {-3176,1376,-3176,3974, 230,1200, -4509,942,2606},           // Dirt inside the final bend
    {413,-10724,1640,-11015, -930,-135, 1848,-218,-10177},      // Upper dirt beside the crossover
};
static const struct RogueShortcutGate sewerGates[] = {
    {-3598,-20780,-2356,-20780, 640,1740, -3084,1060,-20566},   // Elevated halfpipe tunnel
};
static const struct RogueShortcutGate cavesGates[] = {
    {9840,5272,12489,5272, -125,950, 11002,454,6526},           // Rocks after the first turtles
};
static const struct RogueShortcutGate castleGates[] = {
    {-7853,-3215,-6527,-3215, 1860,3020, -7009,2370,-3991},    // Ramp in the final room
};
static const struct RogueShortcutGate polarGates[] = {
    // Adjoining spans across open water. The signs mark the launch ramp and the
    // inside edge of each island. Driving straight across the pads is legal.
    {4031, -13807, 4031, -10374, -150, 1850, 5831, 630, -12593},
    {4031, -10374, 4031, -8616, -150, 1850, 4868, 670, -9495},
    {4031, -8616, 4031, -6941, -150, 1850, 4868, 676, -7820},
    {681, -25321, 681, -23646, 1620, 3100, 1477, 1930, -24567}, // Wall beyond the two seals
};
static const struct RogueShortcutGate oxideGates[] = {
    // Follow the rising left rail between the small floor pad and the big ramp.
    // The penalty lines sit just beyond the rail; the signs follow its crest.
    {6110, 11465, 6765, 11786, -980, 720, 6440, -310, 11760},
    {6765, 11786, 7345, 11899, -730, 980, 7050, -45, 11970},
    {7345, 11899, 8764, 11910, -480, 1400, 8055, 240, 12045, 2},
};
static const struct RogueShortcutGate parkGates[] = {
    {-11595,3816,-8299,1985, -95,1660, -9544,713,1546},         // West lawn
    {11729,3816,8177,2132, -95,1660, 9166,552,4475},            // East lawn
};

const struct RogueShortcutGate *RogueRun_ShortcutGates(int track, unsigned *count)
{
#define COURSE(gates) {gates, sizeof(gates) / sizeof(gates[0])}
	static const struct { const struct RogueShortcutGate *gates; unsigned count; } courses[] = {
	    [DRAGON_MINES] = COURSE(mineGates), [BLIZZARD_BLUFF] = COURSE(blizzardGates),
	    [CRASH_COVE] = COURSE(coveGates),
	    [TIGER_TEMPLE] = COURSE(templeGates), [ROO_TUBES] = COURSE(tubesGates),
	    [SEWER_SPEEDWAY] = COURSE(sewerGates), [MYSTERY_CAVES] = COURSE(cavesGates),
	    [CORTEX_CASTLE] = COURSE(castleGates), [POLAR_PASS] = COURSE(polarGates),
	    [OXIDE_STATION] = COURSE(oxideGates), [COCO_PARK] = COURSE(parkGates),
	};
#undef COURSE
	bool valid = (unsigned)track < sizeof(courses) / sizeof(courses[0]);
	if (count) *count = valid ? courses[track].count : 0;
	return valid ? courses[track].gates : NULL;
}

static int64_t RogueRun_GateSide(const struct RogueShortcutGate *gate, int x, int z)
{
	return (int64_t)(gate->bx - gate->ax) * (z - gate->az) - (int64_t)(gate->bz - gate->az) * (x - gate->ax);
}

bool RogueRun_OnShortcutApproach(int track, unsigned checkpoint)
{
	// On Oxide, a later jump passes through the same airspace on its regular route.
	// The human driver's checkpoint stays on the takeoff section while airborne.
	return track != OXIDE_STATION || (checkpoint >= 76 && checkpoint <= 86);
}

bool RogueRun_CheckShortcut(struct RogueRun *run, unsigned checkpoint, const int previous[3], const int current[3])
{
	if (run->phase != ROGUE_RACE || run->event != ROGUE_EVENT_NO_CUTTING_CORNERS ||
	    !RogueRun_OnShortcutApproach(run->currentTrack, checkpoint))
		return false;
	// Discontinuous recovery/warp updates are not driving across an entrance.
	for (unsigned k = 0; k < 3; k++)
		if (current[k] - previous[k] > 1024 || previous[k] - current[k] > 1024)
			return false;
	unsigned count;
	const struct RogueShortcutGate *gates = RogueRun_ShortcutGates(run->currentTrack, &count);
	for (unsigned i = 0; i < count; i++)
	{
		const struct RogueShortcutGate *g = &gates[i];
		int64_t before = RogueRun_GateSide(g, previous[0], previous[2]);
		int64_t after = RogueRun_GateSide(g, current[0], current[2]);
		bool approachPositive = RogueRun_GateSide(g, g->signX, g->signZ) > 0;
		if (approachPositive ? (before <= 0 || after > 0) : (before >= 0 || after < 0))
			continue;
		double t = (double)before / (double)(before - after);
		double x = previous[0] + t * (current[0] - previous[0]) - g->ax;
		double z = previous[2] + t * (current[2] - previous[2]) - g->az;
		double y = previous[1] + t * (current[1] - previous[1]);
		int dx = g->bx - g->ax, dz = g->bz - g->az;
		double along = x * dx + z * dz;
		if (along >= 0 && along <= dx * dx + dz * dz && y >= g->minY && y <= g->maxY)
		{
			run->wumpaBank = 0;
			return true;
		}
	}
	return false;
}
