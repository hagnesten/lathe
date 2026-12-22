#include "workshop/writing/writing.h"
#include "workshop/coloring/coloring.h"
#include "os/files/files/files.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"

bool workshop::writing_load ( text_document& doc, const stock::text& path, stock::text& why ) {

	int64_t size = 0;
	stock::list < uint8_t > bytes;

	if ( os::file_size ( path, size ) == os::file_error::NONE && size > WRITING_SIZE_MOST ) {

		why = stock::writer ( ).add ( path ).add ( " is " ).bytes ( size ).add ( "; a file to edit is at most " ).bytes ( WRITING_SIZE_MOST ).take ( );

		return false;

	}

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	doc = text_document ( );
	doc.path = path;
	doc.name = stock::path_name ( path );
	writing_set ( doc, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool workshop::writing_save ( text_document& doc, stock::text& why ) {

	stock::writer out;

	for ( int32_t i = 0; i < doc.lines.count ( ); i++ ) {

		if ( i > 0 )
			out.add ( doc.crlf ? "\r\n" : "\n" );

		out.add ( doc.lines [ i ] );

	}

	if ( os::file_replace ( doc.path, out.get ( ), out.size ( ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( doc.path ).take ( );

		return false;

	}

	doc.saved_depth = doc.undo.count ( );
	writing_end_typing ( doc );

	return true;

}

void workshop::writing_set ( text_document& doc, const char* letters, int32_t size ) {

	int32_t start = 0;

	doc.lines.clear ( );
	doc.crlf = false;

	for ( int32_t at = 0; at <= size; at++ ) {

		if ( at < size && letters [ at ] != '\n' )
			continue;

		int32_t end = at;

		if ( end > start && letters [ end - 1 ] == '\r' ) {

			end--;
			doc.crlf = true;

		}

		doc.lines.push ( stock::text ( letters + start, end - start ) );
		start = at + 1;

	}

	if ( doc.lines.empty ( ) )
		doc.lines.push ( stock::text ( ) );

	doc.caret = text_spot ( );
	doc.anchor = text_spot ( );
	doc.version++;

}

stock::text workshop::writing_text ( const text_document& doc ) {

	stock::writer out;

	for ( int32_t i = 0; i < doc.lines.count ( ); i++ ) {

		if ( i > 0 )
			out.letter ( '\n' );

		out.add ( doc.lines [ i ] );

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::writing_dirty ( const text_document& doc ) {

	return doc.undo.count ( ) != doc.saved_depth;

}

workshop::text_spot workshop::writing_clamp ( const text_document& doc, text_spot spot ) {

	text_spot out;

	out.line = stock::clamp ( spot.line, 0, doc.lines.count ( ) - 1 );
	out.column = stock::clamp ( spot.column, 0, doc.lines [ out.line ].size ( ) );

	return out;

}

bool workshop::writing_before ( text_spot a, text_spot b ) {

	return a.line < b.line || ( a.line == b.line && a.column < b.column );

}

bool workshop::writing_same ( text_spot a, text_spot b ) {

	return a.line == b.line && a.column == b.column;

}

bool workshop::writing_selected ( const text_document& doc ) {

	return !writing_same ( doc.caret, doc.anchor );

}

void workshop::writing_range ( const text_document& doc, text_spot& from, text_spot& to ) {

	from = writing_before ( doc.anchor, doc.caret ) ? doc.anchor : doc.caret;
	to = writing_before ( doc.anchor, doc.caret ) ? doc.caret : doc.anchor;

}

stock::text workshop::writing_between ( const text_document& doc, text_spot from, text_spot to ) {

	stock::writer out;

	from = writing_clamp ( doc, from );
	to = writing_clamp ( doc, to );

	if ( from.line == to.line )
		return doc.lines [ from.line ].part ( from.column, to.column - from.column );

	out.add ( doc.lines [ from.line ].get ( ) + from.column, doc.lines [ from.line ].size ( ) - from.column );

	for ( int32_t line = from.line + 1; line < to.line; line++ )
		out.letter ( '\n' ).add ( doc.lines [ line ] );

	out.letter ( '\n' ).add ( doc.lines [ to.line ].get ( ), to.column );

	return stock::text ( out.get ( ), out.size ( ) );

}

stock::text workshop::writing_selection ( const text_document& doc ) {

	text_spot from;
	text_spot to;

	writing_range ( doc, from, to );

	return writing_between ( doc, from, to );

}

workshop::text_spot workshop::writing_after ( text_spot from, const stock::text& added ) {

	text_spot out = from;
	int32_t last = -1;

	for ( int32_t i = 0; i < added.size ( ); i++ ) {

		if ( added [ i ] == '\n' ) {

			out.line++;
			last = i;

		}

	}

	out.column = last < 0 ? from.column + added.size ( ) : added.size ( ) - last - 1;

	return out;

}

void workshop::writing_raw_insert ( text_document& doc, text_spot at, const stock::text& added ) {

	at = writing_clamp ( doc, at );

	stock::text line = doc.lines [ at.line ];
	stock::text head = line.part ( 0, at.column );
	stock::text tail = line.part ( at.column, line.size ( ) - at.column );
	stock::list < stock::text > parts;
	int32_t start = 0;

	for ( int32_t i = 0; i <= added.size ( ); i++ ) {

		if ( i < added.size ( ) && added [ i ] != '\n' )
			continue;

		parts.push ( added.part ( start, i - start ) );
		start = i + 1;

	}

	if ( parts.count ( ) == 1 ) {

		doc.lines [ at.line ] = stock::writer ( ).add ( head ).add ( parts [ 0 ] ).add ( tail ).take ( );

		return;

	}

	doc.lines [ at.line ] = stock::writer ( ).add ( head ).add ( parts [ 0 ] ).take ( );

	for ( int32_t i = 1; i < parts.count ( ); i++ ) {

		stock::text made = i + 1 == parts.count ( ) ? stock::writer ( ).add ( parts [ i ] ).add ( tail ).take ( ) : parts [ i ];

		doc.lines.insert ( at.line + i, made );

	}

}

void workshop::writing_raw_erase ( text_document& doc, text_spot from, text_spot to ) {

	from = writing_clamp ( doc, from );
	to = writing_clamp ( doc, to );

	if ( writing_before ( to, from ) ) {

		text_spot swap = from;

		from = to;
		to = swap;

	}

	stock::text head = doc.lines [ from.line ].part ( 0, from.column );
	stock::text tail = doc.lines [ to.line ].part ( to.column, doc.lines [ to.line ].size ( ) - to.column );

	doc.lines [ from.line ] = stock::writer ( ).add ( head ).add ( tail ).take ( );

	for ( int32_t line = to.line; line > from.line; line-- )
		doc.lines.remove ( line );

}

void workshop::writing_push ( text_document& doc, const text_change& made ) {

	if ( doc.undo.count ( ) >= WRITING_UNDO_MOST ) {

		doc.undo.remove ( 0 );
		doc.saved_depth--;

	}

	if ( doc.undo.count ( ) < doc.saved_depth )
		doc.saved_depth = -1;

	doc.undo.push ( made );
	doc.redo.clear ( );

}

void workshop::writing_apply ( text_document& doc, text_spot from, text_spot to, const stock::text& added, bool typed ) {

	from = writing_clamp ( doc, from );
	to = writing_clamp ( doc, to );

	text_change made;

	made.from = from;
	made.removed = writing_between ( doc, from, to );
	made.added = added;
	made.caret_before = doc.caret;
	made.anchor_before = doc.anchor;
	made.caret_after = writing_after ( from, added );
	made.group = doc.group;
	writing_raw_erase ( doc, from, to );
	writing_raw_insert ( doc, from, added );
	doc.caret = made.caret_after;
	doc.anchor = made.caret_after;
	doc.version++;

	bool merge = typed && doc.typing && !doc.undo.empty ( ) && doc.undo.count ( ) != doc.saved_depth && made.removed.empty ( ) && doc.undo.back ( ).removed.empty ( ) && writing_same ( doc.undo.back ( ).caret_after, from ) && added.find ( "\n" ) < 0;

	if ( merge ) {

		text_change& last = doc.undo.back ( );

		last.added = stock::writer ( ).add ( last.added ).add ( added ).take ( );
		last.caret_after = made.caret_after;
		doc.redo.clear ( );

	} else {

		writing_push ( doc, made );

	}

	doc.typing = typed;

	if ( !typed )
		doc.group++;

}

void workshop::writing_insert ( text_document& doc, const stock::text& added, bool typed ) {

	text_spot from;
	text_spot to;

	writing_range ( doc, from, to );

	if ( typed && writing_selected ( doc ) )
		writing_end_typing ( doc );

	writing_apply ( doc, from, to, added, typed && !writing_same ( from, to ) ? false : typed );
	doc.want_visual = -1;

}

void workshop::writing_erase ( text_document& doc, bool forward, bool word ) {

	text_spot from;
	text_spot to;

	writing_end_typing ( doc );
	writing_range ( doc, from, to );

	if ( writing_same ( from, to ) ) {

		if ( forward )
			to = writing_step ( doc, doc.caret, 1, word );
		else
			from = writing_step ( doc, doc.caret, -1, word );

	}

	if ( !writing_same ( from, to ) )
		writing_apply ( doc, from, to, stock::text ( ), false );

	doc.want_visual = -1;

}

int32_t workshop::writing_indent_of ( const stock::text& line ) {

	int32_t at = 0;

	while ( at < line.size ( ) && ( line [ at ] == '\t' || line [ at ] == ' ' ) )
		at++;

	return at;

}

int32_t workshop::writing_tabs ( const stock::text& line ) {

	int32_t tabs = 0;
	int32_t spaces = 0;

	for ( int32_t at = 0; at < line.size ( ); at++ ) {

		if ( line [ at ] == '\t' )
			tabs++;
		else if ( line [ at ] == ' ' )
			spaces++;
		else
			break;

	}

	return tabs + spaces / WRITING_TAB_WIDTH;

}

int32_t workshop::writing_depth ( const text_document& doc, text_spot at, bool statement, int32_t& opener ) {

	stock::list < code_token > tokens;
	stock::list < int32_t > opens;
	stock::list < bool > cases;
	int32_t last = -1;

	coloring_lex ( doc.lines, tokens );
	opener = 0;

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {

		const code_token& one = tokens [ i ];

		if ( one.line > at.line || ( one.line == at.line && one.from >= at.column ) )
			break;

		if ( one.kind == code_token_kind::COMMENT || one.directive )
			continue;

		last = i;

		const stock::text& line = doc.lines [ one.line ];

		if ( one.kind == code_token_kind::MARK && one.to - one.from == 1 ) {

			char c = line [ one.from ];

			if ( c == '(' || c == '[' || c == '{' ) {

				opens.push ( i );
				cases.push ( false );

			} else if ( ( c == ')' || c == ']' || c == '}' ) && !opens.empty ( ) ) {

				opens.pop ( );
				cases.pop ( );

			}

			continue;

		}

		if ( one.kind == code_token_kind::WORD && !opens.empty ( ) && doc.lines [ tokens [ opens.back ( ) ].line ] [ tokens [ opens.back ( ) ].from ] == '{' ) {

			stock::text word ( line.get ( ) + one.from, one.to - one.from );
			bool labeled = word == "case";

			if ( word == "default" && i + 1 < tokens.count ( ) && tokens [ i + 1 ].kind == code_token_kind::MARK && doc.lines [ tokens [ i + 1 ].line ] [ tokens [ i + 1 ].from ] == ':' )
				labeled = true;

			if ( labeled )
				cases.back ( ) = true;

		}

	}

	int32_t depth = at.line >= 0 && at.line < doc.lines.count ( ) ? writing_tabs ( doc.lines [ at.line ] ) : 0;

	if ( !opens.empty ( ) ) {

		opener = writing_tabs ( doc.lines [ tokens [ opens.back ( ) ].line ] );
		depth = opener + 1 + ( cases.back ( ) ? 1 : 0 );

	}

	int32_t head = statement && last >= 0 ? writing_statement_head ( doc, tokens, last ) : -1;

	return head >= 0 ? writing_tabs ( doc.lines [ tokens [ head ].line ] ) + 1 : depth;

}

int32_t workshop::writing_statement_head ( const text_document& doc, const stock::list < code_token >& tokens, int32_t last ) {

	const code_token& end = tokens [ last ];
	stock::text word ( doc.lines [ end.line ].get ( ) + end.from, end.to - end.from );

	if ( end.kind == code_token_kind::WORD && ( word == "else" || word == "do" ) )
		return last;

	if ( end.kind != code_token_kind::MARK || !( word == ")" ) )
		return -1;

	int32_t level = 0;

	for ( int32_t i = last; i >= 0; i-- ) {

		const code_token& one = tokens [ i ];

		if ( one.kind != code_token_kind::MARK || one.directive || one.to - one.from != 1 )
			continue;

		char c = doc.lines [ one.line ] [ one.from ];

		if ( c == ')' )
			level++;
		else if ( c == '(' && --level == 0 ) {

			int32_t named = i - 1;

			while ( named >= 0 && tokens [ named ].kind == code_token_kind::COMMENT )
				named--;

			if ( named < 0 || tokens [ named ].kind != code_token_kind::WORD )
				return -1;

			stock::text head ( doc.lines [ tokens [ named ].line ].get ( ) + tokens [ named ].from, tokens [ named ].to - tokens [ named ].from );

			return head == "if" || head == "for" || head == "while" ? named : -1;

		}

	}

	return -1;

}

void workshop::writing_reindent ( text_document& doc, int32_t row, int32_t tabs ) {

	if ( row < 0 || row >= doc.lines.count ( ) )
		return;

	int32_t width = writing_indent_of ( doc.lines [ row ] );
	stock::writer made;

	made.repeat ( '\t', tabs < 0 ? 0 : tabs );

	stock::text wanted ( made.get ( ), made.size ( ) );

	if ( doc.lines [ row ].part ( 0, width ) == wanted )
		return;

	int32_t shift = wanted.size ( ) - width;
	text_spot caret = doc.caret;

	writing_apply ( doc, text_spot { row, 0 }, text_spot { row, width }, wanted, false );
	caret.column = stock::max ( 0, caret.column + shift );
	doc.caret = writing_clamp ( doc, caret );
	doc.anchor = doc.caret;

}

void workshop::writing_newline ( text_document& doc ) {

	text_spot from;
	text_spot to;
	int32_t opener = 0;

	writing_end_typing ( doc );
	writing_range ( doc, from, to );

	const stock::text& line = doc.lines [ from.line ];
	const stock::text& tail = doc.lines [ to.line ];
	int32_t depth = writing_depth ( doc, from, true, opener );
	int32_t before = from.column - 1;

	while ( before >= 0 && ( line [ before ] == ' ' || line [ before ] == '\t' ) )
		before--;

	while ( to.column < tail.size ( ) && ( tail [ to.column ] == ' ' || tail [ to.column ] == '\t' ) )
		to.column++;

	if ( before < 0 && writing_same ( from, doc.caret ) && writing_same ( from, doc.anchor ) )
		from.column = 0;

	bool opens = before >= 0 && line [ before ] == '{';
	bool closes = to.column < tail.size ( ) && tail [ to.column ] == '}';
	stock::writer made;

	made.letter ( '\n' ).repeat ( '\t', closes && !opens ? opener : depth );

	text_spot landing = writing_after ( from, stock::text ( made.get ( ), made.size ( ) ) );

	if ( opens && closes ) {

		made.letter ( '\n' ).repeat ( '\t', opener );

	}

	writing_apply ( doc, from, to, stock::text ( made.get ( ), made.size ( ) ), false );
	doc.caret = landing;
	doc.anchor = landing;
	doc.want_visual = -1;

}

void workshop::writing_indent ( text_document& doc, bool outdent ) {

	text_spot from;
	text_spot to;

	writing_end_typing ( doc );
	writing_range ( doc, from, to );

	if ( !outdent && from.line == to.line ) {

		writing_apply ( doc, from, to, stock::text ( "\t" ), false );

		return;

	}

	int32_t last = to.column == 0 && to.line > from.line ? to.line - 1 : to.line;
	text_spot caret = doc.caret;
	text_spot anchor = doc.anchor;
	int32_t group = doc.group;

	for ( int32_t line = from.line; line <= last; line++ ) {

		const stock::text& here = doc.lines [ line ];
		int32_t shift = 0;

		if ( outdent ) {

			int32_t spaces = 0;

			if ( here.size ( ) > 0 && here [ 0 ] == '\t' )
				shift = 1;

			while ( shift == 0 && spaces < WRITING_TAB_WIDTH && spaces < here.size ( ) && here [ spaces ] == ' ' )
				spaces++;

			shift = shift > 0 ? shift : spaces;

			if ( shift == 0 )
				continue;

			doc.group = group;
			writing_apply ( doc, text_spot { line, 0 }, text_spot { line, shift }, stock::text ( ), false );
			shift = -shift;

		} else {

			if ( here.empty ( ) )
				continue;

			doc.group = group;
			writing_apply ( doc, text_spot { line, 0 }, text_spot { line, 0 }, stock::text ( "\t" ), false );
			shift = 1;

		}

		if ( caret.line == line )
			caret.column = stock::max ( 0, caret.column + shift );

		if ( anchor.line == line )
			anchor.column = stock::max ( 0, anchor.column + shift );

	}

	doc.group = group + 1;
	doc.caret = writing_clamp ( doc, caret );
	doc.anchor = writing_clamp ( doc, anchor );

}

void workshop::writing_comment ( text_document& doc ) {

	text_spot from;
	text_spot to;
	bool all = true;
	int32_t least = 1 << 30;

	writing_end_typing ( doc );
	writing_range ( doc, from, to );

	int32_t last = to.column == 0 && to.line > from.line ? to.line - 1 : to.line;

	for ( int32_t line = from.line; line <= last; line++ ) {

		const stock::text& here = doc.lines [ line ];
		int32_t indent = writing_indent_of ( here );

		if ( indent == here.size ( ) )
			continue;

		least = stock::min ( least, indent );
		all = all && here.part ( indent, 2 ) == "//";

	}

	if ( least == ( 1 << 30 ) )
		return;

	int32_t group = doc.group;
	text_spot caret = doc.caret;
	text_spot anchor = doc.anchor;

	for ( int32_t line = from.line; line <= last; line++ ) {

		const stock::text& here = doc.lines [ line ];
		int32_t indent = writing_indent_of ( here );
		int32_t shift = 0;

		if ( indent == here.size ( ) )
			continue;

		doc.group = group;

		if ( all ) {

			int32_t size = here.part ( indent, 3 ) == "// " ? 3 : 2;

			writing_apply ( doc, text_spot { line, indent }, text_spot { line, indent + size }, stock::text ( ), false );
			shift = -size;

		} else {

			writing_apply ( doc, text_spot { line, least }, text_spot { line, least }, stock::text ( "// " ), false );
			shift = 3;

		}

		if ( caret.line == line && caret.column >= least )
			caret.column = stock::max ( least, caret.column + shift );

		if ( anchor.line == line && anchor.column >= least )
			anchor.column = stock::max ( least, anchor.column + shift );

	}

	doc.group = group + 1;
	doc.caret = writing_clamp ( doc, caret );
	doc.anchor = writing_clamp ( doc, anchor );

}

void workshop::writing_duplicate ( text_document& doc ) {

	text_spot from;
	text_spot to;

	writing_end_typing ( doc );
	writing_range ( doc, from, to );

	if ( writing_same ( from, to ) ) {

		text_spot end { from.line, doc.lines [ from.line ].size ( ) };
		stock::text copy = stock::writer ( ).letter ( '\n' ).add ( doc.lines [ from.line ] ).take ( );
		int32_t column = doc.caret.column;

		writing_apply ( doc, end, end, copy, false );
		doc.caret = text_spot { from.line + 1, column };
		doc.anchor = doc.caret;

		return;

	}

	stock::text copy = writing_between ( doc, from, to );
	text_spot caret = doc.caret;
	text_spot anchor = doc.anchor;

	writing_apply ( doc, to, to, copy, false );
	doc.caret = caret;
	doc.anchor = anchor;

}

bool workshop::writing_undo ( text_document& doc ) {

	if ( doc.undo.empty ( ) )
		return false;

	int32_t group = doc.undo.back ( ).group;

	while ( !doc.undo.empty ( ) && doc.undo.back ( ).group == group ) {

		text_change last = doc.undo.back ( );

		doc.undo.pop ( );
		writing_raw_erase ( doc, last.from, writing_after ( last.from, last.added ) );
		writing_raw_insert ( doc, last.from, last.removed );
		doc.caret = writing_clamp ( doc, last.caret_before );
		doc.anchor = writing_clamp ( doc, last.anchor_before );
		doc.redo.push ( last );

	}

	doc.version++;
	doc.typing = false;
	doc.want_visual = -1;

	return true;

}

bool workshop::writing_redo ( text_document& doc ) {

	if ( doc.redo.empty ( ) )
		return false;

	int32_t group = doc.redo.back ( ).group;

	while ( !doc.redo.empty ( ) && doc.redo.back ( ).group == group ) {

		text_change next = doc.redo.back ( );

		doc.redo.pop ( );
		writing_raw_erase ( doc, next.from, writing_after ( next.from, next.removed ) );
		writing_raw_insert ( doc, next.from, next.added );
		doc.caret = writing_clamp ( doc, next.caret_after );
		doc.anchor = doc.caret;
		doc.undo.push ( next );

	}

	doc.version++;
	doc.typing = false;
	doc.want_visual = -1;

	return true;

}

void workshop::writing_move ( text_document& doc, text_spot to, bool extend ) {

	doc.caret = writing_clamp ( doc, to );

	if ( !extend )
		doc.anchor = doc.caret;

	writing_end_typing ( doc );

}

bool workshop::writing_word_letter ( char letter ) {

	uint8_t code = static_cast < uint8_t > ( letter );

	return ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '_' || code >= 0x80u;

}

workshop::text_spot workshop::writing_step ( const text_document& doc, text_spot from, int32_t way, bool word ) {

	text_spot at = writing_clamp ( doc, from );
	const stock::text& line = doc.lines [ at.line ];

	if ( way > 0 ) {

		if ( at.column >= line.size ( ) )
			return at.line + 1 < doc.lines.count ( ) ? text_spot { at.line + 1, 0 } : at;

		if ( !word ) {

			at.column++;

			while ( at.column < line.size ( ) && ( static_cast < uint8_t > ( line [ at.column ] ) & 0xC0u ) == 0x80u )
				at.column++;

			return at;

		}

		bool inside = writing_word_letter ( line [ at.column ] );

		while ( at.column < line.size ( ) && writing_word_letter ( line [ at.column ] ) == inside && line [ at.column ] != ' ' && line [ at.column ] != '\t' )
			at.column++;

		while ( at.column < line.size ( ) && ( line [ at.column ] == ' ' || line [ at.column ] == '\t' ) )
			at.column++;

		return at;

	}

	if ( at.column <= 0 )
		return at.line > 0 ? text_spot { at.line - 1, doc.lines [ at.line - 1 ].size ( ) } : at;

	if ( !word ) {

		at.column--;

		while ( at.column > 0 && ( static_cast < uint8_t > ( line [ at.column ] ) & 0xC0u ) == 0x80u )
			at.column--;

		return at;

	}

	while ( at.column > 0 && ( line [ at.column - 1 ] == ' ' || line [ at.column - 1 ] == '\t' ) )
		at.column--;

	if ( at.column == 0 )
		return at;

	bool inside = writing_word_letter ( line [ at.column - 1 ] );

	while ( at.column > 0 && writing_word_letter ( line [ at.column - 1 ] ) == inside && line [ at.column - 1 ] != ' ' && line [ at.column - 1 ] != '\t' )
		at.column--;

	return at;

}

int32_t workshop::writing_visual ( const stock::text& line, int32_t column ) {

	int32_t visual = 0;

	for ( int32_t i = 0; i < column && i < line.size ( ); i++ ) {

		uint8_t code = static_cast < uint8_t > ( line [ i ] );

		if ( line [ i ] == '\t' )
			visual = ( visual / WRITING_TAB_WIDTH + 1 ) * WRITING_TAB_WIDTH;
		else if ( ( code & 0xC0u ) != 0x80u )
			visual++;

	}

	return visual;

}

int32_t workshop::writing_column_at ( const stock::text& line, int32_t visual ) {

	int32_t seen = 0;
	int32_t i = 0;

	while ( i < line.size ( ) ) {

		int32_t next = line [ i ] == '\t' ? ( seen / WRITING_TAB_WIDTH + 1 ) * WRITING_TAB_WIDTH : seen + 1;

		if ( next > visual ) {

			if ( visual - seen > next - visual )
				i++;

			break;

		}

		seen = next;
		i++;

		while ( i < line.size ( ) && ( static_cast < uint8_t > ( line [ i ] ) & 0xC0u ) == 0x80u )
			i++;

	}

	while ( i < line.size ( ) && ( static_cast < uint8_t > ( line [ i ] ) & 0xC0u ) == 0x80u )
		i++;

	return i;

}

workshop::text_spot workshop::writing_vertical ( text_document& doc, int32_t lines ) {

	text_spot at = writing_clamp ( doc, doc.caret );

	if ( doc.want_visual < 0 )
		doc.want_visual = writing_visual ( doc.lines [ at.line ], at.column );

	int32_t line = stock::clamp ( at.line + lines, 0, doc.lines.count ( ) - 1 );

	if ( line == at.line && lines != 0 )
		return lines < 0 ? text_spot { line, 0 } : text_spot { line, doc.lines [ line ].size ( ) };

	return text_spot { line, writing_column_at ( doc.lines [ line ], doc.want_visual ) };

}

void workshop::writing_word ( const text_document& doc, text_spot at, text_spot& from, text_spot& to ) {

	at = writing_clamp ( doc, at );

	const stock::text& line = doc.lines [ at.line ];

	from = at;
	to = at;

	while ( from.column > 0 && writing_word_letter ( line [ from.column - 1 ] ) )
		from.column--;

	while ( to.column < line.size ( ) && writing_word_letter ( line [ to.column ] ) )
		to.column++;

}

void workshop::writing_select_all ( text_document& doc ) {

	doc.anchor = text_spot ( );
	doc.caret = text_spot { doc.lines.count ( ) - 1, doc.lines.back ( ).size ( ) };
	writing_end_typing ( doc );

}

bool workshop::writing_find ( text_document& doc, const stock::text& words, bool forward ) {

	if ( words.empty ( ) || words.find ( "\n" ) >= 0 )
		return false;

	text_spot from;
	text_spot to;
	int32_t count = doc.lines.count ( );

	writing_range ( doc, from, to );

	for ( int32_t step = 0; step <= count; step++ ) {

		int32_t line = forward ? ( from.line + step ) % count : ( ( from.line - step ) % count + count ) % count;
		const stock::text& here = doc.lines [ line ];
		int32_t found = -1;

		for ( int32_t at = 0; at + words.size ( ) <= here.size ( ); at++ ) {

			bool same = true;

			for ( int32_t i = 0; same && i < words.size ( ); i++ )
				same = stock::lower ( here [ at + i ] ) == stock::lower ( words [ i ] );

			if ( !same )
				continue;

			bool after = step > 0 || ( forward ? at >= to.column : at + words.size ( ) <= from.column - 1 + 1 && at < from.column );

			if ( step == 0 && !after )
				continue;

			if ( step == count && ( forward ? at >= to.column : at < from.column ) )
				continue;

			found = at;

			if ( forward )
				break;

		}

		if ( found >= 0 ) {

			doc.anchor = text_spot { line, found };
			doc.caret = text_spot { line, found + words.size ( ) };
			writing_end_typing ( doc );

			return true;

		}

	}

	return false;

}

void workshop::writing_end_typing ( text_document& doc ) {

	if ( doc.typing )
		doc.group++;

	doc.typing = false;

}