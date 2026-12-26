#include "code/compile/front/reader/reader.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/trail/trail.h"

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
	trail_write ( t );

}

void code::read_problem ( translation& t, int32_t token, const stock::writer& message ) {

	read_problem ( t, token, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

}

void code::read_warning ( translation& t, int32_t token, const stock::writer& message ) {

	if ( t.quiet > 0 )
		return;

	const piece& at = t.tokens [ token >= 0 && token < t.token_count ? token : t.token_count - 1 ];

	t.report->add ( problem_level::WARNING, expand_file_path ( t.source, at.file ), at.line, at.column, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

}

void code::read_note ( translation& t, int32_t token, const char* message ) {

	if ( t.quiet > 0 )
		return;

	const piece& at = t.tokens [ token >= 0 && token < t.token_count ? token : t.token_count - 1 ];

	t.report->add ( problem_level::NOTE, expand_file_path ( t.source, at.file ), at.line, at.column, message );

}

void code::read_note ( translation& t, int32_t token, const stock::writer& message ) {

	read_note ( t, token, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

}

void code::read_aloud ( translation& t, quiet_state& out ) {

	out.quiet = t.quiet;
	out.failures = t.quiet_failures;
	t.quiet = 0;
	t.quiet_failures = 0;

}

void code::read_quiet_again ( translation& t, const quiet_state& from ) {

	t.quiet = from.quiet;
	t.quiet_failures = from.failures;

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

void code::read_skip_body ( translation& t ) {

	read_skip_balanced ( t );

	while ( read_take ( t, KEYWORD_CATCH ) && read_mark ( t, "(" ) ) {

		read_skip_balanced ( t );

		if ( read_mark ( t, "{" ) )
			read_skip_balanced ( t );

	}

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

constinit const code::attribute_name code::read_attribute_names [ READ_ATTRIBUTE_COUNT ] = {

	{ "dllexport", READ_EXPORT },
	{ "dllimport", READ_IMPORT },
	{ "noinline", READ_NO_INLINE },
	{ "selectany", READ_ANY_COPY },
	{ "no_builtin", READ_NO_BUILTIN },
	{ "naked", READ_NAKED },
	{ "packed", READ_PACKED },
	{ "used", READ_USED },
	{ "allocator", READ_ALLOCATOR },
	{ "no_unique_address", READ_OVERLAPS },
	{ "intrin_type", READ_LANES }

};

code::attribute_set code::read_attributes ( translation& t ) {

	attribute_set out;

	for ( ;; ) {

		if ( read_mark ( t, "[" ) && read_mark ( t, "[", 1 ) ) {

			read_attribute_list ( t, out );

		} else if ( read_is ( t, KEYWORD_ALIGNAS ) && read_mark ( t, "(", 1 ) ) {

			out.place = t.at++;
			out.align = stock::max ( out.align, read_alignment ( t, true ) );

		} else if ( ( read_is ( t, KEYWORD_DECLSPEC ) || read_is ( t, KEYWORD_ATTRIBUTE ) ) && read_mark ( t, "(", 1 ) ) {

			t.at++;
			read_attribute_list ( t, out );

		} else if ( read_is ( t, KEYWORD_FORCEINLINE ) || read_is ( t, KEYWORD_CDECL ) || read_is ( t, KEYWORD_STDCALL ) ) {

			if ( read_is ( t, KEYWORD_FORCEINLINE ) )
				out.flags |= READ_INLINE;

			t.at++;

		} else {

			return out;

		}

	}

}

code::attribute_set code::read_skip_attributes ( translation& t ) {

	bool pattern = t.pattern;

	t.pattern = true;

	attribute_set skipped = read_attributes ( t );

	t.pattern = pattern;

	return skipped;

}

void code::read_attribute_list ( translation& t, attribute_set& out ) {

	int32_t close = read_close_of ( t, t.at );

	t.at++;

	while ( t.at < close ) {

		const piece& one = read_peek ( t );
		stock::text name ( one.letters, one.size );
		bool named = one.kind == token_kind::NAME;

		if ( name.size ( ) > 4 && name.starts ( "__" ) && name.ends ( "__" ) )
			name = name.part ( 2, name.size ( ) - 4 );

		t.at++;

		if ( !named )
			continue;

		for ( const attribute_name& known : read_attribute_names )
			if ( name == known.name )
				out.flags |= known.flag;

		bool given = read_mark ( t, "(" );

		if ( name == "aligned" || name == "align" )
			out.align = stock::max ( out.align, given ? read_alignment ( t, false ) : 16 );

		else if ( given && ( name == "section" || name == "allocate" ) && read_peek ( t, 1 ).kind == token_kind::STRING )
			string_value ( read_peek ( t, 1 ).letters, read_peek ( t, 1 ).size, out.section );

		else if ( given && name == "uuid" && read_peek ( t, 1 ).kind == token_kind::STRING )
			out.uuid = t.at + 1;

		else if ( given && name == "vector_size" )
			out.vector = read_vector_size ( t );

		else if ( given && name == "mode" )
			out.mode = read_peek ( t, 1 ).name;

		else if ( given && name == "alias" && read_peek ( t, 1 ).kind == token_kind::STRING )
			string_value ( read_peek ( t, 1 ).letters, read_peek ( t, 1 ).size, out.alias );

		else if ( given && name == "cleanup" )
			out.cleanup = t.at + 1;

		else if ( name == "weak" )
			out.weak = true;

		else if ( name == "constructor" )
			out.starts = given ? read_order ( t ) : READ_LAST_ORDER;

		else if ( name == "destructor" )
			out.ends = given ? read_order ( t ) : READ_LAST_ORDER;

		else if ( name == "abi_tag" )
			out.tags = read_tags ( t );

		if ( read_mark ( t, "(" ) )
			read_skip_balanced ( t );

	}

	t.at = close + 1;

}

int32_t code::read_order ( translation& t ) {

	int32_t place = t.at;
	int32_t order = read_vector_size ( t );

	t.at = place;

	return order;

}

int32_t code::read_vector_size ( translation& t ) {

	int32_t close = read_close_of ( t, t.at );
	operand value;

	t.at++;

	bool fine = !t.pattern && expressions_constant ( t, value );

	t.at = close + 1;

	return fine ? static_cast < int32_t > ( value.number ) : 0;

}

int32_t code::read_tags ( translation& t ) {

	stock::list < int32_t > made;

	for ( int32_t at = t.at; t.tokens [ at ].kind == token_kind::STRING || piece_mark ( t.tokens [ at ], "(" ) || piece_mark ( t.tokens [ at ], "," ); at++ ) {

		stock::text letters;

		if ( t.tokens [ at ].kind != token_kind::STRING )
			continue;

		string_value ( t.tokens [ at ].letters, t.tokens [ at ].size, letters );
		made.push ( names_intern ( t.names, letters.get ( ), letters.size ( ) ) );

	}

	t.tag_lists.push ( made );

	return t.tag_lists.count ( ) - 1;

}

int64_t code::read_one_alignment ( translation& t, bool takes_type ) {

	int32_t place = t.at;
	int64_t found = 0;

	t.alias_align = 0;

	int32_t type = takes_type ? declarations_try_type ( t ) : 0;
	operand value;

	if ( type != 0 )
		found = scopes_align_as ( t, type, t.alias_type, t.alias_align );
	else if ( expressions_constant ( t, value ) )
		found = value.number;

	if ( found < 0 || found > READ_MOST_ALIGN || ( found & ( found - 1 ) ) != 0 ) {

		read_problem ( t, place, "an alignment must be a power of two, 8192 at most" );

		return 0;

	}

	return found;

}

int32_t code::read_alignment ( translation& t, bool takes_type ) {

	int32_t close = read_close_of ( t, t.at );
	int32_t place = ++t.at;
	int64_t found = 0;
	pack_expansion packs;

	if ( !t.pattern && takes_type && piece_mark ( t.tokens [ close - 1 ], "..." ) ) {

		if ( !templates_expansion ( t, place, close - 1, close - 1, packs ) )
			read_problem ( t, place, "... must follow a pattern that names a parameter pack" );

		for ( int32_t k = 0; k < packs.length; k++ ) {

			templates_element_begin ( t, packs, k );
			t.at = place;
			found = stock::max ( found, read_one_alignment ( t, true ) );
			templates_element_end ( t, packs );

		}

	} else if ( !t.pattern ) {

		found = read_one_alignment ( t, takes_type );

	}

	t.at = close + 1;

	return static_cast < int32_t > ( found );

}

void code::read_join ( attribute_set& into, const attribute_set& from ) {

	into.flags |= from.flags;
	into.align = stock::max ( into.align, from.align );

	if ( from.place >= 0 )
		into.place = from.place;

	if ( from.uuid >= 0 )
		into.uuid = from.uuid;

	if ( from.vector != 0 )
		into.vector = from.vector;

	if ( from.mode >= 0 )
		into.mode = from.mode;

	if ( from.tags >= 0 )
		into.tags = from.tags;

	if ( !from.section.empty ( ) )
		into.section = from.section;

	if ( !from.alias.empty ( ) )
		into.alias = from.alias;

	if ( from.cleanup >= 0 )
		into.cleanup = from.cleanup;

	into.starts = stock::max ( into.starts, from.starts );
	into.ends = stock::max ( into.ends, from.ends );
	into.weak = into.weak || from.weak;

}

int32_t code::read_asked_align ( translation& t, int32_t natural, const attribute_set& marks ) {

	if ( marks.place >= 0 && marks.align > 0 && marks.align < natural ) {

		stock::writer message;

		message.add ( "alignas ( " ).number ( marks.align ).add ( " ) is less than the " ).number ( natural ).add ( " this needs" );
		read_problem ( t, marks.place, message );

	}

	return stock::max ( natural, marks.align );

}

bool code::read_names_value ( const translation& t, int32_t at ) {

	const piece& one = t.tokens [ at ];

	if ( one.kind != token_kind::NAME || one.name < KEYWORD_FINAL || piece_mark ( t.tokens [ at - 1 ], "::" ) || piece_mark ( t.tokens [ at - 1 ], "." ) || piece_mark ( t.tokens [ at - 1 ], "->" ) )
		return false;

	int32_t found = scopes_find ( t, t.current, one.name );

	return found >= 0 && ( t.symbols [ found ].kind == symbol_kind::VALUE || t.symbols [ found ].kind == symbol_kind::VARIABLE || t.symbols [ found ].kind == symbol_kind::ENUMERATOR );

}

bool code::read_names_template ( const translation& t, int32_t at ) {

	const piece& one = t.tokens [ at ];

	if ( one.kind != token_kind::NAME || one.name >= t.template_names.count ( ) || t.template_names [ one.name ] == 0 )
		return false;

	int32_t found = piece_mark ( t.tokens [ at - 1 ], "::" ) || piece_mark ( t.tokens [ at - 1 ], "." ) || piece_mark ( t.tokens [ at - 1 ], "->" ) ? -1 : scopes_find ( t, t.current, one.name );

	return found < 0 || t.symbols [ found ].kind == symbol_kind::TEMPLATE || t.symbols [ found ].kind == symbol_kind::TYPE;

}

int32_t code::read_element_end ( const translation& t, int32_t from, bool angle ) {

	int32_t angles = 0;

	return read_element_end ( t, from, angle, angles );

}

int32_t code::read_element_end ( const translation& t, int32_t from, bool angle, int32_t& angles ) {

	int32_t depth = 0;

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

		if ( !angle ) {

			if ( piece_mark ( one, "<" ) && at > from && read_names_template ( t, at - 1 ) )
				at = read_angle_close ( t, at );

			continue;

		}

		if ( piece_mark ( one, "<" ) && at > from && t.tokens [ at - 1 ].kind == token_kind::NAME && !read_names_value ( t, at - 1 ) ) {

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