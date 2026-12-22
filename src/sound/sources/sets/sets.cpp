#include "sound/sources/sets/sets.h"
#include "sound/mixing/desk/desk.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

const char* const sound::sets_orders [ SETS_ORDERS ] = { "random", "shuffle", "sequence", "together" };

bool sound::sets_known ( const stock::text& path ) {

	return path.size ( ) > SETS_EXTENSION_SIZE && stock::equal_folded ( path.get ( ) + path.size ( ) - SETS_EXTENSION_SIZE, SETS_EXTENSION );

}

bool sound::sets_read ( const char* letters, int32_t size, sound_set& out, stock::text& why ) {

	stock::lines_document document;
	stock::lines_scan reader;

	out = sound_set ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( document, 0, 2 );

	if ( !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "sounds" ) || !version || version->integer != SETS_VERSION ) {

		why = stock::text ( "line 1: not a Lathe sound set of version 1" );

		return false;

	}

	reader.document = &document;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		bool fine = sets_read_line ( reader, out );

		if ( fine && stock::scan_more ( reader ) )
			fine = stock::scan_fail ( reader, "more follows than this line takes" );

		if ( fine )
			continue;

		why = reader.problem;
		out = sound_set ( );

		return false;

	}

	return true;

}

bool sound::sets_read_line ( stock::lines_scan& reader, sound_set& out ) {

	stock::text head;

	if ( !stock::scan_word ( reader, head ) )
		return false;

	if ( head == "sound" )
		return sets_read_entry ( reader, out );

	if ( head == "gain" )
		return sets_read_span ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", out.decibels );

	if ( head == "pitch" )
		return sets_read_span ( reader, 0.05f, 8.0f, "a pitch is from 0.05 to 8", out.pitch );

	if ( head == "wait" )
		return sets_read_span ( reader, 0.0f, SETS_WAIT_MOST, "a wait is in seconds, from 0 to 3600", out.wait );

	if ( head == "avoid" )
		return stock::scan_whole ( reader, 0, SETS_ENTRIES_MOST, "avoid is how many of the last sounds are not picked again, from 0 to 1024", out.avoid );

	if ( head == "order" ) {

		for ( int32_t o = 0; o < SETS_ORDERS; o++ ) {

			if ( !stock::scan_is ( reader, sets_orders [ o ] ) )
				continue;

			out.order = static_cast < set_order > ( o );
			reader.token++;

			return true;

		}

		return stock::scan_fail ( reader, "an order is random, shuffle, sequence or together" );

	}

	return stock::scan_fail ( reader, "a line starts with sound, order, avoid, gain, pitch or wait" );

}

bool sound::sets_read_span ( stock::lines_scan& reader, float least, float most, const char* what, set_span& out ) {

	if ( !stock::scan_number ( reader, least, most, what, out.least ) )
		return false;

	out.most = out.least;

	if ( !stock::scan_is ( reader, "to" ) )
		return true;

	reader.token++;

	if ( !stock::scan_number ( reader, least, most, what, out.most ) )
		return false;

	return out.most >= out.least || stock::scan_fail ( reader, "the first number is the least and the second the most" );

}

bool sound::sets_read_entry ( stock::lines_scan& reader, sound_set& out ) {

	const stock::lines_token* path = stock::lines_token_at ( *reader.document, reader.line, reader.token );
	set_entry made;

	if ( !path || path->kind != stock::lines_kind::TEXT || path->text_size == 0 )
		return stock::scan_fail ( reader, "a sound is a file in quotes" );

	if ( out.entries.count ( ) >= SETS_ENTRIES_MOST )
		return stock::scan_fail ( reader, "a set holds at most 1024 sounds" );

	made.path = stock::text ( stock::lines_letters ( *reader.document, path ), path->text_size );
	reader.token++;

	while ( stock::scan_more ( reader ) ) {

		stock::text word;

		if ( !stock::scan_word ( reader, word ) )
			return false;

		bool fine = false;

		if ( word == "weight" )
			fine = stock::scan_number ( reader, 0.0f, SETS_WEIGHT_MOST, "a weight is from 0 to 1000", made.weight );
		else if ( word == "gain" )
			fine = stock::scan_number ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", made.decibels );
		else if ( word == "pitch" )
			fine = stock::scan_number ( reader, 0.05f, 8.0f, "a pitch is from 0.05 to 8", made.pitch );
		else if ( word == "when" )
			fine = stock::scan_word ( reader, made.when ) && stock::scan_word ( reader, made.is );
		else
			return stock::scan_fail ( reader, "a sound takes weight, gain, pitch or when" );

		if ( !fine )
			return false;

	}

	out.entries.push ( stock::move ( made ) );

	return true;

}

stock::text sound::sets_text ( const sound_set& made ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "sounds" );
	stock::lines_integer ( out, SETS_VERSION );
	stock::lines_end ( out );

	if ( made.order != set_order::RANDOM ) {

		stock::lines_word ( out, "order" );
		stock::lines_word ( out, sets_orders [ static_cast < int32_t > ( made.order ) ] );
		stock::lines_end ( out );

	}

	if ( made.avoid != 1 ) {

		stock::lines_word ( out, "avoid" );
		stock::lines_integer ( out, made.avoid );
		stock::lines_end ( out );

	}

	if ( made.decibels.least != 0.0f || made.decibels.most != 0.0f )
		sets_write_span ( "gain", made.decibels, out );

	if ( made.pitch.least != 1.0f || made.pitch.most != 1.0f )
		sets_write_span ( "pitch", made.pitch, out );

	if ( made.wait.most != 0.0f )
		sets_write_span ( "wait", made.wait, out );

	for ( const set_entry& one : made.entries ) {

		stock::lines_word ( out, "sound" );
		stock::lines_text ( out, one.path.get ( ), one.path.size ( ) );

		if ( one.weight != 1.0f ) {

			stock::lines_word ( out, "weight" );
			stock::lines_number ( out, one.weight );

		}

		if ( one.decibels != 0.0f ) {

			stock::lines_word ( out, "gain" );
			stock::lines_number ( out, one.decibels );

		}

		if ( one.pitch != 1.0f ) {

			stock::lines_word ( out, "pitch" );
			stock::lines_number ( out, one.pitch );

		}

		if ( !one.when.empty ( ) ) {

			stock::lines_word ( out, "when" );
			stock::lines_word ( out, one.when.get ( ) );
			stock::lines_word ( out, one.is.get ( ) );

		}

		stock::lines_end ( out );

	}

	return out.out.take ( );

}

void sound::sets_write_span ( const char* name, const set_span& span, stock::lines_writer& out ) {

	stock::lines_word ( out, name );
	stock::lines_number ( out, span.least );

	if ( span.most != span.least ) {

		stock::lines_word ( out, "to" );
		stock::lines_number ( out, span.most );

	}

	stock::lines_end ( out );

}

void sound::sets_choose ( stock::list < set_choice >& choices, const char* name, const char* value ) {

	for ( set_choice& each : choices ) {

		if ( !( each.name == name ) )
			continue;

		each.value = stock::text ( value );

		return;

	}

	set_choice made;

	made.name = stock::text ( name );
	made.value = stock::text ( value );
	choices.push ( stock::move ( made ) );

}

void sound::sets_fitting ( const sound_set& from, const stock::list < set_choice >& choices, stock::list < int32_t >& out ) {

	stock::list < int32_t > others;

	out.clear ( );

	for ( int32_t i = 0; i < from.entries.count ( ); i++ ) {

		const set_entry& one = from.entries [ i ];

		if ( one.when.empty ( ) ) {

			( from.order == set_order::TOGETHER ? out : others ).push ( i );

			continue;

		}

		for ( const set_choice& each : choices )
			if ( each.name == one.when && each.value == one.is )
				out.push ( i );

	}

	if ( out.empty ( ) )
		out = stock::move ( others );

}

void sound::sets_pick ( const sound_set& from, set_memory& memory, stock::random_state& chance, const stock::list < set_choice >& choices, stock::list < set_pick >& out ) {

	stock::list < int32_t > fitting;
	stock::list < int32_t > picked;

	sets_fitting ( from, choices, fitting );

	if ( fitting.empty ( ) )
		return;

	switch ( from.order ) {

		case set_order::RANDOM:

			picked.push ( sets_pick_random ( from, memory, chance, fitting ) );

			break;

		case set_order::SHUFFLE:

			picked.push ( sets_pick_shuffled ( memory, chance, fitting ) );

			break;

		case set_order::SEQUENCE:

			picked.push ( sets_pick_next ( from, memory, fitting ) );

			break;

		case set_order::TOGETHER:

			picked = stock::move ( fitting );

			break;

	}

	float decibels = stock::random_between ( chance, from.decibels.least, from.decibels.most );
	float pitch = stock::random_between ( chance, from.pitch.least, from.pitch.most );

	for ( int32_t i : picked ) {

		const set_entry& one = from.entries [ i ];
		set_pick made;

		made.path = one.path;
		made.gain = desk_gain ( decibels + one.decibels );
		made.pitch = pitch * one.pitch;
		out.push ( stock::move ( made ) );

	}

}

int32_t sound::sets_pick_random ( const sound_set& from, set_memory& memory, stock::random_state& chance, const stock::list < int32_t >& fitting ) {

	int32_t shy = stock::min ( from.avoid, fitting.count ( ) - 1 );
	int32_t oldest = stock::max ( memory.past.count ( ) - shy, 0 );
	stock::list < int32_t > open;
	float whole = 0.0f;

	for ( int32_t i : fitting ) {

		bool lately = false;

		for ( int32_t p = oldest; p < memory.past.count ( ); p++ )
			lately = lately || memory.past [ p ] == i;

		if ( lately )
			continue;

		open.push ( i );
		whole += from.entries [ i ].weight;

	}

	int32_t picked = open.back ( );
	float at = stock::random_unit ( chance ) * whole;

	for ( int32_t i : open ) {

		at -= from.entries [ i ].weight;

		if ( at >= 0.0f )
			continue;

		picked = i;

		break;

	}

	memory.past.push ( picked );

	if ( memory.past.count ( ) > from.avoid )
		memory.past.remove ( 0 );

	return picked;

}

int32_t sound::sets_pick_shuffled ( set_memory& memory, stock::random_state& chance, const stock::list < int32_t >& fitting ) {

	for ( int32_t b = memory.bag.count ( ) - 1; b >= 0; b-- ) {

		bool fits = false;

		for ( int32_t i : fitting )
			fits = fits || memory.bag [ b ] == i;

		if ( !fits )
			memory.bag.remove ( b );

	}

	if ( memory.bag.empty ( ) ) {

		memory.bag = fitting;

		for ( int32_t i = memory.bag.count ( ) - 1; i > 0; i-- )
			stock::swap ( memory.bag [ i ], memory.bag [ static_cast < int32_t > ( stock::random_below ( chance, static_cast < uint32_t > ( i + 1 ) ) ) ] );

		if ( memory.bag.count ( ) > 1 && !memory.past.empty ( ) && memory.bag.back ( ) == memory.past [ 0 ] )
			stock::swap ( memory.bag [ 0 ], memory.bag.back ( ) );

	}

	int32_t picked = memory.bag.back ( );

	memory.bag.remove ( memory.bag.count ( ) - 1 );
	memory.past.clear ( );
	memory.past.push ( picked );

	return picked;

}

int32_t sound::sets_pick_next ( const sound_set& from, set_memory& memory, const stock::list < int32_t >& fitting ) {

	int32_t picked = fitting [ 0 ];

	for ( int32_t i = fitting.count ( ) - 1; i >= 0; i-- )
		if ( fitting [ i ] >= memory.next )
			picked = fitting [ i ];

	memory.next = ( picked + 1 ) % from.entries.count ( );

	return picked;

}