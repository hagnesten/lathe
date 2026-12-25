#include "shade/processor/run/run.h"
#include "shade/processor/step/step.h"
#include "shade/processor/memory/memory.h"
#include "shade/processor/quick/quick.h"
#include "shade/spirv/words/words.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool shade::processor_prepare ( processor_run& run, const processor_module& module, processor_bindings& bound ) {

	run.module = &module;
	run.bound = &bound;
	run.failed = false;
	run.why = stock::text ( "" );
	run.steps = 0;
	run.resource_of.fill ( module.variables.count ( ), -1 );

	for ( processor_lane& lane : run.lanes )
		lane.ready = false;

	for ( int32_t i = 0; i < module.variables.count ( ); i++ ) {

		const processor_variable& each = module.variables [ i ];

		if ( each.storage == SPIRV_STORAGE_UNIFORM || each.storage == SPIRV_STORAGE_STORAGE_BUFFER ) {

			for ( int32_t b = 0; b < bound.buffers.count ( ); b++ )
				if ( bound.buffers [ b ].set == each.set && bound.buffers [ b ].binding == each.binding )
					run.resource_of [ i ] = b;

		} else if ( each.storage == SPIRV_STORAGE_UNIFORM_CONSTANT ) {

			processor_kind kind = processor_type_at ( module, each.type ).kind;

			if ( kind == processor_kind::SAMPLER ) {

				for ( int32_t f = 0; f < bound.filters.count ( ); f++ )
					if ( bound.filters [ f ].set == each.set && bound.filters [ f ].binding == each.binding )
						run.resource_of [ i ] = f;

			} else if ( kind == processor_kind::RAY_SCENE ) {

				for ( int32_t t = 0; t < bound.scenes.count ( ); t++ )
					if ( bound.scenes [ t ].set == each.set && bound.scenes [ t ].binding == each.binding )
						run.resource_of [ i ] = t;

			} else {

				for ( int32_t p = 0; p < bound.pictures.count ( ); p++ )
					if ( run.resource_of [ i ] < 0 && bound.pictures [ p ].set == each.set && bound.pictures [ p ].binding == each.binding )
						run.resource_of [ i ] = p;

			}

		}

		bool resource = each.storage == SPIRV_STORAGE_UNIFORM || each.storage == SPIRV_STORAGE_STORAGE_BUFFER || each.storage == SPIRV_STORAGE_UNIFORM_CONSTANT;
		bool missing = resource ? run.resource_of [ i ] < 0 : each.storage == SPIRV_STORAGE_PUSH_CONSTANT && !bound.draw_data;

		if ( missing ) {

			stock::writer line;

			if ( each.storage == SPIRV_STORAGE_PUSH_CONSTANT )
				line.add ( "the shader takes draw data and none was given" );
			else
				line.add ( "the shader's resource at set " ).number ( each.set ).add ( " binding " ).number ( each.binding ).add ( " is not bound" );

			run.failed = true;
			run.why = stock::text ( line.get ( ) );

			return false;

		}

	}

	return true;

}

bool shade::processor_position_before ( const processor_lane& a, const processor_lane& b ) {

	int32_t shared = a.frames.count ( ) < b.frames.count ( ) ? a.frames.count ( ) : b.frames.count ( );

	for ( int32_t i = 0; i < shared; i++ )
		if ( a.frames [ i ].back != b.frames [ i ].back )
			return a.frames [ i ].back < b.frames [ i ].back;

	int32_t a_next = a.frames.count ( ) > shared ? a.frames [ shared ].back : a.pc;
	int32_t b_next = b.frames.count ( ) > shared ? b.frames [ shared ].back : b.pc;

	if ( a_next != b_next )
		return a_next < b_next;

	return a.frames.count ( ) < b.frames.count ( );

}

bool shade::processor_position_same ( const processor_lane& a, const processor_lane& b ) {

	if ( a.pc != b.pc || a.frames.count ( ) != b.frames.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.frames.count ( ); i++ )
		if ( a.frames [ i ].back != b.frames [ i ].back )
			return false;

	return true;

}

void shade::processor_inputs ( processor_run& run, processor_lane& lane ) {

	const processor_module& module = *run.module;
	const processor_stage_values& io = *lane.io;

	for ( const processor_variable& each : module.variables ) {

		if ( each.storage != SPIRV_STORAGE_INPUT || each.memory < 0 )
			continue;

		const processor_type& shape = processor_type_at ( module, each.type );
		uint32_t* into = lane.memory.data ( ) + each.memory;

		switch ( each.built ) {

			case 15:

				for ( int32_t i = 0; i < 4 && i < shape.words; i++ )
					into [ i ] = __builtin_bit_cast ( uint32_t, io.position [ i ] );

				continue;

			case 42:

				into [ 0 ] = io.vertex_index;

				continue;

			case 43:

				into [ 0 ] = io.instance_index;

				continue;

			case 17:

				into [ 0 ] = io.front_facing ? 1u : 0u;

				continue;

			case 23:

				into [ 0 ] = io.helper ? 1u : 0u;

				continue;

			case 24:
			case 26:
			case 27:
			case 28: {

				const uint32_t* from = each.built == 24 ? io.groups : each.built == 26 ? io.group : each.built == 27 ? io.local : io.thread;

				for ( int32_t i = 0; i < 3 && i < shape.words; i++ )
					into [ i ] = from [ i ];

				continue;

			}

			case 29:

				into [ 0 ] = io.local [ 0 ] + io.local [ 1 ] * static_cast < uint32_t > ( module.group [ 0 ] ) + io.local [ 2 ] * static_cast < uint32_t > ( module.group [ 0 ] * module.group [ 1 ] );

				continue;

			default:

				break;

		}

		if ( each.location < 0 )
			continue;

		int32_t slots = shape.kind == processor_kind::MATRIX ? shape.columns : shape.kind == processor_kind::ARRAY ? shape.count : 1;
		int32_t per = slots > 0 ? shape.words / slots : shape.words;

		for ( int32_t s = 0; s < slots && each.location + s < PROCESSOR_LOCATIONS; s++ )
			for ( int32_t w = 0; w < per && w < 4; w++ )
				into [ s * per + w ] = io.locations [ each.location + s ] [ w ];

	}

}

void shade::processor_outputs ( processor_run& run, processor_lane& lane ) {

	const processor_module& module = *run.module;
	processor_stage_values& io = *lane.io;

	for ( const processor_variable& each : module.variables ) {

		if ( each.storage != SPIRV_STORAGE_OUTPUT || each.memory < 0 )
			continue;

		const processor_type& shape = processor_type_at ( module, each.type );
		const uint32_t* from = lane.memory.data ( ) + each.memory;

		if ( shape.kind == processor_kind::STRUCTURE ) {

			for ( int32_t m = 0; m < shape.count; m++ ) {

				const processor_member& member = module.members [ shape.first_member + m ];

				if ( member.built == 0 )
					for ( int32_t i = 0; i < 4; i++ )
						io.position [ i ] = __builtin_bit_cast ( float, from [ member.plain + i ] );

			}

			continue;

		}

		if ( each.built == 0 ) {

			for ( int32_t i = 0; i < 4 && i < shape.words; i++ )
				io.position [ i ] = __builtin_bit_cast ( float, from [ i ] );

			continue;

		}

		if ( each.built == 22 ) {

			io.depth = __builtin_bit_cast ( float, from [ 0 ] );
			io.depth_written = true;

			continue;

		}

		if ( each.built == static_cast < int32_t > ( SPIRV_BUILT_IN_SAMPLE_MASK ) ) {

			io.coverage = from [ 0 ];

			continue;

		}

		if ( each.location < 0 )
			continue;

		int32_t slots = shape.kind == processor_kind::MATRIX ? shape.columns : shape.kind == processor_kind::ARRAY ? shape.count : 1;
		int32_t per = slots > 0 ? shape.words / slots : shape.words;

		for ( int32_t s = 0; s < slots && each.location + s < PROCESSOR_LOCATIONS; s++ )
			for ( int32_t w = 0; w < per && w < 4; w++ )
				io.locations [ each.location + s ] [ w ] = from [ s * per + w ];

	}

}

bool shade::processor_invoke ( processor_run& run, processor_stage_values* lanes, int32_t count ) {

	const processor_module& module = *run.module;
	int32_t started = module.function_at [ static_cast < int32_t > ( module.entry ) ];
	const processor_function& entry = module.functions [ started ];

	run.lane_count = count < PROCESSOR_LANES ? count : PROCESSOR_LANES;
	run.failed = false;
	run.steps = 0;
	run.entered.fill ( module.functions.count ( ), 0 );

	for ( int32_t i = 0; i < run.lane_count; i++ ) {

		processor_lane& lane = run.lanes [ i ];

		if ( !lane.ready ) {

			lane.values = module.defaults;
			lane.memory.fill ( module.memory_words, 0u );
			lane.ready = true;

		}

		stock::bytes_zero ( lane.values.data ( ) + module.value_words, PROCESSOR_SCRATCH_WORDS * 4 );
		stock::bytes_zero ( lane.memory.data ( ), static_cast < int64_t > ( module.shared_memory ) * 4 );
		lane.frames.clear ( );
		lane.pc = entry.first;
		lane.block = 0;
		lane.previous = 0;
		lane.done = false;
		lane.io = &lanes [ i ];
		lanes [ i ].killed = false;
		lanes [ i ].depth_written = false;
		lanes [ i ].coverage = 0xffffffffu;

		for ( const processor_variable& each : module.variables ) {

			if ( each.storage != SPIRV_STORAGE_PRIVATE || each.initial == 0 || each.memory < 0 )
				continue;

			const uint32_t* from = module.defaults.data ( ) + module.value_at [ static_cast < int32_t > ( each.initial ) ];
			int32_t words = processor_type_at ( module, each.type ).words;

			for ( int32_t w = 0; w < words; w++ )
				lane.memory [ each.memory + w ] = from [ w ];

		}

		processor_inputs ( run, lane );

	}

	processor_enter ( run, started );

	int32_t group [ PROCESSOR_LANES ] = { };

	while ( !run.failed ) {

		int32_t first = -1;

		for ( int32_t i = 0; i < run.lane_count; i++ )
			if ( !run.lanes [ i ].done && ( first < 0 || processor_position_before ( run.lanes [ i ], run.lanes [ first ] ) ) )
				first = i;

		if ( first < 0 )
			break;

		int32_t members = 0;

		for ( int32_t i = 0; i < run.lane_count; i++ )
			if ( !run.lanes [ i ].done && processor_position_same ( run.lanes [ i ], run.lanes [ first ] ) )
				group [ members++ ] = i;

		bool straight = true;

		while ( straight && !run.failed ) {

			straight = !run.bound->plain && processor_run_quick ( run, group, members );
			run.steps++;

			for ( int32_t m = 0; m < members; m++ )
				processor_step ( run, group [ m ] );

		}

		if ( run.steps > run.steps_most )
			processor_fail ( run, "the shader ran for too long; it may loop forever", 0 );

	}

	for ( int32_t i = 0; i < run.lane_count && !run.failed; i++ )
		if ( !lanes [ i ].killed )
			processor_outputs ( run, run.lanes [ i ] );

	return !run.failed;

}

bool shade::processor_dispatch ( const processor_module& module, processor_bindings& bound, int32_t x, int32_t y, int32_t z, stock::text& why ) {

	processor_run run;
	int32_t counts [ 3 ] = { x, y, z };
	int64_t total [ 3 ] = { };

	if ( !processor_prepare ( run, module, bound ) ) {

		why = run.why;

		return false;

	}

	for ( int32_t a = 0; a < 3; a++ )
		total [ a ] = static_cast < int64_t > ( counts [ a ] ) * module.group [ a ];

	for ( int64_t at = 0; at < total [ 0 ] * total [ 1 ] * total [ 2 ]; at++ ) {

		processor_stage_values io;
		int64_t place [ 3 ] = { at % total [ 0 ], at / total [ 0 ] % total [ 1 ], at / ( total [ 0 ] * total [ 1 ] ) };

		for ( int32_t a = 0; a < 3; a++ ) {

			io.thread [ a ] = static_cast < uint32_t > ( place [ a ] );
			io.group [ a ] = static_cast < uint32_t > ( place [ a ] / module.group [ a ] );
			io.local [ a ] = static_cast < uint32_t > ( place [ a ] % module.group [ a ] );
			io.groups [ a ] = static_cast < uint32_t > ( counts [ a ] );

		}

		if ( !processor_invoke ( run, &io, 1 ) ) {

			why = run.why;

			return false;

		}

	}

	return true;

}