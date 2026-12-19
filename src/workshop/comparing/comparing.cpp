#include "workshop/comparing/comparing.h"
#include "stock/containers/sorting/sorting.h"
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
		int32_t at = start + 1;
		uint64_t id = 0;

		if ( stop > start && letters [ start ] == '@' ) {

			while ( at < stop && letters [ at ] >= '0' && letters [ at ] <= '9' )
				id = id * 10u + static_cast < uint64_t > ( letters [ at++ ] - '0' );

			while ( at < stop && letters [ at ] == ' ' )
				at++;

		}

		if ( id != 0 && at < stop ) {

			int32_t type_end = at;

			while ( type_end < stop && letters [ type_end ] != '.' && letters [ type_end ] != ' ' )
				type_end++;

			stock::text type ( letters + at, type_end - at );
			stock::text line ( letters + start, stop - start );

			if ( last < 0 || out [ last ].id != id ) {

				last = comparing_find ( out, id );

				if ( last < 0 ) {

					compared_entity made;

					made.id = id;
					out.push ( stock::move ( made ) );
					last = out.count ( ) - 1;

				}

			}

			compared_entity& one = out [ last ];

			one.whole = stock::text ( stock::writer ( ).add ( one.whole ).add ( line ).letter ( '\n' ).get ( ) );

			if ( !( type == "entity" ) ) {

				int32_t part = comparing_part ( one, type.get ( ) );

				if ( part < 0 ) {

					compared_part made;

					made.type = type;
					one.parts.push ( stock::move ( made ) );
					part = one.parts.count ( ) - 1;

				}

				one.parts [ part ].lines = stock::text ( stock::writer ( ).add ( one.parts [ part ].lines ).add ( line ).letter ( '\n' ).get ( ) );

				const char* named = "name.value ";
				int32_t value = at;
				int32_t matched = 0;

				while ( named [ matched ] && value + matched < stop && letters [ value + matched ] == named [ matched ] )
					matched++;

				if ( !named [ matched ] ) {

					int32_t from = value + matched;
					int32_t to = stop;

					if ( to - from >= 2 && letters [ from ] == '"' && letters [ to - 1 ] == '"' ) {

						from++;
						to--;

					}

					one.name = stock::text ( letters + from, to - from );

				}

			}

		}

		start = end + 1;

	}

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
		bool kept = found == 0 || ( found > 0 && other.find ( stock::text ( stock::writer ( ).letter ( '\n' ).add ( whole ).get ( ) ).get ( ) ) >= 0 );

		if ( !kept && end > start )
			out.add ( whole );

		start = end + 1;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

const char* workshop::comparing_change_name ( compared_change change ) {

	return change == compared_change::ADDED ? "Added" : change == compared_change::REMOVED ? "Removed" : "Changed";

}