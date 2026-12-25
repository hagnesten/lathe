#include "shade/processor/quick/quick.h"
#include "shade/processor/memory/memory.h"
#include "shade/processor/numbers/numbers.h"
#include "shade/processor/step/step.h"
#include "shade/spirv/words/words.h"
#include "stock/memory/bytes/bytes.h"

void shade::processor_find_fixed ( const processor_module& module, const stock::list < int32_t >& constants, stock::list < uint8_t >& fixed ) {

	fixed.fill ( static_cast < int32_t > ( module.bound ), 0 );

	for ( int32_t i : constants )
		fixed [ static_cast < int32_t > ( module.words [ module.code [ i ].at + 1 ] ) ] = 1;

	for ( const processor_variable& each : module.variables )
		fixed [ static_cast < int32_t > ( each.id ) ] = 1;

	for ( const processor_instruction& at : module.code ) {

		if ( ( at.code != SPIRV_OP_ACCESS_CHAIN && at.code != 66u ) || at.count < 3 )
			continue;

		const uint32_t* operand = module.words.data ( ) + at.at;
		bool all = true;

		for ( int32_t i = 2; i < at.count; i++ )
			all = all && operand [ i ] < module.bound && fixed [ static_cast < int32_t > ( operand [ i ] ) ];

		if ( all )
			fixed [ static_cast < int32_t > ( operand [ 1 ] ) ] = 1;

	}

}

int32_t shade::processor_place_of ( const processor_module& module, uint32_t id ) {

	int32_t at = id < module.bound ? module.value_at [ static_cast < int32_t > ( id ) ] : -1;

	return at < 0 ? module.value_words : at;

}

bool shade::processor_decode_gather ( processor_module& into, const processor_instruction& at, processor_decoded& made ) {

	const uint32_t* operand = into.words.data ( ) + at.at;
	int32_t size = processor_value_type ( into, operand [ 1 ] ).words;
	int32_t from [ PROCESSOR_GATHERED_MOST ] = { };
	int32_t filled = 0;

	if ( size > PROCESSOR_GATHERED_MOST )
		return false;

	if ( at.code == SPIRV_OP_COMPOSITE_CONSTRUCT ) {

		for ( int32_t i = 2; i < at.count; i++ ) {

			int32_t part = processor_value_type ( into, operand [ i ] ).words;

			for ( int32_t w = 0; w < part && filled < size; w++ )
				from [ filled++ ] = processor_place_of ( into, operand [ i ] ) + w;

		}

	} else if ( at.code == 79u ) {

		int32_t first = processor_value_type ( into, operand [ 2 ] ).words;

		for ( int32_t i = 4; i < at.count && filled < size; i++ ) {

			uint32_t picked = operand [ i ];

			from [ filled++ ] = picked == 0xFFFFFFFFu ? into.value_words : static_cast < int32_t > ( picked ) < first ? processor_place_of ( into, operand [ 2 ] ) + static_cast < int32_t > ( picked ) : processor_place_of ( into, operand [ 3 ] ) + static_cast < int32_t > ( picked ) - first;

		}

	} else {

		uint32_t part = 0;
		int32_t offset = processor_extract_at ( into, operand [ 0 ], operand + 4, at.count - 4, part );
		int32_t object = processor_value_type ( into, operand [ 2 ] ).words;

		if ( offset < 0 || offset + object > size )
			return false;

		for ( ; filled < size; filled++ )
			from [ filled ] = filled >= offset && filled < offset + object ? processor_place_of ( into, operand [ 2 ] ) + filled - offset : processor_place_of ( into, operand [ 3 ] ) + filled;

	}

	if ( filled < size )
		return false;

	made.kind = processor_quick::GATHER;
	made.words = size;
	made.in [ 0 ] = into.gathered.count ( );
	into.gathered.add ( from, size );

	return true;

}

void shade::processor_decode_each ( const processor_module& module, const processor_instruction& at, processor_decoded& made ) {

	const uint32_t* operand = module.words.data ( ) + at.at;

	if ( at.count < 4 || operand [ 2 ] != module.glsl )
		return;

	uint32_t spare = 0;
	uint32_t code = operand [ 3 ];
	bool whole = code >= 66u && code <= 71u;

	if ( code == 33u || code == 34u || code == SPIRV_GLSL_PACK_UNORM_2X16 || code == 72u || ( !whole && !processor_glsl_each ( code, 0u, 0u, 0u, spare ) ) )
		return;

	made.kind = whole ? processor_quick::WHOLE : processor_quick::EACH;
	made.words = processor_value_type ( module, operand [ whole ? 4 : 1 ] ).words;
	made.extra = code;

	for ( int32_t i = 0; i < 3; i++ ) {

		bool given = 4 + i < at.count;

		made.in [ i ] = given ? processor_place_of ( module, operand [ 4 + i ] ) : module.value_words;
		made.step [ i ] = given && processor_value_type ( module, operand [ 4 + i ] ).words != 1 ? 1 : 0;

	}

}

void shade::processor_decode_pointer ( const processor_module& module, uint32_t id, int32_t words, const stock::list < uint8_t >& fixed, processor_quick local, processor_quick other, processor_decoded& made, int32_t& place ) {

	place = processor_place_of ( module, id );
	made.kind = other;

	if ( id >= module.bound || !fixed [ static_cast < int32_t > ( id ) ] )
		return;

	const uint32_t* pointer = module.defaults.data ( ) + place;
	int64_t offset = static_cast < int32_t > ( pointer [ 1 ] );

	if ( pointer [ 0 ] != PROCESSOR_SPACE_LANE || offset < 0 || offset + words > module.memory_words || processor_type_at ( module, pointer [ 2 ] ).words != words )
		return;

	made.kind = local;
	place = static_cast < int32_t > ( offset );

}

void shade::processor_decode_one ( processor_module& into, const processor_instruction& at, const stock::list < uint8_t >& fixed, processor_decoded& made ) {

	const uint32_t* operand = into.words.data ( ) + at.at;
	bool result = processor_has_result ( at.code ) && !processor_result_first ( at.code );

	made.kind = processor_quick::STEP;
	made.extra = at.code;
	made.out = result ? processor_place_of ( into, operand [ 1 ] ) : 0;

	for ( int32_t i = 0; result && i < 3; i++ )
		made.in [ i ] = 2 + i < at.count ? processor_place_of ( into, operand [ 2 + i ] ) : into.value_words;

	if ( processor_is_binary ( at.code ) || at.code == 142u || at.code == 143u ) {

		bool single = at.code == 142u || at.code == 143u || processor_value_type ( into, operand [ 3 ] ).words == 1;

		made.words = processor_value_type ( into, operand [ 2 ] ).words;
		made.step [ 1 ] = single ? 0 : 1;
		made.kind = at.code == 129u ? processor_quick::ADD : at.code == 131u ? processor_quick::SUBTRACT : at.code == 133u || at.code == 142u || at.code == 143u ? processor_quick::MULTIPLY : at.code == 136u ? processor_quick::DIVIDE : processor_quick::BINARY;

		return;

	}

	if ( processor_is_unary ( at.code ) ) {

		bool same = at.code == 83u || at.code == 124u || ( at.code >= 113u && at.code <= 115u );

		made.words = processor_value_type ( into, operand [ 2 ] ).words;
		made.kind = same ? processor_quick::COPY : processor_quick::UNARY;

		return;

	}

	switch ( at.code ) {

		case 57u:
		case 249u:
		case 250u:
		case 251u:
		case 252u:
		case 253u:
		case 254u:
		case 255u:
		case 4416u:

			made.kind = processor_quick::TURN;

			break;

		case 0u:
		case 5u:
		case 6u:
		case 8u:
		case 224u:
		case 225u:
		case 246u:
		case 247u:
		case 317u:

			made.kind = processor_quick::NOTHING;

			break;

		case SPIRV_OP_LABEL:

			made.kind = processor_quick::BLOCK;
			made.extra = operand [ 0 ];

			break;

		case SPIRV_OP_VARIABLE:

			made.kind = at.count > 3 ? processor_quick::STEP : processor_quick::NOTHING;

			break;

		case SPIRV_OP_ACCESS_CHAIN:
		case 66u:

			made.kind = fixed [ static_cast < int32_t > ( operand [ 1 ] ) ] ? processor_quick::NOTHING : processor_quick::CHAIN;
			made.words = at.count - 3;
			made.in [ 1 ] = at.at + 3;

			break;

		case SPIRV_OP_LOAD:

			made.words = processor_value_type ( into, operand [ 1 ] ).words;
			processor_decode_pointer ( into, operand [ 2 ], made.words, fixed, processor_quick::RECALL, processor_quick::FETCH, made, made.in [ 0 ] );

			break;

		case SPIRV_OP_STORE:

			made.words = processor_value_type ( into, operand [ 1 ] ).words;
			made.in [ 0 ] = processor_place_of ( into, operand [ 1 ] );
			processor_decode_pointer ( into, operand [ 0 ], made.words, fixed, processor_quick::KEEP, processor_quick::PLACE, made, made.out );

			break;

		case 400u:

			made.kind = processor_quick::COPY;
			made.words = processor_value_type ( into, operand [ 1 ] ).words;

			break;

		case SPIRV_OP_COMPOSITE_EXTRACT: {

			uint32_t part = 0;
			int32_t offset = processor_extract_at ( into, operand [ 2 ] < into.bound ? into.type_of [ static_cast < int32_t > ( operand [ 2 ] ) ] : 0u, operand + 3, at.count - 3, part );

			made.kind = offset >= 0 ? processor_quick::COPY : processor_quick::STEP;
			made.words = processor_value_type ( into, operand [ 1 ] ).words;
			made.in [ 0 ] += offset;

			break;

		}

		case SPIRV_OP_COMPOSITE_CONSTRUCT:
		case 79u:
		case 82u:

			processor_decode_gather ( into, at, made );

			break;

		case 77u:

			made.kind = processor_quick::PICK;
			made.words = processor_value_type ( into, operand [ 2 ] ).words;

			break;

		case 148u:

			made.kind = processor_quick::DOT;
			made.words = processor_value_type ( into, operand [ 2 ] ).words;

			break;

		case 145u:

			made.kind = processor_quick::TRANSFORM;
			made.words = processor_value_type ( into, operand [ 2 ] ).rows;
			made.extra = static_cast < uint32_t > ( processor_value_type ( into, operand [ 2 ] ).columns );

			break;

		case 169u:

			made.kind = processor_quick::CHOOSE;
			made.words = processor_value_type ( into, operand [ 1 ] ).words;
			made.step [ 0 ] = processor_value_type ( into, operand [ 2 ] ).words == 1 ? 0 : 1;

			break;

		case SPIRV_OP_EXT_INST:

			processor_decode_each ( into, at, made );

			break;

		default:

			break;

	}

}

bool shade::processor_writes_out ( const processor_module& module, const processor_instruction& at ) {

	if ( at.code == 99u || ( at.code >= 227u && at.code <= 242u ) )
		return true;

	if ( ( at.code != SPIRV_OP_STORE && at.code != 63u ) || at.count < 1 )
		return false;

	uint32_t storage = processor_value_type ( module, module.words [ at.at ] ).storage;

	return storage == SPIRV_STORAGE_STORAGE_BUFFER || storage == SPIRV_STORAGE_UNIFORM;

}

void shade::processor_decode ( processor_module& into, const stock::list < uint8_t >& fixed ) {

	processor_run folding;

	folding.module = &into;
	folding.lanes [ 0 ].values = into.defaults;

	for ( const processor_instruction& at : into.code ) {

		const uint32_t* operand = into.words.data ( ) + at.at;

		if ( ( at.code != SPIRV_OP_ACCESS_CHAIN && at.code != 66u ) || at.count < 3 || !fixed [ static_cast < int32_t > ( operand [ 1 ] ) ] )
			continue;

		processor_chain ( folding, folding.lanes [ 0 ], processor_value ( folding, folding.lanes [ 0 ], operand [ 2 ] ), operand + 3, at.count - 3, processor_result ( folding, folding.lanes [ 0 ], operand [ 1 ] ) );

	}

	into.defaults = folding.lanes [ 0 ].values;
	into.decoded.resize ( into.code.count ( ) );

	bool inside = false;

	for ( int32_t i = 0; i < into.code.count ( ); i++ ) {

		uint32_t code = into.code [ i ].code;

		into.writes = into.writes || processor_writes_out ( into, into.code [ i ] );
		inside = ( inside || code == SPIRV_OP_LABEL ) && code != SPIRV_OP_FUNCTION_END;

		if ( inside )
			processor_decode_one ( into, into.code [ i ], fixed, into.decoded [ i ] );

	}

}

void shade::processor_enter ( processor_run& run, int32_t function ) {

	if ( run.entered [ function ] )
		return;

	const processor_function& into = run.module->functions [ function ];

	run.entered [ function ] = 1;

	for ( int32_t i = 0; i < run.lane_count; i++ ) {

		stock::bytes_zero ( run.lanes [ i ].values.data ( ) + into.value_first, static_cast < int64_t > ( into.value_words ) * 4 );
		stock::bytes_zero ( run.lanes [ i ].memory.data ( ) + into.memory_first, static_cast < int64_t > ( into.memory_words ) * 4 );

	}

}

bool shade::processor_run_quick ( processor_run& run, const int32_t* group, int32_t members ) {

	const processor_module& module = *run.module;
	const processor_decoded* decoded = module.decoded.data ( );
	const int32_t* gathered = module.gathered.data ( );
	uint32_t* values [ PROCESSOR_LANES ] = { };
	uint32_t* memory [ PROCESSOR_LANES ] = { };
	int32_t first = run.lanes [ group [ 0 ] ].pc;
	int32_t end = module.decoded.count ( );
	int32_t pc = first;

	for ( int32_t m = 0; m < members; m++ ) {

		values [ m ] = run.lanes [ group [ m ] ].values.data ( );
		memory [ m ] = run.lanes [ group [ m ] ].memory.data ( );

	}

	while ( pc >= 0 && pc < end && decoded [ pc ].kind > processor_quick::STEP ) {

		const processor_decoded& at = decoded [ pc++ ];
		int32_t words = at.words;

		if ( at.kind == processor_quick::NOTHING )
			continue;

		for ( int32_t m = 0; m < members; m++ ) {

			processor_lane& lane = run.lanes [ group [ m ] ];
			uint32_t* held = values [ m ];
			uint32_t* out = held + at.out;
			const uint32_t* a = held + at.in [ 0 ];
			const uint32_t* b = held + at.in [ 1 ];
			const uint32_t* c = held + at.in [ 2 ];

			switch ( at.kind ) {

				case processor_quick::BLOCK:

					lane.block = at.extra;

					break;

				case processor_quick::COPY:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = a [ i ];

					break;

				case processor_quick::GATHER:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = held [ gathered [ at.in [ 0 ] + i ] ];

					break;

				case processor_quick::PICK:

					out [ 0 ] = b [ 0 ] < static_cast < uint32_t > ( words ) ? a [ b [ 0 ] ] : 0u;

					break;

				case processor_quick::CHOOSE:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = a [ i * at.step [ 0 ] ] ? b [ i ] : c [ i ];

					break;

				case processor_quick::ADD:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = __builtin_bit_cast ( uint32_t, __builtin_bit_cast ( float, a [ i ] ) + __builtin_bit_cast ( float, b [ i * at.step [ 1 ] ] ) );

					break;

				case processor_quick::SUBTRACT:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = __builtin_bit_cast ( uint32_t, __builtin_bit_cast ( float, a [ i ] ) - __builtin_bit_cast ( float, b [ i * at.step [ 1 ] ] ) );

					break;

				case processor_quick::MULTIPLY:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = __builtin_bit_cast ( uint32_t, __builtin_bit_cast ( float, a [ i ] ) * __builtin_bit_cast ( float, b [ i * at.step [ 1 ] ] ) );

					break;

				case processor_quick::DIVIDE:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = __builtin_bit_cast ( uint32_t, __builtin_bit_cast ( float, a [ i ] ) / __builtin_bit_cast ( float, b [ i * at.step [ 1 ] ] ) );

					break;

				case processor_quick::BINARY:

					for ( int32_t i = 0; i < words; i++ )
						processor_binary ( at.extra, a [ i ], b [ i * at.step [ 1 ] ], out [ i ] );

					break;

				case processor_quick::UNARY:

					for ( int32_t i = 0; i < words; i++ )
						processor_unary ( at.extra, a [ i ], out [ i ] );

					break;

				case processor_quick::DOT: {

					double sum = 0.0;

					for ( int32_t i = 0; i < words; i++ )
						sum += static_cast < double > ( __builtin_bit_cast ( float, a [ i ] ) ) * static_cast < double > ( __builtin_bit_cast ( float, b [ i ] ) );

					out [ 0 ] = __builtin_bit_cast ( uint32_t, static_cast < float > ( sum ) );

					break;

				}

				case processor_quick::TRANSFORM:

					for ( int32_t r = 0; r < words; r++ ) {

						double sum = 0.0;

						for ( int32_t k = 0; k < static_cast < int32_t > ( at.extra ); k++ )
							sum += static_cast < double > ( __builtin_bit_cast ( float, a [ k * words + r ] ) ) * static_cast < double > ( __builtin_bit_cast ( float, b [ k ] ) );

						out [ r ] = __builtin_bit_cast ( uint32_t, static_cast < float > ( sum ) );

					}

					break;

				case processor_quick::EACH:

					for ( int32_t i = 0; i < words; i++ )
						processor_glsl_each ( at.extra, a [ i * at.step [ 0 ] ], b [ i * at.step [ 1 ] ], c [ i * at.step [ 2 ] ], out [ i ] );

					break;

				case processor_quick::WHOLE:

					processor_glsl_whole ( at.extra, words, a, b, c, out );

					break;

				case processor_quick::CHAIN:

					processor_chain ( run, lane, a, module.words.data ( ) + at.in [ 1 ], words, out );

					break;

				case processor_quick::RECALL:

					for ( int32_t i = 0; i < words; i++ )
						out [ i ] = memory [ m ] [ at.in [ 0 ] + i ];

					break;

				case processor_quick::KEEP:

					for ( int32_t i = 0; i < words; i++ )
						memory [ m ] [ at.out + i ] = a [ i ];

					break;

				case processor_quick::FETCH:

					processor_fetch ( run, lane, a, out );

					break;

				case processor_quick::PLACE:

					processor_place ( run, lane, out, a );

					break;

				default:

					break;

			}

		}

	}

	for ( int32_t m = 0; m < members; m++ )
		run.lanes [ group [ m ] ].pc = pc;

	run.steps += pc - first;

	return pc >= 0 && pc < end && decoded [ pc ].kind == processor_quick::STEP;

}