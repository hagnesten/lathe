#include "graphics/eclipsing/flakes/flakes.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "gpu/frames/frames.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void graphics::flakes_end ( gpu::device on, flake_state& state ) {

	if ( gpu::device_valid ( on ) ) {

		flake_run* runs [ 2 ] = { &state.view, &state.shadow };

		for ( flake_run* run : runs ) {

			const gpu::buffer all [ 5 ] = { run->queue, run->heads, run->found, run->args, run->indices };

			for ( gpu::buffer one : all )
				gpu::buffer_destroy ( on, one );

		}

		for ( eclipse_step& step : state.steps )
			steps_end ( step );

		gpu::buffer_destroy ( on, state.pool.chunks );
		gpu::buffer_destroy ( on, state.pool.flakes );
		gpu::buffer_destroy ( on, state.pool.corners );
		instances_drop ( on, state.memory );

	}

	state = flake_state ( );

}

void graphics::flakes_view_drop ( gpu::device on, flake_view& of ) {

	gpu::buffer_destroy ( on, of.shown );
	gpu::buffer_destroy ( on, of.told.back );
	of = flake_view ( );

}

void graphics::flakes_ball ( const float* balls, int32_t count, int32_t step, float* out ) {

	float low [ 3 ] = { };
	float high [ 3 ] = { };

	for ( int32_t i = 0; i < count; i++ ) {

		const float* one = balls + i * step;

		for ( int32_t c = 0; c < 3; c++ ) {

			low [ c ] = i == 0 ? one [ c ] - one [ 3 ] : stock::min ( low [ c ], one [ c ] - one [ 3 ] );
			high [ c ] = i == 0 ? one [ c ] + one [ 3 ] : stock::max ( high [ c ], one [ c ] + one [ 3 ] );

		}

	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = ( low [ c ] + high [ c ] ) * 0.5f;

	out [ 3 ] = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* one = balls + i * step;
		float apart = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			apart += ( one [ c ] - out [ c ] ) * ( one [ c ] - out [ c ] );

		out [ 3 ] = stock::max ( out [ 3 ], ( stock::sqrt ( apart ) + one [ 3 ] ) * 1.0001f );

	}

}

void graphics::flakes_chunks ( const models::model& from, stock::list < float >& out, flake_file& file ) {

	out.clear ( );
	file.chunks.clear ( );

	for ( const models::model_part& part : from.parts ) {

		flake_range range;

		range.first = out.count ( ) / FLAKES_CHUNK_FLOATS;

		for ( int32_t first = 0; first < part.flake_count; first += FLAKES_CHUNK ) {

			int32_t count = stock::min ( part.flake_count - first, FLAKES_CHUNK );
			const models::model_flake* flakes = from.flakes.data ( ) + part.first_flake + first;
			float balls [ FLAKES_CHUNK ] [ 3 ] [ 4 ];
			float made [ FLAKES_CHUNK_FLOATS ] = { };
			uint32_t names [ 2 ] = { static_cast < uint32_t > ( part.first_flake + first ), static_cast < uint32_t > ( count ) };

			for ( int32_t i = 0; i < count; i++ ) {

				const models::model_flake& one = flakes [ i ];

				stock::bytes_copy ( balls [ i ] [ 0 ], one.middle, 12 );
				balls [ i ] [ 0 ] [ 3 ] = stock::sqrt ( one.half [ 0 ] * one.half [ 0 ] + one.half [ 1 ] * one.half [ 1 ] + one.half [ 2 ] * one.half [ 2 ] );
				stock::bytes_copy ( balls [ i ] [ 1 ], one.own, 16 );
				stock::bytes_copy ( balls [ i ] [ 2 ], one.parent, 16 );
				made [ 12 ] = i == 0 ? one.own_error : stock::min ( made [ 12 ], one.own_error );
				made [ 13 ] = i == 0 ? one.parent_error : stock::max ( made [ 13 ], one.parent_error );

			}

			for ( int32_t b = 0; b < 3; b++ )
				flakes_ball ( balls [ 0 ] [ b ], count, 12, made + b * 4 );

			stock::bytes_copy ( made + 14, names, 8 );
			out.add ( made, FLAKES_CHUNK_FLOATS );

		}

		range.count = out.count ( ) / FLAKES_CHUNK_FLOATS - range.first;
		file.chunks.push ( range );

	}

}

bool graphics::flakes_grow ( gpu::device on, gpu::commands list, flake_pool& pool, const flake_span& more ) {

	flake_pool made;
	const int64_t sizes [ 3 ] = { FLAKES_CHUNK_FLOATS * 4, sizeof ( models::model_flake ), 4 };
	const char* const names [ 3 ] = { "groups of flakes", "flakes", "corners of flakes" };
	int64_t most = gpu::device_limits ( on ).storage_range_most;
	bool fits = ( pool.used.chunks.count + static_cast < int64_t > ( more.chunks.count ) ) * sizes [ 0 ] <= pool.chunks_room && ( pool.used.flakes.count + static_cast < int64_t > ( more.flakes.count ) ) * sizes [ 1 ] <= pool.flakes_room && ( pool.used.corners.count + static_cast < int64_t > ( more.corners.count ) ) * sizes [ 2 ] <= pool.corners_room;

	if ( fits )
		return true;

	made.spans = pool.spans;
	made.live = pool.live;

	int64_t needs [ 3 ] = { more.chunks.count, more.flakes.count, more.corners.count };

	for ( const flake_span& one : pool.spans ) {

		needs [ 0 ] += one.live ? one.chunks.count : 0;
		needs [ 1 ] += one.live ? one.flakes.count : 0;
		needs [ 2 ] += one.live ? one.corners.count : 0;

	}

	gpu::buffer* buffers [ 3 ] = { &made.chunks, &made.flakes, &made.corners };
	int64_t* rooms [ 3 ] = { &made.chunks_room, &made.flakes_room, &made.corners_room };
	const gpu::buffer before [ 3 ] = { pool.chunks, pool.flakes, pool.corners };
	bool fine = true;

	for ( int32_t i = 0; fine && i < 3; i++ )
		fine = needs [ i ] * sizes [ i ] <= most && steps_room ( on, *buffers [ i ], *rooms [ i ], needs [ i ] * sizes [ i ], GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE, names [ i ] );

	for ( flake_span& one : made.spans ) {

		if ( !one.live )
			continue;

		flake_range* ranges [ 3 ] = { &one.chunks, &one.flakes, &one.corners };
		flake_range* used [ 3 ] = { &made.used.chunks, &made.used.flakes, &made.used.corners };

		for ( int32_t i = 0; fine && i < 3; i++ ) {

			fine = gpu::copy_buffer ( list, before [ i ], ranges [ i ]->first * sizes [ i ], *buffers [ i ], used [ i ]->count * sizes [ i ], ranges [ i ]->count * sizes [ i ] );
			ranges [ i ]->first = used [ i ]->count;
			used [ i ]->count += ranges [ i ]->count;

		}

	}

	for ( int32_t i = 0; i < 3; i++ )
		gpu::buffer_destroy ( on, fine ? before [ i ] : *buffers [ i ] );

	if ( fine )
		pool = stock::move ( made );

	return fine;

}

void graphics::flakes_put ( mesh_drawer& drawer, gpu::commands list, mesh_model_slot& one ) {

	flake_pool& pool = drawer.eclipse.flakes.pool;
	stock::list < float > chunks;
	flake_span span;

	if ( one.data.flakes.empty ( ) )
		return;

	if ( !sifting_usable ( drawer.on ) ) {

		notes_say ( drawer.said, stock::writer ( ).add ( one.path.get ( ) ).add ( ": this graphics card cannot draw flakes, so the model shows its usual detail levels" ).take ( ) );

		return;

	}

	flakes_chunks ( one.data, chunks, one.flaked );
	span.chunks.count = chunks.count ( ) / FLAKES_CHUNK_FLOATS;
	span.flakes.count = one.data.flakes.count ( );
	span.corners.count = one.data.flake_indices.count ( );
	span.live = true;

	bool fine = flakes_grow ( drawer.on, list, pool, span );

	span.chunks.first = pool.used.chunks.count;
	span.flakes.first = pool.used.flakes.count;
	span.corners.first = pool.used.corners.count;
	fine = fine && gpu::upload_to_buffer ( list, pool.chunks, static_cast < int64_t > ( span.chunks.first ) * FLAKES_CHUNK_FLOATS * 4, chunks.data ( ), static_cast < int64_t > ( chunks.count ( ) ) * 4 );
	fine = fine && gpu::upload_to_buffer ( list, pool.flakes, static_cast < int64_t > ( span.flakes.first ) * static_cast < int64_t > ( sizeof ( models::model_flake ) ), one.data.flakes.data ( ), static_cast < int64_t > ( span.flakes.count ) * static_cast < int64_t > ( sizeof ( models::model_flake ) ) );
	fine = fine && gpu::upload_to_buffer ( list, pool.corners, static_cast < int64_t > ( span.corners.first ) * 4, one.data.flake_indices.data ( ), static_cast < int64_t > ( span.corners.count ) * 4 );

	if ( !fine ) {

		notes_say ( drawer.said, stock::writer ( ).add ( one.path.get ( ) ).add ( ": there is no room for its flakes, so the model shows its usual detail levels" ).take ( ) );

		return;

	}

	pool.used.chunks.count += span.chunks.count;
	pool.used.flakes.count += span.flakes.count;
	pool.used.corners.count += span.corners.count;
	pool.live++;

	for ( int32_t i = 0; i < pool.spans.count ( ) && one.flaked.span < 0; i++ )
		if ( !pool.spans [ i ].live )
			one.flaked.span = i;

	if ( one.flaked.span < 0 ) {

		one.flaked.span = pool.spans.count ( );
		pool.spans.push ( span );

	}

	pool.spans [ one.flaked.span ] = span;

}

void graphics::flakes_drop ( mesh_drawer& drawer, mesh_model_slot& one ) {

	flake_pool& pool = drawer.eclipse.flakes.pool;

	if ( one.flaked.span < 0 || one.flaked.span >= pool.spans.count ( ) || !pool.spans [ one.flaked.span ].live )
		return;

	pool.spans [ one.flaked.span ].live = false;
	pool.live--;
	one.flaked = flake_file ( );

	if ( pool.live == 0 )
		pool.used = flake_span ( );

}

bool graphics::flakes_ready ( mesh_drawer& drawer ) {

	flake_state& state = drawer.eclipse.flakes;

	if ( state.pool.live == 0 || state.failed || !drawer.rules.wants ( cull_rule::CARD ) || !drawer.rules.wants ( cull_rule::FLAKES ) )
		return false;

	if ( state.begun )
		return true;

	state.memory.name = "flaked things";
	state.memory.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_VERTEX;
	state.memory.alignment = stock::max < int64_t > ( gpu::device_limits ( drawer.on ).storage_offset_alignment, 16 );
	state.failed = !chipping_begin ( state.steps, drawer.on, state.problem );
	state.begun = !state.failed;

	if ( state.failed )
		notes_say ( drawer.said, stock::writer ( ).add ( "flakes cannot be drawn: " ).add ( state.problem ).take ( ) );

	return state.begun;

}

void graphics::flakes_open ( mesh_drawer& drawer, flake_run& run, flake_way way ) {

	flake_state& state = drawer.eclipse.flakes;

	run.draws.clear ( );
	run.rows.clear ( );
	run.chunks = 0;
	run.shown = 0;
	run.taken = 0;
	run.triangles = 0;
	state.way = way;
	state.into = &run;

}

void graphics::flakes_close ( mesh_drawer& drawer ) {

	drawer.eclipse.flakes.way = flake_way::NONE;
	drawer.eclipse.flakes.into = nullptr;

}

bool graphics::flakes_take ( mesh_drawer& drawer, const mesh_item& item, const mesh_model_slot& file, const repeat_draw& made, bool blows, bool& skipped ) {

	flake_state& state = drawer.eclipse.flakes;
	const models::model_part& part = file.parts [ made.part ];

	skipped = state.way == flake_way::ONLY;

	if ( state.way == flake_way::NONE || part.flake_count <= 0 || file.flaked.span < 0 || made.shifted || blows || item.liquid || state.into->shown + part.flake_count > FLAKES_SHOWN_MOST || state.into->taken >= FLAKES_DRAWS_MOST )
		return false;

	const flake_span& span = state.pool.spans [ file.flaked.span ];
	const flake_range& chunks = file.flaked.chunks [ made.part ];
	const float* model = made.made.model;
	flake_row row;
	float whole = 0.0f;
	float bent = 0.0f;

	for ( int32_t a = 0; a < 3; a++ ) {

		const float* axis = model + a * 4;
		const float* other = model + ( a + 1 ) % 3 * 4;
		float wide = axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ];

		row.wide [ 0 ] = stock::max ( row.wide [ 0 ], stock::sqrt ( wide ) );
		whole += wide;
		bent = stock::max ( bent, stock::abs ( axis [ 0 ] * other [ 0 ] + axis [ 1 ] * other [ 1 ] + axis [ 2 ] * other [ 2 ] ) );

		for ( int32_t c = 0; c < 3; c++ )
			row.rows [ c ] [ a ] = axis [ c ];

		row.rows [ a ] [ 3 ] = model [ 12 + a ];

	}

	if ( row.wide [ 0 ] <= 0.0f )
		return false;

	row.wide [ 1 ] = bent > whole * 0.00001f ? stock::sqrt ( whole ) : row.wide [ 0 ] * 1.0001f;
	row.about [ 0 ] = static_cast < uint32_t > ( span.chunks.first + chunks.first );
	row.about [ 2 ] = static_cast < uint32_t > ( span.flakes.first );
	row.about [ 3 ] = static_cast < uint32_t > ( span.corners.first );
	row.more [ 0 ] = static_cast < uint32_t > ( state.into->chunks );
	row.more [ 1 ] = static_cast < uint32_t > ( state.into->shown - part.first_flake );
	state.into->chunks += chunks.count;
	state.into->shown += part.flake_count;
	state.into->taken++;
	skipped = false;

	if ( state.way == flake_way::REST )
		return true;

	state.into->triangles += part.index_count / 3;
	state.into->rows.push ( row );
	state.into->draws.push ( made );
	state.into->draws [ state.into->draws.count ( ) - 1 ].made.lit [ 1 ] = 0.0f;

	return true;

}

bool graphics::flakes_send ( mesh_drawer& drawer, const void* data, int64_t bytes, eclipse_bound& into ) {

	int64_t offset = 0;
	uint8_t* room = instances_take ( drawer.on, drawer.eclipse.flakes.memory, bytes, offset );

	if ( !room )
		return false;

	stock::bytes_copy ( room, data, bytes );
	into.data = drawer.eclipse.flakes.memory.buffer;
	into.offset = offset;
	into.size = bytes;

	return true;

}

bool graphics::flakes_lay ( mesh_drawer& drawer, gpu::commands list, flake_run& run, const mesh_item* items, const detail_view& lens, const sift_look& look, const pyramid_picture* pyramid, int32_t most ) {

	int32_t draws = run.draws.count ( );
	int32_t triangles = static_cast < int32_t > ( stock::min < int64_t > ( run.triangles, most ) );
	stock::list < mesh_instance > made;
	stock::list < uint32_t > args;
	uint32_t heads [ FLAKES_HEADS ] = { };
	sift_knobs knobs;

	run.walls.clear ( );

	for ( int32_t d = 0; d < draws; d++ ) {

		bool wall = bodies_wall ( drawer, items, run.draws [ d ] );

		run.walls.push ( wall );
		run.rows [ d ].about [ 1 ] = wall ? 1u : 0u;
		made.push ( run.draws [ d ].made );

	}

	for ( int32_t d = 0; d < draws * 2; d++ ) {

		const uint32_t one [ SIFT_ARGS_BYTES / 4 ] = { 0u, 1u, 0u, 0u, static_cast < uint32_t > ( d % draws ) };

		args.add ( one, SIFT_ARGS_BYTES / 4 );

	}

	run.room = triangles * 3;
	run.seen = stock::min ( run.shown, triangles / FLAKES_SEEN_LEAST + draws * 2 );
	run.over = run.triangles > most;
	run.looked = false;
	sifting_knobs ( look, pyramid, knobs );
	stock::bytes_copy ( run.push.deep, lens.deep, 16 );
	run.push.lens [ 0 ] = lens.deeper;
	run.push.lens [ 1 ] = lens.allowed;
	run.push.lens [ 2 ] = run.over ? FLAKES_COARSEST : 1.001f;
	run.push.lens [ 3 ] = 1.0f;

	if ( run.over && lens.allowed <= 0.0f ) {

		detail_view finest;

		details_view ( look.matrix, look.pixels_high, FLAKES_FINEST, 0.0f, finest );
		run.push.lens [ 1 ] = finest.allowed;
		run.push.lens [ 3 ] = 0.0f;

	}

	run.push.part [ 0 ] = static_cast < uint32_t > ( draws );
	run.push.part [ 1 ] = static_cast < uint32_t > ( run.chunks );
	run.push.part [ 3 ] = static_cast < uint32_t > ( run.room );
	run.push.room [ 0 ] = static_cast < uint32_t > ( run.seen );
	heads [ 8 ] = stock::float_bits ( 1.0f );

	bool fine = steps_room ( drawer.on, run.queue, run.queue_room, static_cast < int64_t > ( run.chunks ) * 16, GPU_BUFFER_STORAGE, "groups of flakes in view" ) && steps_room ( drawer.on, run.heads, run.heads_room, sizeof ( heads ), GPU_BUFFER_STORAGE | GPU_BUFFER_INDIRECT | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE, "flake counts" );

	fine = fine && steps_room ( drawer.on, run.found, run.found_room, static_cast < int64_t > ( run.seen ) * 16, GPU_BUFFER_STORAGE, "flakes in view" ) && steps_room ( drawer.on, run.args, run.args_room, static_cast < int64_t > ( args.count ( ) ) * 4, GPU_BUFFER_STORAGE | GPU_BUFFER_INDIRECT | GPU_BUFFER_COPY_TARGET, "flake draws" );
	fine = fine && steps_room ( drawer.on, run.indices, run.indices_room, static_cast < int64_t > ( run.room ) * 4, GPU_BUFFER_STORAGE | GPU_BUFFER_INDEX, "flake indices" );
	fine = fine && flakes_send ( drawer, run.rows.data ( ), static_cast < int64_t > ( draws ) * static_cast < int64_t > ( sizeof ( flake_row ) ), run.rows_from ) && flakes_send ( drawer, made.data ( ), static_cast < int64_t > ( draws ) * MESH_INSTANCE_BYTES, run.made_from ) && flakes_send ( drawer, &knobs, sizeof ( knobs ), run.knobs_from );
	fine = fine && gpu::upload_to_buffer ( list, run.args, 0, args.data ( ), static_cast < int64_t > ( args.count ( ) ) * 4 );

	return fine && gpu::upload_to_buffer ( list, run.heads, 0, heads, sizeof ( heads ) );

}

bool graphics::flakes_step ( flake_state& state, gpu::commands list, flake_run& run, chip_step step, const pyramid_picture* pyramid, gpu::buffer shown ) {

	const flake_pool& pool = state.pool;
	eclipse_step& with = state.steps [ static_cast < int32_t > ( step ) ];
	eclipse_bound bound [ ECLIPSE_SLOTS ];

	switch ( step ) {

		case chip_step::LOOK:

			bound [ 0 ] = run.rows_from;
			bound [ 1 ] = run.knobs_from;
			bound [ 2 ].data = pool.chunks;
			bound [ 3 ].data = run.queue;
			bound [ 4 ].data = run.heads;

			return steps_run ( with, list, bound, &run.push, steps_groups ( run.chunks, 64 ) );

		case chip_step::TALLY:
		case chip_step::PICK:

			bound [ 0 ] = run.rows_from;
			bound [ 1 ] = run.knobs_from;
			bound [ 2 ].data = pool.flakes;
			bound [ 3 ].data = run.queue;
			bound [ 4 ].data = run.heads;
			bound [ 5 ].data = shown.value ? shown : run.found;
			bound [ 6 ].data = run.found;
			bound [ 7 ].data = run.args;
			bound [ 8 ].data = pyramid ? pyramid->cells : pool.corners;

			return steps_run_from ( with, list, bound, &run.push, run.heads, 0 );

		case chip_step::WRITE:

			bound [ 0 ] = run.rows_from;
			bound [ 1 ].data = pool.flakes;
			bound [ 2 ].data = pool.corners;
			bound [ 3 ].data = run.heads;
			bound [ 4 ].data = run.found;
			bound [ 5 ].data = run.args;
			bound [ 6 ].data = run.indices;

			return steps_run_from ( with, list, bound, &run.push, run.heads, 16 );

		default:

			bound [ 0 ].data = run.heads;
			bound [ 1 ].data = run.args;

			return steps_run ( with, list, bound, &run.push, 1 );

	}

}

bool graphics::flakes_pick ( flake_state& state, gpu::commands list, flake_run& run, const pyramid_picture* pyramid, gpu::buffer shown, uint32_t flags, int32_t part ) {

	bool fine = true;

	run.push.part [ 2 ] = flags;
	run.push.room [ 1 ] = static_cast < uint32_t > ( part );

	if ( !run.looked )
		fine = flakes_step ( state, list, run, chip_step::LOOK, pyramid, shown ) && flakes_step ( state, list, run, chip_step::FOLD, pyramid, shown ) && ( !run.over || ( flakes_step ( state, list, run, chip_step::TALLY, pyramid, shown ) && flakes_step ( state, list, run, chip_step::SETTLE, pyramid, shown ) ) );

	run.looked = true;

	return fine && flakes_step ( state, list, run, chip_step::PICK, pyramid, shown ) && flakes_step ( state, list, run, chip_step::LAY, pyramid, shown ) && flakes_step ( state, list, run, chip_step::WRITE, pyramid, shown );

}

bool graphics::flakes_view_ready ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, const sift_look& look, const pyramid_picture* pyramid, flake_view& into ) {

	flake_run& run = drawer.eclipse.flakes.view;
	int64_t before = into.shown_room;

	into.drawn = false;

	if ( run.draws.empty ( ) )
		return true;

	bool fine = steps_room ( drawer.on, into.shown, into.shown_room, static_cast < int64_t > ( run.shown ) * 4, GPU_BUFFER_STORAGE, "flakes seen last" ) && flakes_lay ( drawer, list, run, items, drawer.details, look, pyramid, FLAKES_TRIANGLES_MOST );

	into.fresh = into.fresh || before != into.shown_room;
	into.drawn = fine;

	return fine;

}

bool graphics::flakes_first ( mesh_drawer& drawer, gpu::commands list, flake_view& into ) {

	return !into.drawn || flakes_pick ( drawer.eclipse.flakes, list, drawer.eclipse.flakes.view, nullptr, into.shown, 1u | ( into.fresh ? 2u : 0u ) | 4u, 0 );

}

bool graphics::flakes_second ( mesh_drawer& drawer, gpu::commands list, const pyramid_picture* pyramid, bool hides, flake_view& into ) {

	if ( !into.drawn )
		return true;

	bool fine = flakes_pick ( drawer.eclipse.flakes, list, drawer.eclipse.flakes.view, pyramid, into.shown, ( into.fresh ? 2u : 0u ) | ( hides ? 4u : 0u ) | 8u, 1 );

	into.fresh = false;

	return fine && flakes_ask ( drawer.on, list, drawer.eclipse.flakes.view, into.told );

}

bool graphics::flakes_run ( const mesh_drawer& drawer, gpu::commands list, const flake_run& run, int32_t part, int32_t first, int32_t count ) {

	bool many = gpu::device_features ( drawer.on ).multi_draw_indirect;
	int64_t at = static_cast < int64_t > ( part ) * run.draws.count ( ) + first;
	bool fine = true;

	for ( int32_t d = 0; fine && d < ( many ? 1 : count ); d++ )
		fine = gpu::draw_indirect ( list, run.args, ( at + d ) * SIFT_ARGS_BYTES, many ? count : 1, SIFT_ARGS_BYTES, true );

	return fine;

}

bool graphics::flakes_deepen ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t samples, int32_t part ) {

	const flake_run& run = drawer.eclipse.flakes.view;
	gpu::pipeline deep = sampling_take ( drawer.on, drawer.eclipse.bodies.deep, samples );
	bool fine = deep.value && gpu::pipeline_set ( list, deep ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 2, meshes_plain_set ( drawer, false ) ) && gpu::vertices_set ( list, 1, run.made_from.data, run.made_from.offset ) && gpu::indices_set ( list, run.indices, 0, true );

	for ( int32_t d = 0, end = 0; fine && d < run.draws.count ( ); d = end ) {

		end = d + 1;

		if ( !run.walls [ d ] )
			continue;

		while ( end < run.draws.count ( ) && run.walls [ end ] && run.draws [ end ].slot == run.draws [ d ].slot )
			end++;

		fine = gpu::vertices_set ( list, 0, run.draws [ d ].points, run.draws [ d ].points_at ) && flakes_run ( drawer, list, run, part, d, end - d );

	}

	return fine;

}

bool graphics::flakes_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, flake_run& run, bool casters_only ) {

	bool fine = run.draws.empty ( ) || gpu::indices_set ( list, run.indices, 0, true );

	for ( int32_t d = 0, end = 0; fine && d < run.draws.count ( ); d = end ) {

		const repeat_draw& first = run.draws [ d ];

		end = d + 1;

		while ( end < run.draws.count ( ) && run.draws [ end ].slot == first.slot && run.draws [ end ].paint == first.paint && run.draws [ end ].thin == first.thin && run.draws [ end ].look.value == first.look.value && items [ run.draws [ end ].item ].material == items [ first.item ].material )
			end++;

		fine = ( casters_only ? holes_use ( drawer, list, items [ first.item ].material, hole_kind::MESH ) : meshes_part_paint ( drawer, list, items [ first.item ], first.thin ) ) && gpu::bind_set_use ( list, 2, first.look ) && gpu::vertices_set ( list, 0, first.points, first.points_at ) && gpu::vertices_set ( list, 1, run.made_from.data, run.made_from.offset );
		fine = fine && ( casters_only || flakes_run ( drawer, list, run, 0, d, end - d ) ) && flakes_run ( drawer, list, run, 1, d, end - d );
		drawer.draws++;

	}

	return fine;

}

bool graphics::flakes_shadow ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, int32_t size, const mesh_item* items, int32_t count ) {

	flake_state& state = drawer.eclipse.flakes;
	const float nowhere [ 4 ] = { };
	const double middle [ 3 ] = { };
	sift_look look;
	bool fine = true;

	flakes_open ( drawer, state.shadow, flake_way::ONLY );
	drawer.repeats.draws.clear ( );
	batches_cut ( matrix, eye ? eye : nowhere, static_cast < float > ( size ), drawer.repeats.cut );
	details_view ( matrix, static_cast < float > ( size ), drawer.detail.error > 0.0f ? DETAILS_SHADOW_TEXELS : 0.0f, drawer.detail.fade, drawer.details );

	int32_t hidden = drawer.repeats.hidden;

	for ( int32_t i = 0, slot = -1; fine && i < count; i++ )
		if ( modeling_here ( drawer, items [ i ], true, MESH_BLEND_OPAQUE, slot ) && drawer.files [ slot ].flaked.span >= 0 )
			fine = repeats_gather ( drawer, items, i, slot, true );

	drawer.repeats.hidden = hidden;
	flakes_close ( drawer );

	if ( !fine || state.shadow.draws.empty ( ) )
		return fine;

	look.matrix = matrix;
	look.eye = eye ? eye : nowhere;
	look.origin = middle;
	look.pixels_high = static_cast < float > ( size );
	look.width = size;
	look.height = size;

	return flakes_lay ( drawer, list, state.shadow, items, drawer.details, look, nullptr, FLAKES_TRIANGLES_SHADOW ) && flakes_pick ( state, list, state.shadow, nullptr, gpu::buffer ( ), 0u, 1 );

}

bool graphics::flakes_ask ( gpu::device on, gpu::commands list, const flake_run& run, flake_told& told ) {

	if ( told.waiting ) {

		if ( gpu::frame_number ( on ) <= told.asked + GPU_FRAMES_IN_FLIGHT )
			return true;

		gpu::read ( on, told.back, 0, 0, told.counts, sizeof ( told.counts ) );
		told.waiting = false;

	}

	if ( !told.back.value ) {

		gpu::buffer_desc desc;

		desc.size = FLAKES_HEADS * 4;
		desc.uses = GPU_BUFFER_COPY_TARGET;
		desc.memory = gpu::memory_kind::READBACK;
		desc.name = "flake counts read";
		told.back = gpu::buffer_make ( on, desc );

	}

	told.asked = gpu::frame_number ( on );
	told.waiting = told.back.value && gpu::copy_buffer ( list, run.heads, 0, told.back, 0, FLAKES_HEADS * 4 );

	return true;

}

void graphics::flakes_count ( mesh_drawer& drawer, const flake_told& told ) {

	const uint32_t* counts = told.counts + FLAKES_COUNTS_AT;
	int64_t* left = drawer.eclipse.left;
	uint32_t whole = counts [ static_cast < int32_t > ( flake_count::WHOLE ) ];

	left [ static_cast < int32_t > ( tools::profile_left::FLAKES ) ] += whole;
	left [ static_cast < int32_t > ( tools::profile_left::FLAKES_LEFT ) ] += whole - counts [ static_cast < int32_t > ( flake_count::DRAWN ) ];
	left [ static_cast < int32_t > ( tools::profile_left::SPARED ) ] += counts [ static_cast < int32_t > ( flake_count::SPARED ) ];
	drawer.eclipse.triangles += counts [ static_cast < int32_t > ( flake_count::TRIANGLES ) ] + counts [ static_cast < int32_t > ( flake_count::DEEP ) ];

}