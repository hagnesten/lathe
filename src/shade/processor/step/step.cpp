#include "shade/processor/step/step.h"
#include "shade/processor/memory/memory.h"
#include "shade/processor/quick/quick.h"
#include "shade/processor/rays/rays.h"
#include "shade/processor/numbers/numbers.h"
#include "shade/spirv/words/words.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void shade::processor_fail ( processor_run& run, const char* message, uint32_t code ) {

	if ( run.failed )
		return;

	stock::writer line;

	line.add ( message );

	if ( code )
		line.add ( " (instruction " ).natural ( code ).letter ( ')' );

	run.failed = true;
	run.why = stock::text ( line.get ( ) );

}

int32_t shade::processor_extract_at ( const processor_module& module, uint32_t type, const uint32_t* indices, int32_t count, uint32_t& part ) {

	int32_t offset = 0;

	part = type;

	for ( int32_t k = 0; k < count; k++ ) {

		const processor_type& shape = processor_type_at ( module, part );
		int32_t index = static_cast < int32_t > ( indices [ k ] );

		switch ( shape.kind ) {

			case processor_kind::STRUCTURE:

				if ( index < 0 || index >= shape.count )
					return -1;

				offset += module.members [ shape.first_member + index ].plain;
				part = module.members [ shape.first_member + index ].type;

				break;

			case processor_kind::ARRAY:
			case processor_kind::VECTOR:
			case processor_kind::MATRIX: {

				int32_t limit = shape.kind == processor_kind::ARRAY ? shape.count : shape.kind == processor_kind::MATRIX ? shape.columns : shape.rows;

				if ( index < 0 || index >= limit )
					return -1;

				part = shape.element;
				offset += index * processor_type_at ( module, part ).words;

				break;

			}

			default:

				return -1;

		}

	}

	return offset;

}

void shade::processor_jump ( processor_run& run, processor_lane& lane, uint32_t label ) {

	const processor_module& module = *run.module;
	int32_t target = label < module.bound ? module.label_at [ static_cast < int32_t > ( label ) ] : -1;

	if ( target < 0 ) {

		processor_fail ( run, "a branch goes to an unknown block", 0 );
		lane.done = true;

		return;

	}

	lane.previous = lane.block;
	lane.pc = target;

}

void shade::processor_return ( processor_run& run, processor_lane& lane, const uint32_t* value, int32_t words ) {

	if ( lane.frames.empty ( ) ) {

		lane.done = true;

		return;

	}

	processor_frame frame = lane.frames.back ( );

	lane.frames.pop ( );

	if ( value ) {

		uint32_t* into = processor_result ( run, lane, frame.result );

		for ( int32_t i = 0; i < words; i++ )
			into [ i ] = value [ i ];

	}

	lane.pc = frame.back + 1;
	lane.block = frame.block;
	lane.previous = frame.previous;

}

float shade::processor_slope ( processor_run& run, int32_t lane, uint32_t id, int32_t component, bool across, bool coarse ) {

	if ( run.lane_count < 4 )
		return 0.0f;

	int32_t base = coarse ? 0 : lane;
	int32_t from = across ? ( base & 2 ) : ( base & 1 );
	int32_t to = across ? from | 1 : from | 2;

	return processor_real ( processor_value ( run, run.lanes [ to ], id ) [ component ] ) - processor_real ( processor_value ( run, run.lanes [ from ], id ) [ component ] );

}

bool shade::processor_image_operands ( processor_run& run, processor_lane& lane, const uint32_t* operand, int32_t count, int32_t from, processor_sample_request& asked, int32_t& mip ) {

	if ( from >= count )
		return true;

	uint32_t mask = operand [ from ];
	int32_t at = from + 1;
	auto next = [ & ] ( ) -> const uint32_t* {

		if ( at >= count )
			return nullptr;

		return processor_value ( run, lane, operand [ at++ ] );

	};

	if ( mask & 0x1u ) {

		const uint32_t* bias = next ( );

		asked.bias = bias ? processor_real ( bias [ 0 ] ) : 0.0f;

	}

	if ( mask & 0x2u ) {

		const uint32_t* lod = next ( );

		asked.explicit_lod = true;
		asked.lod = lod ? processor_real ( lod [ 0 ] ) : 0.0f;
		mip = lod ? static_cast < int32_t > ( lod [ 0 ] ) : 0;

	}

	if ( mask & 0x4u ) {

		uint32_t dx_id = at < count ? operand [ at ] : 0;
		const uint32_t* dx = next ( );
		const uint32_t* dy = next ( );
		int32_t size = processor_value_type ( *run.module, dx_id ).words;

		for ( int32_t i = 0; dx && dy && i < size && i < 3; i++ ) {

			asked.gradient_x [ i ] = processor_real ( dx [ i ] );
			asked.gradient_y [ i ] = processor_real ( dy [ i ] );

		}

	}

	if ( mask & 0x8u || mask & 0x10u ) {

		uint32_t offset_id = at < count ? operand [ at ] : 0;
		const uint32_t* offset = next ( );
		int32_t size = processor_value_type ( *run.module, offset_id ).words;

		for ( int32_t i = 0; offset && i < size && i < 3; i++ )
			asked.offset [ i ] = static_cast < int32_t > ( offset [ i ] );

	}

	if ( mask & 0x40u ) {

		const uint32_t* sample = next ( );

		asked.sample = sample ? static_cast < int32_t > ( sample [ 0 ] ) : 0;

	}

	if ( mask & ~0x5Fu ) {

		processor_fail ( run, "an image operand is not supported", 0 );

		return false;

	}

	return true;

}

void shade::processor_image_step ( processor_run& run, int32_t lane_index, const processor_instruction& at ) {

	const processor_module& module = *run.module;
	processor_lane& lane = run.lanes [ lane_index ];
	const uint32_t* operand = module.words.data ( ) + at.at;
	uint32_t code = at.code;

	if ( code == 86u || code == 100u ) {

		uint32_t* out = processor_result ( run, lane, operand [ 1 ] );

		out [ 0 ] = processor_value ( run, lane, operand [ 2 ] ) [ 0 ];
		out [ 1 ] = code == 86u ? processor_value ( run, lane, operand [ 3 ] ) [ 0 ] : 0u;
		out [ 2 ] = processor_value ( run, lane, operand [ 2 ] ) [ 2 ];
		lane.pc++;

		return;

	}

	uint32_t image_id = code == 99u ? operand [ 0 ] : operand [ 2 ];
	const uint32_t* handle = processor_value ( run, lane, image_id );
	int32_t variable = static_cast < int32_t > ( handle [ 0 ] );
	int32_t filter_variable = static_cast < int32_t > ( handle [ 1 ] );
	bool sampled_pair = code == 87u || code == 88u || code == 89u || code == 90u || code == 96u || code == 97u;

	if ( variable < 0 || variable >= module.variables.count ( ) || run.resource_of [ variable ] < 0 ) {

		processor_fail ( run, "a shader reads a texture or image that is not bound", code );
		lane.done = true;

		return;

	}

	const processor_type& held = processor_type_at ( module, module.variables [ variable ].type );
	bool table = held.kind == processor_kind::ARRAY;
	int32_t place_in = table ? static_cast < int32_t > ( handle [ 2 ] ) : 0;

	if ( table && ( place_in < 0 || place_in >= held.count || !run.bound->pictures [ run.resource_of [ variable ] + place_in ].context ) ) {

		processor_fail ( run, "a shader reads an empty place of a table", static_cast < uint32_t > ( place_in ) );
		lane.done = true;

		return;

	}

	const processor_picture& picture = run.bound->pictures [ run.resource_of [ variable ] + place_in ];
	const processor_type& shape = table ? processor_type_at ( module, held.element ) : held;
	processor_filter fallback;
	const processor_filter* filter = &fallback;

	if ( sampled_pair ) {

		if ( filter_variable < 0 || filter_variable >= module.variables.count ( ) || run.resource_of [ filter_variable ] < 0 ) {

			processor_fail ( run, "a shader samples with a sampler that is not bound", code );
			lane.done = true;

			return;

		}

		filter = &run.bound->filters [ run.resource_of [ filter_variable ] ];

	}

	processor_sample_request asked;
	int32_t mip = 0;

	asked.picture = &picture;
	asked.filter = filter;
	asked.dimension = shape.dimension;
	asked.arrayed = shape.arrayed;
	asked.whole = shape.scalar == processor_kind::INT || shape.scalar == processor_kind::UINT;

	if ( code == 99u ) {

		const uint32_t* where = processor_value ( run, lane, operand [ 1 ] );
		const uint32_t* texel = processor_value ( run, lane, operand [ 2 ] );
		int32_t size = processor_value_type ( module, operand [ 1 ] ).words;
		int32_t place [ 4 ] = { };

		for ( int32_t i = 0; i < size && i < 4; i++ )
			place [ i ] = static_cast < int32_t > ( where [ i ] );

		int32_t layer = shape.arrayed ? place [ size - 1 ] : 0;
		bool inside = place [ 0 ] >= 0 && place [ 0 ] < picture.width && ( size < 2 || shape.arrayed || ( place [ 1 ] >= 0 && place [ 1 ] < picture.height ) );

		if ( inside && picture.write )
			picture.write ( picture.context, place [ 0 ], shape.dimension == 0 ? 0 : place [ 1 ], shape.dimension == 2 ? place [ 2 ] : 0, layer, texel );

		lane.pc++;

		return;

	}

	uint32_t* out = processor_result ( run, lane, operand [ 1 ] );
	int32_t out_words = processor_value_type ( module, operand [ 1 ] ).words;
	uint32_t texel [ 4 ] = { };

	switch ( code ) {

		case 103u:
		case 104u:

			if ( code == 103u )
				mip = processor_whole ( run, lane, operand [ 3 ] );

			processor_picture_size ( picture, shape.dimension, shape.arrayed, stock::max ( mip, 0 ), texel );

			break;

		case 106u:

			texel [ 0 ] = static_cast < uint32_t > ( picture.mips );

			break;

		case 95u:
		case 98u: {

			const uint32_t* where = processor_value ( run, lane, operand [ 3 ] );
			int32_t size = processor_value_type ( module, operand [ 3 ] ).words;
			int32_t place [ 4 ] = { };

			for ( int32_t i = 0; i < size && i < 4; i++ )
				place [ i ] = static_cast < int32_t > ( where [ i ] );

			if ( !processor_image_operands ( run, lane, operand, at.count, 4, asked, mip ) )
				return;

			int32_t layer = shape.arrayed ? place [ size - 1 ] : asked.sample;
			int32_t width = stock::max ( 1, picture.width >> stock::max ( mip, 0 ) );
			int32_t height = stock::max ( 1, picture.height >> stock::max ( mip, 0 ) );
			int32_t depth = stock::max ( 1, picture.depth >> stock::max ( mip, 0 ) );
			int32_t y = shape.dimension == 0 ? 0 : place [ 1 ];
			int32_t z = shape.dimension == 2 ? place [ 2 ] : 0;

			if ( place [ 0 ] >= 0 && place [ 0 ] < width && y >= 0 && y < height && z >= 0 && z < depth )
				processor_texel ( picture, place [ 0 ], y, z, layer, mip, texel );

			break;

		}

		default: {

			const uint32_t* where = processor_value ( run, lane, operand [ 3 ] );
			int32_t size = processor_value_type ( module, operand [ 3 ] ).words;
			int32_t next = 4;

			for ( int32_t i = 0; i < size && i < 4; i++ )
				asked.coordinates [ i ] = processor_real ( where [ i ] );

			if ( code == 89u || code == 90u || code == 97u ) {

				asked.compare = true;
				asked.reference = processor_real ( processor_value ( run, lane, operand [ next++ ] ) [ 0 ] );

			}

			if ( code == 96u )
				asked.component = processor_whole ( run, lane, operand [ next++ ] );

			asked.gather = code == 96u || code == 97u;

			if ( !processor_image_operands ( run, lane, operand, at.count, next, asked, mip ) )
				return;

			if ( !asked.explicit_lod && ( mip == 0 ) && ( code == 87u || code == 89u ) ) {

				bool given = asked.gradient_x [ 0 ] != 0.0f || asked.gradient_y [ 0 ] != 0.0f;

				for ( int32_t i = 0; !given && i < size && i < 3; i++ ) {

					asked.gradient_x [ i ] = processor_slope ( run, lane_index, operand [ 3 ], i, true, false );
					asked.gradient_y [ i ] = processor_slope ( run, lane_index, operand [ 3 ], i, false, false );

				}

			}

			if ( asked.compare && !filter->comparing ) {

				processor_filter comparing = *filter;

				comparing.comparing = true;
				asked.filter = &comparing;
				processor_sample ( asked, texel );

			} else {

				processor_sample ( asked, texel );

			}

			break;

		}

	}

	for ( int32_t i = 0; i < out_words && i < 4; i++ )
		out [ i ] = texel [ i ];

	lane.pc++;

}

void shade::processor_glsl_step ( processor_run& run, processor_lane& lane, const processor_instruction& at ) {

	const processor_module& module = *run.module;
	const uint32_t* operand = module.words.data ( ) + at.at;

	if ( at.count < 4 || operand [ 2 ] != module.glsl ) {

		processor_fail ( run, "an extended instruction set other than GLSL.std.450", SPIRV_OP_EXT_INST );
		lane.done = true;

		return;

	}

	uint32_t instruction = operand [ 3 ];
	uint32_t* out = processor_result ( run, lane, operand [ 1 ] );
	int32_t words = processor_value_type ( module, operand [ 1 ] ).words;
	const uint32_t* arguments [ 3 ] = { };
	int32_t sizes [ 3 ] = { };
	uint32_t zero [ 16 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		arguments [ i ] = 4 + i < at.count ? processor_value ( run, lane, operand [ 4 + i ] ) : zero;
		sizes [ i ] = 4 + i < at.count ? processor_value_type ( module, operand [ 4 + i ] ).words : 1;

	}

	if ( instruction == 33u || instruction == 34u ) {

		const processor_type& matrix = processor_value_type ( module, operand [ 4 ] );
		int32_t size = matrix.columns;

		if ( matrix.kind != processor_kind::MATRIX || size != matrix.rows || size > 4 ) {

			processor_fail ( run, "determinant and inverse take a square matrix", SPIRV_OP_EXT_INST );
			lane.done = true;

			return;

		}

		if ( instruction == 33u ) {

			double values [ 16 ] = { };

			for ( int32_t i = 0; i < size * size; i++ )
				values [ i ] = processor_real ( arguments [ 0 ] [ i ] );

			out [ 0 ] = processor_bits_of ( processor_determinant ( values, size ) );

		} else if ( !processor_inverse ( arguments [ 0 ], size, out ) ) {

			for ( int32_t i = 0; i < words; i++ )
				out [ i ] = 0;

		}

		lane.pc++;

		return;

	}

	if ( instruction == SPIRV_GLSL_PACK_UNORM_2X16 ) {

		uint32_t parts [ 2 ] = { };

		for ( int32_t i = 0; i < 2; i++ )
			parts [ i ] = static_cast < uint32_t > ( stock::round ( stock::clamp ( processor_real ( arguments [ 0 ] [ i ] ), 0.0f, 1.0f ) * 65535.0f ) );

		out [ 0 ] = parts [ 0 ] | parts [ 1 ] << 16;
		lane.pc++;

		return;

	}

	if ( instruction >= 66u && instruction <= 72u ) {

		if ( !processor_glsl_whole ( instruction, sizes [ 0 ], arguments [ 0 ], arguments [ 1 ], arguments [ 2 ], out ) )
			processor_fail ( run, "a GLSL.std.450 instruction is not supported", instruction );

		lane.pc++;

		return;

	}

	for ( int32_t i = 0; i < words; i++ ) {

		uint32_t a = arguments [ 0 ] [ sizes [ 0 ] == 1 ? 0 : i ];
		uint32_t b = arguments [ 1 ] [ sizes [ 1 ] == 1 ? 0 : i ];
		uint32_t c = arguments [ 2 ] [ sizes [ 2 ] == 1 ? 0 : i ];

		if ( !processor_glsl_each ( instruction, a, b, c, out [ i ] ) ) {

			processor_fail ( run, "a GLSL.std.450 instruction is not supported", instruction );
			lane.done = true;

			return;

		}

	}

	lane.pc++;

}

void shade::processor_matrix_step ( processor_run& run, processor_lane& lane, const processor_instruction& at ) {

	const processor_module& module = *run.module;
	const uint32_t* operand = module.words.data ( ) + at.at;
	uint32_t* out = processor_result ( run, lane, operand [ 1 ] );
	const uint32_t* a = processor_value ( run, lane, operand [ 2 ] );
	const uint32_t* b = at.count > 3 ? processor_value ( run, lane, operand [ 3 ] ) : nullptr;
	const processor_type& left = processor_value_type ( module, operand [ 2 ] );
	const processor_type& right = at.count > 3 ? processor_value_type ( module, operand [ 3 ] ) : processor_no_type;
	auto real = [ ] ( uint32_t bits ) { return static_cast < double > ( processor_real ( bits ) ); };

	switch ( at.code ) {

		case 84u:

			for ( int32_t c = 0; c < left.columns; c++ )
				for ( int32_t r = 0; r < left.rows; r++ )
					out [ r * left.columns + c ] = a [ c * left.rows + r ];

			break;

		case 142u:
		case 143u:

			for ( int32_t i = 0; i < left.words; i++ )
				out [ i ] = processor_bits ( processor_real ( a [ i ] ) * processor_real ( b [ 0 ] ) );

			break;

		case 144u:

			for ( int32_t c = 0; c < right.columns; c++ ) {

				double sum = 0.0;

				for ( int32_t r = 0; r < right.rows; r++ )
					sum += real ( a [ r ] ) * real ( b [ c * right.rows + r ] );

				out [ c ] = processor_bits_of ( sum );

			}

			break;

		case 145u:

			for ( int32_t r = 0; r < left.rows; r++ ) {

				double sum = 0.0;

				for ( int32_t c = 0; c < left.columns; c++ )
					sum += real ( a [ c * left.rows + r ] ) * real ( b [ c ] );

				out [ r ] = processor_bits_of ( sum );

			}

			break;

		case 146u:

			for ( int32_t c = 0; c < right.columns; c++ ) {

				for ( int32_t r = 0; r < left.rows; r++ ) {

					double sum = 0.0;

					for ( int32_t k = 0; k < left.columns; k++ )
						sum += real ( a [ k * left.rows + r ] ) * real ( b [ c * right.rows + k ] );

					out [ c * left.rows + r ] = processor_bits_of ( sum );

				}

			}

			break;

		case 147u:

			for ( int32_t c = 0; c < right.words; c++ )
				for ( int32_t r = 0; r < left.words; r++ )
					out [ c * left.words + r ] = processor_bits_of ( real ( a [ r ] ) * real ( b [ c ] ) );

			break;

		case 148u: {

			double sum = 0.0;

			for ( int32_t i = 0; i < left.words; i++ )
				sum += real ( a [ i ] ) * real ( b [ i ] );

			out [ 0 ] = processor_bits_of ( sum );

			break;

		}

		default:

			processor_fail ( run, "a matrix instruction is not supported", at.code );

			break;

	}

	lane.pc++;

}

void shade::processor_step ( processor_run& run, int32_t lane_index ) {

	const processor_module& module = *run.module;
	processor_lane& lane = run.lanes [ lane_index ];

	if ( lane.pc < 0 || lane.pc >= module.code.count ( ) ) {

		processor_fail ( run, "the shader ran past the end of its code", 0 );
		lane.done = true;

		return;

	}

	const processor_instruction& at = module.code [ lane.pc ];
	const uint32_t* operand = module.words.data ( ) + at.at;
	uint32_t code = at.code;
	auto value = [ & ] ( int32_t index ) { return processor_value ( run, lane, operand [ index ] ); };
	auto words_of = [ & ] ( int32_t index ) { return processor_value_type ( module, operand [ index ] ).words; };
	auto result = [ & ] ( ) { return processor_result ( run, lane, operand [ 1 ] ); };

	if ( processor_is_binary ( code ) ) {

		uint32_t* out = result ( );
		const uint32_t* a = value ( 2 );
		const uint32_t* b = value ( 3 );
		int32_t count = words_of ( 2 );
		int32_t other = words_of ( 3 );

		for ( int32_t i = 0; i < count; i++ )
			processor_binary ( code, a [ i ], b [ other == 1 ? 0 : i ], out [ i ] );

		lane.pc++;

		return;

	}

	if ( processor_is_unary ( code ) ) {

		uint32_t* out = result ( );
		const uint32_t* a = value ( 2 );
		int32_t count = words_of ( 2 );

		for ( int32_t i = 0; i < count; i++ )
			processor_unary ( code, a [ i ], out [ i ] );

		lane.pc++;

		return;

	}

	switch ( code ) {

		case 0u:
		case 5u:
		case 6u:
		case 8u:
		case 246u:
		case 247u:
		case 317u:

			lane.pc++;

			return;

		case SPIRV_OP_LABEL:

			lane.block = operand [ 0 ];
			lane.pc++;

			return;

		case 245u: {

			uint32_t kept [ 64 ] = { };
			int32_t start = lane.pc;
			int32_t end = start;
			int32_t used = 0;

			while ( end < module.code.count ( ) && module.code [ end ].code == 245u )
				end++;

			for ( int32_t k = start; k < end; k++ ) {

				const processor_instruction& phi = module.code [ k ];
				const uint32_t* pairs = module.words.data ( ) + phi.at;
				int32_t size = processor_value_type ( module, pairs [ 1 ] ).words;
				const uint32_t* chosen = nullptr;

				for ( int32_t p = 2; p + 1 < phi.count; p += 2 )
					if ( pairs [ p + 1 ] == lane.previous )
						chosen = processor_value ( run, lane, pairs [ p ] );

				for ( int32_t w = 0; w < size && used < 64; w++ )
					kept [ used++ ] = chosen ? chosen [ w ] : 0u;

			}

			used = 0;

			for ( int32_t k = start; k < end; k++ ) {

				const uint32_t* pairs = module.words.data ( ) + module.code [ k ].at;
				uint32_t* out = processor_result ( run, lane, pairs [ 1 ] );
				int32_t size = processor_value_type ( module, pairs [ 1 ] ).words;

				for ( int32_t w = 0; w < size && used < 64; w++ )
					out [ w ] = kept [ used++ ];

			}

			lane.pc = end;

			return;

		}

		case 249u:

			processor_jump ( run, lane, operand [ 0 ] );

			return;

		case 250u:

			processor_jump ( run, lane, value ( 0 ) [ 0 ] ? operand [ 1 ] : operand [ 2 ] );

			return;

		case 251u: {

			uint32_t selector = value ( 0 ) [ 0 ];
			uint32_t target = operand [ 1 ];

			for ( int32_t p = 2; p + 1 < at.count; p += 2 )
				if ( operand [ p ] == selector )
					target = operand [ p + 1 ];

			processor_jump ( run, lane, target );

			return;

		}

		case SPIRV_OP_DEMOTE:

			if ( lane.io )
				lane.io->killed = true;

			lane.pc++;

			return;

		case 252u:
		case 4416u:

			lane.done = true;

			if ( lane.io )
				lane.io->killed = true;

			return;

		case 253u:

			processor_return ( run, lane, nullptr, 0 );

			return;

		case 254u:

			processor_return ( run, lane, value ( 0 ), words_of ( 0 ) );

			return;

		case 255u:

			processor_fail ( run, "the shader reached a block marked unreachable", code );
			lane.done = true;

			return;

		case SPIRV_OP_FUNCTION_CALL: {

			uint32_t callee = operand [ 2 ];
			int32_t index = callee < module.bound ? module.function_at [ static_cast < int32_t > ( callee ) ] : -1;

			if ( index < 0 || lane.frames.count ( ) >= 64 ) {

				processor_fail ( run, "a call to an unknown function or calls nested too deeply", code );
				lane.done = true;

				return;

			}

			processor_enter ( run, index );

			const processor_function& function = module.functions [ index ];

			for ( int32_t p = 0; p < function.parameter_count && 3 + p < at.count; p++ ) {

				uint32_t* into = processor_result ( run, lane, function.parameters [ p ] );
				const uint32_t* from = value ( 3 + p );
				int32_t size = words_of ( 3 + p );

				for ( int32_t w = 0; w < size; w++ )
					into [ w ] = from [ w ];

			}

			processor_frame frame;

			frame.back = lane.pc;
			frame.result = operand [ 1 ];
			frame.block = lane.block;
			frame.previous = lane.previous;
			lane.frames.push ( frame );
			lane.pc = function.first;

			return;

		}

		case SPIRV_OP_VARIABLE:

			if ( at.count > 3 )
				processor_place ( run, lane, value ( 1 ), value ( 3 ) );

			lane.pc++;

			return;

		case SPIRV_OP_LOAD:

			processor_fetch ( run, lane, value ( 2 ), result ( ) );
			lane.pc++;

			return;

		case SPIRV_OP_STORE:

			processor_place ( run, lane, value ( 0 ), value ( 1 ) );
			lane.pc++;

			return;

		case SPIRV_OP_ATOMIC_ADD:
		case SPIRV_OP_ATOMIC_MAX:
		case SPIRV_OP_ATOMIC_OR: {

			uint32_t given = value ( 5 ) [ 0 ];
			uint32_t before = 0;

			processor_fetch ( run, lane, value ( 2 ), &before );

			uint32_t after = code == SPIRV_OP_ATOMIC_ADD ? before + given : code == SPIRV_OP_ATOMIC_OR ? before | given : before < given ? given : before;

			processor_place ( run, lane, value ( 2 ), &after );
			result ( ) [ 0 ] = before;
			lane.pc++;

			return;

		}

		case 63u: {

			uint32_t moved [ 256 ] = { };
			const uint32_t* source = value ( 1 );

			if ( processor_type_at ( module, source [ 2 ] ).words <= 256 ) {

				processor_fetch ( run, lane, source, moved );
				processor_place ( run, lane, value ( 0 ), moved );

			}

			lane.pc++;

			return;

		}

		case SPIRV_OP_ACCESS_CHAIN:
		case 66u:

			processor_chain ( run, lane, value ( 2 ), operand + 3, at.count - 3, result ( ) );
			lane.pc++;

			return;

		case 68u:

			result ( ) [ 0 ] = processor_array_length ( run, value ( 2 ), static_cast < int32_t > ( operand [ 3 ] ) );
			lane.pc++;

			return;

		case SPIRV_OP_COMPOSITE_CONSTRUCT: {

			uint32_t* out = result ( );
			int32_t size = words_of ( 1 );
			int32_t filled = 0;

			for ( int32_t i = 2; i < at.count; i++ ) {

				const uint32_t* part = value ( i );
				int32_t part_words = words_of ( i );

				for ( int32_t w = 0; w < part_words && filled < size; w++ )
					out [ filled++ ] = part [ w ];

			}

			lane.pc++;

			return;

		}

		case SPIRV_OP_COMPOSITE_EXTRACT: {

			uint32_t part = 0;
			uint32_t whole_type = operand [ 2 ] < module.bound ? module.type_of [ static_cast < int32_t > ( operand [ 2 ] ) ] : 0u;
			int32_t offset = processor_extract_at ( module, whole_type, operand + 3, at.count - 3, part );
			uint32_t* out = result ( );
			const uint32_t* from = value ( 2 );
			int32_t size = words_of ( 1 );

			for ( int32_t w = 0; w < size; w++ )
				out [ w ] = offset >= 0 ? from [ offset + w ] : 0u;

			lane.pc++;

			return;

		}

		case 82u: {

			uint32_t part = 0;
			int32_t offset = processor_extract_at ( module, operand [ 0 ], operand + 4, at.count - 4, part );
			uint32_t* out = result ( );
			const uint32_t* object = value ( 2 );
			const uint32_t* whole = value ( 3 );
			int32_t size = words_of ( 1 );
			int32_t object_words = words_of ( 2 );

			for ( int32_t w = 0; w < size; w++ )
				out [ w ] = whole [ w ];

			for ( int32_t w = 0; offset >= 0 && w < object_words; w++ )
				out [ offset + w ] = object [ w ];

			lane.pc++;

			return;

		}

		case 77u: {

			int32_t index = processor_whole ( run, lane, operand [ 3 ] );

			result ( ) [ 0 ] = index >= 0 && index < words_of ( 2 ) ? value ( 2 ) [ index ] : 0u;
			lane.pc++;

			return;

		}

		case 78u: {

			uint32_t* out = result ( );
			const uint32_t* vector = value ( 2 );
			int32_t size = words_of ( 1 );
			int32_t index = processor_whole ( run, lane, operand [ 4 ] );

			for ( int32_t w = 0; w < size; w++ )
				out [ w ] = w == index ? value ( 3 ) [ 0 ] : vector [ w ];

			lane.pc++;

			return;

		}

		case 79u: {

			uint32_t picked [ 16 ] = { };
			const uint32_t* first = value ( 2 );
			const uint32_t* second = value ( 3 );
			int32_t first_size = words_of ( 2 );
			int32_t count = at.count - 4;

			for ( int32_t i = 0; i < count && i < 16; i++ ) {

				uint32_t lane_at = operand [ 4 + i ];

				picked [ i ] = lane_at == 0xFFFFFFFFu ? 0u : static_cast < int32_t > ( lane_at ) < first_size ? first [ lane_at ] : second [ lane_at - static_cast < uint32_t > ( first_size ) ];

			}

			uint32_t* out = result ( );

			for ( int32_t i = 0; i < count && i < 16; i++ )
				out [ i ] = picked [ i ];

			lane.pc++;

			return;

		}

		case 400u: {

			uint32_t* out = result ( );
			const uint32_t* from = value ( 2 );
			int32_t size = words_of ( 1 );

			for ( int32_t w = 0; w < size; w++ )
				out [ w ] = from [ w ];

			lane.pc++;

			return;

		}

		case 154u:
		case 155u: {

			const uint32_t* a = value ( 2 );
			int32_t count = words_of ( 2 );
			bool any = false;
			bool all = true;

			for ( int32_t i = 0; i < count; i++ ) {

				any = any || a [ i ] != 0;
				all = all && a [ i ] != 0;

			}

			result ( ) [ 0 ] = ( code == 154u ? any : all ) ? 1u : 0u;
			lane.pc++;

			return;

		}

		case 169u: {

			uint32_t* out = result ( );
			const uint32_t* test = value ( 2 );
			const uint32_t* yes = value ( 3 );
			const uint32_t* no = value ( 4 );
			int32_t size = words_of ( 1 );
			bool scalar = words_of ( 2 ) == 1;

			for ( int32_t w = 0; w < size; w++ )
				out [ w ] = test [ scalar ? 0 : w ] ? yes [ w ] : no [ w ];

			lane.pc++;

			return;

		}

		case SPIRV_OP_EXT_INST:

			processor_glsl_step ( run, lane, at );

			return;

		case 84u:
		case 142u:
		case 143u:
		case 144u:
		case 145u:
		case 146u:
		case 147u:
		case 148u:

			processor_matrix_step ( run, lane, at );

			return;

		case 207u:
		case 208u:
		case 209u:
		case 210u:
		case 211u:
		case 212u:
		case 213u:
		case 214u:
		case 215u: {

			uint32_t* out = result ( );
			int32_t size = words_of ( 1 );
			bool coarse = code >= 213u;
			bool width = code == 209u || code == 212u || code == 215u;
			bool across = code == 207u || code == 210u || code == 213u;

			for ( int32_t i = 0; i < size; i++ ) {

				float dx = processor_slope ( run, lane_index, operand [ 2 ], i, true, coarse );
				float dy = processor_slope ( run, lane_index, operand [ 2 ], i, false, coarse );

				out [ i ] = processor_bits ( width ? stock::abs ( dx ) + stock::abs ( dy ) : across ? dx : dy );

			}

			lane.pc++;

			return;

		}

		case 86u:
		case 87u:
		case 88u:
		case 89u:
		case 90u:
		case 95u:
		case 96u:
		case 97u:
		case 98u:
		case 99u:
		case 100u:
		case 103u:
		case 104u:
		case 106u:

			processor_image_step ( run, lane_index, at );

			return;

		case SPIRV_OP_RAY_QUERY_BEGIN:
		case SPIRV_OP_RAY_QUERY_PROCEED:
		case SPIRV_OP_RAY_QUERY_KIND:
		case SPIRV_OP_RAY_QUERY_AWAY:
		case SPIRV_OP_RAY_QUERY_ITEM:
		case SPIRV_OP_RAY_QUERY_TRIANGLE:
		case SPIRV_OP_RAY_QUERY_PLACE:

			processor_ray_step ( run, lane, at );

			return;

		case 224u:
		case 225u:

			lane.pc++;

			return;

		default:

			processor_fail ( run, "the reference does not run this instruction", code );
			lane.done = true;

			return;

	}

}