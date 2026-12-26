#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/eclipsing/sifting/sifting.h"
#include "graphics/eclipsing/steps/steps.h"
#include "graphics/sampling/sampling.h"
#include "graphics/standing/standing.h"

#define LEDGERS_TILE 8
#define LEDGERS_KNOBS 16
#define LEDGERS_SLOTS 5
#define LEDGERS_HEAD 4

#define LEDGERS_CORNERS_CODE \
	"[draw] buffer < float > ledger_points;\n" \
	"[draw] buffer < uint > ledger_corners;\n" \
	"\n" \
	"standing_point ledger_point ( uint which ) {\n" \
	"\tstanding_point out;\n" \
	"\tuint at = which * 14u;\n" \
	"\tout.position = float3 ( ledger_points [ at ], ledger_points [ at + 1u ], ledger_points [ at + 2u ] );\n" \
	"\tout.normal = float3 ( ledger_points [ at + 3u ], ledger_points [ at + 4u ], ledger_points [ at + 5u ] );\n" \
	"\tout.uv = float2 ( ledger_points [ at + 6u ], ledger_points [ at + 7u ] );\n" \
	"\tout.tangent = float4 ( ledger_points [ at + 8u ], ledger_points [ at + 9u ], ledger_points [ at + 10u ], ledger_points [ at + 11u ] );\n" \
	"\treturn out;\n" \
	"}\n" \
	"\n"

#define LEDGERS_KINDS_CODE \
	"float2 ledger_at ( uint2 at, uint which ) {\n" \
	"\tuint2 size = uint2 ( size ( ledger_seen ).xy );\n" \
	"\tif ( at.x >= size.x || at.y >= size.y )\n" \
	"\t\treturn float2 ( 0.0 );\n" \
	"\treturn load ( ledger_seen, int2 ( at ), int ( which ) ).xy;\n" \
	"}\n" \
	"\n" \
	"float3 ledger_seek ( uint2 at, uint wanted ) {\n" \
	"\tfloat2 found [ 32 ];\n" \
	"\tuint count = 0u;\n" \
	"\tuint samples = ledger_samples ( );\n" \
	"\tfor ( uint i = 0u; i < 4u * samples; i++ ) {\n" \
	"\t\tfloat2 here = ledger_at ( at + uint2 ( ( i / samples ) & 1u, ( i / samples ) >> 1u ), i % samples );\n" \
	"\t\tbool fresh = here.x > 0.0;\n" \
	"\t\tfor ( uint k = 0u; k < count && fresh; k++ )\n" \
	"\t\t\tfresh = found [ k ].x != here.x || found [ k ].y != here.y;\n" \
	"\t\tif ( fresh ) {\n" \
	"\t\t\tif ( count == wanted )\n" \
	"\t\t\t\treturn float3 ( here, 0.0 );\n" \
	"\t\t\tfound [ count ] = here;\n" \
	"\t\t\tcount++;\n" \
	"\t\t}\n" \
	"\t}\n" \
	"\treturn float3 ( 0.0, 0.0, float ( count ) );\n" \
	"}\n" \
	"\n" \
	"float2 ledger_kind ( uint2 at, uint wanted ) {\n" \
	"\treturn ledger_seek ( at, wanted ).xy;\n" \
	"}\n" \
	"\n" \
	"uint ledger_kinds ( uint2 at ) {\n" \
	"\treturn uint ( ledger_seek ( at, 64u ).z );\n" \
	"}\n" \
	"\n"

namespace graphics {

	struct mesh_drawer;

	struct ledger_way {

		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layout;
		eclipse_step sort;
		sampled_pipeline shade;
		int32_t slots [ LEDGERS_SLOTS ] = { };
		bool begun = false;

	};

	struct ledger_state {

		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		sampled_pipeline write;
		int32_t slots [ LEDGERS_SLOTS ] = { };
		ledger_way ways [ 2 ];
		stock::text problem;
		bool begun = false;

	};

	struct ledger_view {

		gpu::texture seen;
		gpu::buffer tiles;
		int64_t room = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 0;
		gpu::buffer back;
		uint64_t asked = 0;
		uint32_t shaded = 0;
		bool waiting = false;
		bool told = false;

	};

	bool ledgers_begin ( mesh_drawer& drawer );

	bool ledgers_way ( mesh_drawer& drawer, int32_t which );

	void ledgers_end ( gpu::device on, ledger_state& state );

	void ledgers_drop ( gpu::device on, ledger_view& of );

	bool ledgers_make ( gpu::device on, ledger_view& of, int32_t width, int32_t height, int32_t samples );

	gpu::bind_set ledgers_set ( const mesh_drawer& drawer, const standing_store& store, gpu::bind_layout layout, const int32_t* slots, const ledger_view* seen );

	bool ledgers_wanted ( mesh_drawer& drawer, const sift_table& table );

	bool ledgers_fill ( mesh_drawer& drawer, gpu::commands list, const sift_view& from, const standing_view& kept, const standing_store& store, const float* constants, gpu::texture depth, int32_t width, int32_t height, int32_t samples, ledger_view& into );

	bool ledgers_draw ( mesh_drawer& drawer, gpu::commands list, const ledger_view& from, const standing_view& kept, const standing_store& store, const float* constants );

	void ledgers_count ( mesh_drawer& drawer, gpu::commands list, ledger_view& of );

	extern const char* const ledgers_write_source;

	extern const char* const ledgers_sort_source;

	extern const char* const ledgers_shade_source;

}