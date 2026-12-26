#include "graphics/eclipsing/steps/steps.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool graphics::steps_begin ( eclipse_step& step, gpu::device on, const char* source, const char* entry, const char* const* names, int32_t count, int32_t knob_bytes, stock::text& problem ) {

	shade::result code;
	gpu::pipeline_desc desc;

	step.on = on;
	step.count = count;
	step.knob_bytes = knob_bytes;

	if ( !shaders_compile ( source, entry, code, problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };

	step.code = shaders_make ( on, code );

	for ( int32_t i = 0; i < count; i++ )
		step.slots [ i ] = shaders_binding ( code.reflect, names [ i ] );

	if ( step.code.value && shaders_layouts ( on, stages, 1, step.layouts ) ) {

		desc.compute = step.code;
		desc.layout_count = 2;
		desc.layouts [ 0 ] = step.layouts [ 0 ];
		desc.layouts [ 1 ] = step.layouts [ 1 ];
		desc.draw_data_size = knob_bytes;
		desc.name = entry;
		step.pipeline = gpu::pipeline_make ( on, desc );

	}

	if ( !step.pipeline.value )
		problem = stock::writer ( ).add ( "the shader " ).add ( entry ).add ( " could not be made" ).take ( );

	return step.pipeline.value != 0;

}

void graphics::steps_end ( eclipse_step& step ) {

	if ( gpu::device_valid ( step.on ) ) {

		for ( const step_set& one : step.sets )
			gpu::bind_set_destroy ( step.on, one.set );

		gpu::pipeline_destroy ( step.on, step.pipeline );
		gpu::shader_destroy ( step.on, step.code );

		for ( gpu::bind_layout one : step.layouts )
			gpu::bind_layout_destroy ( step.on, one );

	}

	step = eclipse_step ( );

}

gpu::bind_set graphics::steps_set ( eclipse_step& step, const gpu::bind_item* items ) {

	uint64_t names [ ECLIPSE_SLOTS ] [ 4 ] = { };
	gpu::bind_set found;

	for ( int32_t i = 0; i < step.count; i++ ) {

		names [ i ] [ 0 ] = items [ i ].data.value;
		names [ i ] [ 1 ] = items [ i ].picture.value;
		names [ i ] [ 2 ] = static_cast < uint64_t > ( items [ i ].offset );
		names [ i ] [ 3 ] = static_cast < uint64_t > ( items [ i ].size );

	}

	uint64_t key = stock::hash_bytes ( names, sizeof ( names ) );

	step.turns++;

	for ( int32_t i = step.sets.count ( ) - 1; i >= 0; i-- ) {

		step_set& one = step.sets [ i ];

		if ( one.key == key ) {

			one.used = step.turns;
			found = one.set;

		} else if ( step.turns - one.used > STEPS_KEPT ) {

			gpu::bind_set_destroy ( step.on, one.set );
			step.sets.remove ( i );

		}

	}

	if ( found.value )
		return found;

	found = gpu::bind_set_make ( step.on, step.layouts [ 1 ], items, step.count );

	if ( !found.value )
		return found;

	step_set& made = step.sets.push ( step_set ( ) );

	made.key = key;
	made.used = step.turns;
	made.set = found;

	return found;

}

bool graphics::steps_bind ( eclipse_step& step, gpu::commands list, const eclipse_bound* bound, const void* knobs ) {

	gpu::bind_item items [ ECLIPSE_SLOTS ];

	for ( int32_t i = 0; i < step.count; i++ ) {

		items [ i ].slot = step.slots [ i ];

		if ( bound [ i ].picture.value ) {

			items [ i ].picture = gpu::texture_view ( step.on, bound [ i ].picture );

			continue;

		}

		const gpu::buffer_desc* about = gpu::buffer_about ( step.on, bound [ i ].data );

		if ( !about )
			return false;

		items [ i ].data = bound [ i ].data;
		items [ i ].offset = bound [ i ].offset;
		items [ i ].size = bound [ i ].size > 0 ? bound [ i ].size : about->size - bound [ i ].offset;

	}

	gpu::bind_set set = steps_set ( step, items );

	return set.value && gpu::pipeline_set ( list, step.pipeline ) && gpu::draw_data ( list, knobs, step.knob_bytes ) && gpu::bind_set_use ( list, 1, set );

}

bool graphics::steps_run ( eclipse_step& step, gpu::commands list, const eclipse_bound* bound, const void* knobs, int32_t across, int32_t down ) {

	return steps_bind ( step, list, bound, knobs ) && gpu::dispatch ( list, across, down, 1 );

}

bool graphics::steps_run_from ( eclipse_step& step, gpu::commands list, const eclipse_bound* bound, const void* knobs, gpu::buffer groups, int64_t at ) {

	return steps_bind ( step, list, bound, knobs ) && gpu::dispatch_indirect ( list, groups, at );

}

int32_t graphics::steps_groups ( int64_t things, int32_t each ) {

	return static_cast < int32_t > ( ( things + each - 1 ) / each );

}

bool graphics::steps_room ( gpu::device on, gpu::buffer& which, int64_t& room, int64_t bytes, uint32_t uses, const char* name ) {

	gpu::buffer_desc desc;

	if ( which.value && bytes <= room )
		return true;

	gpu::buffer_destroy ( on, which );
	desc.size = stock::max < int64_t > ( bytes + bytes / 2, 4096 );
	desc.uses = uses;
	desc.name = name;
	which = gpu::buffer_make ( on, desc );
	room = which.value ? desc.size : 0;

	return which.value != 0;

}