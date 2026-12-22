#include "world/stamps/stamps.h"
#include "stock/essentials/basics/basics.h"

void world::stamps_reset ( world_stamps& of ) {

	of.running.clear ( );
	of.touched.clear ( );
	stamps_touch_all ( of );

}

void world::stamps_fit ( world_stamps& of, int32_t types ) {

	while ( of.touched.count ( ) < types )
		of.touched.push ( 0 );

}

uint64_t world::stamps_begin ( world_stamps& of ) {

	stock::spin_hold hold ( of.guard );
	uint64_t began = of.moment.add ( 1 );

	of.running.push ( began );
	of.settled.store ( of.running [ 0 ] );

	return began;

}

void world::stamps_end ( world_stamps& of, uint64_t began ) {

	stock::spin_hold hold ( of.guard );
	uint64_t now = of.moment.add ( 1 );

	of.running.remove ( of.running.find ( began ) );
	of.settled.store ( of.running.empty ( ) ? now : of.running [ 0 ] );

}

uint64_t world::stamps_touch ( world_stamps& of, int32_t type ) {

	uint64_t now = of.moment.load_relaxed ( );

	stamps_fit ( of, type + 1 );

	if ( of.touched [ type ] != now )
		of.touched [ type ] = now;

	return now;

}

void world::stamps_touch_all ( world_stamps& of ) {

	of.everything = of.moment.load ( );

}

bool world::stamps_open ( const world_stamps& of, int32_t type, uint64_t seen ) {

	return of.everything >= seen || ( type >= 0 && type < of.touched.count ( ) && of.touched [ type ] >= seen );

}