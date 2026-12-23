#include "code/compile/front/expressions/places/places.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/convert/convert.h"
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