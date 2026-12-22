#include "code/compile/front/padding/padding.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

code::operand code::padding_zero ( translation& t, int32_t place ) {

	operand target = convert_value ( t, expressions_assignment ( t ) );

	if ( expressions_is_bad ( target ) )
		return target;

	int32_t type = types_is_pointer ( t.types, target.type ) ? types_at ( t.types, target.type ).base : 0;

	if ( type == 0 || types_is_const ( t.types, type ) || !scopes_complete ( t, type, place ) ) {

		read_problem ( t, place, "the padding of only a complete class or value that is not const can be zeroed" );

		return expressions_bad ( );

	}

	stock::list < uint8_t > covered;
	int32_t address = convert_materialize ( t, target );

	covered.fill ( static_cast < int32_t > ( scopes_size ( t, type ) ), 0 );
	padding_cover ( t, type, 0, covered );

	for ( int32_t i = 0; i < covered.count ( ); i++ ) {

		if ( covered [ i ] == 0xFF )
			continue;

		int32_t byte = lower_offset ( t, address, i );

		lower_store ( t, byte, covered [ i ] == 0 ? lower_constant ( t, ir_type::I8, 0 ) : lower_add ( t, ir_op::AND, ir_type::I8, lower_load ( t, ir_type::I8, byte ), lower_constant ( t, ir_type::I8, covered [ i ] ) ) );

	}

	operand made;

	made.type = types_builtin ( type_kind::VOID );

	return made;

}

void code::padding_cover ( translation& t, int32_t type, int64_t offset, stock::list < uint8_t >& covered ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind == type_kind::ARRAY ) {

		for ( int64_t i = 0; i < one.length; i++ )
			padding_cover ( t, one.base, offset + i * scopes_size ( t, one.base ), covered );

		return;

	}

	if ( one.kind != type_kind::RECORD ) {

		for ( int64_t i = 0; i < scopes_size ( t, type ); i++ )
			covered [ static_cast < int32_t > ( offset + i ) ] = 0xFF;

		return;

	}

	const record made = t.records [ one.entity ];

	for ( int64_t i = 0; i < 8; i++ ) {

		if ( made.vfptr != ENTITIES_NO_VFPTR )
			covered [ static_cast < int32_t > ( offset + made.vfptr + i ) ] = 0xFF;

		if ( made.vbptr != ENTITIES_NO_VFPTR )
			covered [ static_cast < int32_t > ( offset + made.vbptr + i ) ] = 0xFF;

	}

	for ( int32_t i = 0; i < made.bases.count ( ); i++ )
		if ( !scopes_empty ( t, made.bases [ i ] ) )
			padding_cover ( t, t.records [ made.bases [ i ] ].type, offset + made.base_offsets [ i ], covered );

	for ( int32_t index : made.fields ) {

		const field member = t.fields [ index ];

		if ( !member.is_bits )
			padding_cover ( t, member.type, offset + member.offset, covered );

		for ( int32_t b = member.bits.first; member.is_bits && b < member.bits.first + member.bits.count; b++ )
			covered [ static_cast < int32_t > ( offset + member.offset + b / 8 ) ] |= static_cast < uint8_t > ( 1 << ( b % 8 ) );

	}

}