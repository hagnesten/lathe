#include "code/compile/listing/preprocessed/preprocessed.h"

bool code::preprocessed_apart ( const piece& before, const piece& after ) {

	stock::text both = stock::writer ( ).add ( before.letters, before.size ).add ( after.letters, after.size ).take ( );
	lexer state;
	token first;

	lex_start ( state, both.get ( ), both.size ( ), "", nullptr );
	state.quiet = true;

	return !lex ( state, first ) || first.size != before.size;

}

void code::preprocessed_move ( const expander& from, const piece& to, bool markers, int32_t& file, int32_t& line, stock::writer& out ) {

	int32_t down = to.line - line;

	if ( file == to.file && down >= 0 && down <= PREPROCESSED_MOST_EMPTY_LINES ) {

		for ( int32_t i = 0; i < ( markers ? down : 1 ); i++ )
			out.letter ( '\n' );

	} else {

		if ( file >= 0 )
			out.letter ( '\n' );

		if ( markers )
			out.add ( "# " ).number ( to.line ).add ( " \"" ).add ( from.files [ to.file ].path ).add ( "\"\n" );

	}

	file = to.file;
	line = to.line;

}

void code::preprocessed_write ( const expander& from, bool markers, stock::writer& out ) {

	const piece* before = nullptr;
	int32_t file = -1;
	int32_t line = 0;
	int32_t pack = 0;

	for ( int32_t i = 0; i < from.out.count ( ); i++ ) {

		const piece& one = from.out [ i ];

		if ( one.kind == token_kind::END || from.files [ one.file ].path == EXPAND_OPENING )
			continue;

		bool packed = pack < from.packs.count ( ) && from.packs [ pack ].at <= i;

		if ( packed ) {

			while ( pack + 1 < from.packs.count ( ) && from.packs [ pack + 1 ].at <= i )
				pack++;

			int32_t most = from.packs [ pack++ ].value;

			out.add ( file < 0 ? "#pragma pack(" : "\n#pragma pack(" );

			if ( most > 0 )
				out.number ( most );

			out.add ( ")\n" );
			file = -1;

		}

		if ( file != one.file || line != one.line )
			preprocessed_move ( from, one, markers, file, line, out );
		else if ( ( one.flags & TOKENS_SPACE_BEFORE ) || preprocessed_apart ( *before, one ) )
			out.letter ( ' ' );

		out.add ( one.letters, one.size );
		before = &one;

	}

	if ( before )
		out.letter ( '\n' );

	if ( from.directives.size ( ) > 0 ) {

		out.add ( "#pragma comment(linker, \"" );

		for ( int32_t i = 1; i < from.directives.size ( ); i++ )
			out.add ( from.directives.get ( ) [ i ] == '"' || from.directives.get ( ) [ i ] == '\\' ? "\\" : "" ).letter ( from.directives.get ( ) [ i ] );

		out.add ( "\")\n" );

	}

}