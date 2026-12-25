#include "tests/listing_tests/listing_tests.h"
#include "content/fetching/distant/distant.h"
#include "content/fetching/web/web.h"
#include "films/files/coded/coded.h"
#include "films/files/packets/packets.h"
#include "films/files/reading/reading.h"
#include "films/listing/m3u8/m3u8.h"
#include "films/listing/marks/marks.h"
#include "films/listing/mpd/mpd.h"
#include "films/listing/showing/showing.h"
#include "films/picture/picture.h"
#include "jobs/pool/pool.h"
#include "os/network/steady/steady.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"
#include "tests/fetching_tests/fetching_tests.h"

tests::shelf_bench::~shelf_bench ( ) {

	stop.store ( 1 );
	content::distant_clear ( );

	if ( thread.started ( ) )
		thread.join ( );

	os::tcp_close ( listener );

}

bool tests::shelf_start ( shelf_bench& bench, check& report ) {

	return report.expect ( os::tcp_listen ( bench.listener, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE && os::tcp_local ( bench.listener, bench.place ) == os::socket_error::NONE && bench.thread.start ( shelf_work, &bench ), "a web server with many files runs on this PC" );

}

void tests::shelf_work ( void* given ) {

	shelf_bench& bench = *static_cast < shelf_bench* > ( given );

	while ( bench.stop.load ( ) == 0 ) {

		os::socket_watch watch = os::tcp_watch ( bench.listener, true, false );
		os::tcp_socket to;
		os::net_address from;
		stock::list < char > held;

		os::sockets_wait ( &watch, 1, 20000000 );

		if ( os::tcp_accept ( bench.listener, to, from ) != os::socket_error::NONE )
			continue;

		for ( ;; ) {

			char letter = 0;
			int32_t got = 0;

			if ( os::steady_receive ( to, &letter, 1, got, FETCHING_TESTS_PATIENCE, &bench.stop ) != os::socket_error::NONE )
				break;

			held.push ( letter );

			if ( stock::text ( held.data ( ), held.count ( ) ).ends ( "\r\n\r\n" ) ) {

				shelf_answer ( bench, to, stock::text ( held.data ( ), held.count ( ) ) );

				break;

			}

		}

		os::tcp_finish ( to );

		for ( int32_t got = 1; got > 0; ) {

			char rest [ 64 ];

			if ( os::steady_receive ( to, rest, 64, got, 200000000, &bench.stop ) != os::socket_error::NONE )
				break;

		}

		os::tcp_close ( to );

	}

}

void tests::shelf_answer ( shelf_bench& bench, const os::tcp_socket& to, const stock::text& asked ) {

	int32_t range = asked.find ( "Range: bytes=" );
	int32_t end = asked.find ( " HTTP" );
	stock::text path = asked.part ( 4, end - 4 );
	const shelf_file* found = nullptr;
	uint32_t from = 0;
	stock::writer head;

	for ( const shelf_file& each : bench.files )
		if ( each.path == path )
			found = &each;

	if ( !found ) {

		head.add ( "HTTP/1.1 404 Not Found\r\nContent-Length: 4\r\n\r\ngone" );
		os::steady_send ( to, head.get ( ), head.size ( ), FETCHING_TESTS_PATIENCE, &bench.stop );

		return;

	}

	int32_t size = found->bytes.count ( );

	if ( range >= 0 && !found->unsized )
		stock::scan_natural ( asked.get ( ) + range + 13, asked.size ( ) - range - 13, from );

	if ( found->unsized )
		head.add ( "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" );
	else if ( from > 0 )
		head.add ( "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes " ).number ( from ).letter ( '-' ).number ( size - 1 ).letter ( '/' ).number ( size ).add ( "\r\nContent-Length: " ).number ( size - static_cast < int32_t > ( from ) ).add ( "\r\n\r\n" );
	else
		head.add ( "HTTP/1.1 200 OK\r\nContent-Length: " ).number ( size ).add ( "\r\n\r\n" );

	os::steady_send ( to, head.get ( ), head.size ( ), FETCHING_TESTS_PATIENCE, &bench.stop );

	for ( int32_t at = static_cast < int32_t > ( from ); at < size; at += LISTING_TESTS_CHUNK ) {

		int32_t part = stock::min ( LISTING_TESTS_CHUNK, size - at );

		if ( found->unsized ) {

			stock::text line = stock::writer ( ).hex ( static_cast < uint32_t > ( part ), 4 ).add ( "\r\n" ).take ( );

			os::steady_send ( to, line.get ( ), line.size ( ), FETCHING_TESTS_PATIENCE, &bench.stop );

		}

		if ( os::steady_send ( to, found->bytes.data ( ) + at, part, FETCHING_TESTS_PATIENCE, &bench.stop ) != os::socket_error::NONE )
			return;

		if ( found->unsized )
			os::steady_send ( to, "\r\n", 2, FETCHING_TESTS_PATIENCE, &bench.stop );

		if ( bench.slow.load ( ) != 0 )
			os::clock_rest ( LISTING_TESTS_SLOW );

	}

	if ( found->unsized )
		os::steady_send ( to, "0\r\n\r\n", 5, FETCHING_TESTS_PATIENCE, &bench.stop );

}

void tests::shelf_put ( shelf_bench& bench, const char* path, const stock::list < uint8_t >& bytes, bool unsized ) {

	shelf_file one;

	one.path = stock::text ( path );
	one.bytes = bytes;
	one.unsized = unsized;
	bench.files.push ( stock::move ( one ) );

}

void tests::shelf_write ( shelf_bench& bench, const char* path, const stock::text& words ) {

	stock::list < uint8_t > bytes;

	bytes.add ( reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ) );
	shelf_put ( bench, path, bytes );

}

stock::text tests::shelf_address ( const shelf_bench& bench, const char* path ) {

	return stock::writer ( ).add ( WEB_START ).add ( os::address_print ( bench.place ) ).add ( path ).take ( );

}

stock::text tests::listing_called ( const char* before, int32_t number, const char* after ) {

	return stock::writer ( ).add ( before ).number ( number ).add ( after ).take ( );

}

void tests::listing_film ( const coded_look& look, coded_film& film ) {

	coded_stream ( look, film.pictures );
	film.codec = "A_PCM/INT/LIT";
	film.channels = 2;

	for ( int32_t i = 0; i < LISTING_TESTS_FRAMES; i++ ) {

		film.heard.push ( stock::list < uint8_t > ( ) );

		for ( int32_t k = 0; k < PACKED_FILMS_TESTS_STEP; k++ ) {

			coded_little ( static_cast < uint64_t > ( i * PACKED_FILMS_TESTS_STEP + k ), 2, film.heard.back ( ) );
			coded_little ( static_cast < uint64_t > ( -k ), 2, film.heard.back ( ) );

		}

	}

}

void tests::listing_head ( const coded_look& look, const coded_film& film, bool webm, stock::list < uint8_t >& out ) {

	coded_film empty;

	out.clear ( );

	if ( !webm ) {

		coded_mp4 ( look, empty, true, out );

		return;

	}

	empty.codec = film.codec;
	empty.channels = film.channels;
	coded_webm ( look, empty, false, out );

}

void tests::listing_piece_mp4 ( const coded_film& film, int32_t which, int32_t padding, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > one;
	stock::list < uint8_t > two;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > held;

	out.clear ( );
	coded_big ( 0x20000, 4, one );
	coded_big ( 1, 4, one );
	coded_box_add ( "tfhd", one, two );
	one.clear ( );
	coded_big ( 0, 4, one );
	coded_big ( static_cast < uint64_t > ( which * PACKED_FILMS_TESTS_FRAMES ), 4, one );
	coded_box_add ( "tfdt", one, two );
	one.clear ( );
	coded_big ( 0x205, 4, one );
	coded_big ( PACKED_FILMS_TESTS_FRAMES, 4, one );
	coded_big ( 80 + PACKED_FILMS_TESTS_FRAMES * 4, 4, one );
	coded_big ( 0x2000000, 4, one );

	for ( const stock::list < uint8_t >& each : film.pictures ) {

		coded_big ( static_cast < uint64_t > ( each.count ( ) ), 4, one );
		held.add ( each.data ( ), each.count ( ) );

	}

	coded_box_add ( "trun", one, two );
	coded_box_add ( "traf", two, whole );
	coded_box_add ( "moof", whole, out );
	coded_box_add ( "mdat", held, out );

	if ( padding > 0 ) {

		one.clear ( );
		one.resize ( padding );
		coded_box_add ( "free", one, out );

	}

}

void tests::listing_piece_webm ( const coded_film& film, int32_t which, bool heard, stock::list < uint8_t >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < PACKED_FILMS_TESTS_FRAMES; i++ ) {

		int32_t at = which * PACKED_FILMS_TESTS_FRAMES + i;

		coded_big ( 0x1F43B67501ffffffull, 8, out );
		coded_big ( 0xffffffffull, 4, out );
		coded_whole ( 0xE7, static_cast < uint64_t > ( at ) * 100000, out );
		coded_block ( heard ? 2 : 1, 0, heard || i == 0, true, heard ? film.heard [ at ] : film.pictures [ i ], out );

	}

}

void tests::listing_index ( const stock::list < int32_t >& sizes, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > one;

	coded_big ( 0, 4, one );
	coded_big ( 1, 4, one );
	coded_big ( 10, 4, one );
	coded_big ( 0, 8, one );
	coded_big ( static_cast < uint64_t > ( sizes.count ( ) ), 4, one );

	for ( int32_t size : sizes ) {

		coded_big ( static_cast < uint64_t > ( size ), 4, one );
		coded_big ( PACKED_FILMS_TESTS_FRAMES, 4, one );
		coded_big ( 0x90000000ull, 4, one );

	}

	coded_box_add ( "sidx", one, out );

}

void tests::listing_cues ( const stock::list < int32_t >& places, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > all;

	for ( int32_t i = 0; i < places.count ( ); i++ ) {

		stock::list < uint8_t > place;
		stock::list < uint8_t > one;

		coded_whole ( 0xF7, 1, place );
		coded_whole ( 0xF1, static_cast < uint64_t > ( places [ i ] ), place );
		coded_whole ( 0xB3, static_cast < uint64_t > ( i ) * 600000, one );
		coded_part ( 0xB7, place, one );
		coded_part ( 0xBB, one, all );

	}

	coded_part ( 0x1C53BB6B, all, out );

}

void tests::listing_sides_make ( shelf_bench& bench, const coded_look& look, const char* folder, int32_t pieces, int32_t padding, bool unsized ) {

	coded_film film;
	stock::list < uint8_t > bytes;

	coded_stream ( look, film.pictures );
	listing_head ( look, film, false, bytes );
	shelf_put ( bench, stock::writer ( ).add ( folder ).add ( "/head.mp4" ).take ( ).get ( ), bytes, unsized );

	for ( int32_t i = 0; i < pieces; i++ ) {

		listing_piece_mp4 ( film, i, padding, bytes );
		shelf_put ( bench, listing_called ( stock::writer ( ).add ( folder ).add ( "/part00" ).take ( ).get ( ), i + 1, ".m4s" ).get ( ), bytes, unsized );
		shelf_put ( bench, listing_called ( stock::writer ( ).add ( folder ).add ( "/time" ).take ( ).get ( ), i * PACKED_FILMS_TESTS_FRAMES, ".m4s" ).get ( ), bytes, unsized );

	}

}

void tests::listing_sounds_make ( shelf_bench& bench ) {

	coded_film film;
	stock::list < uint8_t > bytes;

	listing_film ( coded_looks [ 0 ], film );
	listing_head ( coded_looks [ 0 ], film, true, bytes );
	shelf_put ( bench, "/sound/head.webm", bytes );

	for ( int32_t i = 0; i < LISTING_TESTS_PIECES; i++ ) {

		listing_piece_webm ( film, i, true, bytes );
		shelf_put ( bench, listing_called ( "/sound/part", i + 1, ".webm" ).get ( ), bytes );

	}

}

void tests::listing_wholes_make ( shelf_bench& bench ) {

	coded_film film;
	stock::list < uint8_t > head;
	stock::list < uint8_t > index;
	stock::list < uint8_t > rest;
	stock::list < uint8_t > bytes;
	stock::list < int32_t > sizes;
	stock::writer ranges;

	listing_film ( coded_looks [ 0 ], film );
	listing_head ( coded_looks [ 0 ], film, false, head );

	for ( int32_t i = 0; i < LISTING_TESTS_PIECES; i++ ) {

		listing_piece_mp4 ( film, i, 0, bytes );
		sizes.push ( bytes.count ( ) );
		rest.add ( bytes.data ( ), bytes.count ( ) );

	}

	listing_index ( sizes, index );
	ranges.add ( "#EXTM3U\n#EXT-X-PLAYLIST-TYPE:VOD\n#EXT-X-MAP:URI=\"whole.mp4\",BYTERANGE=\"" ).number ( head.count ( ) ).add ( "@0\"\n" );

	for ( int32_t i = 0; i < LISTING_TESTS_PIECES; i++ ) {

		ranges.add ( "#EXTINF:0.6,\n#EXT-X-BYTERANGE:" ).number ( sizes [ i ] );

		if ( i == 0 )
			ranges.letter ( '@' ).number ( head.count ( ) + index.count ( ) );

		ranges.add ( "\nwhole.mp4\n" );

	}

	shelf_write ( bench, "/whole/ranges.m3u8", ranges.take ( ) );
	shelf_write ( bench, "/whole/index.mpd", listing_mpd ( stock::writer ( ).add ( "<Period><AdaptationSet mimeType=\"video/mp4\"><Representation id=\"a\" bandwidth=\"1000\" width=\"96\" height=\"80\"><BaseURL>whole.mp4</BaseURL><SegmentBase indexRange=\"" ).number ( head.count ( ) ).letter ( '-' ).number ( head.count ( ) + index.count ( ) - 1 ).add ( "\"><Initialization range=\"0-" ).number ( head.count ( ) - 1 ).add ( "\"/></SegmentBase></Representation></AdaptationSet></Period>" ).take ( ).get ( ) ) );
	bytes = head;
	bytes.add ( index.data ( ), index.count ( ) );
	bytes.add ( rest.data ( ), rest.count ( ) );
	shelf_put ( bench, "/whole/whole.mp4", bytes );
	listing_head ( coded_looks [ 0 ], film, true, head );

	int32_t inside = 0;

	while ( inside + 4 < head.count ( ) && !( head [ inside ] == 0x18 && head [ inside + 1 ] == 0x53 && head [ inside + 2 ] == 0x80 && head [ inside + 3 ] == 0x67 ) )
		inside++;

	stock::list < int32_t > places;

	places.resize ( LISTING_TESTS_PIECES );
	index.clear ( );
	listing_cues ( places, index );
	rest.clear ( );

	for ( int32_t i = 0; i < LISTING_TESTS_PIECES; i++ ) {

		places [ i ] = head.count ( ) + index.count ( ) + rest.count ( ) - inside - 12;
		listing_piece_webm ( film, i, false, bytes );
		rest.add ( bytes.data ( ), bytes.count ( ) );

	}

	index.clear ( );
	listing_cues ( places, index );
	shelf_write ( bench, "/whole/cues.mpd", listing_mpd ( stock::writer ( ).add ( "<Period><AdaptationSet mimeType=\"video/webm\"><Representation id=\"a\" bandwidth=\"1000\" width=\"96\" height=\"80\"><BaseURL>whole.webm</BaseURL><SegmentBase indexRange=\"" ).number ( head.count ( ) ).letter ( '-' ).number ( head.count ( ) + index.count ( ) - 1 ).add ( "\"><Initialization range=\"0-" ).number ( head.count ( ) - 1 ).add ( "\"/></SegmentBase></Representation></AdaptationSet><AdaptationSet mimeType=\"audio/webm\"><SegmentTemplate timescale=\"10\" duration=\"6\" startNumber=\"1\" initialization=\"../sound/head.webm\" media=\"../sound/part$Number$.webm\"/><Representation id=\"s\" bandwidth=\"100\"/></AdaptationSet></Period>" ).take ( ).get ( ) ) );
	bytes = head;
	bytes.add ( index.data ( ), index.count ( ) );
	bytes.add ( rest.data ( ), rest.count ( ) );
	shelf_put ( bench, "/whole/whole.webm", bytes );

}

stock::text tests::listing_mpd ( const char* inside ) {

	return stock::writer ( ).add ( "<?xml version=\"1.0\"?>\n<MPD xmlns=\"urn:mpeg:dash:schema:mpd:2011\" type=\"static\" mediaPresentationDuration=\"PT2.4S\">" ).add ( inside ).add ( "</MPD>\n" ).take ( );

}

stock::text tests::listing_lines ( const char* folder, int32_t pieces ) {

	stock::writer made;

	made.add ( "#EXTM3U\n#EXT-X-VERSION:7\n#EXT-X-MAP:URI=\"" ).add ( folder ).add ( "/head.mp4\"\n" );

	for ( int32_t i = 0; i < pieces; i++ )
		made.add ( "#EXTINF:0.6,\n" ).add ( folder ).add ( "/part00" ).number ( i + 1 ).add ( ".m4s\n" );

	return made.add ( "#EXT-X-ENDLIST\n" ).take ( );

}

void tests::listing_play ( check& report, const shelf_bench& bench, const listing_case& one ) {

	const int32_t order [ 12 ] = { 0, 1, 2, 7, 23, 12, 5, 6, 18, 17, 3, 22 };
	const int64_t starts [ 4 ] = { 0, 60000, 4700, 100000 };
	films::reader from;
	films::frame shown;
	jobs::pool on;
	stock::text why;
	int32_t same = 0;

	on.start ( 2 );

	bool fine = films::reader_open ( from, shelf_address ( bench, one.path ), 0.0, why );

	if ( !report.expect ( fine, fine ? one.name : why.get ( ) ) ) {

		on.stop ( );

		return;

	}

	for ( int32_t which : order )
		same += films::reader_read ( from, which, on, shown, why ) && coded_sum ( shown ) == coded_looks [ 0 ].sums [ which % PACKED_FILMS_TESTS_FRAMES ] ? 1 : 0;

	on.stop ( );
	report.expect ( from.frames == LISTING_TESTS_FRAMES && from.shape.width == 96 && from.shape.height == 80 && stock::abs ( from.length - 2.4 ) < 0.0001 && same == 12, stock::writer ( ).add ( one.name ).add ( ": " ).number ( from.frames ).add ( " frames, " ).fixed ( from.length, 4 ).add ( " s, " ).number ( same ).add ( " of 12 right, in order and out of it" ).take ( ).get ( ) );
	report.expect ( films::reader_at ( from, 1.35 ) == 13 && films::reader_at ( from, 9.0 ) == LISTING_TESTS_FRAMES - 1, "a time finds its frame" );

	if ( !one.heard )
		return;

	float left [ 300 ] = { };
	float right [ 300 ] = { };
	float* planes [ 2 ] = { left, right };
	bool heard = from.channels == 2 && from.sample_rate == PACKED_FILMS_TESTS_RATE;

	for ( int64_t start : starts ) {

		heard = heard && films::reader_sound ( from, start, planes, 300 ) == 300;

		for ( int32_t i = 0; i < 300 && heard; i++ )
			heard = left [ i ] == static_cast < float > ( static_cast < int16_t > ( start + i ) ) / 32768.0f && right [ i ] == static_cast < float > ( -( ( start + i ) % PACKED_FILMS_TESTS_STEP ) ) / 32768.0f;

	}

	report.expect ( heard, stock::writer ( ).add ( one.name ).add ( ": its sound is there from any moment " ).add ( from.unheard ).take ( ).get ( ) );

}

void tests::listing_addresses_are_joined ( check& report ) {

	const char* const pairs [ 19 ] [ 2 ] = { { "g", "http://a/b/c/g" }, { "./g", "http://a/b/c/g" }, { "g/", "http://a/b/c/g/" }, { "/g", "http://a/g" }, { "//g/h", "http://g/h" }, { "?y", "http://a/b/c/d;p?y" }, { "g?y", "http://a/b/c/g?y" }, { "g;x?y", "http://a/b/c/g;x?y" }, { ".", "http://a/b/c/" }, { "./", "http://a/b/c/" }, { "..", "http://a/b/" }, { "../g", "http://a/b/g" }, { "../../g", "http://a/g" }, { "../../../g", "http://a/g" }, { "./g/.", "http://a/b/c/g/" }, { "g/./h", "http://a/b/c/g/h" }, { "g/../h", "http://a/b/c/h" }, { "g?y/../x", "http://a/b/c/g?y/../x" }, { "https://x:81/y", "https://x:81/y" } };

	for ( const char* const* pair : pairs ) {

		stock::text made;

		report.expect ( films::listing_join ( stock::text ( "http://a/b/c/d;p?q" ), stock::text ( pair [ 0 ] ), made ) && made == pair [ 1 ], stock::writer ( ).add ( pair [ 0 ] ).add ( " leads to " ).add ( made ).take ( ).get ( ) );

	}

	stock::text none;

	report.expect ( !films::listing_join ( stock::text ( "http://a/b" ), stock::text ( "ftp://a/b" ), none ), "only to the web" );

}

void tests::listing_lists_are_read ( check& report ) {

	films::listing made;
	stock::text why;
	stock::text lines ( "#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",NAME=\"One, two\",URI=\"one.m3u8\"\n#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",DEFAULT=YES,URI=\"two.m3u8\"\n#EXT-X-STREAM-INF:BANDWIDTH=900000,CODECS=\"vp09.00.10.08,vorbis\",RESOLUTION=640x360,AUDIO=\"a\"\r\nsmall/list.m3u8\r\n#EXT-X-STREAM-INF:BANDWIDTH=2500000,CODECS=\"vp09.00.31.08\",RESOLUTION=1280x720,AUDIO=\"a\"\n/big.m3u8?key=1\n#EXT-X-STREAM-INF:BANDWIDTH=9000000,CODECS=\"avc1.640028\",RESOLUTION=1920x1080\nother.m3u8\n" );

	bool fine = films::m3u8_read ( lines.get ( ), lines.size ( ), stock::text ( "http://a/films/main.m3u8" ), made, why );

	if ( report.expect ( fine && made.sides.count ( ) == 5, "a list of lists is read" ) ) {

		report.expect ( made.sides [ 2 ].list == "http://a/films/small/list.m3u8" && made.sides [ 3 ].list == "http://a/big.m3u8?key=1" && made.sides [ 3 ].width == 1280 && made.sides [ 3 ].rate == 2500000, "with the address, size and rate of each" );
		report.expect ( films::listing_largest ( made, -1 ) == 3 && films::listing_heard ( made, 3 ) == 1, "the largest that can be shown is found, and the usual sound" );
		report.expect ( films::listing_picture ( made, 1000000.0, -1 ) == 2 && films::listing_picture ( made, 3500000.0, -1 ) == 3, "a slow network gets the small one, a fast one the large" );
		report.expect ( films::listing_picture ( made, 3500000.0, 2 ) == 2 && films::listing_picture ( made, 5000000.0, 2 ) == 3 && films::listing_picture ( made, 3500000.0, 3 ) == 3 && films::listing_picture ( made, 2900000.0, 3 ) == 2, "and it does not swing between them" );

	}

	stock::text words = listing_mpd ( "<BaseURL>films/</BaseURL><Period duration=\"PT1M\"><AdaptationSet mimeType=\"video/webm\" codecs=\"vp9\"><SegmentTemplate timescale=\"1000\" startNumber=\"3\" initialization=\"$RepresentationID$/$Bandwidth$.webm\" media=\"$RepresentationID$/$$$Number%05d$-$Time$.webm\"><SegmentTimeline><S t=\"500\" d=\"2000\" r=\"2\"/><S d=\"1500\" r=\"-1\"/></SegmentTimeline></SegmentTemplate><Representation id=\"big\" bandwidth=\"77\" width=\"64\" height=\"32\"><BaseURL>deep/</BaseURL></Representation></AdaptationSet></Period>" );

	made = films::listing ( );
	fine = films::mpd_read ( words.get ( ), words.size ( ), stock::text ( "http://a/b/main.mpd" ), made, why );

	if ( report.expect ( fine && made.sides.count ( ) == 1 && made.sides [ 0 ].pieces.count ( ) > 5, fine ? "a list in DASH's words is read" : why.get ( ) ) ) {

		const films::listing_side& side = made.sides [ 0 ];

		report.expect ( side.heads.count ( ) == 1 && side.heads [ 0 ].address == "http://a/b/films/deep/big/77.webm", side.heads.empty ( ) ? "" : side.heads [ 0 ].address.get ( ) );
		report.expect ( side.pieces [ 0 ].address == "http://a/b/films/deep/big/$00003-500.webm" && side.pieces [ 4 ].address == "http://a/b/films/deep/big/$00007-8000.webm", side.pieces [ 4 ].address.get ( ) );
		report.expect ( stock::abs ( side.pieces.back ( ).start + side.pieces.back ( ).length - 60.0 ) < 1.6, stock::writer ( ).add ( "a line that goes on to the end does, to " ).fixed ( side.pieces.back ( ).start + side.pieces.back ( ).length, 2 ).add ( " s" ).take ( ).get ( ) );

	}

	report.expect ( stock::abs ( films::mpd_length ( "P1DT2H3M4.5S" ) - 93784.5 ) < 0.001 && films::mpd_length ( "2.5" ) <= 0.0, "a length is read the way XML writes it" );

}

void tests::listing_films_play_from_every_list ( check& report ) {

	const listing_case cases [ LISTING_TESTS_CASES ] = { { "/main.m3u8", "HLS that names its lists" }, { "/whole/ranges.m3u8", "HLS in one file" }, { "/groups.m3u8", "HLS whose times start again" }, { "/number.mpd", "DASH by numbers", true }, { "/time.mpd", "DASH by times" }, { "/named.mpd", "DASH by names" }, { "/whole/index.mpd", "DASH with an index in MP4" }, { "/whole/cues.mpd", "DASH with an index in WebM", true }, { "/periods.mpd", "DASH in two periods" } };
	const char* sound = "<AdaptationSet mimeType=\"audio/webm\"><SegmentTemplate timescale=\"10\" duration=\"6\" initialization=\"sound/head.webm\" media=\"sound/part$Number$.webm\"/><Representation id=\"s\" bandwidth=\"100\"/></AdaptationSet>";
	const char* picture = "<AdaptationSet mimeType=\"video/mp4\"><Representation id=\"high\" bandwidth=\"1000\" width=\"96\" height=\"80\">";
	const char* end = "</Representation></AdaptationSet>";
	shelf_bench bench;

	listing_sides_make ( bench, coded_looks [ 0 ], "/high", LISTING_TESTS_PIECES, 0, false );
	listing_sides_make ( bench, coded_looks [ 0 ], "/endless", LISTING_TESTS_PIECES, 0, true );
	listing_sounds_make ( bench );
	listing_wholes_make ( bench );
	shelf_write ( bench, "/main.m3u8", stock::text ( "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=1000,RESOLUTION=96x80,CODECS=\"vp09.00.10.08\"\nhigh.m3u8\n" ) );
	shelf_write ( bench, "/high.m3u8", listing_lines ("endless", LISTING_TESTS_PIECES ) );
	shelf_write ( bench, "/groups.m3u8", stock::text ( "#EXTM3U\n#EXT-X-MAP:URI=\"high/head.mp4\"\n#EXTINF:0.6,\nhigh/part001.m4s\n#EXTINF:0.6,\nhigh/part002.m4s\n#EXT-X-DISCONTINUITY\n#EXTINF:0.6,\nhigh/part001.m4s\n#EXT-X-DISCONTINUITY\n#EXT-X-MAP:URI=\"endless/head.mp4\"\n#EXTINF:0.6,\nendless/part003.m4s\n#EXT-X-ENDLIST\n" ) );
	shelf_write ( bench, "/number.mpd", listing_mpd ( stock::writer ( ).add ( "<Period>" ).add ( picture ).add ( "<SegmentTemplate timescale=\"10\" duration=\"6\" initialization=\"$RepresentationID$/head.mp4\" media=\"$RepresentationID$/part$Number%03d$.m4s\"/>" ).add ( end ).add ( sound ).add ( "</Period>" ).take ( ).get ( ) ) );
	shelf_write ( bench, "/time.mpd", listing_mpd ( stock::writer ( ).add ( "<Period>" ).add ( picture ).add ( "<SegmentTemplate timescale=\"10\" initialization=\"high/head.mp4\" media=\"high/time$Time$.m4s\"><SegmentTimeline><S t=\"0\" d=\"6\" r=\"3\"/></SegmentTimeline></SegmentTemplate>" ).add ( end ).add ( "</Period>" ).take ( ).get ( ) ) );
	shelf_write ( bench, "/named.mpd", listing_mpd ( stock::writer ( ).add ( "<Period>" ).add ( picture ).add ( "<BaseURL>high/</BaseURL><SegmentList timescale=\"10\" duration=\"6\"><Initialization sourceURL=\"head.mp4\"/><SegmentURL media=\"part001.m4s\"/><SegmentURL media=\"part002.m4s\"/><SegmentURL media=\"part003.m4s\"/><SegmentURL media=\"part004.m4s\"/></SegmentList>" ).add ( end ).add ( "</Period>" ).take ( ).get ( ) ) );
	shelf_write ( bench, "/periods.mpd", listing_mpd ( stock::writer ( ).add ( "<Period duration=\"PT1.2S\">" ).add ( picture ).add ( "<SegmentTemplate timescale=\"10\" duration=\"6\" initialization=\"high/head.mp4\" media=\"high/part$Number%03d$.m4s\"/>" ).add ( end ).add ( "</Period><Period>" ).add ( picture ).add ( "<SegmentTemplate timescale=\"10\" duration=\"6\" startNumber=\"3\" presentationTimeOffset=\"12\" initialization=\"high/head.mp4\" media=\"high/part$Number%03d$.m4s\"/>" ).add ( end ).add ( "</Period>" ).take ( ).get ( ) ) );

	if ( !shelf_start ( bench, report ) )
		return;

	for ( const listing_case& one : cases )
		listing_play ( report, bench, one );

}

void tests::listing_films_change_with_the_network ( check& report ) {

	shelf_bench bench;
	coded_look small = coded_looks [ 0 ];
	films::reader from;
	films::reader best;
	films::frame shown;
	jobs::pool on;
	stock::text why;
	int32_t early = 0;
	int32_t later = 0;
	int32_t finest = 0;

	small.width = 48;
	small.height = 40;
	listing_sides_make ( bench, coded_looks [ 0 ], "/high", LISTING_TESTS_LONG, LISTING_TESTS_PADDING, false );
	listing_sides_make ( bench, small, "/low", LISTING_TESTS_LONG, LISTING_TESTS_PADDING, false );
	shelf_write ( bench, "/main.m3u8", stock::text ( "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=5000000,RESOLUTION=96x80,CODECS=\"vp09.00.10.08\"\nhigh.m3u8\n#EXT-X-STREAM-INF:BANDWIDTH=500000,RESOLUTION=48x40,CODECS=\"vp09.00.10.08\"\nlow.m3u8\n" ) );
	shelf_write ( bench, "/high.m3u8", listing_lines ("high", LISTING_TESTS_LONG ) );
	shelf_write ( bench, "/low.m3u8", listing_lines ("low", LISTING_TESTS_LONG ) );

	if ( !shelf_start ( bench, report ) || !on.start ( 2 ) )
		return;

	bool fine = films::reader_open ( from, shelf_address ( bench, "/main.m3u8" ), 0.0, why );

	if ( !report.expect ( fine && from.listed, fine ? "it opens" : why.get ( ) ) ) {

		on.stop ( );

		return;

	}

	report.expect ( from.shape.width == 96 && from.shape.height == 80 && from.listed->side == 1, "it starts small, at the size of the largest" );

	for ( int32_t i = 0; i < 24; i++ ) {

		bool same = films::reader_read ( from, i, on, shown, why ) && coded_sum ( shown ) == coded_looks [ 0 ].sums [ i % PACKED_FILMS_TESTS_FRAMES ];

		early += same && i < 6 ? 1 : 0;
		later += same && i >= 12 ? 1 : 0;

	}

	report.expect ( early == 0 && later == 12 && from.listed->side == 0, stock::writer ( ).add ( "a fast network brings the large pictures, " ).number ( later ).add ( " of 12" ).take ( ).get ( ) );
	bench.slow.store ( 1 );

	for ( int32_t i = 24; i < LISTING_TESTS_LONG * PACKED_FILMS_TESTS_FRAMES; i++ )
		fine = fine && films::reader_read ( from, i, on, shown, why );

	report.expect ( fine && from.listed->side == 1 && from.listed->switches == 2 && shown.shape.width == 96, stock::writer ( ).add ( "a slow one the small ones again, at " ).number ( static_cast < int64_t > ( from.listed->speed / 1000.0 ) ).add ( " kbit a second, part " ).number ( from.listed->piece ).add ( ", missed " ).number ( from.listed->missed ).add ( ", changes " ).number ( from.listed->switches ).take ( ).get ( ) );
	bench.slow.store ( 0 );
	fine = films::reader_open ( best, shelf_address ( bench, "/main.m3u8" ), 0.0, why );
	films::reader_finest ( best );

	for ( int32_t i = 0; i < 12 && fine; i++ )
		finest += films::reader_read ( best, i, on, shown, why ) && coded_sum ( shown ) == coded_looks [ 0 ].sums [ i % PACKED_FILMS_TESTS_FRAMES ] ? 1 : 0;

	report.same ( finest, 12, "a film that is made from it takes the best from its first picture on" );
	on.stop ( );

}

void tests::listing_films_say_why_not ( check& report ) {

	const listing_refusal cases [ 10 ] = {
		{ "/live.m3u8", "#EXTM3U\n#EXT-X-MAP:URI=\"high/head.mp4\"\n#EXTINF:0.6,\nhigh/part001.m4s\n", "it is a live stream" },
		{ "/locked.m3u8", "#EXTM3U\n#EXT-X-KEY:METHOD=AES-128,URI=\"key\"\n#EXTINF:0.6,\nhigh/part001.m4s\n#EXT-X-ENDLIST\n", "its parts are locked" },
		{ "/empty.m3u8", "#EXTM3U\n#EXT-X-ENDLIST\n", "its list names no parts" },
		{ "/length.m3u8", "#EXTM3U\n#EXTINF:-4,\nhigh/part001.m4s\n#EXT-X-ENDLIST\n", "a length that makes no sense" },
		{ "/broadcast.m3u8", "#EXTM3U\n#EXTINF:0.6,\nbroadcast.ts\n#EXT-X-ENDLIST\n", "MPEG-TS" },
		{ "/other.m3u8", "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=9,CODECS=\"avc1.640028\",RESOLUTION=64x64\nhigh.m3u8\n", "H.264" },
		{ "/live.mpd", "<MPD type=\"dynamic\"><Period/></MPD>", "it is a live stream" },
		{ "/locked.mpd", "<MPD mediaPresentationDuration=\"PT2S\"><Period><AdaptationSet mimeType=\"video/mp4\"><ContentProtection schemeIdUri=\"x\"/><Representation id=\"a\" bandwidth=\"5\"><SegmentTemplate duration=\"1\" media=\"$Number$\"/></Representation></AdaptationSet></Period></MPD>", "locked" },
		{ "/broken.mpd", "<MPD mediaPresentationDuration=\"PT2S\"><Period>", "" },
		{ "/page.html", "<html><body>Sign in</body></html>", "it is no film Lathe reads" }
	};
	shelf_bench bench;
	stock::list < uint8_t > parts;

	parts.resize ( 1880 );

	for ( int32_t i = 0; i < parts.count ( ); i += 188 )
		parts [ i ] = 0x47;

	listing_sides_make ( bench, coded_looks [ 0 ], "/high", 1, 0, false );
	shelf_put ( bench, "/broadcast.ts", parts );

	for ( const listing_refusal& one : cases )
		shelf_write ( bench, one.path, stock::text ( one.list ) );

	if ( !shelf_start ( bench, report ) )
		return;

	for ( const listing_refusal& one : cases ) {

		films::reader from;
		stock::text why;

		report.expect ( !films::reader_open ( from, shelf_address ( bench, one.path ), 0.0, why ) && !why.empty ( ) && why.find ( one.why ) >= 0, stock::writer ( ).add ( one.path ).add ( " " ).add ( why ).take ( ).get ( ) );

	}

}

void tests::listing_films_play_on_when_a_part_is_missing ( check& report ) {

	shelf_bench bench;
	films::reader from;
	films::reader best;
	films::frame shown;
	jobs::pool on;
	stock::text why;
	int32_t held = 0;
	int32_t right = 0;

	listing_sides_make ( bench, coded_looks [ 0 ], "/high", LISTING_TESTS_PIECES, 0, false );

	for ( shelf_file& each : bench.files )
		if ( each.path == "/high/part003.m4s" )
			each.path = stock::text ( "/high/gone" );

	shelf_write ( bench, "/film.m3u8", listing_lines ("high", LISTING_TESTS_PIECES ) );

	if ( !shelf_start ( bench, report ) || !on.start ( 2 ) )
		return;

	bool fine = films::reader_open ( from, shelf_address ( bench, "/film.m3u8" ), 0.0, why );

	report.expect ( fine, fine ? "it opens" : why.get ( ) );

	for ( int32_t i = 0; i < LISTING_TESTS_FRAMES && fine; i++ ) {

		bool gone = i / PACKED_FILMS_TESTS_FRAMES == 2;
		bool same = films::reader_read ( from, i, on, shown, why ) && coded_sum ( shown ) == coded_looks [ 0 ].sums [ gone ? PACKED_FILMS_TESTS_FRAMES - 1 : i % PACKED_FILMS_TESTS_FRAMES ];

		held += same && gone ? 1 : 0;
		right += same && !gone ? 1 : 0;

	}

	report.expect ( held == PACKED_FILMS_TESTS_FRAMES && right == LISTING_TESTS_FRAMES - PACKED_FILMS_TESTS_FRAMES, stock::writer ( ).add ( "the last picture stays while a part is missing, " ).number ( held ).add ( " times, and the film goes on after it, " ).number ( right ).add ( " right" ).take ( ).get ( ) );
	fine = films::reader_open ( best, shelf_address ( bench, "/film.m3u8" ), 0.0, why );
	films::reader_finest ( best );
	fine = fine && films::reader_read ( best, 11, on, shown, why ) && !films::reader_read ( best, 12, on, shown, why );
	report.expect ( fine && why.find ( "did not come" ) >= 0, why.get ( ) );
	on.stop ( );

}

void tests::listing_survives_damage ( check& report ) {

	const char* const marks [ 14 ] = { "-1", "9999999999999999999", "0", "\"", "<", ">", "$Number%99999999d$", "$Time$", "@", "=", ",", "PT", "\n", "#EXT-X-MAP:URI=" };
	stock::random_state dice = stock::random_seeded ( 0x115700ull );
	shelf_bench bench;
	coded_film film;
	stock::list < uint8_t > head;
	stock::list < uint8_t > index;
	stock::list < uint8_t > cues;
	stock::list < int32_t > sizes;
	stock::text words [ 4 ];
	int32_t refused = 0;
	int32_t opened = 0;
	bool told = true;

	words [ 0 ] = stock::text ( "#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",URI=\"one.m3u8\"\n#EXT-X-STREAM-INF:BANDWIDTH=900000,CODECS=\"vp09.00.10.08,vorbis\",RESOLUTION=640x360,AUDIO=\"a\"\nlist.m3u8\n" );
	words [ 1 ] = stock::text ( "#EXTM3U\n#EXT-X-MAP:URI=\"whole.mp4\",BYTERANGE=\"700@0\"\n#EXTINF:0.6,\n#EXT-X-BYTERANGE:900@700\nwhole.mp4\n#EXT-X-DISCONTINUITY\n#EXTINF:0.6,\n#EXT-X-BYTERANGE:900\nwhole.mp4\n#EXT-X-ENDLIST\n" );
	words [ 2 ] = listing_mpd ( "<BaseURL>films/</BaseURL><Period duration=\"PT1M\"><AdaptationSet mimeType=\"video/webm\"><SegmentTemplate timescale=\"1000\" startNumber=\"3\" presentationTimeOffset=\"500\" initialization=\"$RepresentationID$.webm\" media=\"$Number%05d$-$Time$.webm\"><SegmentTimeline><S t=\"500\" d=\"2000\" r=\"2\"/><S d=\"1500\" r=\"-1\"/></SegmentTimeline></SegmentTemplate><Representation id=\"big\" bandwidth=\"77\" width=\"64\" height=\"32\"/></AdaptationSet></Period>" );
	words [ 3 ] = listing_mpd ( "<Period><AdaptationSet mimeType=\"video/mp4\"><Representation id=\"a\" bandwidth=\"7\"><BaseURL>a.mp4</BaseURL><SegmentBase indexRange=\"700-900\"><Initialization range=\"0-699\"/></SegmentBase></Representation></AdaptationSet><AdaptationSet mimeType=\"audio/mp4\"><Representation id=\"b\" bandwidth=\"7\"><SegmentList timescale=\"10\" duration=\"6\"><SegmentURL media=\"x\" mediaRange=\"5-90\"/></SegmentList></Representation></AdaptationSet></Period>" );

	for ( int32_t round = 0; round < LISTING_TESTS_ROUNDS; round++ ) {

		const stock::text& whole = words [ round % 4 ];
		stock::list < char > bytes;
		films::listing made;
		stock::text why;

		bytes.add ( whole.get ( ), whole.size ( ) );

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 4 ); k < count; k++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) );
			const char* mark = marks [ stock::random_below ( dice, 14 ) ];

			if ( stock::random_below ( dice, 2 ) == 0 )
				bytes [ at ] = static_cast < char > ( stock::random_next ( dice ) );
			else
				for ( int32_t i = 0; i < stock::length ( mark ) && at + i < bytes.count ( ); i++ )
					bytes [ at + i ] = mark [ i ];

		}

		if ( round % 13 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		bool fine = round % 4 < 2 ? films::m3u8_read ( bytes.data ( ), bytes.count ( ), stock::text ( "http://a/b" ), made, why ) : films::mpd_read ( bytes.data ( ), bytes.count ( ), stock::text ( "http://a/b" ), made, why );

		refused += fine ? 0 : 1;
		told = told && ( fine || !why.empty ( ) );

		for ( int32_t i = 0; fine && i < made.sides.count ( ); i++ )
			for ( const films::listing_piece& one : made.sides [ i ].pieces )
				told = told && one.from >= 0 && one.size <= LISTING_PIECE_MOST && one.start + one.length >= 0.0 && one.start <= LISTING_TIME_MOST * 2.0 && one.length >= 0.0;

	}

	report.expect ( told && refused > LISTING_TESTS_ROUNDS / 20, stock::writer ( ).add ( "damaged lists are refused with a reason or read as far as they make sense, " ).number ( refused ).add ( " of " ).number ( LISTING_TESTS_ROUNDS ).add ( " refused" ).take ( ).get ( ) );
	listing_film ( coded_looks [ 0 ], film );

	for ( int32_t i = 0; i < LISTING_TESTS_PIECES; i++ )
		sizes.push ( 1000 + i );

	listing_index ( sizes, index );
	listing_cues ( sizes, cues );
	listing_head ( coded_looks [ 0 ], film, true, head );

	for ( int32_t round = 0; round < LISTING_TESTS_ROUNDS; round++ ) {

		stock::list < uint8_t > bytes = round % 2 == 0 ? index : cues;
		stock::list < films::listing_piece > made;
		films::listing_piece from;

		from.size = bytes.count ( );
		from.index = true;

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 4 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 7 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		if ( !films::marks_read ( bytes, head, from, made ) )
			continue;

		for ( const films::listing_piece& one : made )
			told = told && one.from >= 0 && one.length >= 0.0;

	}

	report.expect ( told, "and so are damaged indexes" );
	listing_sides_make ( bench, coded_looks [ 0 ], "/high", 2, 0, false );

	for ( int32_t i = 0; i < LISTING_TESTS_BROKEN; i++ ) {

		stock::text folder = listing_called ( "/broken", i, "" );

		for ( int32_t k = 0; k < 5; k++ ) {

			if ( k == 2 || k == 4 )
				continue;

			stock::list < uint8_t > bytes = bench.files [ k ].bytes;
			uint32_t near = static_cast < uint32_t > ( stock::min ( bytes.count ( ), i % 3 == 0 ? bytes.count ( ) : 400 ) );

			for ( int32_t each = 0; each < 3 && ( k > 0 || i % 2 == 0 ); each++ )
				bytes [ static_cast < int32_t > ( stock::random_below ( dice, near ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

			shelf_put ( bench, stock::writer ( ).add ( folder ).add ( bench.files [ k ].path.get ( ) + 5 ).take ( ).get ( ), bytes );

		}

		shelf_write ( bench, stock::writer ( ).add ( folder ).add ( ".m3u8" ).take ( ).get ( ), listing_lines (folder.get ( ) + 1, 2 ) );

	}

	if ( !shelf_start ( bench, report ) )
		return;

	for ( int32_t i = 0; i < LISTING_TESTS_BROKEN; i++ ) {

		films::reader from;
		films::frame one;
		jobs::pool on;
		stock::text why;
		bool fine = on.start ( 1 ) && films::reader_open ( from, shelf_address ( bench, listing_called ( "/broken", i, ".m3u8" ).get ( ) ), 0.0, why );

		for ( int32_t k = 0; fine && k < stock::min ( from.frames, 12 ); k++ )
			films::reader_read ( from, k, on, one, why );

		on.stop ( );
		opened += fine ? 1 : 0;
		told = told && ( fine || !why.empty ( ) );

	}

	report.expect ( told && opened > 0, stock::writer ( ).add ( "damaged parts are left out, " ).number ( opened ).add ( " of " ).number ( LISTING_TESTS_BROKEN ).add ( " films still open" ).take ( ).get ( ) );

}

void tests::listing_smaller_pictures_grow_smoothly ( check& report ) {

	films::raw_picture from;
	films::frame_plane to;
	double worst = 0.0;

	from.width = 7;
	from.height = 5;
	from.depth = 10;
	from.across = 0;
	from.down = 0;
	from.strides [ 0 ] = 7;

	for ( int32_t i = 0; i < 35; i++ )
		from.planes [ 0 ].push ( static_cast < uint16_t > ( i * 211 % 1000 ) );

	to.width = 23;
	to.height = 12;
	to.bytes.resize ( 23 * 12 );
	films::coded_plane ( from, 0, to );

	for ( int32_t y = 0; y < 12; y++ ) {

		for ( int32_t x = 0; x < 23; x++ ) {

			double across = stock::clamp ( ( x + 0.5 ) * 7.0 / 23.0 - 0.5, 0.0, 6.0 );
			double down = stock::clamp ( ( y + 0.5 ) * 5.0 / 12.0 - 0.5, 0.0, 4.0 );
			int32_t left = static_cast < int32_t > ( across );
			int32_t top = static_cast < int32_t > ( down );
			int32_t right = stock::min ( left + 1, 6 );
			int32_t low = stock::min ( top + 1, 4 );
			const uint16_t* all = from.planes [ 0 ].data ( );
			double above = all [ top * 7 + left ] * ( 1.0 - across + left ) + all [ top * 7 + right ] * ( across - left );
			double below = all [ low * 7 + left ] * ( 1.0 - across + left ) + all [ low * 7 + right ] * ( across - left );
			double wanted = ( above * ( 1.0 - down + top ) + below * ( down - top ) ) / 4.0;

			worst = stock::max ( worst, stock::abs ( wanted - to.bytes [ y * 23 + x ] ) );

		}

	}

	report.expect ( worst < 2.0, stock::writer ( ).add ( "between two points lies what is between them, off by " ).fixed ( worst, 3 ).take ( ).get ( ) );

}

void tests::listing_tests ( suite& into ) {

	into.add ( "listing_addresses_are_joined", listing_addresses_are_joined );
	into.add ( "listing_lists_are_read", listing_lists_are_read );
	into.add ( "listing_films_play_from_every_list", listing_films_play_from_every_list );
	into.add ( "listing_films_change_with_the_network", listing_films_change_with_the_network );
	into.add ( "listing_films_say_why_not", listing_films_say_why_not );
	into.add ( "listing_films_play_on_when_a_part_is_missing", listing_films_play_on_when_a_part_is_missing );
	into.add ( "listing_survives_damage", listing_survives_damage );
	into.add ( "listing_smaller_pictures_grow_smoothly", listing_smaller_pictures_grow_smoothly );

}