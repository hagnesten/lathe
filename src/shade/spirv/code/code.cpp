#include "shade/spirv/code/code.h"
#include "shade/calls/calls.h"
#include "shade/expressions/expressions.h"

void shade::emit_label ( emitter& out, uint32_t id ) {

	out.code.op ( SPIRV_OP_LABEL, id );
	out.block = id;
	out.open = true;

}

void shade::emit_branch ( emitter& out, uint32_t target ) {

	if ( !out.open )
		return;

	out.code.op ( 249u, target );
	out.open = false;

}

uint32_t shade::emit_operation ( emitter& out, uint32_t code, uint32_t type_id, uint32_t a, uint32_t b ) {

	uint32_t made = emit_id ( out );

	if ( b )
		out.code.op ( code, type_id, made, a, b );
	else
		out.code.op ( code, type_id, made, a );

	return made;

}

uint32_t shade::emit_temporary ( emitter& out, const type* of ) {

	uint32_t made = emit_id ( out );

	out.locals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, SPIRV_STORAGE_FUNCTION, emit_type_of ( out, of, EMIT_PLAIN ) ), made, SPIRV_STORAGE_FUNCTION );

	return made;

}

uint32_t shade::emit_load ( emitter& out, const type* of, uint32_t pointer ) {

	uint32_t made = emit_id ( out );

	out.code.op ( SPIRV_OP_LOAD, emit_type_of ( out, of, EMIT_PLAIN ), made, pointer );

	return made;

}

int32_t shade::emit_layout_of ( uint32_t storage ) {

	if ( storage == SPIRV_STORAGE_UNIFORM || storage == SPIRV_STORAGE_PUSH_CONSTANT )
		return EMIT_STD140;

	if ( storage == SPIRV_STORAGE_STORAGE_BUFFER )
		return EMIT_STD430;

	return EMIT_PLAIN;

}

uint32_t shade::emit_load_place ( emitter& out, const type* of, uint32_t pointer, uint32_t storage ) {

	int32_t layout = emit_layout_of ( storage );

	if ( layout == EMIT_PLAIN || of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR || of->kind == type_kind::MATRIX )
		return emit_load ( out, of, pointer );

	uint32_t loaded = emit_id ( out );

	out.code.op ( SPIRV_OP_LOAD, emit_type_of ( out, of, layout ), loaded, pointer );

	return emit_operation ( out, 400u, emit_type_of ( out, of, EMIT_PLAIN ), loaded, 0 );

}

uint32_t shade::emit_inside ( emitter& out, uint32_t buffer, uint32_t at, const type* of ) {

	const type* natural = type_number ( out.state->types, scalar::UINT, 1 );
	uint32_t type_id = emit_type_of ( out, natural, EMIT_PLAIN );
	uint32_t count = emit_id ( out );

	out.code.op ( 68u, type_id, count, buffer, 0 );

	if ( of->of != scalar::UINT )
		at = emit_operation ( out, 124u, type_id, at, 0 );

	return emit_extended ( out, natural, 38u, at, emit_operation ( out, 130u, type_id, count, emit_natural ( out, 1u ) ), 0 );

}

uint32_t shade::emit_pointer_to ( emitter& out, node* of, uint32_t& storage ) {

	switch ( of->kind ) {

		case node_kind::VARIABLE: {

			emit_place* place_found = emit_place_of ( out, of->refers );

			if ( !place_found || place_found->handle )
				return 0;

			storage = place_found->storage;

			return place_found->pointer;

		}

		case node_kind::MEMBER: {

			uint32_t base = emit_pointer_to ( out, of->first, storage );

			if ( !base )
				return 0;

			uint32_t pointee = emit_type_of ( out, of->of, emit_layout_of ( storage ) );
			uint32_t made = emit_id ( out );

			out.code.op ( SPIRV_OP_ACCESS_CHAIN, emit_pointer_of ( out, storage, pointee ), made, base, emit_whole ( out, of->index ) );

			return made;

		}

		case node_kind::INDEX: {

			uint32_t base = emit_pointer_to ( out, of->first, storage );

			if ( !base )
				return 0;

			uint32_t at = emit_value ( out, of->second );

			if ( out.state->guarded && of->where.file > 0 && of->first->of->kind == type_kind::BUFFER )
				at = emit_inside ( out, base, at, of->second->of );

			uint32_t pointee = emit_type_of ( out, of->of, emit_layout_of ( storage ) );
			uint32_t made = emit_id ( out );

			if ( of->first->of->kind == type_kind::BUFFER )
				out.code.op ( SPIRV_OP_ACCESS_CHAIN, emit_pointer_of ( out, storage, pointee ), made, base, emit_whole ( out, 0 ), at );
			else
				out.code.op ( SPIRV_OP_ACCESS_CHAIN, emit_pointer_of ( out, storage, pointee ), made, base, at );

			if ( of->of->kind == type_kind::TEXTURE )
				out.notes.op ( SPIRV_OP_DECORATE, made, SPIRV_DECORATION_NON_UNIFORM );

			return made;

		}

		default:

			return 0;

	}

}

void shade::emit_store_to ( emitter& out, node* target, uint32_t value ) {

	uint32_t storage = 0;

	if ( target->kind == node_kind::SWIZZLE ) {

		uint32_t base = emit_pointer_to ( out, target->first, storage );
		const type* whole = target->first->of;

		if ( !base )
			return;

		uint32_t old = emit_load ( out, whole, base );
		uint32_t made = emit_id ( out );

		if ( target->lane_count == 1 ) {

			out.code.op ( 82u, emit_type_of ( out, whole, EMIT_PLAIN ), made, value, old, target->lanes [ 0 ] );

		} else {

			out.code.begin ( 79u );
			out.code.put ( emit_type_of ( out, whole, EMIT_PLAIN ) );
			out.code.put ( made );
			out.code.put ( old );
			out.code.put ( value );

			for ( int32_t lane = 0; lane < whole->rows; lane++ ) {

				uint32_t pick = static_cast < uint32_t > ( lane );

				for ( int32_t k = 0; k < target->lane_count; k++ )
					if ( target->lanes [ k ] == lane )
						pick = static_cast < uint32_t > ( whole->rows + k );

				out.code.put ( pick );

			}

			out.code.end ( );

		}

		out.code.op ( SPIRV_OP_STORE, base, made );

		return;

	}

	uint32_t pointer = emit_pointer_to ( out, target, storage );

	if ( !pointer )
		return;

	int32_t layout = emit_layout_of ( storage );

	if ( layout != EMIT_PLAIN && target->of->kind != type_kind::SCALAR && target->of->kind != type_kind::VECTOR && target->of->kind != type_kind::MATRIX )
		value = emit_operation ( out, 400u, emit_type_of ( out, target->of, layout ), value, 0 );

	out.code.op ( SPIRV_OP_STORE, pointer, value );

}

uint32_t shade::emit_composite ( emitter& out, const type* of, const uint32_t* parts, int32_t count ) {

	uint32_t result = emit_id ( out );

	out.globals.begin ( SPIRV_OP_CONSTANT_COMPOSITE );
	out.globals.put ( emit_type_of ( out, of, EMIT_PLAIN ) );
	out.globals.put ( result );

	for ( int32_t i = 0; i < count; i++ )
		out.globals.put ( parts [ i ] );

	out.globals.end ( );

	return result;

}

int32_t shade::emit_scalars_of ( emitter& out, node* item, uint32_t* into, int32_t room ) {

	uint32_t bits = 0;

	if ( item->of->kind == type_kind::SCALAR ) {

		if ( !node_known ( item, bits ) || room < 1 )
			return -1;

		into [ 0 ] = emit_constant_of ( out, item->of, bits );

		return 1;

	}

	if ( item->kind == node_kind::CONVERT && item->first->of->kind == type_kind::SCALAR && item->first->of->of == item->of->of ) {

		if ( !node_known ( item->first, bits ) || room < item->of->rows )
			return -1;

		for ( int32_t i = 0; i < item->of->rows; i++ )
			into [ i ] = emit_constant_of ( out, item->first->of, bits );

		return item->of->rows;

	}

	if ( item->kind != node_kind::CONSTRUCT || slice_is ( item->label, "resize" ) )
		return -1;

	int32_t count = 0;

	for ( node* argument = item->first; argument; argument = argument->next ) {

		int32_t got = emit_scalars_of ( out, argument, into + count, room - count );

		if ( got < 0 )
			return -1;

		count += got;

	}

	return count;

}

uint32_t shade::emit_list ( emitter& out, node* made, const type* of ) {

	uint32_t bits = 0;

	if ( of->kind == type_kind::SCALAR ) {

		if ( node_known ( made, bits ) )
			return emit_constant_of ( out, of, bits );

		fail ( *out.report, made->where, "a constant takes a value known while compiling" );

		return emit_constant_of ( out, of, 0 );

	}

	if ( of->kind == type_kind::VECTOR || of->kind == type_kind::MATRIX ) {

		uint32_t scalars [ 16 ] = { };
		int32_t count = emit_scalars_of ( out, made, scalars, 16 );

		if ( count != of->rows * of->columns ) {

			fail ( *out.report, made->where, "a constant takes a value known while compiling" );

			return emit_constant_of ( out, of->kind == type_kind::VECTOR ? of : type_number ( out.state->types, scalar::FLOAT, 1 ), 0 );

		}

		if ( of->kind == type_kind::VECTOR )
			return emit_composite ( out, of, scalars, count );

		uint32_t columns [ 4 ] = { };
		const type* column = type_column ( out.state->types, of );

		for ( int32_t c = 0; c < of->columns; c++ )
			columns [ c ] = emit_composite ( out, column, scalars + c * of->rows, of->rows );

		return emit_composite ( out, of, columns, of->columns );

	}

	uint32_t parts [ 256 ] = { };
	int32_t count = 0;

	for ( node* item = made->first; item && count < 256; item = item->next ) {

		const type* item_type = of->kind == type_kind::ARRAY ? of->element : of->fields [ count ].of;

		parts [ count++ ] = emit_list ( out, item, item_type );

	}

	return emit_composite ( out, of, parts, count );

}

uint32_t shade::emit_list_value ( emitter& out, node* made, const type* of ) {

	uint32_t parts [ 256 ] = { };
	int32_t count = 0;
	int32_t index = 0;

	for ( node* item = made->first; item && count < 256; item = item->next, index++ ) {

		const type* item_type = of->kind == type_kind::ARRAY ? of->element : of->fields [ index ].of;

		parts [ count++ ] = item->kind == node_kind::LIST ? emit_list_value ( out, item, item_type ) : emit_value ( out, item );

	}

	uint32_t result = emit_id ( out );

	out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
	out.code.put ( emit_type_of ( out, of, EMIT_PLAIN ) );
	out.code.put ( result );

	for ( int32_t i = 0; i < count; i++ )
		out.code.put ( parts [ i ] );

	out.code.end ( );

	return result;

}

uint32_t shade::emit_convert ( emitter& out, node* made ) {

	const type* from = made->first->of;
	const type* to = made->of;
	uint32_t value = emit_value ( out, made->first );

	if ( from->kind == type_kind::SCALAR && to->kind == type_kind::VECTOR ) {

		value = emit_change ( out, from, type_number ( out.state->types, to->of, 1 ), value );

		return emit_spread ( out, to, value );

	}

	return emit_change ( out, from, to, value );

}

uint32_t shade::emit_change ( emitter& out, const type* from, const type* to, uint32_t value ) {

	if ( from->of == to->of )
		return value;

	uint32_t to_id = emit_type_of ( out, to, EMIT_PLAIN );

	if ( from->of == scalar::BOOL ) {

		uint32_t one = emit_constant_of ( out, to, to->of == scalar::FLOAT ? float_bits_of ( 1.0f ) : 1u );
		uint32_t zero = emit_constant_of ( out, to, 0u );
		uint32_t result = emit_id ( out );

		out.code.op ( 169u, to_id, result, value, one, zero );

		return result;

	}

	if ( to->of == scalar::BOOL ) {

		uint32_t zero = emit_constant_of ( out, from, 0u );

		return emit_operation ( out, from->of == scalar::FLOAT ? 183u : 171u, to_id, value, zero );

	}

	uint32_t code = 124u;

	if ( from->of == scalar::FLOAT )
		code = to->of == scalar::INT ? 110u : 109u;
	else if ( to->of == scalar::FLOAT )
		code = from->of == scalar::INT ? 111u : 112u;

	return emit_operation ( out, code, to_id, value, 0 );

}

uint32_t shade::emit_column_part ( emitter& out, uint32_t matrix, int32_t column, int32_t row ) {

	uint32_t made = emit_id ( out );

	out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, emit_type_of ( out, type_number ( out.state->types, scalar::FLOAT, 1 ), EMIT_PLAIN ), made, matrix, column, row );

	return made;

}

uint32_t shade::emit_construct ( emitter& out, node* made ) {

	const type* of = made->of;
	uint32_t type_id = emit_type_of ( out, of, EMIT_PLAIN );
	uint32_t values [ 64 ] = { };
	int32_t count = 0;

	for ( node* argument = made->first; argument && count < 64; argument = argument->next )
		values [ count++ ] = emit_value ( out, argument );

	if ( count == 1 && types_same ( made->first->of, of ) )
		return values [ 0 ];

	if ( of->kind == type_kind::MATRIX && slice_is ( made->label, "resize" ) ) {

		const type* source = made->first->of;
		uint32_t columns [ 4 ] = { };

		for ( int32_t c = 0; c < of->columns; c++ ) {

			uint32_t parts [ 4 ] = { };

			for ( int32_t r = 0; r < of->rows; r++ ) {

				if ( c < source->columns && r < source->rows )
					parts [ r ] = emit_column_part ( out, values [ 0 ], c, r );
				else
					parts [ r ] = emit_real ( out, r == c ? 1.0f : 0.0f );

			}

			columns [ c ] = emit_id ( out );
			out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
			out.code.put ( emit_type_of ( out, type_column ( out.state->types, of ), EMIT_PLAIN ) );
			out.code.put ( columns [ c ] );

			for ( int32_t r = 0; r < of->rows; r++ )
				out.code.put ( parts [ r ] );

			out.code.end ( );

		}

		uint32_t result = emit_id ( out );

		out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
		out.code.put ( type_id );
		out.code.put ( result );

		for ( int32_t c = 0; c < of->columns; c++ )
			out.code.put ( columns [ c ] );

		out.code.end ( );

		return result;

	}

	if ( of->kind == type_kind::MATRIX && slice_is ( made->label, "scalars" ) ) {

		uint32_t columns [ 4 ] = { };

		for ( int32_t c = 0; c < of->columns; c++ ) {

			columns [ c ] = emit_id ( out );
			out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
			out.code.put ( emit_type_of ( out, type_column ( out.state->types, of ), EMIT_PLAIN ) );
			out.code.put ( columns [ c ] );

			for ( int32_t r = 0; r < of->rows; r++ )
				out.code.put ( values [ c * of->rows + r ] );

			out.code.end ( );

		}

		for ( int32_t c = 0; c < of->columns; c++ )
			values [ c ] = columns [ c ];

		count = of->columns;

	}

	uint32_t result = emit_id ( out );

	out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
	out.code.put ( type_id );
	out.code.put ( result );

	for ( int32_t i = 0; i < count; i++ )
		out.code.put ( values [ i ] );

	out.code.end ( );

	return result;

}

uint32_t shade::emit_arithmetic ( emitter& out, token_kind operation, const type* of, uint32_t a, uint32_t b ) {

	scalar kind = of->of;
	bool real = kind == scalar::FLOAT;
	bool sign = kind == scalar::INT;
	bool truth = kind == scalar::BOOL;
	uint32_t code = 0;
	bool compare = false;

	switch ( operation ) {

		case token_kind::PLUS: code = real ? 129u : 128u; break;
		case token_kind::MINUS: code = real ? 131u : 130u; break;
		case token_kind::STAR: code = real ? 133u : 132u; break;
		case token_kind::SLASH: code = real ? 136u : sign ? 135u : 134u; break;
		case token_kind::PERCENT: code = sign ? 138u : 137u; break;
		case token_kind::LESS: code = real ? 184u : sign ? 177u : 176u; compare = true; break;
		case token_kind::GREATER: code = real ? 186u : sign ? 173u : 172u; compare = true; break;
		case token_kind::LESS_EQUAL: code = real ? 188u : sign ? 179u : 178u; compare = true; break;
		case token_kind::GREATER_EQUAL: code = real ? 190u : sign ? 175u : 174u; compare = true; break;
		case token_kind::EQUAL_EQUAL: code = real ? 180u : truth ? 164u : 170u; compare = true; break;
		case token_kind::BANG_EQUAL: code = real ? 183u : truth ? 165u : 171u; compare = true; break;
		case token_kind::AMPERSAND: code = 199u; break;
		case token_kind::BAR: code = 197u; break;
		case token_kind::CARET: code = 198u; break;
		case token_kind::SHIFT_LEFT: code = 196u; break;
		case token_kind::SHIFT_RIGHT: code = sign ? 195u : 194u; break;
		default: return 0;

	}

	const type* result = compare ? type_number ( out.state->types, scalar::BOOL, of->rows ) : of;
	uint32_t type_id = emit_type_of ( out, result, EMIT_PLAIN );

	if ( operation == token_kind::PERCENT && sign ) {

		uint32_t quotient = emit_operation ( out, 135u, type_id, a, b );

		return emit_operation ( out, 130u, type_id, a, emit_operation ( out, 132u, type_id, quotient, b ) );

	}

	return emit_operation ( out, code, type_id, a, b );

}

uint32_t shade::emit_binary ( emitter& out, node* made ) {

	const type* left = made->first->of;
	const type* right = made->second->of;
	uint32_t a = emit_value ( out, made->first );
	uint32_t b = emit_value ( out, made->second );
	uint32_t type_id = emit_type_of ( out, made->of, EMIT_PLAIN );

	if ( left->kind == type_kind::MATRIX || right->kind == type_kind::MATRIX ) {

		if ( made->operation == token_kind::STAR ) {

			if ( left->kind == type_kind::MATRIX && right->kind == type_kind::VECTOR )
				return emit_operation ( out, 145u, type_id, a, b );

			if ( left->kind == type_kind::VECTOR && right->kind == type_kind::MATRIX )
				return emit_operation ( out, 144u, type_id, a, b );

			if ( left->kind == type_kind::MATRIX && right->kind == type_kind::MATRIX )
				return emit_operation ( out, 146u, type_id, a, b );

			if ( left->kind == type_kind::MATRIX )
				return emit_operation ( out, 143u, type_id, a, b );

			return emit_operation ( out, 143u, type_id, b, a );

		}

		if ( made->operation == token_kind::SLASH ) {

			uint32_t inverse = emit_operation ( out, 136u, emit_type_of ( out, right, EMIT_PLAIN ), emit_real ( out, 1.0f ), b );

			return emit_operation ( out, 143u, type_id, a, inverse );

		}

		uint32_t columns [ 4 ] = { };
		const type* column = type_column ( out.state->types, left );

		for ( int32_t c = 0; c < left->columns; c++ ) {

			uint32_t x = emit_id ( out );
			uint32_t y = emit_id ( out );

			out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, emit_type_of ( out, column, EMIT_PLAIN ), x, a, c );
			out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, emit_type_of ( out, column, EMIT_PLAIN ), y, b, c );
			columns [ c ] = emit_arithmetic ( out, made->operation, column, x, y );

		}

		uint32_t result = emit_id ( out );

		out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
		out.code.put ( type_id );
		out.code.put ( result );

		for ( int32_t c = 0; c < left->columns; c++ )
			out.code.put ( columns [ c ] );

		out.code.end ( );

		return result;

	}

	return emit_arithmetic ( out, made->operation, left, a, b );

}

uint32_t shade::emit_logic ( emitter& out, node* made ) {

	bool both = made->operation == token_kind::AND_AND;
	uint32_t left = emit_value ( out, made->first );
	uint32_t left_block = out.block;
	uint32_t right_label = emit_id ( out );
	uint32_t merge = emit_id ( out );
	uint32_t truth = emit_type_of ( out, made->of, EMIT_PLAIN );

	out.code.op ( 247u, merge, 0 );
	out.code.op ( 250u, left, both ? right_label : merge, both ? merge : right_label );
	out.open = false;
	emit_label ( out, right_label );

	uint32_t right = emit_value ( out, made->second );
	uint32_t right_block = out.block;

	emit_branch ( out, merge );
	emit_label ( out, merge );

	uint32_t result = emit_id ( out );

	out.code.op ( 245u, truth, result, left, left_block, right, right_block );

	return result;

}

uint32_t shade::emit_choose ( emitter& out, node* made ) {

	uint32_t test = emit_value ( out, made->first );
	uint32_t yes = emit_id ( out );
	uint32_t no = emit_id ( out );
	uint32_t merge = emit_id ( out );

	out.code.op ( 247u, merge, 0 );
	out.code.op ( 250u, test, yes, no );
	out.open = false;
	emit_label ( out, yes );

	uint32_t a = emit_value ( out, made->second );
	uint32_t a_block = out.block;

	emit_branch ( out, merge );
	emit_label ( out, no );

	uint32_t b = emit_value ( out, made->third );
	uint32_t b_block = out.block;

	emit_branch ( out, merge );
	emit_label ( out, merge );

	uint32_t result = emit_id ( out );

	out.code.op ( 245u, emit_type_of ( out, made->of, EMIT_PLAIN ), result, a, a_block, b, b_block );

	return result;

}

uint32_t shade::emit_unary ( emitter& out, node* made ) {

	uint32_t value = emit_value ( out, made->first );
	uint32_t type_id = emit_type_of ( out, made->of, EMIT_PLAIN );

	switch ( made->operation ) {

		case token_kind::MINUS:

			if ( made->of->kind == type_kind::MATRIX )
				return emit_operation ( out, 143u, type_id, value, emit_real ( out, -1.0f ) );

			return emit_operation ( out, made->of->of == scalar::FLOAT ? 127u : 126u, type_id, value, 0 );

		case token_kind::BANG: return emit_operation ( out, 168u, type_id, value, 0 );
		case token_kind::TILDE: return emit_operation ( out, 200u, type_id, value, 0 );
		default: return value;

	}

}

uint32_t shade::emit_assign ( emitter& out, node* made ) {

	if ( made->operation == token_kind::ASSIGN ) {

		uint32_t value = emit_value ( out, made->second );

		emit_store_to ( out, made->first, value );

		return value;

	}

	token_kind operation = token_kind::PLUS;

	switch ( made->operation ) {

		case token_kind::MINUS_ASSIGN: operation = token_kind::MINUS; break;
		case token_kind::STAR_ASSIGN: operation = token_kind::STAR; break;
		case token_kind::SLASH_ASSIGN: operation = token_kind::SLASH; break;
		case token_kind::PERCENT_ASSIGN: operation = token_kind::PERCENT; break;
		case token_kind::AND_ASSIGN: operation = token_kind::AMPERSAND; break;
		case token_kind::OR_ASSIGN: operation = token_kind::BAR; break;
		case token_kind::XOR_ASSIGN: operation = token_kind::CARET; break;
		case token_kind::SHIFT_LEFT_ASSIGN: operation = token_kind::SHIFT_LEFT; break;
		case token_kind::SHIFT_RIGHT_ASSIGN: operation = token_kind::SHIFT_RIGHT; break;
		default: break;

	}

	uint32_t old = emit_value ( out, made->first );
	uint32_t right = emit_value ( out, made->second );
	uint32_t result = 0;

	if ( made->first->of->kind == type_kind::MATRIX )
		result = emit_operation ( out, 146u, emit_type_of ( out, made->of, EMIT_PLAIN ), old, right );
	else
		result = emit_arithmetic ( out, operation, made->first->of, old, right );

	emit_store_to ( out, made->first, result );

	return result;

}

uint32_t shade::emit_step ( emitter& out, node* made ) {

	const type* of = made->first->of;
	uint32_t old = emit_value ( out, made->first );
	uint32_t one = emit_constant_of ( out, of, of->of == scalar::FLOAT ? float_bits_of ( 1.0f ) : 1u );
	uint32_t result = emit_arithmetic ( out, made->operation == token_kind::PLUS_PLUS ? token_kind::PLUS : token_kind::MINUS, of, old, one );

	emit_store_to ( out, made->first, result );

	return made->prefix ? result : old;

}

uint32_t shade::emit_invoke ( emitter& out, node* made ) {

	function* callee = made->callee;
	uint32_t arguments [ CHECKER_PARAMETERS_MOST ] = { };
	uint32_t temporaries [ CHECKER_PARAMETERS_MOST ] = { };
	node* given [ CHECKER_PARAMETERS_MOST ] = { };
	int32_t count = 0;

	for ( node* argument = made->first; argument && count < CHECKER_PARAMETERS_MOST; argument = argument->next ) {

		variable* parameter = callee->parameters [ count ];

		given [ count ] = argument;

		if ( parameter->mode == passing::IN ) {

			arguments [ count ] = emit_value ( out, argument );

		} else {

			temporaries [ count ] = emit_temporary ( out, parameter->of );

			if ( parameter->mode == passing::INOUT )
				out.code.op ( SPIRV_OP_STORE, temporaries [ count ], emit_value ( out, argument ) );

			arguments [ count ] = temporaries [ count ];

		}

		count++;

	}

	uint32_t result = emit_id ( out );

	out.code.begin ( SPIRV_OP_FUNCTION_CALL );
	out.code.put ( emit_type_of ( out, callee->returns, EMIT_PLAIN ) );
	out.code.put ( result );
	out.code.put ( emit_function_id ( out, callee ) );

	for ( int32_t i = 0; i < count; i++ )
		out.code.put ( arguments [ i ] );

	out.code.end ( );

	for ( int32_t i = 0; i < count; i++ )
		if ( temporaries [ i ] )
			emit_store_to ( out, given [ i ], emit_load ( out, callee->parameters [ i ]->of, temporaries [ i ] ) );

	return result;

}

uint32_t shade::emit_extended ( emitter& out, const type* of, uint32_t instruction, uint32_t a, uint32_t b, uint32_t c ) {

	uint32_t made = emit_id ( out );

	out.code.begin ( SPIRV_OP_EXT_INST );
	out.code.put ( emit_type_of ( out, of, EMIT_PLAIN ) );
	out.code.put ( made );
	out.code.put ( out.glsl );
	out.code.put ( instruction );
	out.code.put ( a );

	if ( b )
		out.code.put ( b );

	if ( c )
		out.code.put ( c );

	out.code.end ( );

	return made;

}

uint32_t shade::emit_texture_call ( emitter& out, node* made ) {

	intrinsic which = static_cast < intrinsic > ( made->intrinsic );
	node* source = made->first;
	uint32_t image = emit_value ( out, source );
	uint32_t result_type = emit_type_of ( out, made->of, EMIT_PLAIN );
	uint32_t result = emit_id ( out );
	bool from_table = source->kind == node_kind::INDEX;

	if ( from_table )
		out.notes.op ( SPIRV_OP_DECORATE, image, SPIRV_DECORATION_NON_UNIFORM );

	uint32_t given [ 4 ] = { };
	uint32_t pair = 0;
	int32_t count = 0;

	if ( which != intrinsic::LOAD && which != intrinsic::STORE && which != intrinsic::SIZE && which != intrinsic::LEVELS ) {

		for ( node* argument = source->next; argument && count < 4; argument = argument->next )
			given [ count++ ] = emit_value ( out, argument );

		pair = emit_id ( out );
		out.code.op ( 86u, emit_sampled_image_type ( out, emit_type_of ( out, source->of, EMIT_PLAIN ) ), pair, image, given [ 0 ] );

		if ( from_table )
			out.notes.op ( SPIRV_OP_DECORATE, pair, SPIRV_DECORATION_NON_UNIFORM );

	}

	switch ( which ) {

		case intrinsic::SAMPLE:

			out.code.op ( 87u, result_type, result, pair, given [ 1 ] );

			return result;

		case intrinsic::SAMPLE_LEVEL:

			out.code.op ( 88u, result_type, result, pair, given [ 1 ], 2u, given [ 2 ] );

			return result;

		case intrinsic::SAMPLE_BIAS:

			out.code.op ( 87u, result_type, result, pair, given [ 1 ], 1u, given [ 2 ] );

			return result;

		case intrinsic::SAMPLE_GRAD:

			out.code.op ( 88u, result_type, result, pair, given [ 1 ], 4u, given [ 2 ], given [ 3 ] );

			return result;

		case intrinsic::SAMPLE_COMPARE:

			out.code.op ( 89u, result_type, result, pair, given [ 1 ], given [ 2 ] );

			return result;

		case intrinsic::GATHER:

			out.code.op ( 96u, result_type, result, pair, given [ 1 ], emit_whole ( out, 0 ) );

			return result;

		case intrinsic::LOAD:

			if ( source->of->kind == type_kind::IMAGE ) {

				out.code.op ( 98u, result_type, result, image, emit_value ( out, source->next ) );

				return result;

			}

			out.code.op ( 95u, result_type, result, image, emit_value ( out, source->next ), source->of->shape == texture_shape::TWO_D_SAMPLES ? 64u : 2u, emit_value ( out, source->next->next ) );

			return result;

		case intrinsic::STORE:

			out.code.op ( 99u, image, emit_value ( out, source->next ), emit_value ( out, source->next->next ) );

			return result;

		case intrinsic::SIZE:

			out.query = true;

			if ( source->of->kind == type_kind::IMAGE || source->of->shape == texture_shape::TWO_D_SAMPLES )
				out.code.op ( 104u, result_type, result, image );
			else
				out.code.op ( 103u, result_type, result, image, emit_whole ( out, 0 ) );

			return result;

		case intrinsic::LEVELS:

			out.query = true;
			out.code.op ( 106u, result_type, result, image );

			return result;

		default:

			return result;

	}

}

uint32_t shade::emit_ray_call ( emitter& out, node* made ) {

	const type_table& kinds = out.state->types;
	const type* natural = type_number ( kinds, scalar::UINT, 1 );
	bool nearest = made->intrinsic == static_cast < int32_t > ( intrinsic::TRACE );
	uint32_t given [ 5 ] = { };
	int32_t count = 0;

	for ( node* argument = made->first; argument && count < 5; argument = argument->next )
		given [ count++ ] = emit_value ( out, argument );

	if ( !out.ray_query ) {

		uint32_t query = emit_id ( out );

		out.globals.op ( SPIRV_OP_TYPE_RAY_QUERY, query );
		out.ray_query = emit_id ( out );
		out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, SPIRV_STORAGE_PRIVATE, query ), out.ray_query, SPIRV_STORAGE_PRIVATE );
		out.interface.push ( out.ray_query );

	}

	uint32_t number = emit_type_of ( out, natural, EMIT_PLAIN );
	uint32_t truth = emit_type_of ( out, type_number ( kinds, scalar::BOOL, 1 ), EMIT_PLAIN );
	uint32_t committed = emit_natural ( out, 1u );
	uint32_t kind = emit_id ( out );
	uint32_t met = emit_id ( out );

	out.code.op ( SPIRV_OP_RAY_QUERY_BEGIN, out.ray_query, given [ 0 ], emit_natural ( out, nearest ? SPIRV_RAY_SOLID : SPIRV_RAY_SOLID | SPIRV_RAY_FIRST ), emit_natural ( out, 0xFFu ), given [ 1 ], given [ 2 ], given [ 3 ], given [ 4 ] );
	out.code.op ( SPIRV_OP_RAY_QUERY_PROCEED, truth, emit_id ( out ), out.ray_query );
	out.code.op ( SPIRV_OP_RAY_QUERY_KIND, number, kind, out.ray_query, committed );
	out.code.op ( 171u, truth, met, kind, emit_natural ( out, 0u ) );

	if ( !nearest )
		return met;

	uint32_t real = emit_type_of ( out, type_number ( kinds, scalar::FLOAT, 1 ), EMIT_PLAIN );
	uint32_t pair = emit_type_of ( out, type_number ( kinds, scalar::FLOAT, 2 ), EMIT_PLAIN );
	uint32_t whole = emit_type_of ( out, type_number ( kinds, scalar::INT, 1 ), EMIT_PLAIN );
	uint32_t four = emit_type_of ( out, made->of, EMIT_PLAIN );
	uint32_t nothing = emit_spread ( out, made->of, emit_natural ( out, 0xFFFFFFFFu ) );
	uint32_t before = out.block;
	uint32_t yes = emit_id ( out );
	uint32_t merge = emit_id ( out );
	uint32_t away = emit_id ( out );
	uint32_t item = emit_id ( out );
	uint32_t triangle = emit_id ( out );
	uint32_t place = emit_id ( out );
	uint32_t bits [ 4 ] = { emit_id ( out ), emit_id ( out ), emit_id ( out ), emit_id ( out ) };
	uint32_t found = emit_id ( out );
	uint32_t result = emit_id ( out );

	out.code.op ( 247u, merge, 0 );
	out.code.op ( 250u, met, yes, merge );
	out.open = false;
	emit_label ( out, yes );
	out.code.op ( SPIRV_OP_RAY_QUERY_AWAY, real, away, out.ray_query, committed );
	out.code.op ( SPIRV_OP_RAY_QUERY_ITEM, whole, item, out.ray_query, committed );
	out.code.op ( SPIRV_OP_RAY_QUERY_TRIANGLE, whole, triangle, out.ray_query, committed );
	out.code.op ( SPIRV_OP_RAY_QUERY_PLACE, pair, place, out.ray_query, committed );
	out.code.op ( 124u, number, bits [ 0 ], away );
	out.code.op ( 124u, number, bits [ 1 ], item );
	out.code.op ( 124u, number, bits [ 2 ], triangle );
	out.code.op ( SPIRV_OP_EXT_INST, number, bits [ 3 ], out.glsl, SPIRV_GLSL_PACK_UNORM_2X16, place );
	out.code.op ( SPIRV_OP_COMPOSITE_CONSTRUCT, four, found, bits [ 0 ], bits [ 1 ], bits [ 2 ], bits [ 3 ] );
	emit_branch ( out, merge );
	emit_label ( out, merge );
	out.code.op ( 245u, four, result, nothing, before, found, yes );

	return result;

}
uint32_t shade::emit_intrinsic ( emitter& out, node* made ) {

	intrinsic which = static_cast < intrinsic > ( made->intrinsic );
	call_shape shape = intrinsic_shape ( which );

	if ( shape == call_shape::TEXTURE && which != intrinsic::BUFFER_COUNT )
		return emit_texture_call ( out, made );

	if ( shape == call_shape::RAY )
		return emit_ray_call ( out, made );

	if ( shape == call_shape::ATOMIC ) {

		uint32_t storage = 0;
		uint32_t pointer = emit_pointer_to ( out, made->first, storage );
		uint32_t value = emit_value ( out, made->first->next );
		uint32_t result = emit_id ( out );
		uint32_t code = which == intrinsic::ATOMIC_ADD ? SPIRV_OP_ATOMIC_ADD : which == intrinsic::ATOMIC_MAX ? SPIRV_OP_ATOMIC_MAX : SPIRV_OP_ATOMIC_OR;

		out.code.op ( code, emit_type_of ( out, made->of, EMIT_PLAIN ), result, pointer, emit_natural ( out, 1u ), emit_natural ( out, 0u ), value );

		return result;

	}

	if ( which == intrinsic::BUFFER_COUNT ) {

		uint32_t storage = 0;
		uint32_t pointer = emit_pointer_to ( out, made->first, storage );
		uint32_t result = emit_id ( out );

		out.code.op ( 68u, emit_type_of ( out, made->of, EMIT_PLAIN ), result, pointer, 0 );

		return result;

	}

	uint32_t values [ 4 ] = { };
	int32_t count = 0;

	for ( node* argument = made->first; argument && count < 4; argument = argument->next )
		values [ count++ ] = emit_value ( out, argument );

	const type* of = made->of;
	const type* first = made->first->of;
	uint32_t type_id = emit_type_of ( out, of, EMIT_PLAIN );
	scalar kind = first->of;
	bool real = kind == scalar::FLOAT;
	bool sign = kind == scalar::INT;

	switch ( which ) {

		case intrinsic::ABS: return emit_extended ( out, of, real ? 4u : 5u, values [ 0 ], 0, 0 );
		case intrinsic::SIGN: return emit_extended ( out, of, real ? 6u : 7u, values [ 0 ], 0, 0 );
		case intrinsic::FLOOR: return emit_extended ( out, of, 8u, values [ 0 ], 0, 0 );
		case intrinsic::CEIL: return emit_extended ( out, of, 9u, values [ 0 ], 0, 0 );
		case intrinsic::ROUND: return emit_extended ( out, of, 2u, values [ 0 ], 0, 0 );
		case intrinsic::TRUNC: return emit_extended ( out, of, 3u, values [ 0 ], 0, 0 );
		case intrinsic::FRACT: return emit_extended ( out, of, 10u, values [ 0 ], 0, 0 );
		case intrinsic::MIN: return emit_extended ( out, of, real ? 37u : sign ? 39u : 38u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::MAX: return emit_extended ( out, of, real ? 40u : sign ? 42u : 41u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::CLAMP: return emit_extended ( out, of, real ? 43u : sign ? 45u : 44u, values [ 0 ], values [ 1 ], values [ 2 ] );
		case intrinsic::SATURATE: return emit_extended ( out, of, 43u, values [ 0 ], emit_constant_of ( out, of, float_bits_of ( 0.0f ) ), emit_constant_of ( out, of, float_bits_of ( 1.0f ) ) );
		case intrinsic::LERP: return emit_extended ( out, of, 46u, values [ 0 ], values [ 1 ], values [ 2 ] );
		case intrinsic::STEP: return emit_extended ( out, of, 48u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::SMOOTHSTEP: return emit_extended ( out, of, 49u, values [ 0 ], values [ 1 ], values [ 2 ] );
		case intrinsic::SQRT: return emit_extended ( out, of, 31u, values [ 0 ], 0, 0 );
		case intrinsic::RSQRT: return emit_extended ( out, of, 32u, values [ 0 ], 0, 0 );
		case intrinsic::POW: return emit_extended ( out, of, 26u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::EXP: return emit_extended ( out, of, 27u, values [ 0 ], 0, 0 );
		case intrinsic::EXP2: return emit_extended ( out, of, 29u, values [ 0 ], 0, 0 );
		case intrinsic::LOG: return emit_extended ( out, of, 28u, values [ 0 ], 0, 0 );
		case intrinsic::LOG2: return emit_extended ( out, of, 30u, values [ 0 ], 0, 0 );
		case intrinsic::SIN: return emit_extended ( out, of, 13u, values [ 0 ], 0, 0 );
		case intrinsic::COS: return emit_extended ( out, of, 14u, values [ 0 ], 0, 0 );
		case intrinsic::TAN: return emit_extended ( out, of, 15u, values [ 0 ], 0, 0 );
		case intrinsic::ASIN: return emit_extended ( out, of, 16u, values [ 0 ], 0, 0 );
		case intrinsic::ACOS: return emit_extended ( out, of, 17u, values [ 0 ], 0, 0 );
		case intrinsic::ATAN: return emit_extended ( out, of, 18u, values [ 0 ], 0, 0 );
		case intrinsic::ATAN2: return emit_extended ( out, of, 25u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::SINH: return emit_extended ( out, of, 19u, values [ 0 ], 0, 0 );
		case intrinsic::COSH: return emit_extended ( out, of, 20u, values [ 0 ], 0, 0 );
		case intrinsic::TANH: return emit_extended ( out, of, 21u, values [ 0 ], 0, 0 );
		case intrinsic::MOD: return emit_operation ( out, real ? 141u : sign ? 139u : 137u, type_id, values [ 0 ], values [ 1 ] );
		case intrinsic::FMOD: return emit_operation ( out, real ? 140u : sign ? 138u : 137u, type_id, values [ 0 ], values [ 1 ] );
		case intrinsic::DOT: return emit_operation ( out, 148u, type_id, values [ 0 ], values [ 1 ] );
		case intrinsic::CROSS: return emit_extended ( out, of, 68u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::LENGTH: return emit_extended ( out, of, 66u, values [ 0 ], 0, 0 );
		case intrinsic::DISTANCE: return emit_extended ( out, of, 67u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::NORMALIZE: return emit_extended ( out, of, 69u, values [ 0 ], 0, 0 );
		case intrinsic::REFLECT: return emit_extended ( out, of, 71u, values [ 0 ], values [ 1 ], 0 );
		case intrinsic::REFRACT: return emit_extended ( out, of, 72u, values [ 0 ], values [ 1 ], values [ 2 ] );
		case intrinsic::ANY: return first->rows == 1 ? values [ 0 ] : emit_operation ( out, 154u, type_id, values [ 0 ], 0 );
		case intrinsic::ALL: return first->rows == 1 ? values [ 0 ] : emit_operation ( out, 155u, type_id, values [ 0 ], 0 );

		case intrinsic::SELECT: {

			uint32_t result = emit_id ( out );

			out.code.op ( 169u, type_id, result, values [ 0 ], values [ 1 ], values [ 2 ] );

			return result;

		}

		case intrinsic::TRANSPOSE: return emit_operation ( out, 84u, type_id, values [ 0 ], 0 );
		case intrinsic::DETERMINANT: return emit_extended ( out, of, 33u, values [ 0 ], 0, 0 );
		case intrinsic::INVERSE: return emit_extended ( out, of, 34u, values [ 0 ], 0, 0 );
		case intrinsic::DDX: return emit_operation ( out, 207u, type_id, values [ 0 ], 0 );
		case intrinsic::DDY: return emit_operation ( out, 208u, type_id, values [ 0 ], 0 );
		case intrinsic::FWIDTH: return emit_operation ( out, 209u, type_id, values [ 0 ], 0 );
		case intrinsic::COUNT_BITS: return emit_operation ( out, 205u, type_id, values [ 0 ], 0 );
		case intrinsic::REVERSE_BITS: return emit_operation ( out, 204u, type_id, values [ 0 ], 0 );
		case intrinsic::FIRST_BIT_LOW: return emit_extended ( out, of, 73u, values [ 0 ], 0, 0 );
		case intrinsic::FIRST_BIT_HIGH: return emit_extended ( out, of, sign ? 74u : 75u, values [ 0 ], 0, 0 );
		case intrinsic::AS_FLOAT:
		case intrinsic::AS_INT:
		case intrinsic::AS_UINT: return first->of == of->of ? values [ 0 ] : emit_operation ( out, 124u, type_id, values [ 0 ], 0 );
		case intrinsic::IS_NAN: return emit_operation ( out, 156u, type_id, values [ 0 ], 0 );
		case intrinsic::IS_INF: return emit_operation ( out, 157u, type_id, values [ 0 ], 0 );
		default: return values [ 0 ];

	}

}

uint32_t shade::emit_value ( emitter& out, node* of ) {

	switch ( of->kind ) {

		case node_kind::VALUE:
		case node_kind::NUMBER:
		case node_kind::TRUTH:

			return emit_constant_of ( out, of->of, of->bits );

		case node_kind::VARIABLE: {

			emit_place* place_found = emit_place_of ( out, of->refers );

			if ( !place_found ) {

				fail ( *out.report, of->where, "% has no storage here", of->refers ? of->refers->name : slice_of ( "this" ) );

				return emit_constant_of ( out, type_number ( out.state->types, scalar::INT, 1 ), 0 );

			}

			if ( place_found->handle )
				return emit_load ( out, of->of, place_found->pointer );

			return emit_load_place ( out, of->of, place_found->pointer, place_found->storage );

		}

		case node_kind::MEMBER:
		case node_kind::INDEX: {

			uint32_t storage = 0;
			uint32_t pointer = emit_pointer_to ( out, of, storage );

			if ( pointer )
				return emit_load_place ( out, of->of, pointer, storage );

			uint32_t base = emit_value ( out, of->first );
			uint32_t type_id = emit_type_of ( out, of->of, EMIT_PLAIN );
			uint32_t bits = 0;

			if ( of->kind == node_kind::MEMBER ) {

				uint32_t made = emit_id ( out );

				out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, type_id, made, base, of->index );

				return made;

			}

			if ( node_known ( of->second, bits ) ) {

				uint32_t made = emit_id ( out );

				out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, type_id, made, base, bits );

				return made;

			}

			uint32_t at = emit_value ( out, of->second );

			if ( of->first->of->kind == type_kind::VECTOR )
				return emit_operation ( out, 77u, type_id, base, at );

			uint32_t spill = emit_temporary ( out, of->first->of );
			uint32_t element = emit_id ( out );

			out.code.op ( SPIRV_OP_STORE, spill, base );
			out.code.op ( SPIRV_OP_ACCESS_CHAIN, emit_pointer_of ( out, SPIRV_STORAGE_FUNCTION, type_id ), element, spill, at );

			return emit_load ( out, of->of, element );

		}

		case node_kind::SWIZZLE: {

			uint32_t base = emit_value ( out, of->first );
			uint32_t type_id = emit_type_of ( out, of->of, EMIT_PLAIN );
			uint32_t made = emit_id ( out );

			if ( of->lane_count == 1 ) {

				out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, type_id, made, base, of->lanes [ 0 ] );

				return made;

			}

			if ( of->first->of->kind == type_kind::SCALAR ) {

				out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
				out.code.put ( type_id );
				out.code.put ( made );

				for ( int32_t i = 0; i < of->lane_count; i++ )
					out.code.put ( base );

				out.code.end ( );

				return made;

			}

			out.code.begin ( 79u );
			out.code.put ( type_id );
			out.code.put ( made );
			out.code.put ( base );
			out.code.put ( base );

			for ( int32_t i = 0; i < of->lane_count; i++ )
				out.code.put ( static_cast < uint32_t > ( of->lanes [ i ] ) );

			out.code.end ( );

			return made;

		}

		case node_kind::CONVERT: return emit_convert ( out, of );
		case node_kind::CONSTRUCT: return emit_construct ( out, of );
		case node_kind::UNARY: return emit_unary ( out, of );
		case node_kind::BINARY: return of->operation == token_kind::AND_AND || of->operation == token_kind::BAR_BAR ? emit_logic ( out, of ) : emit_binary ( out, of );
		case node_kind::ASSIGN: return emit_assign ( out, of );
		case node_kind::STEP: return emit_step ( out, of );
		case node_kind::CHOOSE: return emit_choose ( out, of );
		case node_kind::INVOKE: return emit_invoke ( out, of );
		case node_kind::INTRINSIC: return emit_intrinsic ( out, of );
		case node_kind::LIST: return emit_list_value ( out, of, of->of );

		default:

			fail ( *out.report, of->where, "this cannot be turned into code yet" );

			return emit_constant_of ( out, type_number ( out.state->types, scalar::INT, 1 ), 0 );

	}

}

void shade::emit_statement ( emitter& out, node* statement ) {

	if ( !statement )
		return;

	if ( !out.open )
		return;

	switch ( statement->kind ) {

		case node_kind::BLOCK:

			for ( node* each = statement->first; each; each = each->next )
				emit_statement ( out, each );

			return;

		case node_kind::DECLARE:

			for ( node* each = statement->first; each; each = each->next ) {

				variable* declared = each->refers;

				if ( !declared )
					continue;

				emit_place made;

				made.of = declared;
				made.holds = declared->of;
				made.storage = SPIRV_STORAGE_FUNCTION;
				made.type_id = emit_type_of ( out, declared->of, EMIT_PLAIN );
				made.pointer = emit_temporary ( out, declared->of );
				out.places.push ( made );

				if ( each->third ) {

					uint32_t value = each->third->kind == node_kind::LIST ? emit_list_value ( out, each->third, declared->of ) : emit_value ( out, each->third );

					out.code.op ( SPIRV_OP_STORE, made.pointer, value );

				}

			}

			return;

		case node_kind::EXPRESSION:

			emit_value ( out, statement->first );

			return;

		case node_kind::IF: {

			if ( statement->constant ) {

				emit_statement ( out, statement->bits ? statement->second : statement->third );

				return;

			}

			uint32_t test = emit_value ( out, statement->first );
			uint32_t yes = emit_id ( out );
			uint32_t no = statement->third ? emit_id ( out ) : 0;
			uint32_t merge = emit_id ( out );

			out.code.op ( 247u, merge, 0 );
			out.code.op ( 250u, test, yes, no ? no : merge );
			out.open = false;
			emit_label ( out, yes );
			emit_statement ( out, statement->second );
			emit_branch ( out, merge );

			if ( no ) {

				emit_label ( out, no );
				emit_statement ( out, statement->third );
				emit_branch ( out, merge );

			}

			emit_label ( out, merge );

			return;

		}

		case node_kind::FOR:
		case node_kind::WHILE:
		case node_kind::DO: {

			bool after = statement->kind == node_kind::DO;
			node* test = statement->kind == node_kind::FOR ? statement->second : statement->first;

			if ( statement->kind == node_kind::FOR )
				emit_statement ( out, statement->first );

			uint32_t header = emit_id ( out );
			uint32_t check = emit_id ( out );
			uint32_t body = emit_id ( out );
			uint32_t next = emit_id ( out );
			uint32_t merge = emit_id ( out );
			emit_loop loop;

			loop.merge = merge;
			loop.next = next;
			emit_branch ( out, header );
			emit_label ( out, header );
			out.code.op ( 246u, merge, next, 0 );
			emit_branch ( out, after ? body : check );

			if ( !after ) {

				emit_label ( out, check );

				if ( test ) {

					out.code.op ( 250u, emit_value ( out, test ), body, merge );
					out.open = false;

				} else {

					emit_branch ( out, body );

				}

			}

			out.loops.push ( loop );
			emit_label ( out, body );
			emit_statement ( out, statement->fourth );
			emit_branch ( out, next );
			out.loops.pop ( );
			emit_label ( out, next );

			if ( statement->kind == node_kind::FOR && statement->third )
				emit_value ( out, statement->third );

			if ( after && test ) {

				out.code.op ( 250u, emit_value ( out, test ), header, merge );
				out.open = false;

			} else {

				emit_branch ( out, header );

			}

			emit_label ( out, merge );

			return;

		}

		case node_kind::BREAK:

			if ( !out.loops.empty ( ) )
				emit_branch ( out, out.loops.back ( ).merge );

			return;

		case node_kind::CONTINUE:

			if ( !out.loops.empty ( ) )
				emit_branch ( out, out.loops.back ( ).next );

			return;

		case node_kind::RETURN:

			if ( statement->first )
				out.code.op ( SPIRV_OP_RETURN_VALUE, emit_value ( out, statement->first ) );
			else
				out.code.op ( SPIRV_OP_RETURN );

			out.open = false;

			return;

		case node_kind::DISCARD:

			out.code.op ( SPIRV_OP_DEMOTE );
			out.demotes = true;

			return;

		default:

			return;

	}

}