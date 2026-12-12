#include <common.h>
#include <rogue_game.h>
#include <SDL3/SDL_stdinc.h>
#include <string.h>

enum
{
	RAIN_DROP_INTERVAL_MS = 500,
	RAIN_FALL_MS = 1000,
	RAIN_LIFETIME_MS = 4500,
	RAIN_DROP_HEIGHT = 0x380,
	RAIN_FRUIT_HOVER = 0x28,
	RAIN_CONTACT_RADIUS = 0x50,
	RAIN_LEAD_MIN = 0xa00,
	RAIN_LEAD_VARIATION = 0x500,
};

struct RogueRainBox
{
	struct Instance *inst;
	SVec3 landing;
	unsigned born;
};

static struct RogueRainBox rainBoxes[ROGUE_RAIN_BOX_COUNT];
static struct Model *rainModel;
static unsigned rainLastDrop;
static enum RogueRaceEvent rainEvent;
static bool rainNextBeakerRed;

void RogueCrateRain_Init(const struct InstDef *definitions, int count, enum RogueRaceEvent event)
{
	// The level loader has reset the instance pool, including on a grid restart.
	memset(rainBoxes, 0, sizeof(rainBoxes));
	rainLastDrop = 0;
	rainModel = NULL;
	rainEvent = event;
	rainNextBeakerRed = true;
	if (event != ROGUE_EVENT_WUMPA_RAIN && event != ROGUE_EVENT_ITEM_BOX_RAIN)
		return;
	// Only some courses place loose fruit. Every race loads the 3D Wumpa used by the HUD.
	if (event == ROGUE_EVENT_WUMPA_RAIN)
		rainModel = GAME_TRACKER->modelPtr[STATIC_FRUITDISP];
	int modelID = event == ROGUE_EVENT_WUMPA_RAIN ? PU_WUMPA_FRUIT : PU_RANDOM_CRATE;
	for (int i = 0; i < count; i++)
	{
		if (definitions[i].model->id == modelID)
		{
			rainModel = definitions[i].model;
			break;
		}
	}
}

static bool RogueCrateRain_SpaceAvailable(const SVec3 *pos)
{
	for (unsigned i = 0; i < len(rainBoxes); i++)
		if (rainBoxes[i].inst && RogueGame_CrateDistanceSquared(pos, &rainBoxes[i].landing) < 0xa0 * 0xa0)
			return false;
	return true;
}

static void RogueCrateRain_DestroyBeaker(struct Thread *thread)
{
	// A kart or projectile can shatter a drop between rain updates.
	for (unsigned i = 0; i < len(rainBoxes); i++)
		if (rainBoxes[i].inst == thread->inst) rainBoxes[i].inst = NULL;
	PROC_DestroyInstance(thread);
}

static void RogueCrateRain_TickBeaker(struct Thread *thread)
{
	if (!RogueGame_RacingEvent(ROGUE_EVENT_BRIO_STRIKES_BACK) || (GAME_TRACKER->gameMode1 & END_OF_RACE))
		thread->flags |= THREAD_FLAG_DEAD;
	else if (!(GAME_TRACKER->gameMode1 & PAUSE_ALL))
		RB_GenericMine_ThTick(thread);
}

static struct Instance *RogueCrateRain_BirthBeaker(int groundY)
{
	int id = rainNextBeakerRed ? STATIC_BEAKER_RED : STATIC_BEAKER_GREEN;
	struct Instance *inst = INSTANCE_BirthWithThread(id, "rain_beaker", SMALL, MINE, RogueCrateRain_TickBeaker, sizeof(struct MineWeapon), NULL);
	if (inst)
	{
		// Rain slots bound the lifetime independently of the racers' mine pool.
		struct MineWeapon *mine = inst->thread->object;
		*mine = (struct MineWeapon){.stopFallAtY = groundY, .flags = rainNextBeakerRed ? MINE_WEAPON_FLAG_RED_BEAKER : 0};
		inst->thread->funcThDestroy = RogueCrateRain_DestroyBeaker;
		inst->thread->funcThCollide = (void *)RB_Hazard_ThCollide_Generic;
		rainNextBeakerRed = !rainNextBeakerRed;
	}
	return inst;
}

static void RogueCrateRain_Drop(struct RogueRainBox *box, const struct Driver *player, uint32_t seed, unsigned drop, unsigned now)
{
	const struct Level *level = GAME_TRACKER->level1;
	if (!level->LevNavTable)
		return;
	const struct NavHeader *path = level->LevNavTable[(seed + drop) % BOTS_NAV_PATH_COUNT];
	if (!path || path->numPoints <= 0)
		return;

	const struct NavFrame *frames = NAVHEADER_GETFRAME(path);
	SVec3 kart = {player->posCurr.x >> 8, player->posCurr.y >> 8, player->posCurr.z >> 8};
	int nearest = 0;
	int64_t best = INT64_MAX;
	for (int i = 0; i < path->numPoints; i++)
	{
		int64_t distance = RogueGame_CrateDistanceSquared(&kart, &frames[i].pos);
		if (distance < best)
		{
			nearest = i;
			best = distance;
		}
	}

	// Measure the lead along the lane so drops follow bends and changes in elevation.
	int lead = RAIN_LEAD_MIN + (int)((seed ^ (drop * UINT32_C(2654435761))) % RAIN_LEAD_VARIATION);
	int travelled = 0;
	for (int i = 0; i < path->numPoints && travelled < lead + 0x700; i++)
	{
		const struct NavFrame *frame = &frames[(nearest + i) % path->numPoints];
		if (travelled >= lead && !(frame->flags & (BOTS_NAV_FLAG_KILLPLANE | BOTS_NAV_FLAG_JUMP)) &&
		    RogueCrateRain_SpaceAvailable(&frame->pos))
		{
			struct ScratchpadStruct surface;
			if (RogueGame_FindCrateGround(&frame->pos, &surface))
			{
				int groundY = surface.Union.QuadBlockColl.hitPos.y;
				bool fruit = rainEvent == ROGUE_EVENT_WUMPA_RAIN;
				struct Instance *inst = rainEvent == ROGUE_EVENT_BRIO_STRIKES_BACK ? RogueCrateRain_BirthBeaker(groundY) :
				                        INSTANCE_Birth3D(rainModel, fruit ? "rain_wumpa" : "rain_item_box", NULL);
				if (!inst)
					return;
				box->inst = inst;
				box->born = now;
				box->landing = frame->pos;
				box->landing.y = groundY + (fruit ? RAIN_FRUIT_HOVER : 0);
				if (fruit)
					inst->flags |= ANIM_LOOP;
				VehPhysForce_RotAxisAngle(&inst->matrix, CTR_VECTOR_DATA(&surface.hit.plane.normal), 0);
				inst->matrix.t[0] = box->landing.x;
				inst->matrix.t[1] = box->landing.y + RAIN_DROP_HEIGHT;
				inst->matrix.t[2] = box->landing.z;
				RB_MakeInstanceReflective(&surface, inst);
				return;
			}
		}
		travelled += frame->distToNextNavXYZ;
	}
}

static bool RogueCrateRain_TouchesKart(const SVec3 *pos, const struct Driver *kart)
{
	// Test the whole movement segment so a boosted kart can cross a box between ticks.
	int x = kart->posPrev.x >> 8, y = kart->posPrev.y >> 8, z = kart->posPrev.z >> 8;
	double dx = (kart->posCurr.x >> 8) - x, dy = (kart->posCurr.y >> 8) - y, dz = (kart->posCurr.z >> 8) - z;
	double px = pos->x - x, py = pos->y - y, pz = pos->z - z;
	double lengthSquared = dx * dx + dy * dy + dz * dz;
	double t = lengthSquared ? (px * dx + py * dy + pz * dz) / lengthSquared : 0;
	t = SDL_clamp(t, 0.0, 1.0);
	px -= t * dx;
	py -= t * dy;
	pz -= t * dz;
	return px * px + py * py + pz * pz <= RAIN_CONTACT_RADIUS * RAIN_CONTACT_RADIUS;
}

static bool RogueCrateRain_TryPickup(struct Instance *inst, const SVec3 *pos, bool fruit)
{
	struct GameTracker *gt = GAME_TRACKER;
	if (inst->thread || inst->scale.x == 0)
		return false;
	for (unsigned racer = 0; racer < len(gt->drivers); racer++)
	{
		struct Driver *kart = gt->drivers[racer];
		if (!kart || kart->kartState == KS_MASK_GRABBED || (kart->actionsFlagSet & ACTION_RACE_FINISHED) ||
		    !RogueCrateRain_TouchesKart(pos, kart))
			continue;
		struct ScratchpadStruct contact = {0};
		struct Thread *driverThread = kart->instSelf->thread;
		contact.Input1.modelID = driverThread->modelIndex;
		if (!fruit)
		{
			RB_CrateWeapon_LInC(inst, driverThread, &contact);
			return false;
		}
		if (!RB_Fruit_LInC(inst, driverThread, &contact))
			return false;
		// Retail queues the human pickup in the HUD. CPUs have no HUD queue.
		if (driverThread->modelIndex == DYNAMIC_ROBOT_CAR)
			RB_Player_ModifyWumpa(kart, 1);
		return true;
	}
	return false;
}

bool RogueGame_CollectLooseFruit(struct Instance *inst, const SVec3 *pos)
{
	return RogueCrateRain_TryPickup(inst, pos, true);
}

void RogueCrateRain_Update(uint32_t seed)
{
	struct GameTracker *gt = GAME_TRACKER;
	struct Driver *player = gt->drivers[0];
	if ((!rainModel && rainEvent != ROGUE_EVENT_BRIO_STRIKES_BACK) || !player || gt->elapsedEventTime <= 0 ||
	    (gt->gameMode1 & (START_OF_RACE | END_OF_RACE | PAUSE_ALL)) || (player->actionsFlagSet & ACTION_RACE_FINISHED))
		return;

	unsigned now = (unsigned)gt->elapsedEventTime;
	struct RogueRainBox *available = NULL;
	for (unsigned i = 0; i < len(rainBoxes); i++)
	{
		struct RogueRainBox *box = &rainBoxes[i];
		struct Instance *inst = box->inst;
		unsigned age = now - box->born;
		if (inst && rainEvent == ROGUE_EVENT_BRIO_STRIKES_BACK)
		{
			if (age >= RAIN_LIFETIME_MS) inst->thread->flags |= THREAD_FLAG_DEAD;
			continue; // Native mine physics handles the fall, landing and collisions.
		}
		// The stock grow thread owns the instance until the broken box has regrown.
		if (inst && age >= RAIN_LIFETIME_MS && !inst->thread)
		{
			INSTANCE_Death(inst);
			box->inst = inst = NULL;
		}
		if (!inst)
		{
			available = box;
			continue;
		}
		if (age < RAIN_FALL_MS)
		{
			inst->matrix.t[1] = box->landing.y + RAIN_DROP_HEIGHT -
			                    RAIN_DROP_HEIGHT * age * age / (RAIN_FALL_MS * RAIN_FALL_MS);
			continue;
		}
		inst->matrix.t[1] = box->landing.y;
		RogueCrateRain_TryPickup(inst, &box->landing, rainEvent == ROGUE_EVENT_WUMPA_RAIN);
	}
	unsigned drop = now / RAIN_DROP_INTERVAL_MS;
	if (drop != rainLastDrop)
	{
		rainLastDrop = drop;
		if (available)
			RogueCrateRain_Drop(available, player, seed, drop, now);
	}
}
