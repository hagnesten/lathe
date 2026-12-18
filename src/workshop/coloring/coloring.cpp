#include "workshop/coloring/coloring.h"
#include "stock/memory/bytes/bytes.h"

void workshop::coloring_lines ( const stock::list < stock::text >& lines, const stock::list < stock::text >* types, stock::list < code_line >& out ) {

	bool in_comment = false;

	out.clear ( );

	for ( const stock::text& line : lines ) {

		code_line made;

		in_comment = coloring_line ( line, in_comment, types, made );
		out.push ( stock::move ( made ) );

	}

}

bool workshop::coloring_line ( const stock::text& line, bool in_comment, const stock::list < stock::text >* types, code_line& out ) {

	const char* letters = line.get ( );
	int32_t size = line.size ( );
	int32_t at = 0;
	bool directive = false;

	out.runs.clear ( );

	if ( in_comment ) {

		int32_t end = line.find ( "*/" );

		if ( end < 0 ) {

			coloring_add ( out, 0, size, code_tone::COMMENT );

			return true;

		}

		coloring_add ( out, 0, end + 2, code_tone::COMMENT );
		at = end + 2;

	}

	while ( at < size ) {

		char c = letters [ at ];

		if ( c == ' ' || c == '\t' ) {

			int32_t start = at;

			while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' ) )
				at++;

			coloring_add ( out, start, at, code_tone::PLAIN );

			continue;

		}

		if ( c == '/' && at + 1 < size && letters [ at + 1 ] == '/' ) {

			coloring_add ( out, at, size, code_tone::COMMENT );

			return false;

		}

		if ( c == '/' && at + 1 < size && letters [ at + 1 ] == '*' ) {

			int32_t end = line.find ( "*/", at + 2 );

			if ( end < 0 ) {

				coloring_add ( out, at, size, code_tone::COMMENT );

				return true;

			}

			coloring_add ( out, at, end + 2, code_tone::COMMENT );
			at = end + 2;

			continue;

		}

		if ( c == '#' && !directive ) {

			bool first = true;

			for ( int32_t i = 0; i < at; i++ )
				first = first && ( letters [ i ] == ' ' || letters [ i ] == '\t' );

			if ( first ) {

				int32_t start = at;

				at++;

				while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' ) )
					at++;

				while ( at < size && coloring_name_letter ( letters [ at ] ) )
					at++;

				coloring_add ( out, start, at, code_tone::DIRECTIVE );
				directive = true;

				continue;

			}

		}

		if ( c == '"' || c == '\'' || ( directive && c == '<' ) ) {

			char close = c == '<' ? '>' : c;
			int32_t start = at;

			at++;

			while ( at < size && letters [ at ] != close ) {

				if ( letters [ at ] == '\\' && close != '>' )
					at++;

				at++;

			}

			at = at < size ? at + 1 : size;
			coloring_add ( out, start, at, code_tone::STRING );

			continue;

		}

		if ( ( c >= '0' && c <= '9' ) || ( c == '.' && at + 1 < size && letters [ at + 1 ] >= '0' && letters [ at + 1 ] <= '9' ) ) {

			int32_t start = at;

			while ( at < size ) {

				char d = letters [ at ];
				bool exponent = ( d == '+' || d == '-' ) && at > start && ( letters [ at - 1 ] == 'e' || letters [ at - 1 ] == 'E' || letters [ at - 1 ] == 'p' || letters [ at - 1 ] == 'P' ) && !( letters [ start ] == '0' && start + 1 < size && ( letters [ start + 1 ] == 'x' || letters [ start + 1 ] == 'X' ) && ( letters [ at - 1 ] == 'e' || letters [ at - 1 ] == 'E' ) );

				if ( !( coloring_name_letter ( d ) || d == '.' || d == '\'' || exponent ) )
					break;

				at++;

			}

			coloring_add ( out, start, at, code_tone::NUMBER );

			continue;

		}

		if ( coloring_name_first ( c ) ) {

			int32_t start = at;

			while ( at < size && coloring_name_letter ( letters [ at ] ) )
				at++;

			int32_t length = at - start;
			int32_t ahead = at;

			while ( ahead < size && ( letters [ ahead ] == ' ' || letters [ ahead ] == '\t' ) )
				ahead++;

			code_tone tone = code_tone::PLAIN;

			if ( coloring_keyword ( letters + start, length ) )
				tone = code_tone::KEYWORD;
			else if ( coloring_builtin ( letters + start, length ) )
				tone = code_tone::TYPE;
			else if ( ahead + 1 < size && letters [ ahead ] == ':' && letters [ ahead + 1 ] == ':' )
				tone = code_tone::SPACE_NAME;
			else if ( ahead < size && letters [ ahead ] == '(' )
				tone = code_tone::FUNCTION;
			else if ( coloring_known ( types, letters + start, length ) )
				tone = code_tone::TYPE;

			coloring_add ( out, start, at, tone );

			continue;

		}

		coloring_add ( out, at, at + 1, code_tone::MARK );
		at++;

	}

	return false;

}

void workshop::coloring_add ( code_line& out, int32_t from, int32_t to, code_tone tone ) {

	if ( to <= from )
		return;

	if ( !out.runs.empty ( ) && out.runs.back ( ).tone == tone && out.runs.back ( ).to == from ) {

		out.runs.back ( ).to = to;

		return;

	}

	code_run made;

	made.from = from;
	made.to = to;
	made.tone = tone;
	out.runs.push ( made );

}

bool workshop::coloring_listed ( const char* const* words, int32_t count, const char* letters, int32_t size ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const char* word = words [ i ];
		int32_t length = 0;

		while ( word [ length ] )
			length++;

		if ( length == size && stock::bytes_compare ( word, letters, size ) == 0 )
			return true;

	}

	return false;

}

bool workshop::coloring_keyword ( const char* letters, int32_t size ) {

	const char* words [ ] = { "alignas", "alignof", "asm", "__asm", "break", "case", "catch", "class", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype", "default", "delete", "do", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "final", "for", "friend", "goto", "if", "inline", "mutable", "namespace", "new", "noexcept", "nullptr", "operator", "override", "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "using", "virtual", "volatile", "while" };

	return coloring_listed ( words, static_cast < int32_t > ( sizeof ( words ) / sizeof ( words [ 0 ] ) ), letters, size );

}

bool workshop::coloring_builtin ( const char* letters, int32_t size ) {

	const char* words [ ] = { "void", "bool", "char", "char8_t", "char16_t", "char32_t", "wchar_t", "short", "int", "long", "float", "double", "signed", "unsigned", "auto", "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "size_t", "intptr_t", "uintptr_t" };

	return coloring_listed ( words, static_cast < int32_t > ( sizeof ( words ) / sizeof ( words [ 0 ] ) ), letters, size );

}

bool workshop::coloring_known ( const stock::list < stock::text >* types, const char* letters, int32_t size ) {

	if ( !types )
		return false;

	for ( const stock::text& one : *types )
		if ( one.size ( ) == size && stock::bytes_compare ( one.get ( ), letters, size ) == 0 )
			return true;

	return false;

}

void workshop::coloring_color ( code_tone tone, bool dark, float* out ) {

	const float darks [ COLORING_TONES ] [ 3 ] = { { 0.86f, 0.88f, 0.91f }, { 0.78f, 0.57f, 0.96f }, { 0.36f, 0.79f, 0.77f }, { 0.94f, 0.84f, 0.52f }, { 0.71f, 0.86f, 0.56f }, { 0.9f, 0.64f, 0.47f }, { 0.47f, 0.56f, 0.48f }, { 0.93f, 0.52f, 0.62f }, { 0.58f, 0.75f, 0.98f }, { 0.68f, 0.71f, 0.77f } };
	const float lights [ COLORING_TONES ] [ 3 ] = { { 0.11f, 0.12f, 0.14f }, { 0.52f, 0.2f, 0.75f }, { 0.04f, 0.49f, 0.52f }, { 0.55f, 0.38f, 0.0f }, { 0.19f, 0.5f, 0.12f }, { 0.69f, 0.29f, 0.05f }, { 0.36f, 0.5f, 0.37f }, { 0.69f, 0.18f, 0.39f }, { 0.14f, 0.34f, 0.7f }, { 0.32f, 0.34f, 0.4f } };
	int32_t at = static_cast < int32_t > ( tone );
	const float* picked = dark ? darks [ at < COLORING_TONES ? at : 0 ] : lights [ at < COLORING_TONES ? at : 0 ];

	out [ 0 ] = picked [ 0 ];
	out [ 1 ] = picked [ 1 ];
	out [ 2 ] = picked [ 2 ];
	out [ 3 ] = 1.0f;

}

bool workshop::coloring_name_first ( char letter ) {

	return ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_' || static_cast < uint8_t > ( letter ) >= 0x80u;

}

bool workshop::coloring_name_letter ( char letter ) {

	return coloring_name_first ( letter ) || ( letter >= '0' && letter <= '9' );

}