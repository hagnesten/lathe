#include "code/compile/front/expressions/places/places.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/signatures/signatures.h"
#include "code/compile/front/types/types.h"

code::operand code::places ( translation& t, supplied_kind kind, int32_t place ) {

	const piece& at = t.tokens [ t.called_at >= 0 ? t.called_at : place ];

	if ( kind == supplied_kind::CALL_LINE || kind == supplied_kind::CALL_COLUMN )
		return convert_constant ( types_builtin ( type_kind::INT ), kind == supplied_kind::CALL_LINE ? at.line : at.column );

	stock::writer text;

	if ( kind == supplied_kind::CALL_FILE ) {

		text.add ( expand_file_path ( t.source, at.file ) );

	} else {

		int32_t emission = signatures_emission ( t );

		if ( emission >= 0 && kind == supplied_kind::CALL_SIGNATURE )
			signatures_whole ( t, emission, true, text );
		else if ( emission >= 0 )
			signatures_name ( t, t.emissions [ emission ].function, text );

	}

	return convert_value ( t, expressions_text ( t, text.get ( ), text.size ( ) + 1, type_kind::CHAR, place ) );

}

code::operand code::places_whole ( translation& t, int32_t place ) {

	const piece& at = t.tokens [ t.called_at >= 0 ? t.called_at : place ];
	const int32_t numbers [ PLACES_WHOLE_SIZE / 4 ] = { 0, 0, 0, 0, at.line, at.column };
	int32_t emission = signatures_emission ( t );
	stock::writer file;
	stock::writer inside;
	stock::writer name;
	operand made;

	file.add ( expand_file_path ( t.source, at.file ) );

	if ( emission >= 0 )
		signatures_whole ( t, emission, false, inside );

	int32_t texts [ ] = { expressions_string_symbol ( t, file.get ( ), file.size ( ) + 1, 1 ), expressions_string_symbol ( t, inside.get ( ), inside.size ( ) + 1, 1 ) };

	name.add ( "@place_" ).number ( t.strings++ );

	int32_t symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& data = t.module.symbols [ symbol ];

	data.local = true;
	data.defined = true;
	data.align = 8;
	data.bytes.add ( reinterpret_cast < const uint8_t* > ( numbers ), PLACES_WHOLE_SIZE );
	data.size = PLACES_WHOLE_SIZE;

	for ( int32_t i = 0; i < 2; i++ ) {

		ir_relocation moved;

		moved.offset = i * 8;
		moved.symbol = texts [ i ];
		data.relocations.push ( moved );

	}

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_array ( t.types, types_qualified ( t.types, types_builtin ( type_kind::CHAR ), TYPES_CONST ), PLACES_WHOLE_SIZE );
	made.global = symbol;
	made.value = lower_symbol ( t, symbol );
	made.place = place;

	return convert_to ( t, made, types_pointer ( t.types, types_qualified ( t.types, types_builtin ( type_kind::VOID ), TYPES_CONST ) ), place, false );

}

code::operand code::places_known ( translation& t ) {

	bool discard = t.discard;

	t.discard = true;

	operand given = expressions_assignment ( t );

	t.discard = discard;

	if ( expressions_is_bad ( given ) )
		return given;

	return convert_constant ( types_builtin ( type_kind::INT ), given.kind == operand_kind::CONSTANT ? 1 : 0 );

}

code::operand code::places_room ( translation& t ) {

	bool discard = t.discard;
	operand kind;

	t.discard = true;

	operand given = expressions_assignment ( t );

	t.discard = discard;

	if ( expressions_is_bad ( given ) || !read_expect ( t, "," ) || !expressions_constant ( t, kind ) )
		return expressions_bad ( );

	return convert_constant ( types_size_type ( t.types ), kind.number & 2 ? 0 : -1 );

}