#include "net/sessions/delaying/delaying.h"
#include "net/sessions/ticking/ticking.h"

void net::delaying_start ( delayed_game& of, const world::world& from, int64_t ticks, int32_t slots ) {

	of.ticks = ticks;
	of.tick = -1;
	of.broken = false;
	of.view = world::reel_view ( );
	of.events.clear ( );

	if ( ticks <= 0 )
		return;

	world::world_start ( of.in );
	of.in.types = from.types;
	world::reel_start ( of.tape, DELAYING_REEL, from );
	publisher_start ( of.replicas, of.in, slots );
	of.replicas.numbered = true;

}

void net::delaying_event ( delayed_game& of, const remote_out& one ) {

	stock::pack_writer message;
	stock::pack_writer kept;

	if ( of.ticks <= 0 || one.target >= 0 )
		return;

	remote_write ( one, message );
	message.finish ( );
	kept.u8 ( one.unreliable ? 1 : 0 );
	kept.varint ( static_cast < uint64_t > ( message.bytes.count ( ) ) );
	kept.raw ( message.bytes.data ( ), message.bytes.count ( ) );
	of.events.add ( kept.bytes.data ( ), kept.bytes.count ( ) );

}

void net::delaying_keep ( delayed_game& of, const world::world& from, int64_t tick ) {

	if ( of.ticks <= 0 || of.broken )
		return;

	of.broken = !world::reel_add ( of.tape, from, tick, of.events );
	of.events.clear ( );
	world::reel_forget ( of.tape, of.view, tick - of.ticks );

}

bool net::delaying_show ( delayed_game& of, int64_t now, const halting& still ) {

	stock::list < uint8_t > bytes;
	stock::text why;
	int64_t wanted = now - of.ticks;
	int32_t index = world::reel_find ( of.tape, wanted );

	if ( of.broken || index < 0 || world::reel_tick ( of.tape, index ) != wanted )
		return false;

	if ( !world::reel_seek ( of.tape, of.view, index ) ) {

		of.broken = true;

		return false;

	}

	world::reel_world ( of.tape, of.view, bytes );

	if ( !world::binary_read ( of.in, bytes.data ( ), bytes.count ( ), why ) ) {

		of.broken = true;

		return false;

	}

	of.tick = wanted;
	of.replicas.still = still;
	publisher_scan ( of.replicas, of.in );
	publisher_capture ( of.replicas, of.in, of.tick, ticking_step ( of.in ) );

	return true;

}

bool net::delaying_told ( stock::pack_reader& from, bool& unreliable, stock::list < uint8_t >& message ) {

	if ( from.left_bytes ( ) <= 0 )
		return false;

	unreliable = from.u8 ( ) != 0;
	message.resize ( static_cast < int32_t > ( from.varint ( ) ) );

	return from.raw ( message.data ( ), message.count ( ) );

}