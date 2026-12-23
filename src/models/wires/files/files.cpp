#include "models/wires/files/files.h"
#include "models/wires/kinds/kinds.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool models::wires_is ( const stock::text& path ) {

	return path.ends ( WIRES_ENDING );

}

const models::wire_node* models::wires_find ( const wire_graph& in, uint64_t id ) {

	for ( const wire_node& one : in.nodes )
		if ( one.id == id )
			return &one;

	return nullptr;

}

models::wire_node* models::wires_find ( wire_graph& in, uint64_t id ) {

	return const_cast < wire_node* > ( wires_find ( static_cast < const wire_graph& > ( in ), id ) );

}

const models::wire_part* models::wires_part ( const wire_node& of, const char* name ) {

	for ( const wire_part& one : of.parts )
		if ( one.name == name )
			return &one;

	return nullptr;

}

void models::wires_put ( wire_node& of, const wire_part& part ) {

	for ( wire_part& one : of.parts ) {

		if ( !( one.name == part.name ) )
			continue;

		one = part;

		return;

	}

	of.parts.push ( part );

}

bool models::wires_clear ( wire_node& of, const char* name ) {

	for ( int32_t i = 0; i < of.parts.count ( ); i++ ) {

		if ( !( of.parts [ i ].name == name ) )
			continue;

		of.parts.remove ( i );

		return true;

	}

	return false;

}

uint64_t models::wires_free ( const wire_graph& in ) {

	uint64_t most = 0;

	for ( const wire_node& one : in.nodes )
		most = stock::max ( most, one.id );

	return most + 1;

}

bool models::wires_reaches ( const wire_graph& in, uint64_t from, uint64_t to ) {

	stock::list < uint64_t > waiting;

	waiting.push ( from );

	for ( int32_t i = 0; i < waiting.count ( ); i++ ) {

		const wire_node* one = wires_find ( in, waiting [ i ] );

		if ( waiting [ i ] == to )
			return true;

		for ( int32_t p = 0; one && p < one->parts.count ( ); p++ )
			if ( one->parts [ p ].value == wire_value::LINK && waiting.find ( one->parts [ p ].from ) < 0 )
				waiting.push ( one->parts [ p ].from );

	}

	return false;

}

void models::wires_remove ( wire_graph& in, uint64_t id ) {

	for ( int32_t i = in.nodes.count ( ) - 1; i >= 0; i-- ) {

		wire_node& one = in.nodes [ i ];

		if ( one.id == id ) {

			in.nodes.remove ( i );

			continue;

		}

		for ( int32_t p = one.parts.count ( ) - 1; p >= 0; p-- )
			if ( one.parts [ p ].value == wire_value::LINK && one.parts [ p ].from == id )
				one.parts.remove ( p );

	}

}

bool models::wires_node_read ( const stock::lines_document& read, int32_t line, wire_graph& out, stock::text& why ) {

	const stock::lines_token* id = stock::lines_token_at ( read, line, 0 );
	const stock::lines_token* name = stock::lines_token_at ( read, line, 1 );
	const stock::lines_token* across = stock::lines_token_at ( read, line, 2 );
	const stock::lines_token* down = stock::lines_token_at ( read, line, 3 );
	wire_node made;

	if ( stock::lines_tokens ( read, line ) != 4 || across->kind != stock::lines_kind::NUMBER || down->kind != stock::lines_kind::NUMBER )
		return false;

	made.id = id->reference;
	made.kind.set ( stock::lines_letters ( read, name ), name->text_size );
	made.place [ 0 ] = static_cast < float > ( across->number );
	made.place [ 1 ] = static_cast < float > ( down->number );

	if ( !kinds_find ( made.kind.get ( ) ) )
		why = stock::writer ( ).add ( "there is no node called " ).add ( made.kind ).take ( );
	else if ( out.nodes.count ( ) >= WIRES_NODES_MOST )
		why = stock::writer ( ).add ( "a graph has at most " ).number ( WIRES_NODES_MOST ).add ( " nodes" ).take ( );
	else
		out.nodes.push ( stock::move ( made ) );

	return why.empty ( );

}

bool models::wires_part_read ( const stock::lines_document& read, int32_t line, wire_part& out ) {

	const stock::lines_token* name = stock::lines_token_at ( read, line, 1 );
	const stock::lines_token* first = stock::lines_token_at ( read, line, 2 );
	int32_t count = stock::lines_tokens ( read, line );

	out.name.set ( stock::lines_letters ( read, name ), name->text_size );

	if ( stock::lines_word_is ( read, line, 2, "from" ) ) {

		const stock::lines_token* source = stock::lines_token_at ( read, line, 3 );
		const stock::lines_token* output = stock::lines_token_at ( read, line, 4 );

		if ( !source || source->kind != stock::lines_kind::REFERENCE || count > 5 || ( output && output->kind != stock::lines_kind::WORD ) )
			return false;

		out.value = wire_value::LINK;
		out.from = source->reference;

		if ( output )
			out.words.set ( stock::lines_letters ( read, output ), output->text_size );

		return true;

	}

	if ( first->kind == stock::lines_kind::TEXT ) {

		out.value = wire_value::WORDS;
		out.words.set ( stock::lines_letters ( read, first ), first->text_size );

		return count == 3;

	}

	out.count = count - 2;

	if ( out.count > 4 )
		return false;

	for ( int32_t i = 0; i < out.count; i++ ) {

		const stock::lines_token* number = stock::lines_token_at ( read, line, 2 + i );

		if ( number->kind != stock::lines_kind::NUMBER )
			return false;

		out.numbers [ i ] = static_cast < float > ( number->number );

	}

	return true;

}

bool models::wires_line_read ( const stock::lines_document& read, int32_t line, wire_graph& out, stock::text& why ) {

	const stock::lines_token* id = stock::lines_token_at ( read, line, 0 );
	const stock::lines_token* name = stock::lines_token_at ( read, line, 1 );
	wire_part part;

	if ( id->kind != stock::lines_kind::REFERENCE || !name || name->kind != stock::lines_kind::WORD || stock::lines_tokens ( read, line ) < 3 )
		return false;

	wire_node* node = wires_find ( out, id->reference );

	if ( !node )
		return wires_node_read ( read, line, out, why );

	if ( !wires_part_read ( read, line, part ) )
		return false;

	wires_put ( *node, part );

	return true;

}

bool models::wires_parse ( const char* letters, int32_t size, wire_graph& out, stock::text& why ) {

	stock::lines_document read;

	out = wire_graph ( );

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( read, 0, 2 );

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "wires" ) || !version || version->integer != 1 ) {

		why = stock::text ( "it does not start with lathe wires 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		stock::text wrong;

		if ( wires_line_read ( read, line, out, wrong ) )
			continue;

		if ( wrong.empty ( ) )
			wrong = stock::text ( "expected @id kind x y for a node, or @id part with one to four numbers, a text in quotes, or from @id output" );

		why = stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( ": " ).add ( wrong ).take ( );

		return false;

	}

	return true;

}
stock::text models::wires_text ( const wire_graph& from ) {

	stock::lines_writer out;

	out.out.add ( "lathe wires 1\n" );

	for ( const wire_node& one : from.nodes ) {

		stock::lines_reference ( out, one.id );
		stock::lines_word ( out, one.kind.get ( ) );
		stock::lines_number ( out, one.place [ 0 ] );
		stock::lines_number ( out, one.place [ 1 ] );
		stock::lines_end ( out );

		for ( const wire_part& part : one.parts ) {

			stock::lines_reference ( out, one.id );
			stock::lines_word ( out, part.name.get ( ) );

			if ( part.value == wire_value::LINK ) {

				stock::lines_word ( out, "from" );
				stock::lines_reference ( out, part.from );

				if ( !part.words.empty ( ) )
					stock::lines_word ( out, part.words.get ( ) );

			} else if ( part.value == wire_value::WORDS ) {

				stock::lines_text ( out, part.words.get ( ), part.words.size ( ) );

			} else {

				for ( int32_t i = 0; i < part.count; i++ )
					stock::lines_number ( out, part.numbers [ i ] );

			}

			stock::lines_end ( out );

		}

	}

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}