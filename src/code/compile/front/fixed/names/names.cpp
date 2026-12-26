#include "code/compile/front/fixed/names/names.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/signatures/signatures.h"
#include "code/compile/front/types/types.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::fixed_names_variable ( const translation& t, int32_t symbol ) {

	for ( int32_t i = 0; i < t.variables.count ( ); i++ )
		if ( t.variables [ i ].symbol == symbol && t.variables [ i ].name >= 0 )
			return i;

	return -1;

}

int32_t code::fixed_names_function ( const translation& t, int32_t symbol ) {

	return symbol < t.symbol_functions.count ( ) ? t.symbol_functions [ symbol ] : -1;

}

bool code::fixed_names_path ( translation& t, int32_t from, int64_t offset, int32_t aimed, stock::list < fixed_step >& steps ) {

	for ( int32_t type = from; ; ) {

		if ( offset == 0 && convert_same_unqualified ( t, type, aimed ) )
			return true;

		const type_entry shape = types_at ( t.types, type );
		fixed_step& made = steps.emplace ( );

		if ( shape.kind == type_kind::ARRAY ) {

			int64_t size = scopes_size ( t, shape.base );
			bool past = offset == shape.length * size && convert_same_unqualified ( t, shape.base, aimed );

			made.element = true;
			made.index = offset / size;
			offset = past ? 0 : offset % size;
			type = shape.base;

			if ( made.index >= shape.length && !past )
				return false;

			continue;

		}

		if ( shape.kind != type_kind::RECORD )
			return false;

		const record holder = t.records [ shape.entity ];
		int64_t start = -1;

		for ( int32_t i = 0; i < holder.bases.count ( ) && start < 0; i++ ) {

			int64_t at = holder.base_offsets [ i ];

			if ( holder.base_virtual [ i ] || offset < at || offset >= at + scopes_size ( t, t.records [ holder.bases [ i ] ].type ) || scopes_empty ( t, holder.bases [ i ] ) )
				continue;

			start = at;
			type = t.records [ holder.bases [ i ] ].type;
			made.name = t.records [ holder.bases [ i ] ].name;

		}

		for ( int32_t index : holder.fields ) {

			int64_t at = t.fields [ index ].offset;

			if ( start >= 0 || offset < at || offset >= at + scopes_size ( t, t.fields [ index ].type ) )
				continue;

			start = at;
			type = t.fields [ index ].type;
			made.name = t.fields [ index ].name;

		}

		if ( start < 0 )
			return false;

		offset -= start;

	}

}

bool code::fixed_names_aim ( translation& t, const fixed_value& value, stock::list < fixed_step >& steps ) {

	int32_t index = fixed_names_variable ( t, value.global );

	if ( index < 0 )
		return value.number == 0 && fixed_names_function ( t, value.global ) >= 0;

	bool fine = fixed_names_path ( t, types_unqualified ( t.types, t.variables [ index ].type ), value.number, types_at ( t.types, value.type ).base, steps );

	if ( steps.count ( ) == 1 && steps [ 0 ].element && steps [ 0 ].index == 0 && types_is_pointer ( t.types, value.type ) )
		steps.clear ( );

	return fine;

}

bool code::fixed_names_known ( translation& t, const fixed_value& value, int32_t place ) {

	const type_entry shape = types_at ( t.types, value.type );
	stock::list < fixed_step > steps;

	if ( shape.kind == type_kind::ARRAY || shape.kind == type_kind::RECORD ) {

		stock::list < object_part > parts;

		if ( shape.kind == type_kind::RECORD && t.records [ shape.entity ].is_union ) {

			read_problem ( t, place, "a union cannot be a template argument yet" );

			return false;

		}

		fixed_names_parts ( t, value.type, parts );

		for ( const object_part& part : parts )
			if ( !fixed_names_known ( t, fixed_names_part ( t, value, part ), place ) )
				return false;

		return true;

	}

	if ( value.global < 0 || shape.kind == type_kind::MEMBER || fixed_names_aim ( t, value, steps ) )
		return true;

	read_problem ( t, place, "a template argument points only to a variable or function that has a name, or to a part of one" );

	return false;

}

void code::fixed_names_parts ( translation& t, int32_t type, stock::list < object_part >& parts ) {

	const type_entry shape = types_at ( t.types, type );

	if ( shape.kind == type_kind::RECORD ) {

		initialize_parts ( t, shape.entity, parts );

		return;

	}

	for ( int64_t i = 0; i < shape.length; i++ ) {

		object_part& made = parts.emplace ( );

		made.type = shape.base;
		made.offset = i * scopes_size ( t, shape.base );

	}

}

code::fixed_value code::fixed_names_part ( translation& t, const fixed_value& whole, const object_part& part ) {

	fixed_value made;
	int64_t size = part.bits.count > 0 ? part.bits.bytes : types_is_reference ( t.types, part.type ) ? 8 : scopes_size ( t, part.type );
	type_kind kind = types_kind ( t.types, part.type );

	made.type = types_unqualified ( t.types, part.type );
	made.bytes.add ( whole.bytes.data ( ) + part.offset, static_cast < int32_t > ( size ) );

	for ( const ir_relocation& one : whole.relocations ) {

		if ( one.offset < part.offset || one.offset >= part.offset + size )
			continue;

		ir_relocation& moved = made.relocations.emplace ( );

		moved = one;
		moved.offset -= part.offset;

	}

	if ( kind == type_kind::RECORD || kind == type_kind::ARRAY )
		return made;

	if ( kind == type_kind::MEMBER ) {

		member_pointers_read ( t, made.type, made.bytes.data ( ), made.relocations.empty ( ) ? -1 : made.relocations [ 0 ].symbol, made.number, made.global );

		return made;

	}

	stock::bytes_copy ( &made.number, made.bytes.data ( ), size < 8 ? size : 8 );

	if ( part.bits.count > 0 )
		made.number = bitfields_number ( made.number, part.bits, types_is_signed ( t.types, part.type ) );

	if ( kind == type_kind::FLOAT ) {

		float narrow = 0.0f;

		stock::bytes_copy ( &narrow, made.bytes.data ( ), 4 );

		double real = narrow;

		stock::bytes_copy ( &made.number, &real, 8 );

	} else if ( types_is_integer ( t.types, made.type ) || kind == type_kind::ENUM ) {

		made.number = convert_wrap ( t, made.number, made.type );

	}

	if ( !made.relocations.empty ( ) ) {

		made.global = made.relocations [ 0 ].symbol;
		made.number = made.relocations [ 0 ].addend;

	}

	return made;

}

int32_t code::fixed_names_field ( translation& t, int32_t member_type, int64_t offset ) {

	int32_t record_index = types_at ( t.types, types_at ( t.types, member_type ).entity ).entity;

	for ( int32_t index : t.records [ record_index ].fields )
		if ( member_pointers_field ( t, index, t.at ).number == offset && convert_same_unqualified ( t, t.fields [ index ].type, types_at ( t.types, member_type ).base ) )
			return index;

	return -1;

}

void code::fixed_names_owner ( translation& t, mangle_state& state, int32_t symbol, stock::writer& out ) {

	int32_t index = fixed_names_variable ( t, symbol );

	if ( index < 0 ) {

		mangle_function_in ( t, state, fixed_names_function ( t, symbol ), out );

		return;

	}

	const variable one = t.variables [ index ];

	if ( one.identity ) {

		out.letter ( '?' );
		mangle_piece ( state, names_letters ( t.names, one.name ), names_size ( t.names, one.name ), out );
		out.add ( "@3U" );
		mangle_piece ( state, "__s_GUID", 8, out );
		out.add ( "@B" );

		return;

	}

	mangle_variable_in ( t, state, one.name, one.scope, one.type, t.scopes [ one.scope ].kind == scope_kind::RECORD, one.access, out );

}

void code::fixed_names_aimed ( translation& t, mangle_state& state, const fixed_value& value, bool nested, stock::writer& out ) {

	stock::list < fixed_step > steps;

	fixed_names_aim ( t, value, steps );

	if ( nested && !steps.empty ( ) && types_is_pointer ( t.types, value.type ) )
		out.letter ( '5' );

	for ( int32_t i = steps.count ( ) - 1; i >= 0; i-- )
		out.letter ( steps [ i ].element ? 'C' : '6' );

	out.letter ( nested ? 'E' : '1' );
	fixed_names_owner ( t, state, value.global, out );

	for ( const fixed_step& one : steps ) {

		if ( one.element ) {

			out.letter ( '0' );
			mangle_number ( one.index, out );

		} else {

			mangle_piece ( state, names_letters ( t.names, one.name ), names_size ( t.names, one.name ), out );

		}

		out.letter ( '@' );

	}

	if ( nested && !steps.empty ( ) )
		out.letter ( '@' );

}

void code::fixed_names_calls ( translation& t, mangle_state& state, const fixed_value& value, bool nested, stock::writer& out ) {

	member_shape shape = member_pointers_shape ( t, value.type );
	int32_t function_index = fixed_names_function ( t, value.global );

	out.letter ( nested ? 'E' : shape == member_shape::SINGLE ? '1' : shape == member_shape::SEVERAL ? 'H' : 'I' );

	if ( t.functions [ function_index ].made == function_made::VIRTUAL_ENTRY )
		member_pointers_entry_name ( t, state, t.functions [ function_index ].target, t.functions [ function_index ].adjust, out );
	else
		mangle_function_in ( t, state, function_index, out );

	if ( nested || shape == member_shape::SINGLE )
		return;

	mangle_number ( member_pointers_adjust ( t, value.number ), out );

	if ( shape == member_shape::SHARED )
		mangle_number ( member_pointers_table ( t, value.number ), out );

}

void code::fixed_names_value ( translation& t, mangle_state& state, const fixed_value& value, bool nested, bool typed, stock::writer& out ) {

	const type_entry shape = types_at ( t.types, value.type );

	if ( shape.kind == type_kind::RECORD || shape.kind == type_kind::ARRAY ) {

		stock::list < object_part > parts;
		bool array = shape.kind == type_kind::ARRAY;

		out.letter ( array ? '3' : '2' );
		mangle_type ( t, state, array ? shape.base : value.type, out );
		fixed_names_parts ( t, value.type, parts );

		for ( const object_part& part : parts ) {

			fixed_names_value ( t, state, fixed_names_part ( t, value, part ), true, !array, out );

			if ( array )
				out.letter ( '@' );

		}

		out.letter ( '@' );

		return;

	}

	if ( typed )
		mangle_type ( t, state, value.type, out );

	if ( shape.kind == type_kind::FLOAT ) {

		double real = 0.0;
		uint32_t bits = 0;

		stock::bytes_copy ( &real, &value.number, 8 );

		float narrow = static_cast < float > ( real );

		stock::bytes_copy ( &bits, &narrow, 4 );
		out.letter ( 'A' );
		mangle_number ( bits, out );

	} else if ( shape.kind == type_kind::DOUBLE || shape.kind == type_kind::LDOUBLE || shape.kind == type_kind::FLOAT128 ) {

		out.letter ( 'B' );
		mangle_number ( value.number, out );

	} else if ( value.global >= 0 && shape.kind == type_kind::MEMBER ) {

		fixed_names_calls ( t, state, value, nested, out );

	} else if ( value.global >= 0 ) {

		fixed_names_aimed ( t, state, value, nested, out );

	} else if ( nested && shape.kind == type_kind::MEMBER && fixed_names_field ( t, value.type, value.number ) >= 0 ) {

		const field& one = t.fields [ fixed_names_field ( t, value.type, value.number ) ];

		out.letter ( '8' );
		mangle_scope ( t, state, t.records [ one.record ].members, out );
		mangle_piece ( state, names_letters ( t.names, one.name ), names_size ( t.names, one.name ), out );
		out.letter ( '@' );

	} else {

		out.letter ( '0' );
		mangle_number ( value.number, out );

	}

}

void code::fixed_names_argument ( translation& t, mangle_state& state, int32_t index, spelled_type typed, stock::writer& out ) {

	const fixed_value value = t.fixed_values [ index ];
	stock::list < fixed_step > steps;
	bool spelled = typed != spelled_type::NEVER && types_kind ( t.types, value.type ) != type_kind::RECORD;

	if ( spelled && typed == spelled_type::PARTS && fixed_names_aim ( t, value, steps ) )
		spelled = !steps.empty ( );

	out.add ( spelled ? "$M" : "$" );
	fixed_names_value ( t, state, value, false, spelled, out );

}

void code::fixed_names_object ( translation& t, int32_t index, stock::writer& out ) {

	mangle_state state;

	out.add ( "??__N" );
	fixed_names_value ( t, state, t.fixed_values [ index ], false, false, out );
	out.letter ( '@' );

}

void code::fixed_names_write_real ( double value, stock::writer& out ) {

	int32_t power = 0;
	double size = value < 0.0 ? -value : value;

	if ( value < 0.0 )
		out.letter ( '-' );

	for ( ; size != 0.0 && size < 1.0 && power > -400; power-- )
		size *= 10.0;

	for ( ; size >= 9.9999995 && power < 400; power++ )
		size /= 10.0;

	out.fixed ( size, 6 ).add ( power < 0 ? "e-" : "e+" ).padded ( power < 0 ? -power : power, 2, '0' );

}

void code::fixed_names_write_aimed ( translation& t, const fixed_value& value, stock::writer& out ) {

	stock::list < fixed_step > steps;
	int32_t index = fixed_names_variable ( t, value.global );

	fixed_names_aim ( t, value, steps );

	bool decayed = index >= 0 && steps.empty ( ) && types_kind ( t.types, t.variables [ index ].type ) == type_kind::ARRAY && types_kind ( t.types, types_at ( t.types, value.type ).base ) != type_kind::ARRAY;

	if ( !types_is_reference ( t.types, value.type ) && !decayed )
		out.letter ( '&' );

	if ( index >= 0 ) {

		signatures_inside ( t, t.variables [ index ].scope, out );
		out.add ( names_letters ( t.names, t.variables [ index ].name ) );

	} else {

		signatures_function ( t, fixed_names_function ( t, value.global ), out );

	}

	for ( const fixed_step& one : steps ) {

		if ( one.element )
			out.letter ( '[' ).number ( one.index ).letter ( ']' );
		else
			out.letter ( '.' ).add ( names_letters ( t.names, one.name ) );

	}

}

void code::fixed_names_write_value ( translation& t, const fixed_value& value, stock::writer& out ) {

	const type_entry shape = types_at ( t.types, value.type );

	if ( shape.kind == type_kind::RECORD || shape.kind == type_kind::ARRAY ) {

		stock::list < object_part > parts;
		stock::writer inside;
		stock::writer kept;

		if ( shape.kind == type_kind::RECORD )
			signatures_plain ( t, value.type, -1, out );

		fixed_names_parts ( t, value.type, parts );

		for ( int32_t i = 0; i < parts.count ( ); i++ ) {

			fixed_value part = fixed_names_part ( t, value, parts [ i ] );
			bool filled = shape.kind == type_kind::RECORD || !part.relocations.empty ( );

			for ( uint8_t byte : part.bytes )
				filled = filled || byte != 0;

			inside.add ( i > 0 ? ", " : "" );
			fixed_names_write_value ( t, part, inside );

			if ( !filled )
				continue;

			kept.clear ( );
			kept.add ( inside.get ( ), inside.size ( ) );

		}

		out.letter ( '{' ).add ( kept.get ( ), kept.size ( ) ).letter ( '}' );

		return;

	}

	if ( types_is_floating ( t.types, value.type ) ) {

		double real = 0.0;

		stock::bytes_copy ( &real, &value.number, 8 );
		real = longs_is ( t, value.type ) ? longs_from_bits ( t, value.type, value.number, value.high ).real : real;
		fixed_names_write_real ( real, out );

	} else if ( value.global >= 0 ) {

		if ( shape.kind != type_kind::MEMBER )
			return fixed_names_write_aimed ( t, value, out );

		int32_t called = fixed_names_function ( t, value.global );

		out.letter ( '&' );
		signatures_function ( t, t.functions [ called ].made == function_made::VIRTUAL_ENTRY ? t.functions [ called ].target : called, out );

	} else {

		signatures_value ( t, value.type, value.number, out );

	}

}