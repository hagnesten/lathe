#include "films/listing/showing/showing.h"
#include "films/listing/m3u8/m3u8.h"
#include "films/listing/mpd/mpd.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool films::showing_is ( const char* letters, int32_t size ) {

	return m3u8_is ( letters, size ) || mpd_is ( letters, size );

}

films::showing* films::showing_open ( const stock::text& address, const stock::list < uint8_t >& letters, const stock::atomic < int32_t >* stop, jobs::pool& on, frame_shape& shape, stock::text& why ) {

	showing* made = stock::create < showing > ( stock::memory_tag::FILES );
	const char* from = reinterpret_cast < const char* > ( letters.data ( ) );
	bool lines = m3u8_is ( from, letters.count ( ) );

	if ( ( lines ? m3u8_read ( from, letters.count ( ), address, made->list, why ) : mpd_read ( from, letters.count ( ), address, made->list, why ) ) && showing_start ( *made, stop, on, why ) ) {

		shape = made->show.held.shape;
		made->pictures.stop = &made->leaving;
		following_let ( made->pictures );

		return made;

	}

	showing_close ( made );

	return nullptr;

}

void films::showing_close ( showing* of ) {

	if ( of )
		stock::destroy ( of );

}

void films::showing_leave ( showing& of ) {

	of.leaving.store ( 1 );

}

void films::showing_finest ( showing& of ) {

	of.finest = true;

	if ( listing_largest ( of.list, of.side ) != of.side )
		of.piece = -1;

}

void films::showing_take_track ( const track& from, track& to ) {

	stock::list < track_packet > packets;

	stock::swap ( packets, to.packets );
	to = from;
	stock::swap ( packets, to.packets );

}

bool films::showing_aim ( showing& of, int32_t side, stock::text& why ) {

	const stock::atomic < int32_t >* stop = of.pictures.stop;
	stock::list < following_base > bases;

	stock::swap ( bases, of.pictures.bases );
	of.side = side;
	coded_leave ( of.show.decoder );

	if ( !following_open ( of.pictures, of.list.sides [ side ], true, stop, why ) )
		return false;

	if ( bases.count ( ) == of.pictures.bases.count ( ) )
		stock::swap ( bases, of.pictures.bases );

	return true;

}

bool films::showing_start ( showing& of, const stock::atomic < int32_t >* stop, jobs::pool& on, stock::text& why ) {

	int32_t side = listing_picture ( of.list, LISTING_SPEED_FIRST, -1 );

	if ( side < 0 ) {

		why = listing_unread ( of.list );
		return false;

	}

	of.pictures.stop = stop;

	if ( !showing_aim ( of, side, why ) || !following_begin ( of.pictures, of.list.sides [ side ].pieces [ 0 ].head, why ) )
		return false;

	const track& found = *following_track ( of.pictures );

	if ( !found.read ( ) || found.sealed ) {

		why = found.sealed ? stock::text ( "its pictures are locked or packed, which Lathe does not open" ) : stock::writer ( ).add ( "its pictures are kept as " ).add ( packets_known ( found.name.get ( ) ) ).add ( "; " FILM_PACKETS_READ ).take ( );
		return false;

	}

	of.list.length = of.list.length > 0.0 ? of.list.length : of.list.sides [ side ].length;

	if ( !showing_turn ( of, 0.0, on, why ) )
		return false;

	of.rate = showing_rate ( of );
	of.frames = stock::clamp ( stock::to_int32 ( of.list.length * of.rate + 0.5 ), 1, SHOWING_FRAMES_MOST );

	while ( of.show.held.shape.width == 0 && of.next < of.packets.count ( ) )
		showing_step ( of, 0.0, on, why );

	if ( of.show.held.shape.width == 0 )
		return false;

	why = stock::text ( );

	return true;

}

double films::showing_rate ( const showing& of ) {

	double first = 0.0;
	double last = 0.0;
	int32_t count = 0;

	for ( const track_packet& one : of.packets ) {

		if ( one.hidden || ( count > 0 && one.time <= last && !of.picture.mixed ( ) ) )
			continue;

		first = count == 0 ? one.time : stock::min ( first, one.time );
		last = count == 0 ? one.time : stock::max ( last, one.time );
		count++;

	}

	double length = of.list.sides [ of.side ].pieces [ of.piece ].length;
	double made = count > 1 && last > first ? ( count - 1 ) / ( last - first ) : length > 0.0 ? 1.0 / length : SHOWING_RATE_LEAST;
	double whole = stock::round ( made );
	double slow = whole * 1000.0 / 1001.0;

	if ( stock::abs ( made - slow ) < stock::abs ( made - whole ) )
		whole = slow;

	return stock::clamp ( stock::abs ( made - whole ) < whole * 0.002 ? whole : made, SHOWING_RATE_LEAST, SHOWING_RATE_MOST );

}

bool films::showing_load ( showing& of, int32_t which, stock::list < track_packet >& out, stock::text& why ) {

	if ( !following_load ( of.pictures, which, out, why ) )
		return false;

	of.speed = of.pictures.speed > 0.0 ? of.pictures.speed : of.speed;

	return true;

}

bool films::showing_turn ( showing& of, double time, jobs::pool& on, stock::text& why ) {

	int32_t which = listing_at ( of.list.sides [ of.side ], time );
	int32_t side = of.finest ? listing_largest ( of.list, of.side ) : of.speed > 0.0 && of.piece >= 0 ? listing_picture ( of.list, of.speed, of.side ) : of.side;
	bool follows = which == of.piece + 1;
	stock::list < track_packet > coming;
	stock::text ignored;

	if ( which == of.missed && !of.finest && os::clock_now ( ) - of.missed_at < SHOWING_REST )
		return false;

	if ( side != of.side ) {

		int32_t was = of.side;

		follows = false;

		if ( showing_aim ( of, side, ignored ) ) {

			which = listing_at ( of.list.sides [ side ], time );
			of.switches++;

		} else {

			of.list.sides [ side ].locked = true;

			if ( !showing_aim ( of, was, why ) )
				return false;

		}

	}

	if ( !showing_load ( of, which, coming, why ) ) {

		of.missed = which;
		of.missed_at = os::clock_now ( );

		return false;

	}

	of.missed = -1;

	if ( !coming [ 0 ].key && follows )
		while ( of.next < of.packets.count ( ) )
			showing_step ( of, FILM_PACKETS_TIME_MOST, on, ignored );

	int32_t from = which;

	while ( !coming [ 0 ].key && !follows && from > 0 && which - from < SHOWING_BACK ) {

		from--;

		if ( !showing_load ( of, from, coming, why ) )
			return false;

	}

	for ( ;; ) {

		if ( of.turns != of.pictures.turns ) {

			coded_leave ( of.show.decoder );
			of.turns = of.pictures.turns;

		}

		showing_take_track ( *following_track ( of.pictures ), of.picture );
		of.picture.clear = false;
		of.show.picture = &of.picture;
		stock::swap ( of.packets, coming );
		coded_drop ( of.show, 0, 0.0 );
		of.piece = from;
		of.next = 0;
		of.last = -1;

		if ( from == which )
			return true;

		while ( of.next < of.packets.count ( ) )
			showing_step ( of, FILM_PACKETS_TIME_MOST, on, ignored );

		if ( !showing_load ( of, ++from, coming, why ) )
			return false;

	}

}

bool films::showing_make ( showing& of, const raw_picture& from ) {

	frame_shape shape = coded_shape ( of.picture, from );
	const listing_side& most = of.list.sides [ listing_largest ( of.list, of.side ) ];

	if ( most.width > shape.width && most.height > shape.height && most.width <= FRAME_SIDE_MOST && most.height <= FRAME_SIDE_MOST ) {

		shape.width = most.width;
		shape.height = most.height;

	}

	return frame_make ( of.show.held, shape );

}

bool films::showing_step ( showing& of, double wanted, jobs::pool& on, stock::text& why ) {

	int32_t packet = of.next++;
	const track_packet& one = of.packets [ packet ];
	const raw_picture* made = coded_step ( of.show, of.pictures.bytes, one, on, why );

	if ( !made )
		return false;

	bool first = of.show.held.shape.width == 0;

	if ( first && !showing_make ( of, *made ) )
		return false;

	coded_put ( of.show, *made, nullptr, packet, one.time, first ? one.time : wanted );

	return true;

}

int32_t films::showing_at ( const showing& of, double time ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < of.packets.count ( ); i++ ) {

		double one = of.packets [ i ].time;
		double best = found < 0 ? 0.0 : of.packets [ found ].time;

		if ( !of.packets [ i ].hidden && ( found < 0 || ( best > time ? one < best : one <= time && one >= best ) ) )
			found = i;

	}

	return stock::max ( found, 0 );

}

bool films::showing_read ( showing& of, int32_t which, jobs::pool& on, frame& out, stock::text& why ) {

	double time = ( stock::clamp ( which, 0, of.frames - 1 ) + 0.25 ) / of.rate;
	bool there = of.piece >= 0 && listing_at ( of.list.sides [ of.side ], time ) == of.piece;

	why = stock::text ( );

	if ( there || showing_turn ( of, time, on, why ) ) {

		int32_t wanted = showing_at ( of, time );

		if ( coded_have ( of.show, wanted ) )
			of.last = wanted;

		int32_t begin = coded_begin ( of.packets, wanted, of.next, of.last );

		if ( begin != of.next )
			coded_drop ( of.show, begin, -1.0 );

		of.next = begin;

		while ( of.last != wanted && of.next <= wanted )
			showing_step ( of, of.packets [ wanted ].time, on, why );

		of.last = wanted;
		coded_drop ( of.show, of.packets.count ( ), of.packets [ wanted ].time );

	} else if ( of.finest ) {

		why = stock::writer ( ).add ( "the part at " ).fixed ( time, 1 ).add ( " s did not come: " ).add ( why.empty ( ) ? "it cannot be read" : why.get ( ) ).take ( );

		return false;

	}

	why = stock::text ( );
	out = of.show.held;
	out.time = of.frames > 0 ? stock::clamp ( which, 0, of.frames - 1 ) / of.rate : 0.0;

	return true;

}

bool films::showing_hear ( showing& of, const stock::atomic < int32_t >* stop, stock::text& why ) {

	int32_t side = listing_heard ( of.list, of.side );

	if ( side < 0 )
		return false;

	if ( !following_open ( of.sounds, of.list.sides [ side ], false, stop, why ) || !following_begin ( of.sounds, of.list.sides [ side ].pieces [ 0 ].head, why ) ) {

		if ( side == of.side )
			why = stock::text ( );

		return false;

	}

	showing_take_track ( *following_track ( of.sounds ), of.heard );

	if ( of.heard.codec == track_codec::OTHER || of.heard.sealed ) {

		why = stock::text ( of.heard.sealed ? "it is locked" : "Lathe reads Opus, Vorbis and plain sound" );
		return false;

	}

	if ( !showing_more ( &of ) ) {

		why = stock::text ( "a part of it cannot be read" );
		return false;

	}

	of.sounds.stop = &of.leaving;
	following_let ( of.sounds );

	return true;

}

bool films::showing_more ( void* given ) {

	showing& of = *static_cast < showing* > ( given );
	stock::list < track_packet > coming;
	stock::text why;

	if ( !of.sounds.of || of.heard_piece + 1 >= of.sounds.of->pieces.count ( ) || !following_load ( of.sounds, of.heard_piece + 1, coming, why ) )
		return false;

	const track& now = *following_track ( of.sounds );

	if ( now.codec != of.heard.codec || now.setup.count ( ) != of.heard.setup.count ( ) || !stock::bytes_equal ( now.setup.data ( ), of.heard.setup.data ( ), now.setup.count ( ) ) )
		return false;

	of.heard_piece++;

	for ( track_packet& one : coming ) {

		one.time = of.heard.packets.empty ( ) ? one.time : stock::max ( one.time, of.heard.packets.back ( ).time );
		of.heard.packets.push ( one );

	}

	return true;

}

void films::showing_jump ( void* given, double time ) {

	showing& of = *static_cast < showing* > ( given );

	if ( !of.sounds.of )
		return;

	of.heard.packets.clear ( );
	of.heard_piece = stock::max ( listing_at ( *of.sounds.of, time ) - 1, 0 ) - 1;
	showing_more ( given );

}