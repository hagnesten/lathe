#include "shade/processor/rays/rays.h"
#include "shade/processor/memory/memory.h"
#include "shade/processor/numbers/numbers.h"
#include "shade/processor/step/step.h"
#include "shade/spirv/words/words.h"

uint32_t* shade::processor_query_word ( uint32_t* query, ray_query_word which ) {

	return query + static_cast < int32_t > ( which );

}

void shade::processor_query_begin ( processor_run& run, processor_lane& lane, const uint32_t* operand, uint32_t* query ) {

	const uint32_t* from = processor_value ( run, lane, operand [ 4 ] );
	const uint32_t* way = processor_value ( run, lane, operand [ 6 ] );

	*processor_query_word ( query, ray_query_word::SCENE ) = processor_value ( run, lane, operand [ 1 ] ) [ 0 ];
	*processor_query_word ( query, ray_query_word::FLAGS ) = processor_value ( run, lane, operand [ 2 ] ) [ 0 ];
	*processor_query_word ( query, ray_query_word::NEAR ) = processor_value ( run, lane, operand [ 5 ] ) [ 0 ];
	*processor_query_word ( query, ray_query_word::FAR ) = processor_value ( run, lane, operand [ 7 ] ) [ 0 ];
	*processor_query_word ( query, ray_query_word::ITEM ) = 0xFFFFFFFFu;

	for ( int32_t i = 0; i < 3; i++ ) {

		processor_query_word ( query, ray_query_word::FROM ) [ i ] = from [ i ];
		processor_query_word ( query, ray_query_word::WAY ) [ i ] = way [ i ];

	}

}

void shade::processor_query_trace ( processor_run& run, uint32_t* query ) {

	const processor_scene& scene = run.bound->scenes [ run.resource_of [ static_cast < int32_t > ( *processor_query_word ( query, ray_query_word::SCENE ) ) ] ];
	processor_ray ray;
	processor_ray_hit hit;

	for ( int32_t i = 0; i < 3; i++ ) {

		ray.from [ i ] = processor_real ( processor_query_word ( query, ray_query_word::FROM ) [ i ] );
		ray.way [ i ] = processor_real ( processor_query_word ( query, ray_query_word::WAY ) [ i ] );

	}

	ray.near = processor_real ( *processor_query_word ( query, ray_query_word::NEAR ) );
	ray.far = processor_real ( *processor_query_word ( query, ray_query_word::FAR ) );
	ray.any = ( *processor_query_word ( query, ray_query_word::FLAGS ) & SPIRV_RAY_FIRST ) != 0;
	scene.trace ( scene.context, ray, hit );
	*processor_query_word ( query, ray_query_word::ITEM ) = static_cast < uint32_t > ( hit.item );
	*processor_query_word ( query, ray_query_word::TRIANGLE ) = static_cast < uint32_t > ( hit.triangle );
	*processor_query_word ( query, ray_query_word::AWAY ) = processor_bits ( hit.away );
	*processor_query_word ( query, ray_query_word::U ) = processor_bits ( hit.u );
	*processor_query_word ( query, ray_query_word::V ) = processor_bits ( hit.v );

}

void shade::processor_ray_step ( processor_run& run, processor_lane& lane, const processor_instruction& at ) {

	const uint32_t* operand = run.module->words.data ( ) + at.at;
	const uint32_t* pointer = processor_value ( run, lane, operand [ at.code == SPIRV_OP_RAY_QUERY_BEGIN ? 0 : 2 ] );
	uint32_t* query = lane.memory.data ( ) + pointer [ 1 ];

	lane.pc++;

	if ( at.code == SPIRV_OP_RAY_QUERY_BEGIN ) {

		processor_query_begin ( run, lane, operand, query );

		return;

	}

	uint32_t* out = processor_result ( run, lane, operand [ 1 ] );

	switch ( at.code ) {

		case SPIRV_OP_RAY_QUERY_PROCEED:

			processor_query_trace ( run, query );
			out [ 0 ] = 0;

			return;

		case SPIRV_OP_RAY_QUERY_KIND:

			out [ 0 ] = *processor_query_word ( query, ray_query_word::ITEM ) == 0xFFFFFFFFu ? 0u : 1u;

			return;

		case SPIRV_OP_RAY_QUERY_AWAY:

			out [ 0 ] = *processor_query_word ( query, ray_query_word::AWAY );

			return;

		case SPIRV_OP_RAY_QUERY_ITEM:

			out [ 0 ] = *processor_query_word ( query, ray_query_word::ITEM );

			return;

		case SPIRV_OP_RAY_QUERY_TRIANGLE:

			out [ 0 ] = *processor_query_word ( query, ray_query_word::TRIANGLE );

			return;

		default:

			out [ 0 ] = *processor_query_word ( query, ray_query_word::U );
			out [ 1 ] = *processor_query_word ( query, ray_query_word::V );

			return;

	}

}