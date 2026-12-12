#include <common.h>
#include <rogue_game.h>
#include <platform/native_renderer.h>
#include <ctr_gte_transfer.h>

#include <stdlib.h>
#include <string.h>

// GPU packets are consumed in depth order, after their originating draw pass.
// Keep each packet's paint source alongside the two native primitive arenas.
enum RoguePaintSource { PAINT_STOCK, PAINT_SCENERY, PAINT_BOSS, PAINT_PLAYER, PAINT_PLAYER_WHEEL, PAINT_COMBO_EXHAUST };
struct RogueSceneryBuffer
{
	uintptr_t start;
	size_t words;
	u8 *sources;
	enum RogueRaceEvent event;
	struct NativePacketPaint bossPaint;
	struct NativePacketPaint playerPaint;
	struct NativePacketPaint exhaustPaint;
	bool preview;
};

static struct RogueSceneryBuffer sceneryBuffers[2];
static struct RogueSceneryBuffer *sceneryWrite;

uint8_t RogueGame_DiscoHue(unsigned kartSlot)
{
	unsigned raceTime = GAME_TRACKER->msInThisLEV;
	return ((u64)raceTime * 3 / 64 + kartSlot * 30) % 240;
}

uint8_t RogueGame_TntPulse(void)
{
	// One eased rise and fall in four seconds of race time. Both the shader and
	// background clear use the native scenery parameter's 0..240 range.
	unsigned raceTime = GAME_TRACKER->msInThisLEV;
	int cosine = MATH_Cos((raceTime % 4000) * ANG_TWO_PI / 4000);
	return (u8)(((FP_ONE - cosine) * 120 + FP_ONE / 2) / FP_ONE);
}

// Match the scenery shader on background clears, which bypass fragment shading.
static u8 RogueGame_DiscoClearChannel(u8 original, int peak, unsigned hue)
{
	int paint = SDL_clamp(abs((int)(hue % 240) - 120) - 40, 0, 40);
	return (160 * original + peak * (120 + 9 * paint) + 320) / 640;
}

void RogueGame_ApplySceneryClear(struct NativePacketPaint paint, uint8_t *r, uint8_t *g, uint8_t *b)
{
	if (paint.alpha == NATIVE_ALPHA_DISCO_SCENERY)
	{
		unsigned hue = paint.phase + 120;
		int peak = SDL_max(*r, SDL_max(*g, *b));
		*r = RogueGame_DiscoClearChannel(*r, peak, hue);
		*g = RogueGame_DiscoClearChannel(*g, peak, hue + 160);
		*b = RogueGame_DiscoClearChannel(*b, peak, hue + 80);
	}
	else if (paint.alpha == NATIVE_ALPHA_NITRO)
	{
		// Crate face paint 0x8269 (RGB555: 9, 19, 0). Match the fragment shader.
		int peak = SDL_max(*r, SDL_max(*g, *b));
		*r = (peak * 9 + 9) / 19;
		*g = peak;
		*b = 0;
	}
	else if (paint.alpha == NATIVE_ALPHA_TNT_SCENERY)
	{
		// TNT's crate face uses RGB555 (18, 2, 0). Keep the local brightness.
		int peak = SDL_max(*r, SDL_max(*g, *b));
		int pulse = paint.phase + 120, original = 240 - pulse;
		*r = (*r * original + peak * pulse + 120) / 240;
		*g = (*g * original * 9 + peak * pulse + 1080) / 2160;
		*b = (*b * original + 120) / 240;
	}
	else if (paint.alpha == NATIVE_ALPHA_BRIO_SCENERY)
	{
		int peak = SDL_max(*r, SDL_max(*g, *b));
		int tint = abs(paint.phase), original = 8 * (160 - tint);
		*r = (*r * original + peak * tint * (paint.phase < 0 ? 8 : 1) + 640) / 1280;
		*g = (*g * original + peak * tint * (paint.phase > 0 ? 8 : 1) + 640) / 1280;
		*b = (*b * original + peak * tint + 640) / 1280;
	}
}

static s8 RogueGame_OxideGlowPulse(void)
{
	// Use the level clock so the glow is visible during the countdown.
	unsigned ms = (unsigned)GAME_TRACKER->msInThisLEV % 1920;
	return (s8)(MATH_Cos(ms * ANG_TWO_PI / 1920) * 120 / FP_ONE);
}

static struct NativePacketPaint RogueGame_SkinPaint(enum RogueSkin skin)
{
	switch (skin)
	{
	case ROGUE_SKIN_RED: return (struct NativePacketPaint){NATIVE_ALPHA_TNT_SCENERY, 120};
	case ROGUE_SKIN_BLACK: return (struct NativePacketPaint){NATIVE_ALPHA_OXIDE_BLACK};
	case ROGUE_SKIN_TIMELESS: return (struct NativePacketPaint){NATIVE_ALPHA_TIMELESS};
	case ROGUE_SKIN_NITRO_GREEN: return (struct NativePacketPaint){NATIVE_ALPHA_NITRO};
	case ROGUE_SKIN_NEBULA: return (struct NativePacketPaint){NATIVE_ALPHA_NEBULA};
	case ROGUE_SKIN_GHOST: return (struct NativePacketPaint){NATIVE_ALPHA_GHOST};
	case ROGUE_SKIN_WUMPA_FRUIT: return (struct NativePacketPaint){NATIVE_ALPHA_WUMPA_FRUIT};
	case ROGUE_SKIN_BOOST_PAD:
	{
		int frame = RoguePads_SkinFrame(GAME_TRACKER->timer);
		return frame < 0 ? (struct NativePacketPaint){NATIVE_ALPHA_STOCK} :
		                   (struct NativePacketPaint){NATIVE_ALPHA_BOOST_PAD, frame};
	}
	case ROGUE_SKIN_WIREFRAME: return (struct NativePacketPaint){NATIVE_ALPHA_WIREFRAME};
	case ROGUE_SKIN_TEXTURELESS:
	{
		static const s8 hues[] = {
		    [CRASH_BANDICOOT] = -103, [NEO_CORTEX] = -86, [TINY_TIGER] = -50,
		    [COCO_BANDICOOT] = 104, [N_GIN] = 64, [DINGODILE] = -76,
		    [POLAR] = 5, [PURA] = -108, [PINSTRIPE] = 113,
		    [PAPU_PAPU] = -73, [RIPPER_ROO] = 30, [KOMODO_JOE] = -30,
		    [N_TROPY] = 16, [PENTA_PENGUIN] = 20, [FAKE_CRASH] = -102,
		};
		unsigned racer = GAME_CHARACTER_IDS[0];
		return (struct NativePacketPaint){NATIVE_ALPHA_TEXTURELESS, racer < len(hues) ? hues[racer] : 0};
	}
	case ROGUE_SKIN_GOLD: return (struct NativePacketPaint){NATIVE_ALPHA_OXIDE_GOLD, RogueGame_OxideGlowPulse()};
	case ROGUE_SKIN_PLATINUM: return (struct NativePacketPaint){NATIVE_ALPHA_OXIDE_PLATINUM};
	case ROGUE_SKIN_RAINBOW:
	{
		unsigned ms = (unsigned)GAME_TRACKER->msInThisLEV % 3200;
		return (struct NativePacketPaint){NATIVE_ALPHA_OXIDE_RAINBOW, (s8)((int)(ms * 240 / 3200) - 120)};
	}
	default: return (struct NativePacketPaint){NATIVE_ALPHA_STOCK};
	}
}

struct NativePacketPaint RogueGame_SceneryPaint(enum RogueRaceEvent event)
{
	switch (event)
	{
	case ROGUE_EVENT_DISCO_NIGHT: return (struct NativePacketPaint){NATIVE_ALPHA_DISCO_SCENERY, (s8)((int)RogueGame_DiscoHue(0) - 120)};
	case ROGUE_EVENT_HOPPING_MAD: return (struct NativePacketPaint){NATIVE_ALPHA_TNT_SCENERY, (s8)((int)RogueGame_TntPulse() - 120)};
	case ROGUE_EVENT_BRIO_STRIKES_BACK: return (struct NativePacketPaint){NATIVE_ALPHA_BRIO_SCENERY, (s8)((int)RogueGame_TntPulse() - 120)};
	case ROGUE_EVENT_NITRO_VISION: return (struct NativePacketPaint){NATIVE_ALPHA_NITRO};
	default: return (struct NativePacketPaint){NATIVE_ALPHA_STOCK};
	}
}

void RogueGame_BeginSceneryFrame(void)
{
	struct GameTracker *gt = GAME_TRACKER;
	struct RogueSceneryBuffer *buffer = &sceneryBuffers[gt->swapchainIndex];
	struct PrimMem *mem = &gt->backBuffer->primMem;
	sceneryWrite = NULL;
	buffer->start = 0;
	enum RogueSkin bossSkin = RogueSkins_BossColor(RogueGame_OxideDuelRace());
	buffer->bossPaint = RogueGame_SkinPaint(bossSkin);
	if (bossSkin == ROGUE_SKIN_PLATINUM)
		buffer->bossPaint = (struct NativePacketPaint){NATIVE_ALPHA_OXIDE_PLATINUM_GLOW, RogueGame_OxideGlowPulse()};
	else if (bossSkin == ROGUE_SKIN_RAINBOW)
		buffer->bossPaint.alpha = NATIVE_ALPHA_OXIDE_RAINBOW_GLOW;
	buffer->playerPaint = RogueGame_SkinPaint(RogueGame_PlayerSkin());
	buffer->event = RogueGame_SceneryEvent();
	buffer->preview = RogueGame_IsCharacterSelect() && gt->levelID == MAIN_MENU_LEVEL;
	if ((!buffer->preview && rogueRun.phase != ROGUE_RACE && buffer->event == ROGUE_EVENT_NONE && buffer->bossPaint.alpha == NATIVE_ALPHA_STOCK &&
	     buffer->playerPaint.alpha == NATIVE_ALPHA_STOCK) || !mem->start || !mem->capacityBytes)
	{
		return;
	}
	size_t words = mem->capacityBytes / sizeof(u32);
	if (buffer->words != words)
	{
		u8 *map = realloc(buffer->sources, words);
		if (map == NULL)
		{
			return;
		}
		buffer->sources = map;
		buffer->words = words;
	}
	memset(buffer->sources, PAINT_STOCK, words);
	buffer->start = (uintptr_t)mem->start;
	sceneryWrite = buffer;
}

static void RogueGame_MarkPackets(const void *first, const void *end, enum RoguePaintSource source)
{
	if (sceneryWrite == NULL)
	{
		return;
	}
	uintptr_t lo = (uintptr_t)first - sceneryWrite->start;
	uintptr_t hi = (uintptr_t)end - sceneryWrite->start;
	if (lo < hi && hi <= sceneryWrite->words * sizeof(u32))
	{
		memset(sceneryWrite->sources + lo / sizeof(u32), source, (hi - lo) / sizeof(u32));
	}
}

void RogueGame_MarkScenery(const void *first, const void *end)
{
	if (sceneryWrite && sceneryWrite->event != ROGUE_EVENT_NONE)
		RogueGame_MarkPackets(first, end, PAINT_SCENERY);
}

void RogueGame_MarkComboExhaust(const void *first, const void *end)
{
	if (!sceneryWrite) return;
	int color = RogueGame_ComboExhaustColor();
	if (color >= 0)
	{
		sceneryWrite->exhaustPaint = (struct NativePacketPaint){NATIVE_ALPHA_COMBO_EXHAUST, color};
		RogueGame_MarkPackets(first, end, PAINT_COMBO_EXHAUST);
	}
}

struct NativePacketPaint RogueGame_PacketPaint(const void *packet)
{
	const struct NativePacketPaint stock = {NATIVE_ALPHA_STOCK};
	if (!sceneryBuffers[0].start && !sceneryBuffers[1].start)
	{
		return stock;
	}
	for (unsigned i = 0; i < len(sceneryBuffers); i++)
	{
		const struct RogueSceneryBuffer *buffer = &sceneryBuffers[i];
		size_t word = ((uintptr_t)packet - buffer->start) / sizeof(u32);
		if (buffer->start && word < buffer->words)
		{
			switch (buffer->sources[word])
			{
			case PAINT_PLAYER: return buffer->playerPaint;
			case PAINT_PLAYER_WHEEL:
				return buffer->playerPaint.alpha == NATIVE_ALPHA_BOOST_PAD ? buffer->playerPaint :
				       (struct NativePacketPaint){buffer->playerPaint.alpha, INT8_MIN};
			case PAINT_BOSS: return buffer->bossPaint;
			case PAINT_COMBO_EXHAUST: return buffer->exhaustPaint;
			case PAINT_SCENERY: return RogueGame_SceneryPaint(buffer->event);
			default: return stock;
			}
		}
	}
	return stock;
}

static bool RogueGame_IsSceneryInstance(const struct Instance *inst)
{
	if (!sceneryWrite || (inst->flags & SCREENSPACE_INSTANCE))
	{
		return false;
	}
	int id = inst->model->id;
	if (id >= PU_WUMPA_FRUIT && id <= PU_TURBO)
	{
		return false;
	}
	// Level props and moving hazards belong to the course. Kart attachments,
	// weapons and pickup effects are drawn from the dynamic instance pool.
	return inst->instDef != NULL || (id >= DYNAMIC_SNOWBALL && id <= TEMP_SNOWBALL) ||
	       (id >= DYNAMIC_SEAL && id <= DYNAMIC_DRUM) || id == STATIC_STARTBANNERWAVE;
}

void RogueGame_MarkRenderedInstance(const struct Instance *inst, const void *first, const void *end)
{
	if (!sceneryWrite) return;
	const struct Driver *player = GAME_TRACKER->drivers[0];
	if (player && inst == player->instSelf)
	{
		// Character selection can switch the displayed model after the frame begins.
		if (sceneryWrite->preview) sceneryWrite->playerPaint = RogueGame_SkinPaint(RogueGame_PlayerSkin());
		if (sceneryWrite->playerPaint.alpha == NATIVE_ALPHA_BOOST_PAD || sceneryWrite->playerPaint.alpha == NATIVE_ALPHA_WUMPA_FRUIT)
		{
			// Anchor projected skin patterns to the kart in both preview and chase cameras.
			const struct PushBuffer *pb = &GAME_TRACKER->pushBuffer[0];
			const MATRIX *view = &pb->matrix_ViewProj;
			int pos[3];
			for (unsigned axis = 0; axis < len(pos); axis++)
			{
				int64_t rotated = 0;
				for (unsigned i = 0; i < len(pos); i++)
					rotated += (int64_t)view->m[axis][i] * inst->matrix.t[i];
				pos[axis] = view->t[axis] + (int)FP_INT(rotated);
			}
			if (pos[2] > 0)
				NativeRenderer_SetSkinOrigin(pb->rect.x + pb->rect.w / 2 + (int)((int64_t)pos[0] * pb->distanceToScreen_PREV / pos[2]),
				                                 pb->rect.y + pb->rect.h / 2 + (int)((int64_t)pos[1] * pb->distanceToScreen_PREV / pos[2]));
		}
		if (sceneryWrite->playerPaint.alpha != NATIVE_ALPHA_STOCK) RogueGame_MarkPackets(first, end, PAINT_PLAYER);
	}
	else if (player && inst->thread && inst->thread->funcThTick == VehTurbo_ThTick &&
	         ((const struct Turbo *)inst->thread->object)->driver == player)
		RogueGame_MarkComboExhaust(first, end);
	else if (sceneryWrite->bossPaint.alpha != NATIVE_ALPHA_STOCK)
	{
		const struct Driver *oxide = GAME_TRACKER->drivers[1];
		if (oxide && inst == oxide->instSelf) RogueGame_MarkPackets(first, end, PAINT_BOSS);
	}
	else if (sceneryWrite->event != ROGUE_EVENT_NONE && RogueGame_IsSceneryInstance(inst))
		RogueGame_MarkPackets(first, end, PAINT_SCENERY);
}

void RogueGame_MarkRenderedWheels(const struct Instance *inst, const void *first, const void *end)
{
	const struct Driver *player = GAME_TRACKER->drivers[0];
	if (!sceneryWrite || !player || inst != player->instSelf) return;
	if (sceneryWrite->preview) sceneryWrite->playerPaint = RogueGame_SkinPaint(RogueGame_PlayerSkin());
	u8 paint = sceneryWrite->playerPaint.alpha;
	if (paint == NATIVE_ALPHA_WIREFRAME || paint == NATIVE_ALPHA_TEXTURELESS || paint == NATIVE_ALPHA_NEBULA ||
	    paint == NATIVE_ALPHA_GHOST || paint == NATIVE_ALPHA_BOOST_PAD || paint == NATIVE_ALPHA_WUMPA_FRUIT)
		RogueGame_MarkPackets(first, end, PAINT_PLAYER_WHEEL);
}

bool RogueGame_IsSceneryEmitter(const struct ParticleEmitter *emitter)
{
	extern struct ParticleEmitter emSet_TubeBubbles[], emSet_Fireball[], emSet_fjFire[], emSet_OrcaSplash[], emSet_PlantTires[];
	return emitter == emSet_TubeBubbles || emitter == emSet_Fireball || emitter == emSet_fjFire ||
	       emitter == emSet_OrcaSplash || emitter == emSet_PlantTires;
}

// Enlarge the projected winning-race flakes over the road. Their original
// tumble, depth order and color still come from DrawConfetti.
static void RogueGame_EnlargeConfetti(const RECT *view, POLY_F4 *flake, POLY_F4 *end)
{
	int halfWidth = view->w / 2;
	int halfHeight = view->h / 2;
	if (!halfWidth || !halfHeight)
	{
		return;
	}
	for (; flake < end; flake++)
	{
		int cx = (flake->x0 + flake->x1 + flake->x2 + flake->x3) / 4;
		int cy = (flake->y0 + flake->y1 + flake->y2 + flake->y3) / 4;
		int distance = SDL_max(abs(cx - halfWidth) * 256 / halfWidth, abs(cy - halfHeight) * 256 / halfHeight);
		int width = SDL_max(abs(flake->x3 - flake->x0), abs(flake->x2 - flake->x1));
		int height = SDL_max(abs(flake->y3 - flake->y0), abs(flake->y2 - flake->y1));
		int span = SDL_max(width, height);
		int maxSpan = view->h / 5;
		if (distance >= 256 || span == 0 || span >= maxSpan)
		{
			continue;
		}
		// Up to four times the original size in the center, tapering toward the edges.
		int grow = SDL_min(3 * (256 - distance), (maxSpan - span) * 256 / span);
		setXY4(flake,
		       flake->x0 + (flake->x0 - cx) * grow / 256, flake->y0 + (flake->y0 - cy) * grow / 256,
		       flake->x1 + (flake->x1 - cx) * grow / 256, flake->y1 + (flake->y1 - cy) * grow / 256,
		       flake->x2 + (flake->x2 - cx) * grow / 256, flake->y2 + (flake->y2 - cy) * grow / 256,
		       flake->x3 + (flake->x3 - cx) * grow / 256, flake->y3 + (flake->y3 - cy) * grow / 256);
	}
}

void RogueGame_DrawVictoryConfetti(void)
{
	struct GameTracker *gt = GAME_TRACKER;
	if (!RogueGame_RacingEvent(ROGUE_EVENT_VICTORY_LAP) || gt->trafficLightsTimer > 0 ||
	    (gt->gameMode1 & (START_OF_RACE | END_OF_RACE)))
	{
		return;
	}
	const struct Driver *leader = gt->driversInRaceOrder[0];
	if (!leader || (unsigned)leader->driverID >= gt->numPlyrCurrGame)
	{
		return;
	}

	// Each candidate can emit one quad. Leave half the remaining space for the HUD and later passes.
	enum { VICTORY_LAP_FLAKES = 1400 };
	struct PrimMem *mem = &gt->backBuffer->primMem;
	ptrdiff_t space = (u8 *)mem->guardEnd - (u8 *)mem->cursor;
	if (space < 2 * (ptrdiff_t)sizeof(POLY_F4))
	{
		return;
	}
	int count = SDL_min(VICTORY_LAP_FLAKES, (int)(space / (2 * sizeof(POLY_F4))));
	struct GameTrackerConfetti shower = {
	    .numParticles_currWord = count, .numParticles_max = count, .velY = 3 * gt->confetti.velY,
	};
	struct PushBuffer *view = &gt->pushBuffer[leader->driverID];
	POLY_F4 *firstFlake = mem->cursor;
	DrawConfetti(view, mem, &shower, gt->frameTimer_Confetti, gt->gameMode1 & PAUSE_ALL);
	RogueGame_EnlargeConfetti(&view->rect, firstFlake, mem->cursor);
}

// Scope the native texture to one depth-sorted billboard. Later primitives keep their normal VRAM binding.
static void RogueGame_SignTexturePacket(DR_PSYX_TEX *p, TextureID texture)
{
	setlen(p, 2);
	p->code[0] = 0xb1000000 | (texture & 0xffffff);
	p->code[1] = texture ? 64 | (64 << 16) : 0;
}

static void RogueGame_DrawShortcutSign(struct PushBuffer *pb, struct PrimMem *mem, TextureID texture, const SVec4 *pos)
{
	union { u32 packed; s16 coords[2]; } screen;
	int depth;
	CTR_GteLoadPositionV0(pos);
	gte_rtps();
	CTR_GteStorePositionXY(screen.coords);
	gte_stsz(&depth);
	if (depth < 72 || depth > 4608)
		return;
	int x = screen.coords[0], y = screen.coords[1];
	int halfW = SDL_min(92, 360 * pb->distanceToScreen_PREV / depth);
	int halfH = (halfW * 3 + 2) / 5;
	if (x + halfW < 0 || x - halfW >= pb->rect.w || y + halfH < 0 || y - halfH >= pb->rect.h)
		return;
	struct { DR_PSYX_TEX bind; POLY_FT4 quad; DR_PSYX_TEX restore; } *sign = mem->cursor;
	if ((u8 *)mem->guardEnd - (u8 *)mem->cursor < (ptrdiff_t)sizeof(*sign))
		return;
	mem->cursor = sign + 1;
	memset(sign, 0, sizeof(*sign));
	RogueGame_SignTexturePacket(&sign->bind, texture);
	RogueGame_SignTexturePacket(&sign->restore, 0);
	POLY_FT4 *quad = &sign->quad;
	setPolyFT4(quad);
	setRGB0(quad, 128, 128, 128);
	setXY4(quad, x-halfW,y-halfH, x+halfW,y-halfH, x-halfW,y+halfH, x+halfW,y+halfH);
	setUV4(quad, 0,0, 63,0, 0,63, 63,63);
	quad->tpage = getTPage(2, 0, 960, 0);
	u32 *ot = &pb->ptrOT[depth >> 6];
	addPrim(ot, &sign->restore);
	addPrim(ot, quad);
	addPrim(ot, &sign->bind);
}

void RogueGame_DrawShortcutSigns(void)
{
	if (!RogueGame_RacingEvent(ROGUE_EVENT_NO_CUTTING_CORNERS))
		return;
	struct GameTracker *gt = GAME_TRACKER;
	const struct Driver *player = gt->drivers[0];
	if (!player || !RogueRun_OnShortcutApproach(gt->levelID, player->checkpoint.currentIndex))
		return;
	struct PushBuffer *pb = &gt->pushBuffer[0];
	struct PrimMem *mem = &gt->backBuffer->primMem;
	TextureID texture = NativeRenderer_GetShortcutSignTexture();
	if (!texture || !pb->ptrOT)
		return;
	unsigned count;
	const struct RogueShortcutGate *gates = RogueRun_ShortcutGates(gt->levelID, &count);
	PushBuffer_SetPsyqGeom(pb);
	CTR_GteSetRotMatrix(&pb->matrix_ViewProj);
	CTR_GteSetTransMatrix(&pb->matrix_ViewProj);
	for (unsigned i = 0; i < count; i++)
	{
		const struct RogueShortcutGate *g = &gates[i];
		int markers = SDL_max(1, g->signCount);
		for (int j = 0; j < markers; j++)
		{
			// Center one billboard in each equal part of the entrance.
			int offset = 2 * j + 1 - markers;
			SVec4 pos = {
			    g->signX + (g->bx - g->ax) * offset / (2 * markers), g->signY,
			    g->signZ + (g->bz - g->az) * offset / (2 * markers), 0
			};
			RogueGame_DrawShortcutSign(pb, mem, texture, &pos);
		}
	}
}
