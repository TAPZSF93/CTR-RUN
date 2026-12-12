/*
 * Derived from REDRIVER2/PsyCross MIT source:
 * externals/PsyCross/include/PsyX/PsyX_render.h
 * See THIRD_PARTY_NOTICES.md for copyright and license details.
 */

#ifndef NATIVE_RENDERER_TYPES_H
#define NATIVE_RENDERER_TYPES_H

#include <macros.h>
#include <psx/libgte.h>
#include <psx/libgpu.h>

#define LUT_WIDTH              (256)
#define LUT_HEIGHT             (256)

#define VRAM_WIDTH             (1024)
#define VRAM_HEIGHT            (512)

#define TPAGE_WIDTH            (256)
#define TPAGE_HEIGHT           (256)

#define MAX_VERTEX_BUFFER_SIZE (1u << 16)

// Vertex alpha carries the paint selector. Values 0..236 are Disco Night kart hues.
enum
{
	NATIVE_ALPHA_COMBO_EXHAUST = 237,
	NATIVE_ALPHA_WUMPA_FRUIT = 238,
	NATIVE_ALPHA_BOOST_PAD = 239,
	NATIVE_ALPHA_GHOST = 240,
	NATIVE_ALPHA_OXIDE_BLACK = 241,
	NATIVE_ALPHA_OXIDE_GOLD = 242,
	NATIVE_ALPHA_BRIO_SCENERY = 243,
	NATIVE_ALPHA_DISCO_SCENERY = 244,
	NATIVE_ALPHA_OXIDE_PLATINUM = 245,
	NATIVE_ALPHA_OXIDE_RAINBOW = 246,
	NATIVE_ALPHA_TNT_SCENERY = 247,
	NATIVE_ALPHA_OXIDE_PLATINUM_GLOW = 248,
	NATIVE_ALPHA_OXIDE_RAINBOW_GLOW = 249,
	NATIVE_ALPHA_TIMELESS = 250,
	NATIVE_ALPHA_WIREFRAME = 251,
	NATIVE_ALPHA_TEXTURELESS = 252,
	NATIVE_ALPHA_NITRO = 253,
	NATIVE_ALPHA_NEBULA = 254,
	NATIVE_ALPHA_STOCK = 255,
};

enum { NATIVE_BOOST_PAD_TILE_SIZE = 32 };

struct NativePacketPaint
{
	u8 alpha;
	s8 phase;
};

typedef struct
{
	s16 x, y, page, clut;

	u8 u, v, bright, dither;
	u8 r, g, b, a;

	s8 tcx, tcy, sceneryPhase, wireCorner;
} GrVertex;

CTR_STATIC_ASSERT(sizeof(GrVertex) == 20);

typedef enum
{
	a_position,
	a_texcoord,
	a_color,
	a_extra,
} ShaderAttrib;

typedef enum
{
	BM_NONE,
	BM_AVERAGE,
	BM_ADD,
	BM_SUBTRACT,
	BM_ADD_QUATER_SOURCE
} BlendMode;

typedef enum
{
	TF_4_BIT,
	TF_8_BIT,
	TF_16_BIT,

	TF_32_BIT_RGBA
} TexFormat;

typedef u32 TextureID;
typedef u32 ShaderID;

#endif
