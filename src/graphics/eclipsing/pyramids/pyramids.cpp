#include "graphics/eclipsing/pyramids/pyramids.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool graphics::pyramids_begin ( pyramid_state& state, gpu::device on, stock::text& problem ) {

	const char* const firsts [ 2 ] = { "pyramid_depth", "pyramid_cells" };
	const char* const halves [ 1 ] = { "pyramid_cells" };
	const char* const knobs =
		"[draw] uniform pyramid_knobs {\n"
		"\tuint4 from;\n"
		"\tuint4 to;\n"
		"}\n"
		"\n"
		"[pass] rw_buffer < float > pyramid_cells;\n"
		"\n";

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::text source = stock::writer ( ).add ( knobs ).add ( i == 0 ? "[pass] texture2d pyramid_depth;\n" : "[pass] texture2d_samples pyramid_depth;\n" ).add (
			"\n"
			"compute ( 8, 8, 1 ) void pyramid_first ( uint3 thread : thread_id ) {\n"
			"\tif ( thread.x >= pyramid_knobs.to.y || thread.y >= pyramid_knobs.to.z )\n"
			"\t\treturn;\n"
			"\tint2 last = int2 ( pyramid_knobs.from.xy ) - int2 ( 1, 1 );\n"
			"\tfloat far = 1.0;\n"
			"\tfor ( int y = 0; y < 4; y++ )\n"
			"\t\tfor ( int x = 0; x < 4; x++ )\n"
			"\t\t\tfor ( int s = 0; s < int ( pyramid_knobs.from.z ); s++ )\n"
			"\t\t\t\tfar = min ( far, load ( pyramid_depth, min ( int2 ( thread.xy ) * 4 + int2 ( x, y ), last ), s ).r );\n"
			"\tpyramid_cells [ thread.y * pyramid_knobs.to.y + thread.x ] = far;\n"
			"}\n" ).take ( );

		if ( !steps_begin ( state.first [ i ], on, source.get ( ), "pyramid_first", firsts, 2, PYRAMID_KNOBS, problem ) )
			return false;

	}

	stock::text source = stock::writer ( ).add ( knobs ).add (
		"compute ( 8, 8, 1 ) void pyramid_half ( uint3 thread : thread_id ) {\n"
		"\tif ( thread.x >= pyramid_knobs.to.y || thread.y >= pyramid_knobs.to.z )\n"
		"\t\treturn;\n"
		"\tuint2 last = pyramid_knobs.from.yz - uint2 ( 1u, 1u );\n"
		"\tuint2 low = min ( thread.xy * 2u, last );\n"
		"\tuint2 high = min ( thread.xy * 2u + uint2 ( 1u, 1u ), last );\n"
		"\tuint upper = pyramid_knobs.from.x + low.y * pyramid_knobs.from.y;\n"
		"\tuint lower = pyramid_knobs.from.x + high.y * pyramid_knobs.from.y;\n"
		"\tpyramid_cells [ pyramid_knobs.to.x + thread.y * pyramid_knobs.to.y + thread.x ] = min ( min ( pyramid_cells [ upper + low.x ], pyramid_cells [ upper + high.x ] ), min ( pyramid_cells [ lower + low.x ], pyramid_cells [ lower + high.x ] ) );\n"
		"}\n" ).take ( );

	return steps_begin ( state.half, on, source.get ( ), "pyramid_half", halves, 1, PYRAMID_KNOBS, problem );

}

void graphics::pyramids_end ( pyramid_state& state ) {

	steps_end ( state.first [ 0 ] );
	steps_end ( state.first [ 1 ] );
	steps_end ( state.half );

}

void graphics::pyramids_lay ( pyramid_picture& of, int32_t width, int32_t height ) {

	int32_t wide = steps_groups ( width, PYRAMID_TILE );
	int32_t tall = steps_groups ( height, PYRAMID_TILE );

	of.width = width;
	of.height = height;
	of.levels = 0;
	of.total = 0;

	while ( of.levels < PYRAMID_LEVELS_MOST ) {

		of.wide [ of.levels ] = wide;
		of.tall [ of.levels ] = tall;
		of.from [ of.levels++ ] = of.total;
		of.total += wide * tall;

		if ( wide == 1 && tall == 1 )
			break;

		wide = ( wide + 1 ) / 2;
		tall = ( tall + 1 ) / 2;

	}

}

void graphics::pyramids_drop ( gpu::device on, pyramid_picture& of ) {

	gpu::buffer_destroy ( on, of.cells );
	of = pyramid_picture ( );

}

bool graphics::pyramids_build ( pyramid_state& state, gpu::commands list, gpu::texture depth, int32_t width, int32_t height, int32_t samples, pyramid_picture& into ) {

	if ( into.width != width || into.height != height )
		pyramids_lay ( into, width, height );

	if ( !steps_room ( state.half.on, into.cells, into.room, static_cast < int64_t > ( into.total ) * 4, GPU_BUFFER_STORAGE, "depth pyramid" ) )
		return false;

	eclipse_bound bound [ 2 ];
	eclipse_step& first = state.first [ samples > 1 ? 1 : 0 ];
	uint32_t knobs [ PYRAMID_KNOBS / 4 ] = { static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), static_cast < uint32_t > ( stock::max ( samples, 1 ) ), 0, 0, static_cast < uint32_t > ( into.wide [ 0 ] ), static_cast < uint32_t > ( into.tall [ 0 ] ), 0 };

	bound [ 0 ].picture = depth;
	bound [ 1 ].data = into.cells;

	bool fine = steps_run ( first, list, bound, knobs, steps_groups ( into.wide [ 0 ], PYRAMID_GROUP ), steps_groups ( into.tall [ 0 ], PYRAMID_GROUP ) );

	for ( int32_t level = 1; fine && level < into.levels; level++ ) {

		for ( int32_t i = 0; i < 2; i++ ) {

			knobs [ i * 4 ] = static_cast < uint32_t > ( into.from [ level - 1 + i ] );
			knobs [ i * 4 + 1 ] = static_cast < uint32_t > ( into.wide [ level - 1 + i ] );
			knobs [ i * 4 + 2 ] = static_cast < uint32_t > ( into.tall [ level - 1 + i ] );

		}

		fine = steps_run ( state.half, list, bound + 1, knobs, steps_groups ( into.wide [ level ], PYRAMID_GROUP ), steps_groups ( into.tall [ level ], PYRAMID_GROUP ) );

	}

	return fine;

}