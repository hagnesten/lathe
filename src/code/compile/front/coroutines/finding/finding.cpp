#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"

int32_t code::coroutines_past_class ( const translation& t, int32_t at ) {

	bool derived = false;

	for ( int32_t i = at + 1; i < t.token_count; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( one.kind == token_kind::NAME )
			continue;

		if ( piece_mark ( one, "{" ) )
			return read_close_of ( t, i );

		derived = derived || piece_mark ( one, ":" );

		if ( piece_mark ( one, ";" ) || one.kind == token_kind::END || ( !derived && !piece_mark ( one, "::" ) ) )
			break;

	}

	return at;

}

int32_t code::coroutines_past_lambda ( const translation& t, int32_t at ) {

	const piece& before = t.tokens [ at - 1 ];
	int32_t auto_at = piece_mark ( before, "&" ) || piece_mark ( before, "&&" ) ? at - 2 : at - 1;
	bool ends_value = before.kind == token_kind::NAME ? before.name >= KEYWORD_FINAL || before.name == KEYWORD_DELETE || before.name == KEYWORD_THIS : before.kind != token_kind::MARK || piece_mark ( before, ")" ) || piece_mark ( before, "]" );

	if ( ends_value || ( t.tokens [ auto_at ].kind == token_kind::NAME && t.tokens [ auto_at ].name == KEYWORD_AUTO ) )
		return at;

	int32_t close = read_close_of ( t, at );

	if ( piece_mark ( t.tokens [ at + 1 ], "[" ) )
		return close;

	for ( int32_t i = close + 1; i < t.token_count; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( piece_mark ( one, "{" ) )
			return read_close_of ( t, i );

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) )
			i = read_close_of ( t, i );
		else if ( piece_mark ( one, ";" ) || piece_mark ( one, "}" ) || one.kind == token_kind::END )
			break;

	}

	return at;

}

int32_t code::coroutines_written ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.made != function_made::WRITTEN || one.body_first < 0 )
		return -1;

	int32_t depth = 0;

	for ( int32_t at = one.body_first; at < t.token_count; at++ ) {

		const piece& here = t.tokens [ at ];

		if ( here.kind == token_kind::END )
			break;

		if ( here.kind == token_kind::NAME ) {

			if ( here.name == KEYWORD_CO_AWAIT || here.name == KEYWORD_CO_RETURN || here.name == KEYWORD_CO_YIELD )
				return at;

			if ( here.name == KEYWORD_STRUCT || here.name == KEYWORD_CLASS || here.name == KEYWORD_UNION )
				at = coroutines_past_class ( t, at );

		} else if ( piece_mark ( here, "[" ) ) {

			at = coroutines_past_lambda ( t, at );

		} else if ( piece_mark ( here, "{" ) ) {

			depth++;

		} else if ( piece_mark ( here, "}" ) && --depth == 0 ) {

			break;

		}

	}

	return -1;

}

bool code::coroutines_inside ( const translation& t ) {

	return t.emit >= 0 && t.emissions [ t.emit ].coroutine.promise_type != 0;

}