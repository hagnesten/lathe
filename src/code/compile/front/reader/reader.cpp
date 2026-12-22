#include "code/compile/front/reader/reader.h"

const code::piece& code::read_peek ( const translation& t, int32_t ahead ) {

	int32_t at = t.at + ahead;

	if ( at < 0 || at >= t.token_count )
		return t.tokens [ t.token_count - 1 ];

	return t.tokens [ at ];

}

bool code::read_end ( const translation& t ) {

	return t.stopped || read_peek ( t ).kind == token_kind::END;

}

bool code::read_is ( const translation& t, int32_t keyword, int32_t ahead ) {

	const piece& one = read_peek ( t, ahead );

	return one.kind == token_kind::NAME && one.name == keyword;

}

bool code::read_mark ( const translation& t, const char* mark, int32_t ahead ) {

	return piece_mark ( read_peek ( t, ahead ), mark );

}

bool code::read_take ( translation& t, int32_t keyword ) {

	if ( !read_is ( t, keyword ) )
		return false;

	t.at++;

	return true;

}

bool code::read_take_mark ( translation& t, const char* mark ) {

	if ( !read_mark ( t, mark ) )
		return false;

	t.at++;

	return true;

}

bool code::read_expect ( translation& t, const char* mark ) {

	if ( read_take_mark ( t, mark ) )
		return true;

	stock::writer message;
	const piece& here = read_peek ( t );

	message.add ( "expected " ).add ( mark );

	if ( here.kind == token_kind::END )
		message.add ( " before the end of the file" );
	else
		message.add ( " before " ).add ( here.letters, here.size );

	read_problem ( t, t.at, message );

	return false;

}

int32_t code::read_name ( translation& t ) {

	const piece& one = read_peek ( t );

	if ( one.kind != token_kind::NAME ) {

		read_problem ( t, t.at, "expected a name" );

		return -1;

	}

	t.at++;

	return one.name;

}

void code::read_problem ( translation& t, int32_t token, const char* message ) {

	if ( t.quiet > 0 ) {

		t.quiet_failures++;

		return;

	}

	t.errors++;

	const piece& at = t.tokens [ token >= 0 && token < t.token_count ? token : t.token_count - 1 ];

	if ( t.errors > UNIT_MOST_ERRORS ) {

		t.stopped = true;

		return;

	}

	if ( t.errors == UNIT_MOST_ERRORS ) {

		t.report->add ( problem_level::ERROR, expand_file_path ( t.source, at.file ), at.line, at.column, "too many errors; the rest are left out" );
		t.stopped = true;

		return;

	}

	t.report->add ( problem_level::ERROR, expand_file_path ( t.source, at.file ), at.line, at.column, message );

}

void code::read_problem ( translation& t, int32_t token, const stock::writer& message ) {

	read_problem ( t, token, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

}

void code::read_note ( translation& t, int32_t token, const char* message ) {

	if ( t.quiet > 0 )
		return;

	const piece& at = t.tokens [ token >= 0 && token < t.token_count ? token : t.token_count - 1 ];

	t.report->add ( problem_level::NOTE, expand_file_path ( t.source, at.file ), at.line, at.column, message );

}

bool code::read_failed ( const translation& t ) {

	return t.stopped || ( t.quiet > 0 && t.quiet_failures > 0 );

}

bool code::read_step ( translation& t ) {

	t.steps++;

	if ( t.steps > UNIT_MOST_STEPS && !t.stopped ) {

		read_problem ( t, t.at, "this unit needs too much work to compile; it may hold a template that never ends" );
		t.stopped = true;

	}

	return !t.stopped;

}

bool code::read_enter ( translation& t ) {

	t.depth++;

	if ( t.depth > UNIT_MOST_DEPTH ) {

		if ( !t.stopped )
			read_problem ( t, t.at, "this code nests too deeply" );

		t.stopped = true;

		return false;

	}

	return !t.stopped;

}

void code::read_leave ( translation& t ) {

	t.depth--;

}

int32_t code::read_close_of ( const translation& t, int32_t open ) {

	int32_t depth = 0;

	for ( int32_t at = open; at < t.token_count; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( one.kind == token_kind::END )
			return at;

		if ( one.kind != token_kind::MARK )
			continue;

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
			depth++;
		else if ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) ) {

			depth--;

			if ( depth == 0 )
				return at;

		}

	}

	return t.token_count - 1;

}

void code::read_skip_balanced ( translation& t ) {

	t.at = read_close_of ( t, t.at );

	if ( !read_end ( t ) )
		t.at++;

}

void code::read_skip_to ( translation& t, const char* mark ) {

	while ( !read_end ( t ) && !read_mark ( t, mark ) ) {

		if ( read_mark ( t, "(" ) || read_mark ( t, "[" ) || read_mark ( t, "{" ) )
			read_skip_balanced ( t );
		else
			t.at++;

	}

}

void code::read_skip_statement ( translation& t ) {

	while ( !read_end ( t ) && !read_mark ( t, ";" ) && !read_mark ( t, "}" ) ) {

		if ( read_mark ( t, "(" ) || read_mark ( t, "[" ) || read_mark ( t, "{" ) )
			read_skip_balanced ( t );
		else
			t.at++;

	}

	read_take_mark ( t, ";" );

}

uint8_t code::read_attributes ( translation& t ) {

	uint8_t flags = 0;

	for ( ;; ) {

		if ( read_mark ( t, "[" ) && read_mark ( t, "[", 1 ) ) {

			read_skip_balanced ( t );

			continue;

		}

		if ( read_is ( t, KEYWORD_ALIGNAS ) && read_mark ( t, "(", 1 ) ) {

			read_problem ( t, t.at, "alignas is not supported yet" );
			t.at++;
			read_skip_balanced ( t );

			continue;

		}

		if ( read_is ( t, KEYWORD_DECLSPEC ) && read_mark ( t, "(", 1 ) ) {

			int32_t close = read_close_of ( t, t.at + 1 );

			for ( int32_t i = t.at + 2; i < close; i++ ) {

				const piece& one = t.tokens [ i ];

				if ( piece_is ( one, "dllexport" ) )
					flags |= READ_EXPORT;
				else if ( piece_is ( one, "noinline" ) )
					flags |= READ_NO_INLINE;
				else if ( piece_is ( one, "dllimport" ) )
					flags |= READ_IMPORT;

			}

			t.at = close + 1;

			continue;

		}

		if ( read_is ( t, KEYWORD_ATTRIBUTE ) && read_mark ( t, "(", 1 ) ) {

			int32_t close = read_close_of ( t, t.at + 1 );

			for ( int32_t i = t.at + 2; i < close; i++ ) {

				const piece& one = t.tokens [ i ];

				if ( piece_is ( one, "no_builtin" ) )
					flags |= READ_NO_BUILTIN;
				else if ( piece_is ( one, "noinline" ) )
					flags |= READ_NO_INLINE;
				else if ( piece_is ( one, "always_inline" ) )
					flags |= READ_FORCE_INLINE;
				else if ( piece_is ( one, "naked" ) )
					flags |= READ_NAKED;

			}

			t.at = close + 1;

			continue;

		}

		if ( read_is ( t, KEYWORD_FORCEINLINE ) || read_is ( t, KEYWORD_CDECL ) || read_is ( t, KEYWORD_STDCALL ) ) {

			if ( read_is ( t, KEYWORD_FORCEINLINE ) )
				flags |= READ_FORCE_INLINE;

			t.at++;

			continue;

		}

		return flags;

	}

}

int32_t code::read_element_end ( const translation& t, int32_t from, bool angle ) {

	int32_t depth = 0;
	int32_t angles = 0;

	for ( int32_t at = from; at < t.token_count; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( one.kind == token_kind::END )
			return at;

		if ( one.kind != token_kind::MARK )
			continue;

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			depth++;

			continue;

		}

		if ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) ) {

			if ( depth == 0 )
				return at;

			depth--;

			continue;

		}

		if ( depth > 0 )
			continue;

		if ( piece_mark ( one, ";" ) )
			return at;

		if ( piece_mark ( one, "," ) && angles == 0 )
			return at;

		if ( !angle )
			continue;

		if ( piece_mark ( one, "<" ) && at > from && t.tokens [ at - 1 ].kind == token_kind::NAME ) {

			angles++;

			continue;

		}

		if ( piece_mark ( one, ">" ) ) {

			if ( angles == 0 )
				return at;

			angles--;

			continue;

		}

		if ( piece_mark ( one, ">>" ) ) {

			if ( angles <= 1 )
				return at;

			angles -= 2;

		}

	}

	return t.token_count - 1;

}

int32_t code::read_angle_close ( const translation& t, int32_t open ) {

	int32_t at = open + 1;

	for ( int32_t guard = 0; guard < t.token_count; guard++ ) {

		int32_t end = read_element_end ( t, at, true );

		if ( end >= t.token_count - 1 || !piece_mark ( t.tokens [ end ], "," ) )
			return end;

		at = end + 1;

	}

	return t.token_count - 1;

}

stock::text code::read_spelling ( const translation& t, int32_t token ) {

	const piece& one = t.tokens [ token >= 0 && token < t.token_count ? token : t.token_count - 1 ];

	return stock::text ( one.letters, one.size );

}