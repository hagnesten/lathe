#include "code/compile/front/statements/nesting/nesting.h"
#include "code/compile/front/reader/reader.h"

bool code::nesting_word ( const translation& t, int32_t at, int32_t keyword ) {

	return at < t.token_count && t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name == keyword;

}

int32_t code::nesting_past ( const translation& t, int32_t at, const char* mark ) {

	while ( at < t.token_count && t.tokens [ at ].kind != token_kind::END && !piece_mark ( t.tokens [ at ], "}" ) ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, mark ) )
			return at + 1;

		at = piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ? read_close_of ( t, at ) + 1 : at + 1;

	}

	return at;

}

bool code::nesting_ranged ( const translation& t, int32_t open, int32_t close ) {

	for ( int32_t at = open + 1; at < close; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
			at = read_close_of ( t, at );
		else if ( piece_mark ( one, "?" ) )
			return false;
		else if ( piece_mark ( one, ":" ) )
			return true;

	}

	return false;

}

int32_t code::nesting_head ( const translation& t, nesting_walk& walk, int32_t at, int32_t number ) {

	while ( at < t.token_count && t.tokens [ at ].kind != token_kind::END && !piece_mark ( t.tokens [ at ], "(" ) && !piece_mark ( t.tokens [ at ], "{" ) )
		at++;

	if ( at >= t.token_count || !piece_mark ( t.tokens [ at ], "(" ) )
		return at;

	int32_t close = read_close_of ( t, at );

	if ( walk.found < 0 && walk.place > at && walk.place < close )
		walk.found = number;

	return close + 1;

}

int32_t code::nesting_block ( const translation& t, nesting_walk& walk, int32_t at ) {

	int32_t close = read_close_of ( t, at );
	int32_t number = ++walk.last;

	at++;

	while ( at < close && walk.found < 0 )
		at = nesting_statement ( t, walk, at, number );

	return close + 1;

}

uint64_t code::nesting_key ( int32_t function_index, int32_t place ) {

	return static_cast < uint64_t > ( function_index ) << 32 | static_cast < uint32_t > ( place );

}

void code::nesting_choose ( translation& t, int32_t function_index, int32_t place, bool first ) {

	stock::lookup_set ( t.chosen_branches, nesting_key ( function_index, place ), first ? 1 : 0 );

}

int32_t code::nesting_chosen ( const translation& t, nesting_walk& walk, int32_t at, int32_t number, bool first ) {

	at = nesting_head ( t, walk, at + 1, number );

	for ( bool counts = first; ; counts = !counts ) {

		int32_t before = walk.last;

		at = nesting_statement ( t, walk, at, number );

		if ( !counts )
			walk.last = before;

		if ( counts != first || walk.found >= 0 || !nesting_word ( t, at, KEYWORD_ELSE ) )
			return at;

		at++;

	}

}

int32_t code::nesting_choice ( const translation& t, nesting_walk& walk, int32_t at, int32_t number ) {

	int32_t known = stock::lookup_find ( t.chosen_branches, nesting_key ( walk.function, at ) );

	if ( known >= 0 )
		return nesting_chosen ( t, walk, at, number, known == 1 );

	number = ++walk.last;
	at = nesting_head ( t, walk, at + 1, number );
	number = ++walk.last;
	at = nesting_statement ( t, walk, at, number );

	if ( walk.found >= 0 || !nesting_word ( t, at, KEYWORD_ELSE ) )
		return at;

	number = ++walk.last;

	return nesting_statement ( t, walk, at + 1, number );

}

int32_t code::nesting_loop ( const translation& t, nesting_walk& walk, int32_t at ) {

	int32_t number = ++walk.last;
	int32_t body = nesting_head ( t, walk, at + 1, number );
	int32_t open = at + 1;

	while ( open < body && !piece_mark ( t.tokens [ open ], "(" ) )
		open++;

	if ( nesting_word ( t, at, KEYWORD_FOR ) && nesting_ranged ( t, open, body - 1 ) ) {

		walk.last += 2;
		number = walk.last;

	}

	return nesting_statement ( t, walk, body, number );

}

int32_t code::nesting_tried ( const translation& t, nesting_walk& walk, int32_t at, int32_t number ) {

	at = nesting_statement ( t, walk, at + 1, number );

	while ( walk.found < 0 && ( nesting_word ( t, at, KEYWORD_CATCH ) || nesting_word ( t, at, KEYWORD_EXCEPT ) || nesting_word ( t, at, KEYWORD_FINALLY ) ) )
		at = nesting_statement ( t, walk, nesting_head ( t, walk, at + 1, number ), number );

	return at;

}

int32_t code::nesting_statement ( const translation& t, nesting_walk& walk, int32_t at, int32_t number ) {

	while ( at + 1 < t.token_count && piece_mark ( t.tokens [ at ], "[" ) && piece_mark ( t.tokens [ at + 1 ], "[" ) )
		at = read_close_of ( t, at ) + 1;

	if ( at >= t.token_count || t.tokens [ at ].kind == token_kind::END )
		return t.token_count;

	if ( piece_mark ( t.tokens [ at ], "{" ) )
		return nesting_block ( t, walk, at );

	if ( nesting_word ( t, at, KEYWORD_IF ) )
		return nesting_choice ( t, walk, at, number );

	if ( nesting_word ( t, at, KEYWORD_FOR ) || nesting_word ( t, at, KEYWORD_WHILE ) || nesting_word ( t, at, KEYWORD_SWITCH ) )
		return nesting_loop ( t, walk, at );

	if ( nesting_word ( t, at, KEYWORD_TRY ) || nesting_word ( t, at, KEYWORD_GUARDED ) )
		return nesting_tried ( t, walk, at, number );

	if ( nesting_word ( t, at, KEYWORD_DO ) ) {

		int32_t inside = ++walk.last;

		return nesting_past ( t, nesting_statement ( t, walk, at + 1, inside ), ";" );

	}

	if ( nesting_word ( t, at, KEYWORD_CASE ) || nesting_word ( t, at, KEYWORD_DEFAULT ) )
		return nesting_statement ( t, walk, nesting_past ( t, at, ":" ), number );

	if ( at + 1 < t.token_count && t.tokens [ at ].kind == token_kind::NAME && piece_mark ( t.tokens [ at + 1 ], ":" ) )
		return nesting_statement ( t, walk, at + 2, number );

	int32_t end = nesting_past ( t, at, ";" );

	if ( walk.found < 0 && walk.place >= at && walk.place < end )
		walk.found = number;

	return end > at ? end : at + 1;

}

int32_t code::nesting_number ( const translation& t, int32_t function_index, int32_t place ) {

	int32_t at = function_index >= 0 ? t.functions [ function_index ].body_first : -1;

	if ( at < 0 || place <= at )
		return NESTING_BODY;

	while ( at < t.token_count && at < place ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, "{" ) || piece_mark ( one, "(" ) || piece_mark ( one, "[" ) ) {

			int32_t close = read_close_of ( t, at );

			if ( close > place )
				break;

			at = close;

		}

		at++;

	}

	if ( at >= t.token_count || !piece_mark ( t.tokens [ at ], "{" ) )
		return NESTING_BODY;

	nesting_walk walk;

	walk.function = function_index;
	walk.place = place;
	nesting_block ( t, walk, at );

	return walk.found >= 0 ? walk.found : NESTING_BODY;

}