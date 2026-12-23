#include "workshop/comparing/comparing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/containers/table/table.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::comparing_split ( const char* letters, int32_t size, stock::list < compared_entity >& out ) {

	int32_t start = 0;
	int32_t last = -1;

	out.clear ( );

	while ( letters && start < size ) {

		int32_t end = start;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		int32_t stop = end > start && letters [ end - 1 ] == '\r' ? end - 1 : end;

		comparing_line ( letters + start, stop - start, last, out );
		start = end + 1;

	}

}

void workshop::comparing_line ( const char* letters, int32_t size, int32_t& last, stock::list < compared_entity >& out ) {

	int32_t at = 1;
	uint64_t id = 0;

	if ( size == 0 || letters [ 0 ] != '@' )
		return;

	while ( at < size && letters [ at ] >= '0' && letters [ at ] <= '9' )
		id = id * 10u + static_cast < uint64_t > ( letters [ at++ ] - '0' );

	while ( at < size && letters [ at ] == ' ' )
		at++;

	if ( id == 0 || at >= size )
		return;

	int32_t type_end = at;

	while ( type_end < size && letters [ type_end ] != '.' && letters [ type_end ] != ' ' )
		type_end++;

	stock::text type ( letters + at, type_end - at );
	stock::text line ( letters, size );

	if ( last < 0 || out [ last ].id != id )
		last = comparing_entity_for ( out, id );

	compared_entity& one = out [ last ];

	comparing_append ( one.whole, line );

	if ( type == "entity" ) {

		if ( type_end + 1 < size )
			stock::scan_number ( letters + type_end + 1, size - type_end - 1, one.order );

		return;

	}

	comparing_append ( one.parts [ comparing_part_for ( one, type ) ].lines, line );
	comparing_name ( line.part ( at, size - at ), one.name );

}

int32_t workshop::comparing_entity_for ( stock::list < compared_entity >& in, uint64_t id ) {

	int32_t found = comparing_find ( in, id );

	if ( found >= 0 )
		return found;

	compared_entity made;

	made.id = id;
	in.push ( stock::move ( made ) );

	return in.count ( ) - 1;

}

int32_t workshop::comparing_part_for ( compared_entity& one, const stock::text& type ) {

	int32_t found = comparing_part ( one, type.get ( ) );

	if ( found >= 0 )
		return found;

	compared_part made;

	made.type = type;
	one.parts.push ( stock::move ( made ) );

	return one.parts.count ( ) - 1;

}

void workshop::comparing_append ( stock::text& lines, const stock::text& line ) {

	lines = stock::writer ( ).add ( lines ).add ( line ).letter ( '\n' ).take ( );

}

void workshop::comparing_name ( const stock::text& value, stock::text& out ) {

	if ( !value.starts ( COMPARING_NAME ) )
		return;

	int32_t from = stock::length ( COMPARING_NAME );
	int32_t to = value.size ( );

	if ( to - from >= 2 && value [ from ] == '"' && value [ to - 1 ] == '"' ) {

		from++;
		to--;

	}

	out = value.part ( from, to - from );

}
int32_t workshop::comparing_find ( const stock::list < compared_entity >& in, uint64_t id ) {

	for ( int32_t i = 0; i < in.count ( ); i++ )
		if ( in [ i ].id == id )
			return i;

	return -1;

}

int32_t workshop::comparing_part ( const compared_entity& one, const char* type ) {

	for ( int32_t i = 0; i < one.parts.count ( ); i++ )
		if ( one.parts [ i ].type == type )
			return i;

	return -1;

}

void workshop::comparing_scenes ( const stock::list < compared_entity >& before, const stock::list < compared_entity >& after, stock::list < compared_difference >& out ) {

	stock::list < int32_t > old_order;
	stock::list < int32_t > new_order;

	out.clear ( );

	for ( int32_t i = 0; i < before.count ( ); i++ )
		old_order.push ( i );

	for ( int32_t i = 0; i < after.count ( ); i++ )
		new_order.push ( i );

	stock::sort_stable ( old_order, [ & ] ( int32_t a, int32_t b ) {

		return before [ a ].id < before [ b ].id;

	} );

	stock::sort_stable ( new_order, [ & ] ( int32_t a, int32_t b ) {

		return after [ a ].id < after [ b ].id;

	} );

	int32_t i = 0;
	int32_t j = 0;

	while ( i < old_order.count ( ) || j < new_order.count ( ) ) {

		const compared_entity* was = i < old_order.count ( ) ? &before [ old_order [ i ] ] : nullptr;
		const compared_entity* now = j < new_order.count ( ) ? &after [ new_order [ j ] ] : nullptr;
		compared_difference made;

		if ( was && ( !now || was->id < now->id ) ) {

			made.id = was->id;
			made.name = was->name;
			made.change = compared_change::REMOVED;
			made.before = was->whole;
			out.push ( stock::move ( made ) );
			i++;

		} else if ( now && ( !was || now->id < was->id ) ) {

			made.id = now->id;
			made.name = now->name;
			made.change = compared_change::ADDED;
			made.after = now->whole;
			out.push ( stock::move ( made ) );
			j++;

		} else {

			if ( !( was->whole == now->whole ) )
				comparing_entity ( *was, *now, out );

			i++;
			j++;

		}

	}

	comparing_moved ( before, after, out );

}

void workshop::comparing_entity ( const compared_entity& before, const compared_entity& after, stock::list < compared_difference >& out ) {

	for ( const compared_part& was : before.parts ) {

		int32_t at = comparing_part ( after, was.type.get ( ) );

		if ( at >= 0 && after.parts [ at ].lines == was.lines )
			continue;

		compared_difference made;

		made.id = before.id;
		made.name = after.name.empty ( ) ? before.name : after.name;
		made.change = at < 0 ? compared_change::REMOVED : compared_change::CHANGED;
		made.type = was.type;
		made.before = at < 0 ? was.lines : comparing_only ( was.lines, after.parts [ at ].lines );
		made.after = at < 0 ? stock::text ( ) : comparing_only ( after.parts [ at ].lines, was.lines );
		out.push ( stock::move ( made ) );

	}

	for ( const compared_part& now : after.parts ) {

		if ( comparing_part ( before, now.type.get ( ) ) >= 0 )
			continue;

		compared_difference made;

		made.id = after.id;
		made.name = after.name.empty ( ) ? before.name : after.name;
		made.change = compared_change::ADDED;
		made.type = now.type;
		made.after = now.lines;
		out.push ( stock::move ( made ) );

	}

}

void workshop::comparing_tops ( const stock::list < compared_entity >& in, const stock::list < compared_entity >& other, stock::list < int32_t >& out ) {

	stock::table < uint64_t, int32_t > known;

	for ( int32_t i = 0; i < other.count ( ); i++ )
		if ( comparing_part ( other [ i ], "parent" ) < 0 )
			known.set ( other [ i ].id, i );

	out.clear ( );

	for ( int32_t i = 0; i < in.count ( ); i++ )
		if ( comparing_part ( in [ i ], "parent" ) < 0 && known.find ( in [ i ].id ) )
			out.push ( i );

	stock::sort_stable ( out, [ & ] ( int32_t a, int32_t b ) {

		return in [ a ].order != in [ b ].order ? in [ a ].order < in [ b ].order : in [ a ].id < in [ b ].id;

	} );

}

void workshop::comparing_moved ( const stock::list < compared_entity >& before, const stock::list < compared_entity >& after, stock::list < compared_difference >& out ) {

	stock::list < int32_t > was;
	stock::list < int32_t > now;
	stock::table < uint64_t, int32_t > places;
	stock::list < int32_t > olds;
	stock::list < int32_t > ends;
	stock::list < int32_t > links;
	stock::list < bool > stayed;

	comparing_tops ( before, after, was );
	comparing_tops ( after, before, now );

	for ( int32_t i = 0; i < was.count ( ); i++ )
		places.set ( before [ was [ i ] ].id, i );

	for ( int32_t i = 0; i < now.count ( ); i++ ) {

		int32_t low = 0;
		int32_t high = ends.count ( );

		olds.push ( *places.find ( after [ now [ i ] ].id ) );

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( olds [ ends [ middle ] ] < olds [ i ] )
				low = middle + 1;
			else
				high = middle;

		}

		links.push ( low > 0 ? ends [ low - 1 ] : -1 );
		stayed.push ( false );

		if ( low == ends.count ( ) )
			ends.push ( i );
		else
			ends [ low ] = i;

	}

	for ( int32_t i = ends.empty ( ) ? -1 : ends [ ends.count ( ) - 1 ]; i >= 0; i = links [ i ] )
		stayed [ i ] = true;

	for ( int32_t i = 0; i < now.count ( ); i++ ) {

		if ( stayed [ i ] )
			continue;

		compared_difference made;

		made.id = after [ now [ i ] ].id;
		made.name = after [ now [ i ] ].name;
		made.type = stock::text ( "place" );
		made.before = comparing_place ( before, was, olds [ i ] );
		made.after = comparing_place ( after, now, i );
		out.push ( stock::move ( made ) );

	}

}

stock::text workshop::comparing_place ( const stock::list < compared_entity >& in, const stock::list < int32_t >& tops, int32_t at ) {

	if ( at == 0 )
		return stock::text ( "first" );

	const compared_entity& near = in [ tops [ at - 1 ] ];
	stock::writer out;

	out.add ( "after " );

	if ( near.name.empty ( ) )
		out.letter ( '@' ).natural ( near.id );
	else
		out.add ( near.name );

	return out.take ( );

}

stock::text workshop::comparing_only ( const stock::text& lines, const stock::text& other ) {

	stock::writer out;
	int32_t start = 0;

	while ( start < lines.size ( ) ) {

		int32_t end = start;

		while ( end < lines.size ( ) && lines [ end ] != '\n' )
			end++;

		stock::text line = lines.part ( start, end - start );
		stock::text whole ( stock::writer ( ).add ( line ).letter ( '\n' ).get ( ) );
		int32_t found = other.find ( whole.get ( ) );
		bool kept = found == 0 || ( found > 0 && other.find ( stock::writer ( ).letter ( '\n' ).add ( whole ).take ( ).get ( ) ) >= 0 );

		if ( !kept && end > start )
			out.add ( whole );

		start = end + 1;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

const char* workshop::comparing_change_name ( compared_change change ) {

	return change == compared_change::ADDED ? "Added" : change == compared_change::REMOVED ? "Removed" : "Changed";

}