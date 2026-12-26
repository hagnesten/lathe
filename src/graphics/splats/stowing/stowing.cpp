#include "graphics/splats/stowing/stowing.h"
#include "graphics/meshes/meshes.h"
#include "graphics/splats/laying/laying.h"
#include "graphics/splats/ordering/ordering.h"
#include "gpu/frames/frames.h"
#include "models/splats/opening/opening.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

graphics::splat_file* graphics::stowing_find ( splat_state& state, stock::name path ) {

	for ( splat_file* one : state.files )
		if ( one->path == path )
			return one;

	return nullptr;

}

bool graphics::stowing_apart ( const mesh_drawer& drawer ) {

	return drawer.priming && !drawer.patient;

}

void graphics::stowing_ask ( mesh_drawer& drawer, stock::name path ) {

	if ( path.empty ( ) )
		return;

	if ( !drawer.splats )
		drawer.splats = stock::create < splat_state > ( stock::memory_tag::ASSETS );

	splat_state& state = *drawer.splats;
	splat_file* found = stowing_find ( state, path );

	if ( found ) {

		found->used = state.turn;

		return;

	}

	splat_file* made = stock::create < splat_file > ( stock::memory_tag::ASSETS );

	made->path = path;
	made->full = meshes_path ( drawer, stock::text ( path.get ( ) ) );
	made->used = state.turn;

	if ( !stowing_apart ( drawer ) ) {

		stowing_load ( *made );
		state.files.push ( made );

		return;

	}

	if ( !state.running ) {

		os::thread_settings how;

		how.name = "lathe splats";
		how.priority = os::thread_priority::LOW;
		state.running = state.thread.start ( stowing_work, &state, how );

	}

	if ( !state.running )
		stowing_load ( *made );

	os::lock_hold held ( state.guard );

	state.files.push ( made );
	state.work.wake_all ( );

}

void graphics::stowing_load ( splat_file& one ) {

	tools::mark_scope loading ( tools::marks_text ( one.full ), tools::mark_group::LOAD );
	stock::text why;

	one.places.clear ( );
	one.count = 0;

	if ( !models::splats_load ( one.full, one.cloud, why ) ) {

		one.problem = stock::writer ( ).add ( stock::path_name ( one.full ) ).add ( ": " ).add ( why ).take ( );
		one.step = splat_step::FAILED;

		return;

	}

	one.count = one.cloud.dots.count ( );

	if ( one.cloud.kind == models::cloud_kind::SPLATS ) {

		one.places.resize ( one.count * 3 );

		for ( int32_t i = 0; i < one.count; i++ )
			stock::bytes_copy ( one.places.data ( ) + i * 3ll, one.cloud.dots [ i ].place, 12 );

	}

	one.problem = stock::text ( );
	one.step = splat_step::READ;

}

bool graphics::stowing_upload ( mesh_drawer& drawer, gpu::commands list ) {

	if ( !drawer.splats )
		return true;

	splat_state& state = *drawer.splats;
	os::lock_hold held ( state.guard );

	state.turn++;

	for ( int32_t i = state.files.count ( ) - 1; i >= 0; i-- ) {

		splat_file& one = *state.files [ i ];

		if ( state.turn - one.used > STOWING_REST || ( one.again && one.step != splat_step::ASKED ) ) {

			bool again = one.again && state.turn - one.used <= STOWING_REST;

			stowing_rest ( state, one );
			stowing_drop ( drawer, one );

			if ( !again ) {

				stock::destroy ( state.files [ i ] );
				state.files.remove ( i );

				continue;

			}

			one.again = false;
			one.step = splat_step::ASKED;

			if ( stowing_apart ( drawer ) && state.running )
				state.work.wake_all ( );
			else
				stowing_load ( one );

		}

		if ( one.step == splat_step::FAILED && !one.problem.empty ( ) ) {

			notes_say ( drawer.said, one.problem );
			one.problem = stock::text ( );

		}

		if ( one.step != splat_step::READ )
			continue;

		one.step = laying_ready ( drawer ) && laying_corners ( drawer, list ) && stowing_send ( drawer, list, one ) && stowing_orders ( drawer, one ) ? splat_step::SENT : splat_step::FAILED;
		one.cloud.dots = stock::list < models::cloud_dot > ( );
		one.cloud.terms = stock::list < uint8_t > ( );
		drawer.loads++;

		if ( one.step == splat_step::FAILED ) {

			stowing_drop ( drawer, one );
			notes_say ( drawer.said, stock::writer ( ).add ( "the graphics card cannot hold " ).add ( stock::path_name ( one.full ) ).take ( ) );

		}

	}

	return true;

}

bool graphics::stowing_send ( mesh_drawer& drawer, gpu::commands list, splat_file& one ) {

	gpu::buffer_desc desc;

	desc.size = static_cast < int64_t > ( one.count ) * CLOUD_DOT_BYTES;
	desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
	desc.name = "splats";
	one.dots = gpu::buffer_make ( drawer.on, desc );

	if ( !one.dots.value || !gpu::upload_to_buffer ( list, one.dots, 0, one.cloud.dots.data ( ), desc.size ) )
		return false;

	if ( one.cloud.terms.empty ( ) )
		return true;

	desc.size = one.cloud.terms.count ( );
	desc.name = "splat shine";
	one.terms = gpu::buffer_make ( drawer.on, desc );

	return one.terms.value && gpu::upload_to_buffer ( list, one.terms, 0, one.cloud.terms.data ( ), desc.size );

}

void graphics::stowing_plain ( const mesh_drawer& drawer, gpu::bind_item* out ) {

	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { drawer.white, drawer.flat, drawer.white, drawer.white, drawer.white };

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		out [ p ].slot = drawer.material_bindings [ p ];
		out [ p ].picture = gpu::texture_view ( drawer.on, pictures [ p ] );

	}

	out [ MESH_MATERIAL_PICTURES ].slot = drawer.picture_filter_binding;
	out [ MESH_MATERIAL_PICTURES ].filter = drawer.picture_filter;
	out [ MESH_MATERIAL_PICTURES + 1 ].slot = drawer.values_binding;
	out [ MESH_MATERIAL_PICTURES + 1 ].data = drawer.plain_values;
	out [ MESH_MATERIAL_PICTURES + 1 ].size = MATERIALS_BUFFER_BYTES;

}

bool graphics::stowing_orders ( mesh_drawer& drawer, splat_file& one ) {

	bool points = one.cloud.kind == models::cloud_kind::POINTS;

	for ( int32_t i = 0; i < ( points ? 1 : STOWING_ORDERS ); i++ ) {

		splat_order& order = one.orders [ i ];
		gpu::bind_item items [ STOWING_ITEMS ];

		if ( !points ) {

			gpu::buffer_desc desc;

			desc.size = static_cast < int64_t > ( one.count ) * 4;
			desc.uses = GPU_BUFFER_STORAGE;
			desc.memory = gpu::memory_kind::UPLOAD;
			desc.name = "splat order";
			order.buffer = gpu::buffer_make ( drawer.on, desc );
			order.into = order.buffer.value ? reinterpret_cast < uint32_t* > ( gpu::buffer_mapped ( drawer.on, order.buffer ) ) : nullptr;

			if ( !order.into )
				return false;

		}

		const gpu::buffer from [ STOWING_BINDINGS ] = { one.dots, one.terms.value ? one.terms : one.dots, points ? one.dots : order.buffer };

		for ( int32_t k = 0; k < STOWING_BINDINGS; k++ ) {

			items [ k ].slot = drawer.splats->bindings [ k ];
			items [ k ].data = from [ k ];
			items [ k ].size = gpu::buffer_about ( drawer.on, from [ k ] )->size;

		}

		stowing_plain ( drawer, items + STOWING_BINDINGS );
		order.set = gpu::bind_set_make ( drawer.on, drawer.splats->layout, items, STOWING_ITEMS );
		order.ready = points;

		if ( !order.set.value )
			return false;

	}

	return true;

}

void graphics::stowing_rest ( splat_state& state, splat_file& one ) {

	while ( one.busy )
		state.rest.wait ( state.guard );

}

void graphics::stowing_drop ( mesh_drawer& drawer, splat_file& one ) {

	for ( splat_order& order : one.orders ) {

		gpu::bind_set_destroy ( drawer.on, order.set );
		gpu::buffer_destroy ( drawer.on, order.buffer );
		order = splat_order ( );

	}

	gpu::buffer_destroy ( drawer.on, one.dots );
	gpu::buffer_destroy ( drawer.on, one.terms );
	one.dots = gpu::buffer ( );
	one.terms = gpu::buffer ( );
	one.places = stock::list < float > ( );
	one.count = 0;

}

int32_t graphics::stowing_reload ( mesh_drawer& drawer, const stock::text& full ) {

	int32_t done = 0;

	if ( !drawer.splats )
		return 0;

	os::lock_hold held ( drawer.splats->guard );

	for ( splat_file* one : drawer.splats->files ) {

		if ( !( stock::path_normalize ( one->full ) == full ) )
			continue;

		one->again = true;
		done++;

	}

	return done;

}

const graphics::splat_order* graphics::stowing_order ( mesh_drawer& drawer, splat_file& one, const float* toward ) {

	uint64_t frame = gpu::frame_number ( drawer.on );
	bool apart = stowing_apart ( drawer ) && drawer.splats->running;

	if ( one.cloud.kind == models::cloud_kind::POINTS )
		return &one.orders [ 0 ];

	os::lock_hold held ( drawer.splats->guard );
	splat_order* best = nullptr;
	splat_order* spare = nullptr;
	float best_near = -2.0f;
	float coming = -2.0f;

	for ( splat_order& order : one.orders ) {

		float near = order.toward [ 0 ] * toward [ 0 ] + order.toward [ 1 ] * toward [ 1 ] + order.toward [ 2 ] * toward [ 2 ];

		if ( order.wanted || order.busy ) {

			coming = stock::max ( coming, near );

			continue;

		}

		if ( order.ready && near > best_near ) {

			best = &order;
			best_near = near;

		}

	}

	for ( splat_order& order : one.orders )
		if ( !order.wanted && !order.busy && &order != best && ( !order.ready || order.used + GPU_FRAMES_IN_FLIGHT < frame ) && ( !spare || order.used < spare->used ) )
			spare = &order;

	if ( best_near < ( apart ? STOWING_NEAR : STOWING_SAME ) && spare && coming < STOWING_NEAR ) {

		stock::bytes_copy ( spare->toward, toward, 12 );
		spare->ready = false;

		if ( apart ) {

			spare->wanted = true;
			drawer.splats->work.wake_all ( );

		} else {

			ordering_far_first ( one.places.data ( ), one.count, toward, spare->into );
			spare->ready = true;
			best = spare;

		}

	}

	if ( best )
		best->used = frame;

	return best;

}

void graphics::stowing_work ( void* given ) {

	splat_state& state = *static_cast < splat_state* > ( given );

	state.guard.take ( );

	while ( !state.stopping ) {

		splat_file* file = nullptr;
		splat_order* order = nullptr;

		for ( splat_file* one : state.files )
			for ( splat_order& wanted : one->orders )
				if ( !order && wanted.wanted ) {

					file = one;
					order = &wanted;

				}

		for ( splat_file* one : state.files )
			if ( !file && one->step == splat_step::ASKED )
				file = one;

		if ( !file ) {

			state.work.wait ( state.guard );

			continue;

		}

		file->busy = true;

		if ( order ) {

			order->wanted = false;
			order->busy = true;

		}

		state.guard.give ( );

		if ( order ) {

			ordering_far_first ( file->places.data ( ), file->count, order->toward, order->into );
			state.guard.take ( );
			order->busy = false;
			order->ready = true;

		} else {

			splat_file read;

			read.full = file->full;
			stowing_load ( read );
			state.guard.take ( );
			file->cloud = stock::move ( read.cloud );
			file->places = stock::move ( read.places );
			file->problem = stock::move ( read.problem );
			file->count = read.count;
			file->step = read.step;

		}

		file->busy = false;
		state.loads++;
		state.rest.wake_all ( );

	}

	state.guard.give ( );

}

void graphics::stowing_end ( mesh_drawer& drawer ) {

	if ( !drawer.splats )
		return;

	splat_state& state = *drawer.splats;

	if ( state.running ) {

		state.guard.take ( );
		state.stopping = true;
		state.work.wake_all ( );
		state.guard.give ( );
		state.thread.join ( );

	}

	for ( splat_file* one : state.files ) {

		stowing_drop ( drawer, *one );
		stock::destroy ( one );

	}

	laying_end ( drawer );
	gpu::bind_layout_destroy ( drawer.on, state.layout );
	stock::destroy ( drawer.splats );
	drawer.splats = nullptr;

}