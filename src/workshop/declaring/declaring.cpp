#include "workshop/declaring/declaring.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"

bool workshop::declaring_is ( const code_reading& reading, int32_t at, const char* letters ) {

	if ( at < 0 || at >= reading.tokens.count ( ) )
		return false;

	const code_token& one = reading.tokens [ at ];

	return ( *reading.lines ) [ one.line ].part ( one.from, one.to - one.from ) == letters;

}

int32_t workshop::declaring_before ( const code_reading& reading, int32_t at ) {

	at--;

	while ( at >= 0 && ( reading.tokens [ at ].kind == code_token_kind::COMMENT || declaring_is ( reading, at, "]" ) ) ) {

		if ( declaring_is ( reading, at, "]" ) ) {

			int32_t depth = 0;

			for ( ; at >= 0; at-- ) {

				depth += declaring_is ( reading, at, "]" ) ? 1 : declaring_is ( reading, at, "[" ) ? -1 : 0;

				if ( depth == 0 )
					break;

			}

		}

		at--;

	}

	return at;

}

bool workshop::declaring_typed ( const code_reading& reading, int32_t at ) {

	const char* marks [ 4 ] = { "*", "&", "&&", ">" };
	const char* words [ 10 ] = { "return", "new", "delete", "else", "case", "goto", "throw", "sizeof", "operator", "do" };
	int32_t before = declaring_before ( reading, at );

	for ( int32_t steps = 0; before >= 0 && reading.tokens [ before ].kind == code_token_kind::MARK && steps < 4; steps++ ) {

		bool passed = false;

		for ( const char* mark : marks )
			passed = passed || declaring_is ( reading, before, mark );

		if ( !passed )
			return false;

		if ( declaring_is ( reading, before, ">" ) )
			return true;

		before = declaring_before ( reading, before );

	}

	if ( before < 0 || reading.tokens [ before ].kind != code_token_kind::WORD || reading.tokens [ before ].directive )
		return false;

	for ( const char* word : words )
		if ( declaring_is ( reading, before, word ) )
			return false;

	return true;

}

workshop::declared_kind workshop::declaring_kind ( const code_reading& reading, int32_t at, int32_t scope ) {

	int32_t before = declaring_before ( reading, at );
	int32_t after = at + 1;

	while ( after < reading.tokens.count ( ) && reading.tokens [ after ].kind == code_token_kind::COMMENT )
		after++;

	if ( declaring_is ( reading, before, "define" ) || declaring_is ( reading, before, "using" ) )
		return declared_kind::DEFINITION;

	if ( declaring_is ( reading, before, "struct" ) || declaring_is ( reading, before, "class" ) || declaring_is ( reading, before, "union" ) || declaring_is ( reading, before, "enum" ) ) {

		if ( declaring_is ( reading, after, "{" ) || declaring_is ( reading, after, ":" ) || declaring_is ( reading, after, "final" ) )
			return declared_kind::DEFINITION;

		return declaring_is ( reading, after, ";" ) ? declared_kind::DECLARATION : declared_kind::NONE;

	}

	if ( scope == COLORING_SCOPE_FUNCTION || scope == COLORING_SCOPE_BLOCK || scope == COLORING_SCOPE_LIST )
		return declared_kind::NONE;

	if ( scope == COLORING_SCOPE_ENUM )
		return declaring_is ( reading, before, "{" ) || declaring_is ( reading, before, "," ) ? declared_kind::DEFINITION : declared_kind::NONE;

	if ( declaring_is ( reading, after, "(" ) ) {

		bool owned = declaring_is ( reading, before, "::" );
		int32_t depth = 0;

		if ( !owned && !declaring_typed ( reading, at ) )
			return declared_kind::NONE;

		for ( ; after < reading.tokens.count ( ); after++ ) {

			depth += declaring_is ( reading, after, "(" ) ? 1 : declaring_is ( reading, after, ")" ) ? -1 : 0;

			if ( depth == 0 )
				break;

		}

		for ( ; after < reading.tokens.count ( ); after++ ) {

			if ( declaring_is ( reading, after, "{" ) )
				return declared_kind::DEFINITION;

			if ( declaring_is ( reading, after, ";" ) )
				return owned ? declared_kind::NONE : declared_kind::DECLARATION;

		}

		return declared_kind::NONE;

	}

	bool ends = declaring_is ( reading, after, ";" ) || declaring_is ( reading, after, "=" ) || declaring_is ( reading, after, "[" ) || declaring_is ( reading, after, "{" );

	return ends && declaring_typed ( reading, at ) ? declared_kind::DEFINITION : declared_kind::NONE;

}

void workshop::declaring_find_in ( const stock::text& file, const stock::list < stock::text >& lines, const stock::text& name, stock::list < declared_place >& out ) {

	code_reading reading;
	stock::list < int32_t > scopes;
	int32_t parens = 0;

	coloring_read ( lines, nullptr, reading );
	scopes.push ( COLORING_SCOPE_FILE );

	for ( int32_t i = 0; i < reading.tokens.count ( ); i++ ) {

		const code_token& token = reading.tokens [ i ];

		if ( token.excluded || token.kind == code_token_kind::COMMENT || token.kind == code_token_kind::TEXT )
			continue;

		if ( token.kind == code_token_kind::MARK ) {

			parens += declaring_is ( reading, i, "(" ) ? 1 : declaring_is ( reading, i, ")" ) && parens > 0 ? -1 : 0;

			if ( declaring_is ( reading, i, "{" ) )
				scopes.push ( token.scope >= 0 ? token.scope : COLORING_SCOPE_BLOCK );
			else if ( declaring_is ( reading, i, "}" ) && scopes.count ( ) > 1 )
				scopes.pop ( );

			continue;

		}

		if ( parens > 0 || token.kind != code_token_kind::WORD || token.to - token.from != name.size ( ) || !declaring_is ( reading, i, name.get ( ) ) )
			continue;

		declared_place place;

		place.kind = declaring_kind ( reading, i, scopes.back ( ) );

		if ( place.kind == declared_kind::NONE )
			continue;

		place.file = file;
		place.line = token.line + 1;
		place.column = token.from + 1;
		out.push ( place );

	}

}

void workshop::declaring_find ( const stock::list < stock::text >& files, const stock::list < text_document >* open, const stock::text& name, stock::list < declared_place >& out ) {

	out.clear ( );

	for ( const stock::text& file : files ) {

		const text_document* edited = nullptr;

		for ( int32_t i = 0; open && i < open->count ( ) && !edited; i++ )
			if ( stock::path_normalize ( ( *open ) [ i ].path ) == stock::path_normalize ( file ) )
				edited = &( *open ) [ i ];

		if ( edited ) {

			declaring_find_in ( file, edited->lines, name, out );

			continue;

		}

		int64_t size = 0;
		stock::list < uint8_t > bytes;
		stock::list < stock::text > lines;

		if ( os::file_size ( file, size ) != os::file_error::NONE || size > WRITING_SIZE_MOST || os::file_load ( file, bytes ) != os::file_error::NONE )
			continue;

		coloring_split ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), lines );
		declaring_find_in ( file, lines, name, out );

	}

}

bool workshop::declaring_local ( const stock::list < stock::text >& lines, text_spot from, const stock::text& name, text_spot& out ) {

	const char* ends [ 9 ] = { "=", ";", ",", ")", "(", "[", "{", ":", "]" };
	code_reading reading;
	int32_t at = -1;
	int32_t outside = 0;
	int32_t depth = 0;
	bool head = false;

	coloring_read ( lines, nullptr, reading );

	for ( int32_t i = 0; i < reading.tokens.count ( ); i++ )
		if ( reading.tokens [ i ].line < from.line || ( reading.tokens [ i ].line == from.line && reading.tokens [ i ].from <= from.column ) )
			at = i;

	for ( int32_t i = at; i >= 0; i-- ) {

		const code_token& token = reading.tokens [ i ];

		if ( declaring_is ( reading, i, "}" ) )
			outside++;

		if ( declaring_is ( reading, i, "{" ) && outside > 0 )
			outside--;
		else if ( declaring_is ( reading, i, "{" ) && ( token.scope == COLORING_SCOPE_TYPE || token.scope == COLORING_SCOPE_SPACE || token.scope == COLORING_SCOPE_ENUM ) )
			return false;
		else if ( declaring_is ( reading, i, "{" ) && token.scope == COLORING_SCOPE_FUNCTION )
			head = true;

		if ( head && declaring_is ( reading, i, ")" ) )
			depth++;

		if ( head && depth > 0 && declaring_is ( reading, i, "(" ) && --depth == 0 ) {

			if ( !declaring_is ( reading, i - 1, "]" ) )
				return false;

			head = false;

		}

		if ( outside > 0 || token.kind != code_token_kind::WORD || !declaring_is ( reading, i, name.get ( ) ) || !declaring_typed ( reading, i ) )
			continue;

		for ( const char* end : ends ) {

			if ( !declaring_is ( reading, i + 1, end ) )
				continue;

			out = text_spot { token.line, token.from };

			return true;

		}

	}

	return false;

}

int32_t workshop::declaring_best ( const stock::list < declared_place >& places, declared_kind wanted, const stock::text& file, int32_t line ) {

	int32_t best = -1;
	int32_t most = -1;

	for ( int32_t i = 0; i < places.count ( ); i++ ) {

		bool here = places [ i ].file == file && places [ i ].line == line;
		int32_t score = ( here ? 0 : 4 ) + ( places [ i ].kind == wanted ? 2 : 0 ) + ( places [ i ].file == file ? 1 : 0 );

		if ( score <= most )
			continue;

		most = score;
		best = i;

	}

	return best;

}