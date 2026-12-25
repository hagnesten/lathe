#include "films/listing/following/following.h"
#include "films/listing/m3u8/m3u8.h"
#include "films/listing/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

films::following::~following ( ) {

	following_close ( *this );

}

void films::following_let ( following& of ) {

	for ( content::distant_hold* one : of.holds )
		content::distant_drop ( one );

	of.holds.clear ( );

}

void films::following_close ( following& of ) {

	following_let ( of );
	of.bytes.close ( );
	of.first.close ( );
	of.beginning.clear ( );
	of.parts.clear ( );
	of.bases.clear ( );
	of.boxes = box_reading ( );
	of.matroska = matroska_reading ( );
	of.set = track_set ( );
	of.of = nullptr;
	of.head = -1;
	of.kept = -1;
	of.asked = -1;
	of.ready = false;
	of.goes_on = false;

}

bool films::following_open ( following& to, listing_side& of, bool picture, const stock::atomic < int32_t >* stop, stock::text& why ) {

	following_close ( to );
	to.of = &of;
	to.stop = stop;
	to.picture = picture;
	to.bytes.owner = &to;
	to.bytes.reads = following_read;
	to.bytes.length = 0x7fffffffffffffffll;

	if ( of.pieces.empty ( ) && !of.list.empty ( ) ) {

		stock::list < uint8_t > letters;

		if ( !following_text ( of.list, stop, letters, why ) || !m3u8_pieces ( reinterpret_cast < const char* > ( letters.data ( ) ), letters.count ( ), of.list, of, why ) ) {

			of.pieces.clear ( );
			of.heads.clear ( );

			return false;

		}

	}

	if ( !following_spread ( to, why ) )
		return false;

	for ( int32_t i = 0; i < stock::max ( of.groups, 1 ); i++ )
		to.bases.push ( following_base ( ) );

	return true;

}

bool films::following_text ( const stock::text& address, const stock::atomic < int32_t >* stop, stock::list < uint8_t >& out, stock::text& why ) {

	int64_t size = 0;
	int64_t got = 0;
	content::distant_hold* from = content::distant_open ( address, stop, size, why );

	if ( !from )
		return false;

	bool fine = size > 0 && size <= LISTING_TEXT_MOST;

	if ( fine ) {

		out.resize ( static_cast < int32_t > ( size ) );
		fine = content::distant_read ( from, 0, out.data ( ), size, got ) == os::file_error::NONE && got == size;

	}

	content::distant_drop ( from );
	why = fine ? stock::text ( ) : stock::text ( "its list cannot be read" );

	return fine;

}

bool films::following_fetch ( following& of, const listing_piece& from, stock::list < uint8_t >& out, stock::text& why ) {

	int64_t size = 0;
	int64_t got = 0;
	content::distant_hold* held = content::distant_open ( from.address, of.stop, size, why );

	if ( !held )
		return false;

	int64_t count = stock::min ( from.size < 0 ? size - from.from : from.size, size - from.from );
	bool fine = count > 0 && count <= LISTING_PIECE_MOST;

	if ( fine ) {

		out.resize ( static_cast < int32_t > ( count ) );
		fine = content::distant_read ( held, from.from, out.data ( ), count, got ) == os::file_error::NONE && got == count;

	}

	double speed = content::distant_speed ( *held ) * 8.0;

	if ( speed > 0.0 )
		of.speed = of.speed > 0.0 ? stock::min ( speed, of.speed * 0.6 + speed * 0.4 ) : speed;

	content::distant_drop ( held );
	why = fine ? stock::text ( ) : stock::writer ( ).add ( count > LISTING_PIECE_MOST ? "a part is larger than 64 MB: " : "a part cannot be read: " ).add ( from.address ).take ( );

	return fine;

}

bool films::following_spread ( following& of, stock::text& why ) {

	for ( int32_t depth = 0; depth < LISTING_DEEPEST; depth++ ) {

		stock::list < listing_piece > made;
		bool found = false;

		for ( const listing_piece& one : of.of->pieces ) {

			stock::list < uint8_t > bytes;
			stock::list < uint8_t > head;

			if ( !one.index ) {

				made.push ( one );
				continue;

			}

			found = true;

			if ( !following_fetch ( of, one, bytes, why ) || ( one.head >= 0 && !following_fetch ( of, of.of->heads [ one.head ], head, why ) ) )
				return false;

			if ( !marks_read ( bytes, head, one, made ) ) {

				why = stock::text ( "its table of parts is damaged" );
				return false;

			}

		}

		if ( !found )
			return !made.empty ( );

		of.of->pieces = made;

	}

	why = stock::text ( "its table of parts is damaged" );

	return false;

}

void films::following_ahead ( following& of, int32_t which ) {

	stock::list < content::distant_hold* > made;
	stock::text ignored;

	if ( of.asked >= 0 && of.asked != which )
		of.goes_on = true;

	of.asked = which;

	for ( int32_t i = 0; i <= ( of.goes_on ? FOLLOWING_AHEAD : 0 ) && which + i < of.of->pieces.count ( ); i++ ) {

		const listing_piece& next = of.of->pieces [ which + i ];
		content::distant_hold* one = i > 0 && next.address == of.of->pieces [ which + i - 1 ].address ? nullptr : content::distant_begin ( next.address, of.stop, ignored );

		if ( one )
			made.push ( one );

	}

	following_let ( of );
	of.holds = made;

}

films::following_part* films::following_part_of ( following& of, int32_t which, stock::text& why ) {

	following_part* into = nullptr;

	for ( following_part& one : of.parts )
		if ( one.which == which ) {

			one.used = ++of.uses;

			return &one;

		}

	stock::list < uint8_t > bytes;

	if ( !following_fetch ( of, of.of->pieces [ which ], bytes, why ) )
		return nullptr;

	if ( of.parts.count ( ) < FOLLOWING_KEPT ) {

		of.parts.push ( following_part ( ) );
		into = &of.parts.back ( );

	} else {

		into = &of.parts [ 0 ];

		for ( following_part& one : of.parts )
			if ( one.used < into->used )
				into = &one;

	}

	into->which = which;
	into->used = ++of.uses;
	stock::swap ( into->bytes, bytes );

	return into;

}

bool films::following_begin ( following& of, int32_t head, stock::text& why ) {

	if ( of.ready && of.head == head )
		return true;

	of.ready = false;
	of.head = head;
	of.boxes = box_reading ( );
	of.matroska = matroska_reading ( );
	of.set = track_set ( );
	of.kept = -1;

	if ( head < 0 ) {

		why = stock::text ( "its parts have no beginning of their own; Lathe plays parts in MP4 and WebM form, not MPEG-TS" );
		return false;

	}

	if ( !following_fetch ( of, of.of->heads [ head ], of.beginning, why ) )
		return false;

	marks_supply ( of.beginning, of.first );
	of.boxed = !matroska_is ( of.beginning.data ( ), of.beginning.count ( ) );

	if ( of.boxed ? !boxes_open ( of.boxes, of.first, of.set, why ) : !matroska_open ( of.matroska, of.first, of.set, why ) )
		return false;

	if ( !of.boxed )
		matroska_grow ( of.matroska, of.beginning.count ( ) );

	for ( int32_t i = 0; i < of.set.tracks.count ( ) && of.kept < 0; i++ )
		if ( of.picture ? of.set.tracks [ i ].picture : of.set.tracks [ i ].heard )
			of.kept = i;

	if ( of.kept < 0 ) {

		why = stock::text ( of.picture ? "it has no pictures" : "it has no sound" );
		return false;

	}

	of.turns++;
	of.ready = true;

	return true;

}

void films::following_parse ( following& of, int32_t which, int32_t size ) {

	const listing_piece& piece = of.of->pieces [ which ];
	int64_t from = ( which + 1ll ) * FOLLOWING_SLOT;
	track_window& window = of.boxed ? of.boxes.from : of.matroska.from;

	for ( track& each : of.set.tracks )
		each.packets.clear ( );

	window.from = &of.bytes;
	window.size = from + size;
	window.held = 0;

	if ( !of.boxed ) {

		of.matroska.at = from;
		of.matroska.done = false;
		matroska_grow ( of.matroska, from + size );

		return;

	}

	for ( box_track& each : of.boxes.tracks )
		each.passed = static_cast < int64_t > ( stock::clamp ( ( piece.start + piece.base ) * each.scale, 0.0, 1.0e15 ) );

	of.boxes.at = from;
	of.boxes.done = false;
	boxes_grow ( of.boxes, from + size );

}

bool films::following_load ( following& of, int32_t which, stock::list < track_packet >& out, stock::text& why, int32_t depth ) {

	if ( depth == 0 )
		following_ahead ( of, which );

	const listing_piece& piece = of.of->pieces [ which ];

	if ( !following_begin ( of, piece.head, why ) )
		return false;

	const following_part* part = following_part_of ( of, which, why );

	if ( !part )
		return false;

	following_parse ( of, which, part->bytes.count ( ) );

	out.clear ( );
	stock::swap ( out, of.set.tracks [ of.kept ].packets );

	if ( out.empty ( ) ) {

		why = stock::writer ( ).add ( "a part holds nothing that can be shown: " ).add ( piece.address ).take ( );
		return false;

	}

	return following_times ( of, which, out, why, depth );

}

bool films::following_times ( following& of, int32_t which, stock::list < track_packet >& out, stock::text& why, int32_t depth ) {

	const listing_piece& piece = of.of->pieces [ which ];
	int32_t group = stock::clamp ( piece.group, 0, of.bases.count ( ) - 1 );
	double first = out [ 0 ].time;

	for ( const track_packet& one : out )
		first = stock::min ( first, one.time );

	if ( !piece.based && !of.bases [ group ].known ) {

		int32_t start = which;
		double at = first - piece.start;

		while ( start > 0 && of.of->pieces [ start - 1 ].group == piece.group )
			start--;

		if ( start != which && depth == 0 ) {

			stock::list < track_packet > ignored;

			if ( following_load ( of, start, ignored, why, 1 ) )
				at = of.bases [ group ].at;

			if ( !following_begin ( of, piece.head, why ) )
				return false;

		}

		of.bases [ group ].known = true;
		of.bases [ group ].at = at;

	}

	double base = piece.based ? piece.base : of.bases [ group ].at;
	double before = -FILM_PACKETS_TIME_MOST;
	const track* found = following_track ( of );
	bool mixed = found && found->mixed ( );

	for ( track_packet& one : out ) {

		one.time = stock::max ( one.time - base, before );
		before = mixed ? before : one.time;

	}

	return true;

}

const films::track* films::following_track ( const following& of ) {

	return of.ready ? &of.set.tracks [ of.kept ] : nullptr;

}

os::file_error films::following_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	const following& of = *static_cast < const following* > ( given );
	int64_t slot = offset / FOLLOWING_SLOT - 1;
	int64_t inside = offset % FOLLOWING_SLOT;

	got = 0;

	if ( offset < 0 || size <= 0 )
		return os::file_error::NONE;

	for ( const following_part& one : of.parts )
		if ( one.which == slot ) {

			got = stock::clamp < int64_t > ( one.bytes.count ( ) - inside, 0, size );

			if ( got > 0 )
				stock::bytes_copy ( into, one.bytes.data ( ) + inside, got );

			return os::file_error::NONE;

		}

	return os::file_error::FAILED;

}