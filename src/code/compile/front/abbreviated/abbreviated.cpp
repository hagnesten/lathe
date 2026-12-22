#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "stock/memory/bytes/bytes.h"

bool code::abbreviated_word ( const piece& one ) {

	return one.kind == token_kind::NAME && one.size == 4 && stock::bytes_equal ( one.letters, "auto", 4 );

}

int32_t code::abbreviated_placeholder ( const translation& t, int32_t from, template_parameter& out ) {

	int32_t at = from;

	while ( t.tokens [ at ].kind == token_kind::NAME && ( t.tokens [ at ].name == KEYWORD_CONST || t.tokens [ at ].name == KEYWORD_VOLATILE ) )
		at++;

	int32_t after = at;

	out.constraint = concepts_find ( t, at, after );

	if ( out.constraint >= 0 && piece_mark ( t.tokens [ after ], "<" ) ) {

		out.constraint_first = after;
		out.constraint_end = read_angle_close ( t, after ) + 1;
		after = out.constraint_end;

	}

	at = out.constraint >= 0 ? after : at;

	bool converts = piece_mark ( t.tokens [ at + 1 ], "(" ) && !piece_mark ( t.tokens [ at + 2 ], "&" ) && !piece_mark ( t.tokens [ at + 2 ], "&&" ) && !piece_mark ( t.tokens [ at + 2 ], "*" );

	return abbreviated_word ( t.tokens [ at ] ) && !converts ? at : -1;

}

int32_t code::abbreviated_constrained ( const translation& t ) {

	const piece& after = t.tokens [ t.at + 1 ];
	template_parameter placeholder;

	if ( !abbreviated_word ( after ) && !piece_mark ( after, "<" ) && !piece_mark ( after, "::" ) )
		return -1;

	int32_t at = abbreviated_placeholder ( t, t.at, placeholder );

	return placeholder.constraint >= 0 ? at : -1;

}

bool code::abbreviated_parameters ( translation& t, int32_t open, stock::list < template_parameter >& into ) {

	int32_t close = read_close_of ( t, open );
	bool found = false;

	for ( int32_t at = open + 1; at < close; ) {

		template_parameter made;
		int32_t end = read_element_end ( t, at, true );
		bool self = t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name == KEYWORD_THIS;
		int32_t word = abbreviated_placeholder ( t, self ? at + 1 : at, made );

		if ( word >= 0 ) {

			stock::writer spelled;

			spelled.add ( ABBREVIATED_PREFIX ).number ( word );
			made.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
			made.pack = declarations_pack_dots ( t, at, end ) >= 0;
			t.source.out [ word ].name = made.name;
			into.push ( made );
			found = true;

		}

		at = end + 1;

	}

	return found;

}

bool code::abbreviated_ahead ( translation& t, stock::list < template_parameter >& into ) {

	for ( int32_t at = t.at; at < t.token_count; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, ";" ) || piece_mark ( one, "{" ) || piece_mark ( one, "}" ) || piece_mark ( one, "=" ) || piece_mark ( one, ":" ) )
			return false;

		if ( one.kind == token_kind::NAME && one.name == KEYWORD_OPERATOR ) {

			at += piece_mark ( t.tokens [ at + 1 ], "(" ) || piece_mark ( t.tokens [ at + 1 ], "[" ) ? 2 : 1;

		} else if ( piece_mark ( one, "<" ) ) {

			at = read_angle_close ( t, at );

		} else if ( piece_mark ( one, "(" ) ) {

			bool asked = t.tokens [ at - 1 ].kind == token_kind::NAME && t.tokens [ at - 1 ].name == KEYWORD_DECLTYPE;

			if ( !asked && abbreviated_parameters ( t, at, into ) )
				return true;

			at = read_close_of ( t, at );

		}

	}

	return false;

}