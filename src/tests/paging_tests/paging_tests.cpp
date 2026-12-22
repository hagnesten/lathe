#include "tests/paging_tests/paging_tests.h"
#include "image/jpeg/jpeg.h"
#include "image/jpeg_writing/jpeg_writing.h"
#include "os/time/clock/clock.h"
#include "play/hearing/hearing.h"
#include "stock/codecs/hex/hex.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

tests::page_guest::~page_guest ( ) {

	os::tcp_close ( link );

}

bool tests::page_call ( net::visit_desk& of, page_guest& guest ) {

	os::net_address at;

	if ( os::tcp_local ( of.door, at ) != os::socket_error::NONE || os::tcp_connect ( guest.link, at ) != os::socket_error::NONE )
		return false;

	for ( int32_t i = 0; i < PAGING_TEST_TURNS && guest.link.state == os::tcp_state::CONNECTING; i++ ) {

		os::tcp_connected ( guest.link );
		os::clock_rest ( 1000000 );

	}

	return guest.link.state == os::tcp_state::OPEN;

}

bool tests::page_say ( page_guest& guest, const void* bytes, int32_t size ) {

	int32_t sent = 0;

	return os::tcp_send ( guest.link, bytes, size, sent ) == os::socket_error::NONE && sent == size;

}

bool tests::page_words ( page_guest& guest, const stock::text& words ) {

	const uint8_t mask [ 4 ] = { 0x37, 0xFA, 0x21, 0x3D };
	stock::list < uint8_t > out;

	net::chatter_frame ( net::chatter_kind::WORDS, reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ), mask, out );

	return page_say ( guest, out.data ( ), out.count ( ) );

}

void tests::page_hear ( net::visit_desk& of, page_guest& guest, int32_t least, int64_t now ) {

	uint8_t bytes [ 4096 ];
	int32_t size = 0;

	for ( int32_t i = 0; i < PAGING_TEST_TURNS && !guest.ended && guest.got.count ( ) < least; i++ ) {

		net::visits_update ( of, now );

		os::socket_error state = os::tcp_receive ( guest.link, bytes, sizeof ( bytes ), size );

		if ( state == os::socket_error::NONE )
			guest.got.add ( bytes, size );
		else if ( state == os::socket_error::EMPTY )
			os::clock_rest ( 1000000 );
		else
			guest.ended = true;

	}

}

bool tests::page_enter ( net::visit_desk& of, page_guest& guest ) {

	stock::text asked ( "GET /play HTTP/1.1\r\nHost: here\r\nUpgrade: websocket\r\nsec-websocket-key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n" );
	stock::text wanted ( "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n" );

	if ( !page_call ( of, guest ) || !page_say ( guest, asked.get ( ), asked.size ( ) ) )
		return false;

	page_hear ( of, guest, wanted.size ( ), 0 );

	bool fine = guest.got.count ( ) == wanted.size ( ) && stock::bytes_equal ( guest.got.data ( ), wanted.get ( ), wanted.size ( ) );

	guest.got.clear ( );

	return fine;

}

stock::text tests::page_answer ( net::visit_desk& of, const stock::text& asked ) {

	page_guest guest;

	if ( !page_call ( of, guest ) || !page_say ( guest, asked.get ( ), asked.size ( ) ) )
		return stock::text ( );

	page_hear ( of, guest, 0x7FFFFFFF, 0 );

	return stock::text ( reinterpret_cast < const char* > ( guest.got.data ( ) ), guest.got.count ( ) );

}

void tests::a_page_is_served_and_its_key_opens_the_game ( check& report ) {

	net::visit_desk desk;
	stock::text why;
	page_guest guest;

	if ( !report.expect ( net::visits_open ( desk, os::address_loopback ( os::address_family::V4, 0 ), stock::text ( "<p>the page</p>" ), why ) && desk.key.size ( ) == 32, "a page opens on a free port with a key of 16 bytes" ) )
		return;

	stock::text page = page_answer ( desk, stock::text ( "GET / HTTP/1.1\r\nHost: here\r\n\r\n" ) );

	report.expect ( page.starts ( "HTTP/1.1 200 OK\r\n" ) && page.find ( "\r\nContent-Length: 15\r\n" ) > 0 && page.ends ( "\r\n\r\n<p>the page</p>" ), "the page comes whole and the connection ends" );
	report.expect ( page.find ( desk.key.get ( ) ) < 0, "without the key" );
	report.expect ( page_answer ( desk, stock::text ( "GET /../secrets HTTP/1.1\r\n\r\n" ) ).starts ( "HTTP/1.1 404 " ), "nothing else is there" );
	report.expect ( page_answer ( desk, stock::text ( "GET /play HTTP/1.1\r\n\r\n" ) ).starts ( "HTTP/1.1 400 " ), "and the game's own address wants a socket" );

	if ( !report.expect ( page_enter ( desk, guest ), "which opens with the answer RFC 6455 gives for its key" ) )
		return;

	report.expect ( desk.visits.count ( ) == 1 && desk.visits [ 0 ]->step == net::visit_step::KNOCKING, "it is not let in yet" );
	page_words ( guest, stock::writer ( ).add ( "open " ).add ( desk.key ).take ( ) );

	for ( int32_t i = 0; i < PAGING_TEST_TURNS && desk.visits.count ( ) == 1 && desk.visits [ 0 ]->step == net::visit_step::KNOCKING; i++ ) {

		net::visits_update ( desk, 0 );
		os::clock_rest ( 1000000 );

	}

	if ( !report.expect ( desk.visits.count ( ) == 1 && desk.visits [ 0 ]->step == net::visit_step::WELCOME, "the key lets it in" ) )
		return;

	net::visits_words ( *desk.visits [ 0 ], "hi" );
	page_hear ( desk, guest, 4, VISITS_PATIENCE * 100 );
	report.same ( stock::hex_write ( guest.got.data ( ), guest.got.count ( ) ), "81026869", "what it is told is not masked, and it may stay" );

}

void tests::a_page_turns_away_whoever_breaks_its_rules ( check& report ) {

	net::visit_desk desk;
	stock::text why;
	page_guest wrong;
	page_guest bare;
	page_guest silent;
	page_guest crowd [ VISITS_MOST + 1 ];
	stock::writer long_one;
	const uint8_t unmasked [ 4 ] = { 0x81, 0x02, 'h', 'i' };

	net::visits_open ( desk, os::address_loopback ( os::address_family::V4, 0 ), stock::text ( "page" ), why );
	long_one.add ( "GET / HTTP/1.1\r\n" );

	for ( int32_t i = 0; i < VISITS_HEAD_MOST; i++ )
		long_one.letter ( 'a' );

	report.expect ( page_answer ( desk, long_one.take ( ) ).starts ( "HTTP/1.1 431 " ), "a request without an end is refused after 8 KB" );
	report.expect ( page_enter ( desk, wrong ) && page_words ( wrong, stock::text ( "open 00000000000000000000000000000000" ) ), "one comes with a wrong key" );
	page_hear ( desk, wrong, 4, 0 );
	report.same ( stock::hex_write ( wrong.got.data ( ), wrong.got.count ( ) ), "880203ea", "and is told 1002, that it broke the rules" );
	report.expect ( page_enter ( desk, bare ) && page_say ( bare, unmasked, 4 ), "one sends without a mask" );
	page_hear ( desk, bare, 4, 0 );
	report.same ( stock::hex_write ( bare.got.data ( ), bare.got.count ( ) ), "880203ea", "and is told the same" );
	page_hear ( desk, wrong, 0x7FFFFFFF, VISITS_PATIENCE );
	page_hear ( desk, bare, 0x7FFFFFFF, VISITS_PATIENCE );
	report.expect ( wrong.ended && bare.ended && desk.visits.empty ( ), "both are gone" );
	report.expect ( page_call ( desk, silent ), "one says nothing" );

	for ( int32_t i = 0; i < PAGING_TEST_TURNS && desk.visits.empty ( ); i++ )
		net::visits_update ( desk, VISITS_PATIENCE * 2 );

	net::visits_update ( desk, VISITS_PATIENCE * 3 - 1 );
	report.expect ( desk.visits.count ( ) == 1, "it has five seconds" );
	page_hear ( desk, silent, 0x7FFFFFFF, VISITS_PATIENCE * 3 );
	report.expect ( silent.ended && desk.visits.empty ( ), "and no more" );

	for ( page_guest& one : crowd )
		page_call ( desk, one );

	page_hear ( desk, crowd [ VISITS_MOST ], 0x7FFFFFFF, 0 );
	report.expect ( crowd [ VISITS_MOST ].ended && desk.visits.count ( ) == VISITS_MOST, "eight may come at once, and the ninth is sent away" );

}

void tests::what_a_page_sends_becomes_input ( check& report ) {

	ship::game_manifest game;
	os::event got;
	const char* refused [ ] = { "", " ", "down", "down ", "down KeyAA", "up None", "at 5", "at 5 6 7", "at 5,6", "turn nan 1", "turn 1 inf", "turn 1e30 1", "press", "press 5", "press -1", "release x", "wheel", "text", "text ", "text abcde", "open 1", "sudo 1" };
	stock::random_state dice = stock::random_seeded ( 90210 );
	const char* starts [ 9 ] = { "down ", "up ", "text ", "at ", "turn ", "press ", "release ", "wheel ", "" };
	int32_t wild = 0;

	os::events_begin ( );
	report.expect ( program::paging_read ( stock::text ( "down KeyW" ), game, got ) && got.kind == os::event_kind::KEY_DOWN && got.pressed == os::key::W, "a key goes down" );
	report.expect ( program::paging_read ( stock::text ( "up ArrowUp" ), game, got ) && got.kind == os::event_kind::KEY_UP && got.pressed == os::key::UP, "a key comes up" );
	report.expect ( program::paging_key ( stock::text ( "Digit0" ) ) == os::key::DIGIT_0 && program::paging_key ( stock::text ( "F24" ) ) == os::key::F24 && program::paging_key ( stock::text ( "Numpad0" ) ) == os::key::NUMPAD_0 && program::paging_key ( stock::text ( "ControlLeft" ) ) == os::key::CONTROL_LEFT && program::paging_key ( stock::text ( "MetaRight" ) ) == os::key::META_RIGHT, "keys are named as browsers name them" );
	report.expect ( program::paging_read ( stock::text ( "at 640 9000" ), game, got ) && got.kind == os::event_kind::MOUSE_MOVED && got.x == 640 && got.y == 719, "the pointer stays inside the picture" );
	report.expect ( program::paging_read ( stock::text ( "turn -3.5 2" ), game, got ) && got.kind == os::event_kind::MOUSE_MOTION && got.delta_x == -3.5f && got.delta_y == 2.0f, "the mouse moves by parts" );
	report.expect ( program::paging_read ( stock::text ( "press 2" ), game, got ) && got.kind == os::event_kind::MOUSE_DOWN && got.button == os::mouse_button::RIGHT, "a browser's button 2 is the right one" );
	got = os::event ( );
	report.expect ( program::paging_read ( stock::text ( "text \xC3\xA9" ), game, got ) && stock::equal ( os::event_text ( got ), "\xC3\xA9" ), "a letter comes through as it was typed" );

	for ( const char* one : refused )
		report.expect ( !program::paging_read ( stock::text ( one ), game, got ), one );

	for ( int32_t round = 0; round < 20000; round++ ) {

		stock::writer made;
		os::event read;

		made.add ( starts [ stock::random_below ( dice, 9 ) ] );

		for ( uint32_t left = stock::random_below ( dice, 12 ); left > 0; left-- )
			made.letter ( static_cast < char > ( stock::random_below ( dice, 256 ) ) );

		if ( program::paging_read ( made.take ( ), game, read ) )
			wild += read.x < 0 || read.x >= game.width || read.y < 0 || read.y >= game.height || !( stock::abs ( read.delta_x ) <= PAGING_TURN_MOST ) || !( stock::abs ( read.delta_y ) <= PAGING_TURN_MOST ) || read.pressed >= os::key::COUNT || read.button >= os::mouse_button::COUNT ? 1 : 0;

	}

	os::events_end ( );
	report.same ( wild, 0, "20,000 damaged messages give nothing out of range" );

}

void tests::the_oldest_page_plays_and_the_rest_watch ( check& report ) {

	program::paging* made = stock::create < program::paging > ( stock::memory_tag::NET );
	ship::player_state* state = stock::create < ship::player_state > ( stock::memory_tag::WORLD );
	page_guest guests [ 2 ];
	stock::text why;

	state->online.alone = &state->play;

	program::running_turn turn ( *state, false );

	os::events_begin ( );
	net::visits_open ( made->desk, os::address_loopback ( os::address_family::V4, 0 ), stock::text ( "page" ), why );

	for ( page_guest& one : guests ) {

		page_enter ( made->desk, one );
		page_words ( one, stock::writer ( ).add ( "open " ).add ( made->desk.key ).take ( ) );
		page_words ( one, stock::text ( &one == guests ? "down KeyW" : "down KeyS" ) );

		for ( int32_t i = 0; i < PAGING_TEST_TURNS && one.got.count ( ) < ( &one == guests ? 9 : 10 ); i++ ) {

			program::paging_visits ( *made, turn, 0 );
			page_hear ( made->desk, one, 1, 0 );

		}

	}

	report.expect ( guests [ 0 ].got.count ( ) == 9 && stock::bytes_equal ( guests [ 0 ].got.data ( ) + 2, "playing", 7 ), "the first page is told that it plays" );
	report.expect ( guests [ 1 ].got.count ( ) == 10 && stock::bytes_equal ( guests [ 1 ].got.data ( ) + 2, "watching", 8 ), "the second that it watches" );
	report.expect ( turn.held.keys [ static_cast < int32_t > ( os::key::W ) ] && !turn.held.keys [ static_cast < int32_t > ( os::key::S ) ], "only the first one's key is held" );
	guests [ 1 ].got.clear ( );
	os::tcp_close ( guests [ 0 ].link );

	for ( int32_t i = 0; i < PAGING_TEST_TURNS && guests [ 1 ].got.count ( ) < 9; i++ ) {

		program::paging_visits ( *made, turn, 0 );
		page_hear ( made->desk, guests [ 1 ], 1, 0 );

	}

	report.expect ( guests [ 1 ].got.count ( ) == 9 && stock::bytes_equal ( guests [ 1 ].got.data ( ) + 2, "playing", 7 ), "when the first leaves, the second plays" );
	report.expect ( !turn.held.keys [ static_cast < int32_t > ( os::key::W ) ], "and the key the first held is let go" );

	stock::list < uint8_t > picture;

	picture.resize ( 10 );
	report.expect ( program::paging_waits ( *made ), "a page that has seen everything waits for a picture" );
	program::paging_picture ( *made, picture );
	program::paging_picture ( *made, picture );
	report.expect ( !program::paging_waits ( *made ), "with two on their way it does not" );
	program::paging_picture ( *made, picture );
	report.same ( made->quality, PAGING_QUALITY - PAGING_QUALITY_STEP, "and a third in that time makes the pictures coarser" );
	page_words ( guests [ 1 ], stock::text ( "seen 3" ) );
	page_words ( guests [ 1 ], stock::text ( "seen 1" ) );

	for ( int32_t i = 0; i < PAGING_TEST_TURNS && !program::paging_waits ( *made ); i++ ) {

		program::paging_visits ( *made, turn, 0 );
		os::clock_rest ( 1000000 );

	}

	report.expect ( made->player && made->player->seen == 1, "a page cannot say it saw what it was not sent" );
	os::events_end ( );
	stock::destroy ( made );
	stock::destroy ( state );

}

void tests::a_written_jpeg_reads_back_close ( check& report ) {

	jobs::pool workers;
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > bytes;
	image::picture read;
	int64_t off = 0;
	int32_t worst = 0;

	workers.start ( 2 );
	pixels.fill ( 16 * 16 * 4, 128 );
	report.expect ( image::jpeg_write ( pixels.data ( ), 16, 16, 80, workers, bytes ), "a picture is written" );
	report.expect ( bytes.count ( ) > 6 && stock::hex_write ( bytes.data ( ) + bytes.count ( ) - 6, 6 ) == "28a28a00ffd9", "middle gray is four times 00 1010 and twice 00 00, the codes of tables K.3 to K.6 for no change and nothing more" );
	pixels.clear ( );

	for ( int32_t y = 0; y < 37; y++ ) {

		for ( int32_t x = 0; x < 150; x++ ) {

			pixels.push ( static_cast < uint8_t > ( x * 255 / 149 ) );
			pixels.push ( static_cast < uint8_t > ( y * 255 / 36 ) );
			pixels.push ( static_cast < uint8_t > ( 255 - x * 255 / 149 ) );
			pixels.push ( 255 );

		}

	}

	image::jpeg_write ( pixels.data ( ), 150, 37, 90, workers, bytes );

	if ( !report.expect ( image::jpeg_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK && read.width == 150 && read.height == 37, "a picture whose sides are no multiple of 16 is read back at its size" ) ) {

		workers.stop ( );

		return;

	}

	for ( int32_t y = 0; y < 37; y++ ) {

		for ( int32_t x = 0; x < 150 * 3; x++ ) {

			int32_t apart = stock::abs ( read.row ( y ) [ x ] - pixels [ y * 600 + x / 3 * 4 + x % 3 ] );

			off += apart;
			worst = stock::max ( worst, apart );

		}

	}

	report.expect ( off < 37 * 150 * 3 * 3 && worst < 24, stock::text ( stock::writer ( ).add ( "slow changes of color come back within 3 of 255 on average: " ).number ( off ).add ( " over 16650 values, at most " ).number ( worst ).get ( ) ).get ( ) );

	int32_t fine = bytes.count ( );
	stock::random_state dice = stock::random_seeded ( 77 );

	for ( uint8_t& one : pixels )
		one = static_cast < uint8_t > ( stock::random_below ( dice, 256 ) );

	image::jpeg_write ( pixels.data ( ), 150, 37, 100, workers, bytes );
	report.expect ( bytes.count ( ) > fine && image::jpeg_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK && read.width == 150, "noise at the finest setting, which needs the longest codes, is still read" );
	report.expect ( !image::jpeg_write ( pixels.data ( ), 0, 37, 90, workers, bytes ) && bytes.empty ( ), "a picture without a width is not written" );
	workers.stop ( );

}

void tests::sound_nobody_plays_is_kept_for_the_page ( check& report ) {

	play::hearing_state heard;

	if ( !report.expect ( play::hearing_start ( heard, false ), "a game starts without a sound device" ) )
		return;

	int32_t channels = heard.mixer.settings.channels;

	play::hearing_pass ( heard, 1.0 / 64.0 );
	play::hearing_pass ( heard, 1.0 / 64.0 );
	report.same ( heard.unheard.count ( ), 750 * channels, "one tick at 64 a second is 750 frames of 48,000, and only the last is held" );
	heard.unheard.clear ( );
	heard.keeping = true;
	play::hearing_pass ( heard, 1.0 / 64.0 );
	play::hearing_pass ( heard, 1.0 / 64.0 );
	report.same ( heard.unheard.count ( ), 1500 * channels, "kept for a page, two ticks are 1500" );

	for ( int32_t i = 0; i < 640; i++ )
		play::hearing_pass ( heard, 1.0 / 64.0 );

	report.expect ( heard.unheard.count ( ) <= 24750 * channels, "and never more than half a second and one tick" );

}

void tests::paging_tests ( suite& into ) {

	into.add ( "a_page_is_served_and_its_key_opens_the_game", a_page_is_served_and_its_key_opens_the_game );
	into.add ( "a_page_turns_away_whoever_breaks_its_rules", a_page_turns_away_whoever_breaks_its_rules );
	into.add ( "what_a_page_sends_becomes_input", what_a_page_sends_becomes_input );
	into.add ( "the_oldest_page_plays_and_the_rest_watch", the_oldest_page_plays_and_the_rest_watch );
	into.add ( "a_written_jpeg_reads_back_close", a_written_jpeg_reads_back_close );
	into.add ( "sound_nobody_plays_is_kept_for_the_page", sound_nobody_plays_is_kept_for_the_page );

}