#include <common.h>
#include <ctr_gte_transfer.h>
#include <platform/native_assets.h>
#include <platform/native_disc_image.h>
#include <platform/native_renderer.h>
#include <rogue_game.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

enum { PAD_HALF_WIDTH = 144, PAD_HALF_LENGTH = 128, PAD_GROUND_TOLERANCE = 48 };

struct RoguePad
{
	SVec3 center, normal;
	int forwardX, forwardZ;
	unsigned type;
};

struct RoguePadTile
{
	const struct QuadBlock *quad;
	int group;
};

static struct RoguePad *extraPads;
static unsigned extraPadCount;
static const struct AnimTex *extraPadTexture;

// Visible pad faces from the NTSC-U single-player meshes. The associated
// collision quads can be invisible or carry the material of the road below.
static const struct { u16 quad; u8 face; } roguePadTextureSources[] = {
	    [DINGO_CANYON] = {41, 0},    [DRAGON_MINES] = {986, 0},   [BLIZZARD_BLUFF] = {350, 0},
	    [CRASH_COVE] = {745, 0},      [TIGER_TEMPLE] = {459, 0},   [PAPU_PYRAMID] = {149, 0},
	    [ROO_TUBES] = {704, 0},       [HOT_AIR_SKYWAY] = {411, 0}, [SEWER_SPEEDWAY] = {751, 0},
	    [MYSTERY_CAVES] = {456, 0},   [CORTEX_CASTLE] = {313, 0},  [N_GIN_LABS] = {601, 0},
	    [POLAR_PASS] = {489, 0},      [OXIDE_STATION] = {29, 0},    [COCO_PARK] = {389, 0},
	    [TINY_ARENA] = {1305, 2},     [TURBO_TRACK] = {216, 0},
};

static const struct AnimTex *RoguePads_TrackTexture(const struct mesh_info *mesh, unsigned track)
{
	if (track >= len(roguePadTextureSources) || track == SLIDE_COLISEUM ||
	    roguePadTextureSources[track].quad >= mesh->numQuadBlock) return NULL;
	const struct QuadBlock *quad = &mesh->ptrQuadBlockArray[roguePadTextureSources[track].quad];
	uintptr_t material = (uintptr_t)quad->ptr_texture_mid[roguePadTextureSources[track].face];
	// The level renderer uses bit zero to reference a cycling AnimTex.
	return (material & 1) ? (const struct AnimTex *)(material - 1) : NULL;
}

static u8 *RoguePads_ReadSkinAsset(int kind, size_t *size)
{
	const struct BigHeader *bigfile = sdata->ptrBigfile1;
	int index = LOAD_GetBigfileIndex(PAPU_PYRAMID, LOAD_LEVEL_LOD_1P, kind);
	if (!bigfile || index < 0 || index >= bigfile->numEntry) return NULL;
	const struct BigEntry *entry = BIG_GETENTRY(bigfile) + index;
	if (entry->offset < 0 || entry->size <= 0 || entry->size > 16 * 1024 * 1024) return NULL;
	unsigned sectors = ((unsigned)entry->size + LOAD_CD_DATA_SECTOR_ROUND_MASK) >> LOAD_CD_DATA_SECTOR_SHIFT;
	u8 *bytes = malloc((size_t)sectors << LOAD_CD_DATA_SECTOR_SHIFT);
	if (!bytes) return NULL;

	// Read outside the game load queue so previewing a skin cannot change the current level or VRAM.
	bool read = false;
	FILE *host = NativeAssets_OpenHostBigfile("rb");
	if (host)
	{
		uint64_t offset = (uint64_t)entry->offset << LOAD_CD_DATA_SECTOR_SHIFT;
		read = offset <= LONG_MAX && fseek(host, (long)offset, SEEK_SET) == 0 &&
		       fread(bytes, 1, entry->size, host) == (size_t)entry->size;
		fclose(host);
	}
	else
	{
		struct NativeDiscImageFile discFile;
		read = NativeDiscImage_FindFile("BIGFILE.BIG", &discFile) &&
		       NativeDiscImage_ReadDataSectors(&discFile, entry->offset, sectors, bytes);
	}
	if (read)
	{
		*size = entry->size;
		return bytes;
	}
	free(bytes);
	return NULL;
}

static const void *RoguePads_SkinOffset(const u8 *file, size_t size, uintptr_t offset, size_t length)
{
	return !(offset & 3) && offset <= size && length <= size - offset ? file + offset : NULL;
}

static const struct AnimTex *RoguePads_SkinAnimation(const u8 *file, size_t size)
{
	const struct Level *level = RoguePads_SkinOffset(file, size, 0, sizeof(*level));
	if (!level) return NULL;
	const struct mesh_info *mesh = RoguePads_SkinOffset(file, size, (uintptr_t)level->ptr_mesh_info, sizeof(*mesh));
	unsigned index = roguePadTextureSources[PAPU_PYRAMID].quad;
	if (!mesh || mesh->numQuadBlock <= (int)index) return NULL;
	const struct QuadBlock *quads = RoguePads_SkinOffset(file, size, (uintptr_t)mesh->ptrQuadBlockArray, (index + 1) * sizeof(*quads));
	if (!quads) return NULL;
	uintptr_t material = (uintptr_t)quads[index].ptr_texture_mid[roguePadTextureSources[PAPU_PYRAMID].face];
	return (material & 1) ? RoguePads_SkinOffset(file, size, material - 1, sizeof(struct AnimTex)) : NULL;
}

static bool RoguePads_ReadSkinVram(const u8 *file, size_t size, u16 *pixels)
{
	if (size < sizeof(u32)) return false;
	bool packed = CTR_ReadU32LE(file) == 0x20;
	size_t offset = packed ? sizeof(u32) : 0;
	while (offset < size)
	{
		size_t length = size - offset;
		if (packed)
		{
			if (length < sizeof(u32)) return false;
			length = CTR_ReadU32LE(file + offset);
			offset += sizeof(u32);
			if (!length) return true;
		}
		const struct VramHeader *image = RoguePads_SkinOffset(file, size, offset, length);
		if (!image || length < sizeof(*image)) return false;
		const RECT *r = &image->rect;
		if (r->x < 0 || r->y < 0 || r->w <= 0 || r->h <= 0 ||
		    r->x + r->w > VRAM_WIDTH || r->y + r->h > VRAM_HEIGHT ||
		    (size_t)r->w * r->h > (length - sizeof(*image)) / sizeof(u16)) return false;
		const u16 *src = (const u16 *)VRAMHEADER_GETPIXLES(image);
		for (int y = 0; y < r->h; y++)
			memcpy(pixels + (r->y + y) * VRAM_WIDTH + r->x, src + y * r->w, r->w * sizeof(u16));
		if (!packed) return true;
		offset += length;
	}
	return false;
}

static u16 RoguePads_SkinTexel(const u16 *vram, const struct TextureLayout *tex, unsigned u, unsigned v)
{
	unsigned mode = (tex->tpage >> 7) & 3;
	if (mode > 2) return 0;
	unsigned x = ((tex->tpage & 15) << 6) + (u >> (2 - mode));
	unsigned y = ((tex->tpage & 16) << 4) + v;
	if (x >= VRAM_WIDTH || y >= VRAM_HEIGHT) return 0;
	u16 packed = vram[y * VRAM_WIDTH + x];
	if (mode == 2) return packed;
	unsigned bits = 4 << mode;
	unsigned index = (packed >> ((u & ((16 / bits) - 1)) * bits)) & ((1u << bits) - 1);
	x = ((tex->clut & 63) << 4) + index;
	y = tex->clut >> 6;
	return x < VRAM_WIDTH && y < VRAM_HEIGHT ? vram[y * VRAM_WIDTH + x] : 0;
}

static unsigned RoguePads_SkinUV(unsigned a, unsigned b, unsigned c, unsigned d, unsigned x, unsigned y)
{
	const unsigned last = NATIVE_BOOST_PAD_TILE_SIZE - 1;
	return ((a * (last - x) + b * x) * y + (c * (last - x) + d * x) * (last - y)) / (last * last);
}

static bool RoguePads_LoadSkin(unsigned *frames, unsigned *skip, int *phase)
{
	enum { TILE = NATIVE_BOOST_PAD_TILE_SIZE, MAX_FRAMES = 64 };
	size_t levSize = 0, vrmSize = 0;
	u8 *lev = RoguePads_ReadSkinAsset(LVI_LEV, &levSize);
	u8 *vrm = RoguePads_ReadSkinAsset(LVI_VRAM, &vrmSize);
	u16 *vram = calloc(VRAM_WIDTH * VRAM_HEIGHT, sizeof(u16));
	bool loaded = false;
	if (lev && levSize > sizeof(u32) && vrm && vram && RoguePads_ReadSkinVram(vrm, vrmSize, vram))
	{
		const u8 *data = lev + sizeof(u32); // Skip the LEV pointer-map offset.
		size_t size = levSize - sizeof(u32);
		const struct AnimTex *anim = RoguePads_SkinAnimation(data, size);
		if (anim && anim->numFrames > 0 && anim->numFrames <= MAX_FRAMES && anim->frameSkip >= 0 && anim->frameSkip <= 8)
		{
			const u32 *offsets = RoguePads_SkinOffset(data, size, (const u8 *)anim - data + sizeof(*anim), anim->numFrames * sizeof(u32));
			u8 *atlas = offsets ? malloc(anim->numFrames * TILE * TILE * 3) : NULL;
			if (atlas)
			{
				unsigned frame;
				for (frame = 0; frame < (unsigned)anim->numFrames; frame++)
				{
					const struct IconGroup4 *group = RoguePads_SkinOffset(data, size, offsets[frame], sizeof(*group));
					if (!group) break;
					const struct TextureLayout *tex = &group->near;
					bool visible = false;
					for (unsigned y = 0; y < TILE; y++)
					{
						for (unsigned x = 0; x < TILE; x++)
						{
							unsigned u = RoguePads_SkinUV(tex->u0, tex->u1, tex->u2, tex->u3, x, y);
							unsigned v = RoguePads_SkinUV(tex->v0, tex->v1, tex->v2, tex->v3, x, y);
							u16 color = RoguePads_SkinTexel(vram, tex, u, v);
							u8 *pixel = atlas + ((frame * TILE + y) * TILE + x) * 3;
							for (unsigned channel = 0; channel < 3; channel++)
								pixel[channel] = ((color >> (5 * channel)) & 31) * 255 / 31;
							visible |= (color & 0x7fff) != 0;
						}
					}
					if (!visible) break;
				}
				if (frame == (unsigned)anim->numFrames && NativeRenderer_UploadBoostPadFrames(atlas, frame))
				{
					*frames = frame;
					*skip = anim->frameSkip;
					*phase = anim->frameOffset;
					loaded = true;
				}
				free(atlas);
			}
		}
	}
	free(vram);
	free(vrm);
	free(lev);
	return loaded;
}

int RoguePads_SkinFrame(unsigned timer)
{
	static bool attempted;
	static unsigned frames, skip;
	static int phase;
	if (!attempted)
	{
		attempted = true;
		if (!RoguePads_LoadSkin(&frames, &skip, &phase))
			fputs("[CTR Run] Could not read animated boost-pad skin from retail assets\n", stderr);
	}
	if (!frames) return -1;
	int frame = (((int)timer + phase) >> skip) % (int)frames;
	return frame < 0 ? frame + frames : frame;
}

static unsigned RoguePads_Type(const struct QuadBlock *q)
{
	return (q->quadFlags & QUADBLOCK_FLAG_TRIGGER) ? q->terrain_type & COLL_STEP_TRIGGER_TURBO_PAD_MASK : 0;
}

static bool RoguePads_ShareEdge(const struct mesh_info *mesh, const struct QuadBlock *a, const struct QuadBlock *b)
{
	// The four outer corners can be duplicated across a mesh seam.
	unsigned shared = 0;
	for (int i = 0; i < 4; i++)
	{
		SVec3 p = mesh->ptrVertexArray[a->index[i]].pos;
		for (int j = 0; j < 4; j++)
		{
			SVec3 q = mesh->ptrVertexArray[b->index[j]].pos;
			if (p.x == q.x && p.y == q.y && p.z == q.z)
			{
				if (++shared == 2) return true;
				break;
			}
		}
	}
	return false;
}

static int RoguePads_GroupTiles(const struct mesh_info *mesh, struct RoguePadTile *tiles, int count)
{
	int groups = count;
	for (int i = 0; i < count; i++)
		for (int j = 0; j < i; j++)
		{
			int from = tiles[i].group, to = tiles[j].group;
			if (from == to || RoguePads_Type(tiles[i].quad) != RoguePads_Type(tiles[j].quad) ||
			    !RoguePads_ShareEdge(mesh, tiles[i].quad, tiles[j].quad)) continue;
			for (int k = 0; k < count; k++)
				if (tiles[k].group == from) tiles[k].group = to;
			groups--;
		}
	return groups;
}

static int RoguePads_Height(const struct RoguePad *pad, int dx, int dz)
{
	return pad->center.y - (dx * pad->normal.x + dz * pad->normal.z) / pad->normal.y;
}

static SVec3 RoguePads_Point(const struct RoguePad *pad, int side, int forward)
{
	int dx = (side * pad->forwardZ + forward * pad->forwardX) / FP_ONE;
	int dz = (forward * pad->forwardZ - side * pad->forwardX) / FP_ONE;
	return (SVec3){pad->center.x + dx, RoguePads_Height(pad, dx, dz), pad->center.z + dz};
}

static bool RoguePads_Clear(const struct Level *level, const SVec3 *p, const struct RoguePadTile *tiles, int count)
{
	for (int i = 0; i < count; i++)
	{
		const struct BoundingBox *b = &tiles[i].quad->bbox;
		if (p->x >= b->min.x - 224 && p->x <= b->max.x + 224 &&
		    p->z >= b->min.z - 224 && p->z <= b->max.z + 224 &&
		    p->y >= b->min.y - 160 && p->y <= b->max.y + 160) return false;
	}
	for (unsigned i = 0; i < len(level->DriverSpawn); i++)
		if (RogueGame_CrateDistanceSquared(p, &level->DriverSpawn[i].pos) < 0x400 * 0x400) return false;
	for (unsigned i = 0; i < extraPadCount; i++)
		if (RogueGame_CrateDistanceSquared(p, &extraPads[i].center) < 512 * 512) return false;
	return true;
}

static bool RoguePads_Place(const struct Level *level, const struct RoguePadTile *tiles, int count, unsigned sector, unsigned total)
{
	// Start in this section of the lap. On a jump or a crowded section, try the other lanes, then advance.
	for (unsigned lane = 0; lane < BOTS_NAV_PATH_COUNT; lane++)
	{
		const struct NavHeader *path = level->LevNavTable[(sector + lane) % BOTS_NAV_PATH_COUNT];
		if (!path || path->numPoints < 2) continue;
		const struct NavFrame *frames = NAVHEADER_GETFRAME(path);
		unsigned n = path->numPoints, start = (2 * sector + 1) * n / (2 * total);
		for (unsigned step = 0; step < n; step++)
		{
			unsigned index = (start + step) % n;
			const struct NavFrame *frame = &frames[index], *next = &frames[(index + 1) % n];
			if ((frame->flags | next->flags) & (BOTS_NAV_FLAG_JUMP | BOTS_NAV_FLAG_KILLPLANE)) continue;
			if (!RoguePads_Clear(level, &frame->pos, tiles, count)) continue;
			struct ScratchpadStruct hit;
			if (!RogueGame_FindCrateGround(&frame->pos, &hit) || abs(hit.hit.plane.normal.y) < FP_ONE / 2) continue;
			struct RoguePad *pad = &extraPads[extraPadCount];
			pad->center = frame->pos;
			pad->center.y = hit.Union.QuadBlockColl.hitPos.y;
			pad->normal = hit.hit.plane.normal;
			int dx = next->pos.x - frame->pos.x, dz = next->pos.z - frame->pos.z;
			if (!dx && !dz) continue;
			int yaw = ratan2(dx, dz);
			pad->forwardX = MATH_Sin(yaw);
			pad->forwardZ = MATH_Cos(yaw);
			int corner;
			for (corner = 0; corner < 4; corner++)
			{
				SVec3 p = RoguePads_Point(pad, (corner & 1) ? PAD_HALF_WIDTH : -PAD_HALF_WIDTH,
				                         (corner & 2) ? PAD_HALF_LENGTH : -PAD_HALF_LENGTH);
				if (!RogueGame_FindCrateGround(&p, &hit) || abs(p.y - hit.Union.QuadBlockColl.hitPos.y) > 12) break;
			}
			if (corner == 4) return true;
		}
	}
	return false;
}

bool RoguePads_Init(const struct Level *level, bool enabled)
{
	free(extraPads);
	extraPads = NULL;
	extraPadCount = 0;
	extraPadTexture = NULL;
	if (!enabled) return true;
	if (!level || !level->ptr_mesh_info || !level->LevNavTable) return false;
	const struct mesh_info *mesh = level->ptr_mesh_info;
	const struct AnimTex *texture = RoguePads_TrackTexture(mesh, GAME_TRACKER->levelID);
	if (!texture) return false;
	int count = 0;
	for (int i = 0; i < mesh->numQuadBlock; i++)
		count += RoguePads_Type(&mesh->ptrQuadBlockArray[i]) != 0;
	if (!count) return false;
	struct RoguePadTile *tiles = calloc(count, sizeof(*tiles));
	if (!tiles) return false;
	int tile = 0;
	for (int i = 0; i < mesh->numQuadBlock; i++)
	{
		const struct QuadBlock *q = &mesh->ptrQuadBlockArray[i];
		if (RoguePads_Type(q))
		{
			tiles[tile] = (struct RoguePadTile){q, tile};
			tile++;
		}
	}
	unsigned originals = RoguePads_GroupTiles(mesh, tiles, count);
	// N. Gin Labs has seven stock pads. The sparser courses get 9x stock, the rest 3x.
	unsigned copies = originals < 7 ? 8 : 2;
	unsigned total = copies * originals;
	extraPads = calloc(total, sizeof(*extraPads));
	for (int i = 0; extraPads && i < count; i++)
	{
		if (tiles[i].group != i) continue;
		for (unsigned copy = 0; copy < copies; copy++)
		{
			if (!RoguePads_Place(level, tiles, count, extraPadCount, total)) goto done;
			extraPads[extraPadCount++].type = RoguePads_Type(tiles[i].quad);
		}
	}
done:
	free(tiles);
	if (extraPadCount == total)
	{
		extraPadTexture = texture;
		return true;
	}
	free(extraPads);
	extraPads = NULL;
	extraPadCount = 0;
	return false;
}

unsigned RoguePads_Contact(const struct Driver *driver)
{
	if (!extraPadCount || !RogueGame_RacingEvent(ROGUE_EVENT_BOOST_PAD_PARTY)) return 0;
	int x = driver->posCurr.x >> 8, y = driver->posCurr.y >> 8, z = driver->posCurr.z >> 8;
	for (unsigned i = 0; i < extraPadCount; i++)
	{
		const struct RoguePad *p = &extraPads[i];
		int dx = x - p->center.x, dz = z - p->center.z;
		if (abs(dx) > PAD_HALF_WIDTH + PAD_HALF_LENGTH || abs(dz) > PAD_HALF_WIDTH + PAD_HALF_LENGTH) continue;
		if (abs(dx * p->forwardX + dz * p->forwardZ) <= PAD_HALF_LENGTH * FP_ONE &&
		    abs(dx * p->forwardZ - dz * p->forwardX) <= PAD_HALF_WIDTH * FP_ONE &&
		    abs(y - RoguePads_Height(p, dx, dz)) <= PAD_GROUND_TOLERANCE) return p->type;
	}
	return 0;
}

static void RoguePads_DrawFace(const struct RoguePad *pad, u32 *ot, struct PrimMem *mem,
                               const struct TextureLayout *tex, int outer, int inner, int back, int front)
{
	if ((u8 *)mem->guardEnd - (u8 *)mem->cursor < (ptrdiff_t)sizeof(POLY_FT4)) return;
	union { int packed; short xy[2]; } screen[4];
	for (int i = 0; i < 4; i++)
	{
		SVec3 p = RoguePads_Point(pad, (i & 1) ? inner : outer, (i & 2) ? front : back);
		SVec4 pos = {p.x, p.y + 5, p.z, 0};
		int depth;
		CTR_GteLoadPositionV0(&pos);
		gte_rtps();
		CTR_GteStorePositionXY(screen[i].xy);
		gte_stsz(&depth);
		if (depth < 16) return;
	}
	POLY_FT4 *face = mem->cursor;
	mem->cursor = face + 1;
	setPolyFT4(face);
	setRGB0(face, 128, 128, 128);
	setUV4(face, tex->u0, tex->v0, tex->u1, tex->v1, tex->u2, tex->v2, tex->u3, tex->v3);
	face->tpage = tex->tpage;
	face->clut = tex->clut;
	setXY4(face, screen[0].xy[0], screen[0].xy[1], screen[1].xy[0], screen[1].xy[1],
	             screen[2].xy[0], screen[2].xy[1], screen[3].xy[0], screen[3].xy[1]);
	addPrim(ot, face);
}

void RoguePads_Draw(void)
{
	if (!extraPadCount || !RogueGame_RacingEvent(ROGUE_EVENT_BOOST_PAD_PARTY)) return;
	const struct IconGroup4 *frame = (const struct IconGroup4 *)extraPadTexture->ptrActiveTex;
	if (!frame) return;
	// The wide tile is one half of the arrow. Papu's narrower tile contains both halves.
	bool halfArrow = frame->near.u1 - frame->near.u0 == 31;
	struct PushBuffer *pb = &GAME_TRACKER->pushBuffer[0];
	struct PrimMem *mem = &GAME_TRACKER->backBuffer->primMem;
	if (!pb->ptrOT) return;
	PushBuffer_SetPsyqGeom(pb);
	CTR_GteSetRotMatrix(&pb->matrix_ViewProj);
	CTR_GteSetTransMatrix(&pb->matrix_ViewProj);
	for (unsigned i = 0; i < extraPadCount; i++)
	{
		const struct RoguePad *pad = &extraPads[i];
		SVec4 center = {pad->center.x, pad->center.y, pad->center.z, 0};
		int depth;
		CTR_GteLoadPositionV0(&center);
		gte_rtps();
		gte_stsz(&depth);
		if (depth < 32 || depth > 5500) continue;
		// Put coplanar markings together, just ahead of the road in the ordering table.
		u32 *ot = &pb->ptrOT[(depth > 192 ? depth - 192 : 0) >> 6];
		const struct TextureLayout *tex = depth < 1800 ? &frame->near : &frame->middle;
		for (int back = -PAD_HALF_LENGTH; back < PAD_HALF_LENGTH; back += PAD_HALF_LENGTH)
		{
			int front = back + PAD_HALF_LENGTH;
			RoguePads_DrawFace(pad, ot, mem, tex, -PAD_HALF_WIDTH, halfArrow ? 0 : PAD_HALF_WIDTH, back, front);
			if (halfArrow) RoguePads_DrawFace(pad, ot, mem, tex, PAD_HALF_WIDTH, 0, back, front);
		}
	}
}
