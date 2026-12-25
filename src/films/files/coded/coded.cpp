#include "films/files/coded/coded.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

films::coded_reader::~coded_reader ( ) {

	coded_close ( *this );

}

void films::coded_close ( coded_reader& of ) {

	coded_leave ( of.decoder );
	coded_leave ( of.clear );
	of.picture = nullptr;
	of.heard = nullptr;
	of.set = track_set ( );
	of.ivf = ivf_reading ( );
	of.boxes = box_reading ( );
	of.matroska = matroska_reading ( );
	of.reached = 0;
	of.indexed = 0;
	of.done = false;
	of.shown.clear ( );
	of.waiting.clear ( );
	of.kept.clear ( );
	of.next = 0;
	of.last = -1;
	of.damaged = 0;
	of.held = frame ( );

}

bool films::coded_is ( const uint8_t* bytes, int64_t size ) {

	return ivf_is ( bytes, size ) || matroska_is ( bytes, size ) || boxes_is ( bytes, size );

}

bool films::coded_open ( coded_reader& to, const sound::supply& from, jobs::pool& on, bool early, frame_shape& shape, stock::list < double >& starts, double& length, stock::text& why ) {

	uint8_t mark [ 16 ] = { };
	int64_t got = 0;

	coded_close ( to );
	from.read_at ( 0, mark, sizeof ( mark ), got );
	to.in = ivf_is ( mark, got ) ? coded_box::IVF : boxes_is ( mark, got ) ? coded_box::BOXES : coded_box::MATROSKA;

	if ( !( to.in == coded_box::IVF ? ivf_open ( to.ivf, from, to.set, why ) : to.in == coded_box::BOXES ? boxes_open ( to.boxes, from, to.set, why ) : matroska_open ( to.matroska, from, to.set, why ) ) )
		return false;

	do {

		coded_reach ( to );

	} while ( !to.done && !( early && coded_enough ( to ) ) );

	to.picture = packets_picture ( to.set );
	to.heard = packets_heard ( to.set );

	if ( !to.picture ) {

		why = stock::text ( to.set.tracks.empty ( ) ? "it has no tracks" : "it has no pictures" );
		return false;

	}

	if ( !to.picture->read ( ) || to.picture->sealed ) {

		why = to.picture->sealed ? stock::text ( "its pictures are locked or packed, which Lathe does not open" ) : stock::writer ( ).add ( "its pictures are kept as " ).add ( packets_known ( to.picture->name.get ( ) ) ).add ( "; " FILM_PACKETS_READ ).take ( );
		return false;

	}

	if ( to.picture->packets.empty ( ) ) {

		why = stock::text ( "it has no pictures" );
		return false;

	}

	coded_index ( to, starts );

	if ( to.shown.empty ( ) ) {

		why = stock::text ( "it shows none of its pictures" );
		return false;

	}

	length = to.set.length;

	if ( length <= starts.back ( ) )
		length = starts.back ( ) + ( starts.count ( ) > 1 ? ( starts.back ( ) - to.picture->packets [ to.shown [ 0 ] ].time ) / ( starts.count ( ) - 1 ) : 1.0 / 24.0 );

	for ( int32_t i = 0; i < to.shown.count ( ) && to.held.shape.width == 0; i++ )
		if ( !coded_read ( to, from, i, on, to.held, why ) && to.damaged > stock::min ( to.shown.count ( ) - 1, 8 ) )
			return false;

	shape = to.held.shape;

	return shape.width > 0;

}

void films::coded_reach ( coded_reader& of ) {

	of.reached += CODED_STEP;

	switch ( of.in ) {

		case coded_box::IVF: ivf_grow ( of.ivf, of.reached ); of.done = of.ivf.done; break;
		case coded_box::BOXES: boxes_grow ( of.boxes, of.reached ); of.done = of.boxes.done; break;
		default: matroska_grow ( of.matroska, of.reached ); of.done = of.matroska.done; break;

	}

	packets_settle ( of.set );

}

void films::coded_index ( coded_reader& of, stock::list < double >& starts ) {

	const stock::list < track_packet >& packets = of.picture->packets;
	int32_t window = of.picture->mixed ( ) ? CODED_MIXED_MOST : 0;
	int32_t most = of.done ? 0 : window;
	int32_t given = 0;

	for ( ; ; ) {

		while ( of.waiting.count ( ) - given <= window && of.indexed < packets.count ( ) ) {

			int32_t place = of.waiting.count ( );

			of.waiting.push ( of.indexed );

			for ( ; place > given && packets [ of.waiting [ place - 1 ] ].time > packets [ of.indexed ].time; place-- )
				of.waiting [ place ] = of.waiting [ place - 1 ];

			of.waiting [ place ] = of.indexed++;

		}

		if ( of.waiting.count ( ) - given <= most )
			break;

		const track_packet& one = packets [ of.waiting [ given ] ];

		if ( !one.hidden && ( starts.empty ( ) || one.time > starts.back ( ) ) ) {

			starts.push ( starts.empty ( ) ? 0.0 : one.time );
			of.shown.push ( of.waiting [ given ] );

		}

		given++;

	}

	for ( int32_t i = given; i < of.waiting.count ( ); i++ )
		of.waiting [ i - given ] = of.waiting [ i ];

	of.waiting.resize ( of.waiting.count ( ) - given );

}

bool films::coded_enough ( const coded_reader& of ) {

	const track* picture = packets_picture ( of.set );
	bool enough = picture && picture->packets.count ( ) > ( picture->mixed ( ) ? CODED_MIXED_MOST + 2 : 1 ) && of.set.length > 0.0;

	for ( const track& each : of.set.tracks )
		enough = enough && ( !each.heard || each.codec == track_codec::OTHER || !each.packets.empty ( ) || of.reached >= CODED_EARLY_MOST );

	return enough;

}

bool films::coded_more ( void* given ) {

	coded_reader& of = *static_cast < coded_reader* > ( given );

	if ( of.done )
		return false;

	coded_reach ( of );

	return true;

}

int32_t films::coded_begin ( const stock::list < track_packet >& packets, int32_t wanted, int32_t next, int32_t last ) {

	int32_t least = next > wanted ? 0 : next;
	int32_t key = wanted;

	if ( last == wanted )
		return next;

	while ( key > least && !( packets [ key ].key && packets [ key ].time <= packets [ wanted ].time ) )
		key--;

	return key;

}

bool films::coded_have ( coded_reader& of, int32_t packet ) {

	for ( coded_kept& each : of.kept ) {

		if ( each.packet != packet )
			continue;

		stock::swap ( each.picture, of.held );
		each.packet = -1;

		return true;

	}

	return false;

}

void films::coded_drop ( coded_reader& of, int32_t packet, double time ) {

	for ( coded_kept& each : of.kept )
		if ( each.packet >= packet || each.time <= time )
			each.packet = -1;

}

void films::coded_put ( coded_reader& of, const raw_picture& from, const raw_picture* clear, int32_t packet, double time, double wanted ) {

	if ( !of.picture->mixed ( ) || time == wanted || of.held.shape.width == 0 ) {

		coded_take ( of, from, clear );
		return;

	}

	if ( time < wanted )
		return;

	coded_kept* to = nullptr;

	for ( coded_kept& each : of.kept )
		if ( !to || each.packet < 0 || ( to->packet >= 0 && each.time > to->time ) )
			to = &each;

	if ( ( !to || to->packet >= 0 ) && of.kept.count ( ) <= CODED_MIXED_MOST ) {

		of.kept.push ( coded_kept ( ) );
		to = &of.kept.back ( );

		if ( !frame_make ( to->picture, of.held.shape ) ) {

			of.kept.pop ( );
			return;

		}

	}

	if ( to->packet >= 0 && to->time <= time )
		return;

	to->packet = packet;
	to->time = time;
	stock::swap ( to->picture, of.held );
	coded_take ( of, from, clear );
	stock::swap ( to->picture, of.held );

}

bool films::coded_read ( coded_reader& of, const sound::supply& from, int32_t which, jobs::pool& on, frame& out, stock::text& why ) {

	int32_t wanted = of.shown [ stock::clamp ( which, 0, of.shown.count ( ) - 1 ) ];
	const stock::list < track_packet >& packets = of.picture->packets;
	double time = packets [ wanted ].time;

	if ( coded_have ( of, wanted ) )
		of.last = wanted;

	int32_t begin = coded_begin ( packets, wanted, of.next, of.last );

	if ( begin != of.next )
		coded_drop ( of, begin, -1.0 );

	of.next = begin;

	while ( of.last != wanted && of.next <= wanted ) {

		int32_t packet = of.next++;
		const track_packet& one = packets [ packet ];
		const raw_picture* made = coded_step ( of, from, one, on, why );

		if ( made ) {

			const raw_picture* see = nullptr;
			stock::text ignored;

			if ( of.picture->clear && one.clear_size > 0 && packets_load ( from, one.clear_at, one.clear_size, of.bytes ) )
				see = coded_decode ( of.clear, *of.picture, true, of.bytes, on, ignored );

			coded_put ( of, *made, see, packet, one.time, time );

		} else if ( !why.empty ( ) )
			of.damaged++;

	}

	of.last = wanted;
	coded_drop ( of, packets.count ( ), time );

	if ( of.held.shape.width == 0 )
		return false;

	why = stock::text ( );

	if ( &out != &of.held )
		out = of.held;

	return true;

}

const films::raw_picture* films::coded_step ( coded_reader& of, const sound::supply& from, const track_packet& one, jobs::pool& on, stock::text& why ) {

	why = stock::text ( );

	if ( one.size > FILM_PACKETS_SIZE_MOST || !packets_load ( from, one.at, one.size, of.bytes ) ) {

		why = stock::text ( "a part of it cannot be read" );
		return nullptr;

	}

	return coded_decode ( of.decoder, *of.picture, false, of.bytes, on, why );

}

void films::coded_leave ( coded_decoder& of ) {

	vp8_close ( of.vp8 );
	vp9_close ( of.vp9 );
	av1_close ( of.av1 );
	avc_close ( of.avc );
	hevc_close ( of.hevc );
	of =coded_decoder { };

}

const films::raw_picture* films::coded_decode ( coded_decoder& of, const track& from, bool clear, const stock::list < uint8_t >& bytes, jobs::pool& on, stock::text& why ) {

	if ( from.codec == track_codec::VP8 ) {

		of.vp8 = of.vp8 ? of.vp8 : vp8_open ( );

		return vp8_decode ( *of.vp8, bytes.data ( ), bytes.count ( ), on, why );

	}

	if ( from.codec == track_codec::VP9 ) {

		of.vp9 = of.vp9 ? of.vp9 : vp9_open ( );

		return vp9_decode ( *of.vp9, bytes.data ( ), bytes.count ( ), on, why );

	}

	if ( from.codec == track_codec::AVC ) {

		if ( !of.avc ) {

			of.avc = avc_open ( );

			if ( !from.setup.empty ( ) && !avc_setup ( *of.avc, from.setup.data ( ), from.setup.count ( ), why ) ) {

				avc_close ( of.avc );
				of.avc = nullptr;

				return nullptr;

			}

		}

		return avc_decode ( *of.avc, bytes.data ( ), bytes.count ( ), on, why );

	}

	if ( from.codec == track_codec::HEVC ) {

		if ( !of.hevc ) {

			of.hevc = hevc_open ( );

			if ( !from.setup.empty ( ) && !hevc_setup ( *of.hevc, from.setup.data ( ), from.setup.count ( ), why ) ) {

				hevc_close ( of.hevc );
				of.hevc = nullptr;

				return nullptr;

			}

		}

		return hevc_decode ( *of.hevc, bytes.data ( ), bytes.count ( ), on, why );

	}

	if ( !of.av1 ) {

		of.av1 = av1_open ( );

		if ( !clear )
			av1_setup ( *of.av1, from.setup.data ( ), from.setup.count ( ) );

	}

	return av1_decode ( *of.av1, bytes.data ( ), bytes.count ( ), on, why );

}

films::frame_shape films::coded_shape ( const track& of, const raw_picture& from ) {

	frame_shape made;
	bool sharp = from.height >= CODED_LINES_SHARP;

	made.width = from.width;
	made.height = from.height;
	made.chroma = from.space == CODED_SPACE_RGB || !from.across ? frame_chroma::FULL : from.down ? frame_chroma::HALF : frame_chroma::HALF_WIDE;
	made.wide = of.range_known ? of.wide : from.full;
	made.alpha = of.clear;
	made.matrix = sharp ? frame_matrix::BT709 : frame_matrix::BT601;

	if ( from.space == 1 || from.space == 3 )
		made.matrix = frame_matrix::BT601;
	else if ( from.space == 2 || from.space == 4 )
		made.matrix = frame_matrix::BT709;
	else if ( from.space == 5 )
		made.matrix = frame_matrix::BT2020;
	else if ( of.matrix_known )
		made.matrix = of.matrix;

	return made;

}

void films::coded_take ( coded_reader& of, const raw_picture& from, const raw_picture* clear ) {

	if ( of.held.shape.width == 0 && !frame_make ( of.held, coded_shape ( *of.picture, from ) ) )
		return;

	if ( from.space == CODED_SPACE_RGB )
		coded_colors ( of, from );
	else
		for ( int32_t p = 0; p < 3; p++ )
			coded_plane ( from, p, of.held.planes [ p ] );

	if ( !of.held.shape.alpha )
		return;

	frame_plane& see = of.held.planes [ FRAME_ALPHA ];

	if ( clear )
		coded_plane ( *clear, 0, see );
	else
		stock::bytes_fill ( see.bytes.data ( ), 255, see.bytes.count ( ) );

}

void films::coded_plane ( const raw_picture& from, int32_t plane, frame_plane& to ) {

	int32_t wide = plane == 0 ? from.width : ( from.width + from.across ) >> from.across;
	int32_t high = plane == 0 ? from.height : ( from.height + from.down ) >> from.down;
	int32_t shift = from.depth - 8;
	int32_t half = shift > 0 ? 1 << ( shift - 1 ) : 0;
	bool same = wide == to.width;

	if ( ( !same || high != to.height ) && to.width >= wide && to.height >= high && wide > 0 && high > 0 ) {

		coded_smooth ( from, plane, to );

		return;

	}

	for ( int32_t y = 0; y < to.height; y++ ) {

		const uint16_t* row = from.planes [ plane ].data ( ) + static_cast < int64_t > ( static_cast < int64_t > ( y ) * high / to.height ) * from.strides [ plane ];
		uint8_t* out = to.bytes.data ( ) + static_cast < int64_t > ( y ) * to.width;

		if ( same && shift == 0 ) {

			for ( int32_t x = 0; x < wide; x++ )
				out [ x ] = static_cast < uint8_t > ( row [ x ] );

			continue;

		}

		for ( int32_t x = 0; x < to.width; x++ )
			out [ x ] = static_cast < uint8_t > ( stock::min ( ( row [ same ? x : static_cast < int64_t > ( x ) * wide / to.width ] + half ) >> shift, 255 ) );

	}

}

void films::coded_smooth ( const raw_picture& from, int32_t plane, frame_plane& to ) {

	int32_t wide = plane == 0 ? from.width : ( from.width + from.across ) >> from.across;
	int32_t high = plane == 0 ? from.height : ( from.height + from.down ) >> from.down;
	int32_t shift = from.depth - 8 + 16;
	int64_t half = 1ll << ( shift - 1 );
	stock::list < int32_t > places;

	places.resize ( to.width );

	for ( int32_t x = 0; x < to.width; x++ )
		places [ x ] = static_cast < int32_t > ( stock::clamp < int64_t > ( ( 2ll * x + 1 ) * wide * 128 / to.width - 128, 0, ( wide - 1ll ) * 256 ) );

	for ( int32_t y = 0; y < to.height; y++ ) {

		int32_t at = static_cast < int32_t > ( stock::clamp < int64_t > ( ( 2ll * y + 1 ) * high * 128 / to.height - 128, 0, ( high - 1ll ) * 256 ) );
		const uint16_t* above = from.planes [ plane ].data ( ) + static_cast < int64_t > ( at >> 8 ) * from.strides [ plane ];
		const uint16_t* below = from.planes [ plane ].data ( ) + static_cast < int64_t > ( stock::min ( ( at >> 8 ) + 1, high - 1 ) ) * from.strides [ plane ];
		uint8_t* out = to.bytes.data ( ) + static_cast < int64_t > ( y ) * to.width;
		int32_t down = at & 255;

		for ( int32_t x = 0; x < to.width; x++ ) {

			int32_t left = places [ x ] >> 8;
			int32_t right = stock::min ( left + 1, wide - 1 );
			int32_t share = places [ x ] & 255;
			int64_t top = above [ left ] * ( 256 - share ) + above [ right ] * share;
			int64_t low = below [ left ] * ( 256 - share ) + below [ right ] * share;

			out [ x ] = static_cast < uint8_t > ( stock::min < int64_t > ( ( top * ( 256 - down ) + low * down + half ) >> shift, 255 ) );

		}

	}

}

void films::coded_colors ( coded_reader& of, const raw_picture& from ) {

	const int32_t places [ 3 ] = { 1, 2, 0 };
	frame_plane one;

	one.width = of.held.shape.width;
	one.height = of.held.shape.height;
	one.bytes.resize ( one.width * one.height );
	of.rgba.fill ( one.width * one.height * 4, static_cast < uint8_t > ( 255 ) );

	for ( int32_t p = 0; p < 3; p++ ) {

		coded_plane ( from, p, one );

		for ( int32_t i = 0; i < one.bytes.count ( ); i++ )
			of.rgba [ i * 4 + places [ p ] ] = one.bytes [ i ];

	}

	frame_from_rgba ( of.rgba.data ( ), of.held );

}