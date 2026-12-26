#include "code/compile/front/neon/neon_memory/neon_memory.h"
#include "code/compile/back/arm64/arm_encode/arm_encode.h"
#include "code/compile/back/listing/listing.h"
#include "code/compile/front/arm_vectors/arm_vectors.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

bool code::neon_memory_named ( const stock::text& name, neon_memory_call& out ) {

	const char* const ends [ 3 ] = { "", "_lane", "_dup" };
	const char* const apart [ 3 ] = { "_x2", "_x3", "_x4" };
	stock::text plain = name;

	out.stores = name.starts ( "vst" );

	if ( ( !out.stores && !name.starts ( "vld" ) ) || name.size ( ) < 6 || name [ 3 ] < '1' || name [ 3 ] > '4' )
		return false;

	out.count = name [ 3 ] - '0';

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( out.count == 1 && plain.size ( ) == name.size ( ) && plain.ends ( apart [ i ] ) ) {

			plain = plain.part ( 0, plain.size ( ) - 3 );
			out.count = i + 2;
			out.reach = neon_reach::APART;

		}

	}

	int32_t cut = plain.size ( ) - 1;

	while ( cut > 0 && plain [ cut ] != '_' )
		cut--;

	stock::text start = plain.part ( 0, cut );

	out.found.kind = neon_kind ( plain.get ( ) + cut + 1, plain.size ( ) - cut - 1 );

	for ( int32_t i = 0; i < 3 && out.found.kind != 0; i++ ) {

		stock::text pattern = stock::writer ( ).add ( out.stores ? "vst" : "vld" ).letter ( name [ 3 ] ).letter ( '*' ).add ( ends [ i ] ).take ( );

		if ( !neon_fits ( pattern.get ( ), start.get ( ), 1, out.found ) )
			continue;

		out.reach = i == 1 ? neon_reach::LANE : i == 2 ? neon_reach::SPREAD : out.reach;

		return true;

	}

	return false;

}

int32_t code::neon_group ( translation& t, const neon_value& one, int32_t count, int32_t place ) {

	int32_t size = neon_kind_size ( one.kind );
	bool real = one.kind == 'f' || one.kind == 'd';
	bool poly = one.kind == 'p' || one.kind == 'q' || one.kind == 'k';
	stock::writer spelled;

	spelled.add ( real ? "float" : poly ? "poly" : neon_kind_is_signed ( one.kind ) ? "int" : "uint" );
	spelled.number ( size * 8 ).letter ( 'x' ).number ( one.bytes / size ).letter ( 'x' ).number ( count ).add ( "_t" );

	int32_t name = names_find ( t.names, spelled.get ( ), spelled.size ( ) );
	int32_t symbol = name >= 0 ? scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, name ) : -1;

	if ( symbol >= 0 )
		return t.symbols [ symbol ].type;

	read_problem ( t, place, "this NEON type is not declared" );

	return 0;

}

int32_t code::neon_step ( translation& t, const char* text, const neon_value& made, const neon_value& a, const neon_value& b, const neon_value& c, int32_t place ) {

	const neon_value* const given [ 3 ] = { &a, &b, &c };
	const char* end = text;
	stock::list < neon_value > values;

	values.push ( made );

	for ( const neon_value* one : given )
		if ( one->form != neon_form::NOTHING )
			values.push ( *one );

	while ( *end )
		end++;

	return neon_emit ( t, text, end, values, made, false, place );

}

int32_t code::neon_put ( translation& t, const neon_value& one, int64_t lane, int32_t scalar, int32_t place ) {

	bool real = one.kind == 'f' || one.kind == 'd';
	neon_value given;

	given.form = real ? neon_form::HELD : neon_form::PLAIN;
	given.kind = one.kind;
	given.value = scalar;

	stock::text spelled = stock::writer ( ).add ( "=ins %e0[" ).number ( lane ).add ( real ? "],%e2[0]" : "],%2" ).take ( );

	return neon_step ( t, spelled.get ( ), one, one, given, neon_value ( ), place );

}

void code::neon_store_lane ( translation& t, const neon_value& one, int64_t lane, int32_t address, int32_t place ) {

	neon_value held;

	held.form = neon_form::HELD;
	held.kind = one.kind;
	held.value = neon_lane ( t, one, held, lane, place );
	lower_store ( t, address, convert_materialize ( t, neon_give ( t, held ) ) );

}

void code::neon_list ( translation& t, const stock::text& text, ir_listing&& listing, const stock::list < int32_t >& values, int32_t place ) {

	stock::list < listing_binding > bindings;
	stock::writer why;
	encode_output encoded;

	if ( !lower_live ( t ) )
		return;

	if ( !listing_assemble ( t.module, text, bindings, false, encoded, why ) ) {

		read_problem ( t, place, why );

		return;

	}

	listing.bytes = stock::move ( encoded.bytes );
	ir_list ( *lower_function ( t ), stock::move ( listing ), values );

}

void code::neon_interleave ( translation& t, const neon_memory_call& call, const neon_value& shape, int32_t pointer, int32_t group, int32_t place ) {

	ir_type width = neon_width ( shape );
	int32_t size = neon_kind_size ( shape.kind );
	ir_listing listing;
	stock::list < int32_t > values;
	stock::list < int32_t > targets;
	stock::writer spelled;

	spelled.add ( call.stores ? "st" : "ld" ).number ( call.count ).add ( " {" );
	values.push ( pointer );
	listing.inputs.push ( NEON_MEMORY_ADDRESS );

	for ( int32_t i = 0; i < call.count; i++ ) {

		int32_t part = lower_offset ( t, group, i * shape.bytes );

		if ( i > 0 )
			spelled.letter ( ',' );

		spelled.letter ( 'v' ).number ( NEON_MEMORY_FIRST - ARM_V0 + i ).letter ( '.' ).number ( shape.bytes / size ).letter ( size == 8 ? 'd' : size == 4 ? 's' : size == 2 ? 'h' : 'b' );

		if ( call.stores ) {

			values.push ( lower_load ( t, width, part ) );
			listing.inputs.push ( NEON_MEMORY_FIRST + i );

		} else {

			targets.push ( part );
			listing.outputs.push ( NEON_MEMORY_FIRST + i );
			listing.stored.push ( width );

		}

	}

	spelled.add ( "},[x8]" );
	values.add ( targets.data ( ), targets.count ( ) );
	neon_list ( t, spelled.take ( ), stock::move ( listing ), values, place );

}

code::operand code::neon_move ( translation& t, const neon_memory_call& call, const stock::text& name, const stock::list < operand >& given, int32_t place ) {

	neon_value shape = neon_shape ( call.found, 'T' );
	neon_value aimed = neon_shape ( call.found, 'E' );
	neon_value number = neon_shape ( call.found, 'I' );
	int32_t size = neon_kind_size ( shape.kind );
	ir_type width = neon_width ( shape );
	bool lane = call.reach == neon_reach::LANE;
	bool holds = call.stores || lane;
	bool grouped = call.count > 1;
	int32_t group = -1;
	int32_t next = 1;
	operand nothing;

	nothing.type = types_builtin ( type_kind::VOID );
	aimed.form = neon_form::POINTER;

	if ( given.count ( ) != 1 + ( holds ? 1 : 0 ) + ( lane ? 1 : 0 ) )
		return neon_wrong ( t, name, place );

	int32_t type = grouped ? neon_group ( t, shape, call.count, place ) : neon_type ( t, shape );
	operand made = grouped && !call.stores ? expressions_temporary ( t, type, place ) : nothing;

	aimed.kind = shape.kind;

	operand pointer = convert_to ( t, given [ 0 ], neon_type ( t, aimed ), place, true );

	if ( type == 0 || expressions_is_bad ( pointer ) )
		return expressions_bad ( );

	int32_t address = convert_materialize ( t, pointer );

	if ( holds && grouped ) {

		if ( !convert_same_unqualified ( t, given [ next ].type, type ) )
			return neon_wrong ( t, name, place );

		group = convert_address ( t, given [ next++ ] ).value;

	} else if ( holds ) {

		shape = neon_take ( t, given [ next++ ], shape, place );

		if ( shape.form == neon_form::NOTHING )
			return expressions_bad ( );

	}

	if ( lane ) {

		number = neon_take ( t, given [ next ], number, place );

		if ( number.form == neon_form::NOTHING )
			return expressions_bad ( );

		if ( number.number < 0 || number.number >= shape.bytes / size ) {

			read_problem ( t, place, "this vector has no such lane" );

			return expressions_bad ( );

		}

	}

	if ( grouped && call.reach == neon_reach::WHOLE && shape.bytes != size ) {

		neon_interleave ( t, call, shape, address, call.stores ? group : made.value, place );

		return made;

	}

	ir_type scalar = lower_type ( t, types_at ( t.types, neon_type ( t, shape ) ).base );

	for ( int32_t i = 0; i < call.count; i++ ) {

		bool single = lane || call.reach == neon_reach::SPREAD;
		int32_t from = lower_offset ( t, address, i * ( single ? size : shape.bytes ) );
		neon_value one = shape;

		if ( grouped && holds )
			one.value = lower_load ( t, width, lower_offset ( t, group, i * shape.bytes ) );

		if ( call.stores ) {

			if ( lane )
				neon_store_lane ( t, one, number.number, from, place );
			else
				lower_store ( t, from, one.value );

			continue;

		}

		if ( lane ) {

			int32_t loaded = lower_load ( t, scalar, from );

			if ( scalar == ir_type::I8 || scalar == ir_type::I16 )
				loaded = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, loaded );

			one.value = neon_put ( t, one, number.number, loaded, place );

		} else if ( single ) {

			one.value = arm_vectors_spread ( t, neon_type ( t, shape ), scalar, lower_load ( t, scalar, from ) );

		} else {

			one.value = lower_load ( t, width, from );

		}

		if ( grouped )
			lower_store ( t, lower_offset ( t, made.value, i * shape.bytes ), one.value );
		else
			made = neon_give ( t, one );

	}

	return made;

}

int32_t code::neon_table ( translation& t, const stock::list < int32_t >& tables, int32_t index, int32_t kept, int32_t bytes, int32_t place ) {

	const char* arrangement = bytes == NEON_WHOLE ? ".16b" : ".8b";
	ir_type width = bytes == NEON_WHOLE ? ir_type::V128 : ir_type::F64;
	int32_t slot = lower_slot ( t, bytes, bytes );
	ir_listing listing;
	stock::list < int32_t > values;
	stock::writer spelled;

	spelled.add ( kept >= 0 ? "tbx v21" : "tbl v21" ).add ( arrangement ).add ( ",{" );

	for ( int32_t i = 0; i < tables.count ( ); i++ ) {

		spelled.add ( i == 0 ? "v" : ",v" ).number ( NEON_MEMORY_FIRST - ARM_V0 + i ).add ( ".16b" );
		values.push ( tables [ i ] );
		listing.inputs.push ( NEON_MEMORY_FIRST + i );

	}

	spelled.add ( "},v20" ).add ( arrangement );
	values.push ( index );
	listing.inputs.push ( NEON_MEMORY_INDEX );

	if ( kept >= 0 ) {

		values.push ( kept );
		listing.inputs.push ( NEON_MEMORY_KEPT );

	}

	values.push ( slot );
	listing.outputs.push ( NEON_MEMORY_KEPT );
	listing.stored.push ( width );
	neon_list ( t, spelled.take ( ), stock::move ( listing ), values, place );

	return lower_load ( t, width, slot );

}

code::operand code::neon_tables ( translation& t, const stock::text& name, const stock::list < operand >& given, int32_t place ) {

	bool wide = name [ 1 ] == 'q';
	int32_t at = wide ? 4 : 3;
	bool keeps = name [ at ] == 'x';
	int32_t count = name [ at + 1 ] - '0';
	neon_match found;
	stock::list < int32_t > tables;
	int32_t next = keeps ? 1 : 0;

	found.whole = wide && name [ at + 2 ] == 'q';

	int32_t cut = at + ( found.whole ? 3 : 2 );

	found.kind = name.size ( ) > cut + 1 && name [ cut ] == '_' ? neon_kind ( name.get ( ) + cut + 1, name.size ( ) - cut - 1 ) : static_cast < char > ( 0 );

	if ( count < 1 || count > 4 || found.kind == 0 || neon_kind_size ( found.kind ) != 1 || given.count ( ) != next + 2 )
		return neon_wrong ( t, name, place );

	neon_value made = neon_shape ( found, 'T' );
	neon_value held = neon_shape ( found, wide ? 'Q' : 't' );
	neon_value kept;
	neon_value index = neon_take ( t, given [ next + 1 ], neon_shape ( found, !wide && found.kind == 'c' ? 'T' : 'U' ), place );

	if ( keeps )
		kept = neon_take ( t, given [ 0 ], made, place );

	if ( index.form == neon_form::NOTHING || ( keeps && kept.form == neon_form::NOTHING ) )
		return expressions_bad ( );

	if ( count == 1 ) {

		held = neon_take ( t, given [ next ], held, place );

		if ( held.form == neon_form::NOTHING )
			return expressions_bad ( );

		tables.push ( held.value );

	} else {

		int32_t type = neon_group ( t, held, count, place );

		if ( type == 0 || !convert_same_unqualified ( t, given [ next ].type, type ) )
			return neon_wrong ( t, name, place );

		int32_t group = convert_address ( t, given [ next ] ).value;

		for ( int32_t i = 0; i < count; i++ )
			tables.push ( lower_load ( t, neon_width ( held ), lower_offset ( t, group, i * held.bytes ) ) );

	}

	if ( wide ) {

		made.value = neon_table ( t, tables, index.value, keeps ? kept.value : -1, made.bytes, place );

		return neon_give ( t, made );

	}

	stock::list < int32_t > joined;
	neon_value whole = neon_shape ( found, 'Q' );

	for ( int32_t i = 0; i < count; i += 2 ) {

		neon_value low = held;
		neon_value high = held;

		low.value = tables [ i ];

		if ( i + 1 < count ) {

			high.value = tables [ i + 1 ];
			joined.push ( neon_step ( t, "=ins %v0.d[1],%v2.d[0]", whole, low, high, neon_value ( ), place ) );

		} else {

			joined.push ( neon_step ( t, "fmov %d0,%d1", whole, low, neon_value ( ), neon_value ( ), place ) );

		}

	}

	made.value = neon_table ( t, joined, index.value, -1, made.bytes, place );

	if ( keeps ) {

		neon_value limit = index;
		neon_value mask = index;

		limit.value = arm_vectors_spread ( t, neon_type ( t, index ), ir_type::I32, lower_constant ( t, ir_type::I32, count * NEON_HALF ) );
		mask.value = neon_step ( t, "cmhi", index, limit, index, neon_value ( ), place );
		made.value = neon_step ( t, "=bsl", made, mask, made, kept, place );

	}

	return neon_give ( t, made );

}

code::operand code::neon_pairs ( translation& t, const char* first, const char* second, const neon_match& found, const stock::list < operand >& given, int32_t place ) {

	neon_value shape = neon_shape ( found, 'T' );

	if ( given.count ( ) != 2 )
		return neon_wrong ( t, stock::text ( first ), place );

	neon_value a = neon_take ( t, given [ 0 ], shape, place );
	neon_value b = neon_take ( t, given [ 1 ], shape, place );
	int32_t type = neon_group ( t, shape, 2, place );

	if ( type == 0 || a.form == neon_form::NOTHING || b.form == neon_form::NOTHING )
		return expressions_bad ( );

	operand made = expressions_temporary ( t, type, place );

	lower_store ( t, made.value, neon_step ( t, first, shape, a, b, neon_value ( ), place ) );
	lower_store ( t, lower_offset ( t, made.value, shape.bytes ), neon_step ( t, second, shape, a, b, neon_value ( ), place ) );

	return made;

}

code::operand code::neon_poly ( translation& t, bool high, const stock::list < operand >& given, int32_t place ) {

	neon_match found;

	found.kind = 'k';
	found.whole = high;

	if ( given.count ( ) != 2 )
		return neon_wrong ( t, stock::text ( "vmull_p64" ), place );

	neon_value shape = neon_shape ( found, high ? 'T' : 'e' );
	neon_value a = neon_take ( t, given [ 0 ], shape, place );
	neon_value b = neon_take ( t, given [ 1 ], shape, place );

	if ( a.form == neon_form::NOTHING || b.form == neon_form::NOTHING )
		return expressions_bad ( );

	neon_value whole = neon_shape ( found, 'Q' );
	int32_t slot = lower_slot ( t, NEON_WHOLE, NEON_WHOLE );

	lower_store ( t, slot, neon_step ( t, high ? "pmull2 %v0.1q,%v1.2d,%v2.2d" : "pmull %v0.1q,%v1.1d,%v2.1d", whole, a, b, neon_value ( ), place ) );

	return vectors_made ( types_builtin ( type_kind::UINT128 ), lower_load ( t, ir_type::I128, slot ) );

}

code::operand code::neon_memory ( translation& t, const stock::text& name, const stock::list < operand >& given, int32_t place ) {

	const char* const pairs [ 3 ] = { "vzip*", "vuzp*", "vtrn*" };
	const char* const firsts [ 3 ] = { "zip1", "uzp1", "trn1" };
	const char* const seconds [ 3 ] = { "zip2", "uzp2", "trn2" };
	neon_memory_call call;
	int32_t cut = name.size ( ) - 1;

	if ( neon_memory_named ( name, call ) )
		return neon_move ( t, call, name, given, place );

	if ( name == "vmull_p64" || name == "vmull_high_p64" )
		return neon_poly ( t, name != "vmull_p64", given, place );

	if ( name.starts ( "vtbl" ) || name.starts ( "vtbx" ) || name.starts ( "vqtbl" ) || name.starts ( "vqtbx" ) )
		return neon_tables ( t, name, given, place );

	while ( cut > 0 && name [ cut ] != '_' )
		cut--;

	stock::text start = name.part ( 0, cut );

	call.found.kind = neon_kind ( name.get ( ) + cut + 1, name.size ( ) - cut - 1 );

	for ( int32_t i = 0; i < 3 && call.found.kind != 0; i++ )
		if ( neon_fits ( pairs [ i ], start.get ( ), 1, call.found ) )
			return neon_pairs ( t, firsts [ i ], seconds [ i ], call.found, given, place );

	stock::writer message;

	message.add ( name ).add ( " is not declared" );
	read_problem ( t, place, message );

	return expressions_bad ( );

}