#include "workshop/choosing/choosing.h"
#include "world/scenes/scenes.h"

void workshop::choosing_settle ( shell& made ) {

	const world::world* in = shell_world ( made );

	for ( int32_t i = made.chosen.count ( ) - 1; i >= 0 && in; i-- )
		if ( !world::scenes_find ( *in, made.chosen [ i ] ).valid ( ) )
			made.chosen.remove ( i );

	if ( made.selected && in && !world::scenes_find ( *in, made.selected ).valid ( ) )
		made.selected = made.chosen.empty ( ) ? 0 : made.chosen.back ( );

	if ( !made.selected )
		made.chosen.clear ( );
	else if ( !choosing_has ( made, made.selected ) )
		choosing_only ( made, made.selected );

	if ( made.at )
		made.at->selection = made.chosen;

}

bool workshop::choosing_has ( const shell& made, uint64_t id ) {

	return id && made.chosen.find ( id ) >= 0;

}

void workshop::choosing_only ( shell& made, uint64_t id ) {

	made.chosen.clear ( );

	if ( id )
		made.chosen.push ( id );

	made.selected = id;

}

void workshop::choosing_add ( shell& made, uint64_t id ) {

	if ( !id )
		return;

	if ( !choosing_has ( made, id ) )
		made.chosen.push ( id );

	made.selected = id;

}

void workshop::choosing_toggle ( shell& made, uint64_t id ) {

	if ( !id )
		return;

	int32_t at = made.chosen.find ( id );

	if ( at < 0 ) {

		choosing_add ( made, id );

		return;

	}

	made.chosen.remove ( at );

	if ( made.selected == id )
		made.selected = made.chosen.empty ( ) ? 0 : made.chosen.back ( );

}

void workshop::choosing_range ( shell& made, uint64_t to ) {

	int32_t from = -1;
	int32_t end = -1;

	for ( int32_t i = 0; i < made.rows.count ( ); i++ ) {

		if ( made.rows [ i ].id == made.selected )
			from = i;

		if ( made.rows [ i ].id == to )
			end = i;

	}

	if ( !made.selected || from < 0 || end < 0 ) {

		choosing_only ( made, to );

		return;

	}

	int32_t low = from < end ? from : end;
	int32_t high = from < end ? end : from;

	made.chosen.clear ( );

	for ( int32_t i = low; i <= high; i++ )
		if ( made.chosen.find ( made.rows [ i ].id ) < 0 )
			made.chosen.push ( made.rows [ i ].id );

	made.selected = to;

}

void workshop::choosing_click ( shell& made, uint64_t id, bool control, bool shift ) {

	if ( shift )
		choosing_range ( made, id );
	else if ( control )
		choosing_toggle ( made, id );
	else
		choosing_only ( made, id );

}

void workshop::choosing_adopt ( shell& made, const stock::list < uint64_t >& ids ) {

	made.chosen.clear ( );

	for ( uint64_t id : ids )
		if ( id && made.chosen.find ( id ) < 0 )
			made.chosen.push ( id );

	made.selected = made.chosen.empty ( ) ? 0 : made.chosen.back ( );

}