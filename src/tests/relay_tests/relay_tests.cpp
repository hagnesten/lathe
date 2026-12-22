#include "tests/relay_tests/relay_tests.h"
#include "program/relaying/relaying.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

constinit stock::random_state relay_luck;

bool tests::relay_entropy ( void* into, int64_t size ) {

	for ( int64_t i = 0; i < size; i++ )
		static_cast < uint8_t* > ( into ) [ i ] = static_cast < uint8_t > ( stock::random_next ( relay_luck ) >> 24 );

	return true;

}

os::net_address tests::relay_home ( int32_t which ) {

	os::net_address made;

	made.family = os::address_family::V4;
	made.bytes [ 0 ] = 10;
	made.bytes [ 2 ] = static_cast < uint8_t > ( which >> 8 );
	made.bytes [ 3 ] = static_cast < uint8_t > ( which );
	made.port = 5000;

	return made;

}

bool tests::relay_open ( relay_bench& bench, bool hidden ) {

	net::relay_settings settings;
	net::link_settings linking;
	stock::text why;

	relay_luck = stock::random_seeded ( 77, 1 );
	settings.entropy = relay_entropy;
	linking.seed = 31;

	if ( !net::rooms_start ( bench.relay, settings, why ) || !net::wire_open_hub ( bench.post, bench.hub ) || !net::endpoint_open_hub ( bench.host, linking, bench.hub, why ) )
		return false;

	bench.hub.boxes [ 1 ].guarded = true;
	net::endpoint_serve ( bench.host );

	if ( !net::endpoint_offer ( bench.host, bench.post.address, hidden, stock::text ( ), bench.now, why ) )
		return false;

	relay_play ( bench, 0.5 );

	linking.seed = 32;
	linking.code = stock::text ( bench.host.wire.through.code );

	if ( bench.host.wire.through.state != net::route_state::OPEN || !net::endpoint_open_hub ( bench.guest, linking, bench.hub, why ) )
		return false;

	bench.hub.boxes [ 2 ].guarded = true;

	return net::endpoint_connect ( bench.guest, bench.post.address, bench.now, why );

}

void tests::relay_play ( relay_bench& bench, double seconds ) {

	uint8_t room [ 2048 ] = { };
	int32_t got = 0;
	os::net_address from;

	for ( int64_t until = bench.now + static_cast < int64_t > ( seconds * 1.0e9 ); bench.now < until; bench.now += RELAY_TEST_STEP ) {

		stock::list < net::relay_sent > out;

		net::endpoint_update ( bench.host, bench.now );
		net::endpoint_update ( bench.guest, bench.now );

		while ( net::wire_receive ( bench.post, room, 2048, got, from ) )
			net::rooms_take ( bench.relay, room, got, from, bench.now, out );

		net::rooms_update ( bench.relay, bench.now, out );

		for ( const net::relay_sent& one : out )
			net::wire_send ( bench.post, one.to, one.bytes.data ( ), one.bytes.count ( ) );

	}

}

bool tests::relay_talk ( relay_bench& bench, const char* words ) {

	net::delivered heard [ 2 ];
	int32_t size = stock::length ( words );

	net::endpoint_send ( bench.host, 0, net::channel::RELIABLE, words, size );
	net::endpoint_send ( bench.guest, 0, net::channel::RELIABLE, words, size );
	relay_play ( bench, 0.5 );

	bool both = net::endpoint_receive ( bench.host, 0, heard [ 0 ] );

	both = net::endpoint_receive ( bench.guest, 0, heard [ 1 ] ) && both;

	return both && heard [ 0 ].bytes.count ( ) == size && heard [ 1 ].bytes.count ( ) == size && stock::bytes_equal ( heard [ 0 ].bytes.data ( ), words, size ) && stock::bytes_equal ( heard [ 1 ].bytes.data ( ), words, size );

}

void tests::relay_street_pass ( relay_street& street, const stock::list < net::relay_sent >& sent, const os::net_address& from ) {

	for ( const net::relay_sent& one : sent ) {

		stock::list < net::relay_sent > answers;
		os::net_address seen = from;
		int32_t size = one.bytes.count ( );
		bool relayed = os::address_same ( one.to, street.at );

		if ( relayed )
			net::rooms_take ( street.relay, one.bytes.data ( ), size, from, street.now, answers );

		for ( int32_t i = 0; i < 2 && !relayed; i++ ) {

			stock::list < uint8_t > bytes = one.bytes;

			if ( !os::address_same ( one.to, street.homes [ i ] ) || ( !street.open && !os::address_same ( from, street.at ) ) )
				continue;

			if ( net::routes_take ( street.ways [ i ], bytes.data ( ), size, seen, answers ) && net::routes_number ( seen ) >= 0 ) {

				bytes.resize ( size );
				street.got [ i ] = bytes;

			}

		}

		if ( !answers.empty ( ) )
			relay_street_pass ( street, answers, one.to );

	}

}

void tests::relay_street_play ( relay_street& street, double seconds ) {

	for ( int64_t until = street.now + static_cast < int64_t > ( seconds * 1.0e9 ); street.now < until; street.now += RELAY_TEST_STEP ) {

		stock::list < net::relay_sent > told;

		net::rooms_update ( street.relay, street.now, told );
		relay_street_pass ( street, told, street.at );

		for ( int32_t i = 0; i < 2; i++ ) {

			stock::list < net::relay_sent > sent;

			net::routes_update ( street.ways [ i ], street.now, sent );
			relay_street_pass ( street, sent, street.homes [ i ] );

		}

	}

}

bool tests::relay_street_say ( relay_street& street, int32_t from, const char* words ) {

	stock::list < net::relay_sent > sent;
	net::relay_sent made;
	int32_t size = stock::length ( words ) + 1;

	street.got [ 1 - from ].clear ( );

	if ( !net::routes_send ( street.ways [ from ], net::routes_address ( from == 0 ? street.ways [ 1 ].number : 0 ), reinterpret_cast < const uint8_t* > ( words ), size, made ) )
		return false;

	sent.push ( made );
	relay_street_pass ( street, sent, street.homes [ from ] );

	return street.got [ 1 - from ].count ( ) == size && stock::bytes_equal ( street.got [ 1 - from ].data ( ), words, size );

}

net::note tests::relay_answer ( net::relay& of, const net::note& asked, const os::net_address& from, int64_t now ) {

	stock::list < uint8_t > bytes;
	stock::list < net::relay_sent > out;
	net::note answer;

	net::notes_write ( asked, bytes );
	net::rooms_take ( of, bytes.data ( ), bytes.count ( ), from, now, out );

	if ( !out.empty ( ) )
		net::notes_read ( out [ 0 ].bytes.data ( ), out [ 0 ].bytes.count ( ), answer );

	return answer;

}

net::note tests::relay_asked ( net::relay& of, net::note asked, const os::net_address& from, int64_t now ) {

	asked.kind = net::note_kind::ASK;

	net::note first = relay_answer ( of, asked, from, now );

	stock::bytes_copy ( asked.check, first.check, NOTES_SECRET_BYTES );

	return relay_answer ( of, asked, from, now );

}

void tests::players_meet_by_a_code_and_then_talk_straight ( check& report ) {

	relay_bench bench;

	if ( !report.expect ( relay_open ( bench, false ), "a host behind a router gets a code from the relay, and a guest behind another asks with it" ) )
		return;

	relay_play ( bench, 0.3 );
	report.expect ( net::endpoint_connected ( bench.guest, 0 ) && net::endpoint_count ( bench.host ) == 1, "the guest is connected" );
	report.same ( net::routes_number ( bench.host.links [ 0 ].peer ), 1, "and the host knows it by its number, whichever way its first packet came" );
	report.expect ( relay_talk ( bench, "hello" ), "and both hear each other" );
	relay_play ( bench, 1.0 );
	report.expect ( net::routes_straight ( bench.host.wire.through, 1 ) && net::routes_straight ( bench.guest.wire.through, 0 ), "within two seconds each has found the other through its router" );

	int64_t carried = bench.relay.counters.carried;

	report.expect ( relay_talk ( bench, "straight" ), "they hear each other that way" );
	report.same ( bench.relay.counters.carried, carried, "and the relay carries nothing more" );

	net::endpoint_close ( bench.guest, bench.now );
	relay_play ( bench, 0.1 );
	report.expect ( net::rooms_guests ( bench.relay ) == 0 && net::rooms_count ( bench.relay ) == 1, "a guest that closes frees its place" );
	net::endpoint_close ( bench.host, bench.now );
	relay_play ( bench, 0.1 );
	report.same ( net::rooms_count ( bench.relay ), 0, "and the host its game" );

}

void tests::a_hidden_game_tells_nobody_an_address ( check& report ) {

	relay_bench bench;

	if ( !report.expect ( relay_open ( bench, true ), "a hidden game opens" ) )
		return;

	relay_play ( bench, 3.0 );
	report.expect ( net::endpoint_connected ( bench.guest, 0 ) && relay_talk ( bench, "hidden" ), "the guest joins it and both hear each other" );
	report.expect ( bench.host.wire.through.peers [ 1 ].place.family == os::address_family::NONE && bench.guest.wire.through.peers [ 0 ].place.family == os::address_family::NONE, "neither is told where the other is" );
	report.expect ( bench.host.wire.through.sent_straight == 0 && bench.guest.wire.through.sent_straight == 0 && bench.guest.wire.through.sent_carried > 0, "and everything goes through the relay" );

}

void tests::a_blocked_path_goes_back_through_the_relay ( check& report ) {

	relay_street street;
	net::relay_settings settings;
	stock::text why;

	relay_luck = stock::random_seeded ( 78, 1 );
	settings.entropy = relay_entropy;
	net::rooms_start ( street.relay, settings, why );
	street.at = relay_home ( 900 );
	street.homes [ 0 ] = relay_home ( 1 );
	street.homes [ 1 ] = relay_home ( 2 );
	net::routes_host ( street.ways [ 0 ], street.at, false, "", 5, street.now );
	relay_street_play ( street, 0.5 );
	net::routes_join ( street.ways [ 1 ], street.at, street.ways [ 0 ].code, 6, street.now );
	relay_street_play ( street, 1.0 );
	report.expect ( net::routes_straight ( street.ways [ 0 ], 1 ) && relay_street_say ( street, 0, "one" ) && relay_street_say ( street, 1, "two" ), "two players talk straight to each other" );
	street.open = false;
	report.expect ( !relay_street_say ( street, 0, "lost" ), "their path is blocked, and what is sent is lost" );
	relay_street_play ( street, 3.2 );
	report.expect ( !net::routes_straight ( street.ways [ 0 ], 1 ) && relay_street_say ( street, 0, "three" ) && relay_street_say ( street, 1, "four" ), "three seconds without an answer and they are back through the relay" );
	street.open = true;
	relay_street_play ( street, 0.5 );
	report.expect ( net::routes_straight ( street.ways [ 0 ], 1 ) && net::routes_straight ( street.ways [ 1 ], 0 ), "and straight again when the path opens while they look" );

}

void tests::a_game_keeps_its_code_when_the_relay_starts_again ( check& report ) {

	relay_bench bench;
	stock::text why;

	if ( !report.expect ( relay_open ( bench, true ), "a hidden game opens" ) )
		return;

	relay_play ( bench, 0.5 );

	stock::text code ( bench.host.wire.through.code );

	net::rooms_start ( bench.relay, net::relay_settings ( bench.relay.settings ), why );
	relay_play ( bench, 3.0 );
	bench.now += 100000000ll;
	relay_play ( bench, 3.0 );
	report.expect ( net::rooms_count ( bench.relay ) == 1 && net::rooms_find ( bench.relay, code.get ( ) ) >= 0, "the game is back under the same code" );
	report.expect ( net::endpoint_connected ( bench.guest, 0 ) && relay_talk ( bench, "again" ), "and its guest never left" );

}

void tests::a_player_whose_address_changes_keeps_its_place ( check& report ) {

	net::relay relay;
	net::relay_settings settings;
	net::note asked;
	stock::text why;

	relay_luck = stock::random_seeded ( 79, 1 );
	settings.entropy = relay_entropy;
	net::rooms_start ( relay, settings, why );
	asked.salt = 9;
	asked.hosting = true;

	net::note host = relay_asked ( relay, asked, relay_home ( 1 ), RELAY_TEST_START );

	report.expect ( host.kind == net::note_kind::SEATED && host.number == 0, "a host opens a game" );
	asked = net::note ( );
	asked.salt = 10;
	stock::bytes_copy ( asked.code, host.code, NOTES_CODE_LETTERS );

	net::note guest = relay_asked ( relay, asked, relay_home ( 2 ), RELAY_TEST_START );

	asked.salt = 11;
	stock::bytes_copy ( asked.pass, guest.pass, NOTES_SECRET_BYTES );

	net::note moved = relay_asked ( relay, asked, relay_home ( 3 ), RELAY_TEST_START );

	report.expect ( guest.number == 1 && moved.number == 1 && net::rooms_guests ( relay ) == 1, "a guest that asks again from another address with its pass has its old place" );
	report.expect ( !relay.spots.has ( { relay_home ( 2 ) } ), "and the old address none" );
	asked.salt = 12;
	asked.pass [ 0 ] ^= 1;
	report.same ( relay_asked ( relay, asked, relay_home ( 4 ), RELAY_TEST_START ).number, 2, "with a wrong pass it is a new guest" );

}

void tests::codes_cannot_be_guessed_quickly ( check& report ) {

	net::relay relay;
	net::relay_settings settings;
	net::note asked;
	stock::text why;
	int32_t refused = 0;

	relay_luck = stock::random_seeded ( 80, 1 );
	settings.entropy = relay_entropy;
	net::rooms_start ( relay, settings, why );
	asked.salt = 1;
	asked.hosting = true;

	net::note host = relay_asked ( relay, asked, relay_home ( 1 ), RELAY_TEST_START );
	char letters [ NOTES_CODE_LETTERS + 1 ] = { };

	report.expect ( net::notes_code_read ( host.code, letters ) && stock::equal ( letters, host.code ), "a code is eight of the 31 letters and digits that are not mistaken for others" );

	stock::text spoken = stock::writer ( ).add ( host.code, 4 ).letter ( '-' ).add ( host.code + 4 ).take ( );

	report.expect ( net::notes_code_read ( spoken.get ( ), letters ) && stock::equal ( letters, host.code ), "and may be typed with a dash" );
	report.expect ( !net::notes_code_read ( "2345678", letters ) && !net::notes_code_read ( "234567890", letters ) && !net::notes_code_read ( "2345678O", letters ), "but not with a letter too few, too many, or one no code has" );
	asked.hosting = false;
	stock::bytes_copy ( asked.code, "22222222", NOTES_CODE_LETTERS );

	for ( int32_t i = 0; i < 12; i++ ) {

		asked.salt = static_cast < uint64_t > ( 100 + i );
		refused += relay_asked ( relay, asked, relay_home ( 2 ), RELAY_TEST_START ).refusal == net::note_refusal::NO_SUCH_CODE ? 1 : 0;

	}

	report.same ( refused, 10, "ten wrong codes are answered" );
	stock::bytes_copy ( asked.code, host.code, NOTES_CODE_LETTERS );
	report.expect ( relay_asked ( relay, asked, relay_home ( 2 ), RELAY_TEST_START ).refusal == net::note_refusal::TOO_MANY_TRIES, "then not even the right one" );
	report.expect ( relay_asked ( relay, asked, relay_home ( 3 ), RELAY_TEST_START ).kind == net::note_kind::SEATED, "though it is from elsewhere" );
	report.expect ( relay_asked ( relay, asked, relay_home ( 2 ), RELAY_TEST_START + ROOMS_TRIES_FOR + 1 ).kind == net::note_kind::SEATED, "and from there after a minute" );

}

void tests::a_relay_keeps_to_its_limits ( check& report ) {

	net::relay relay;
	net::relay_settings settings;
	net::note asked;
	stock::text why;
	stock::list < net::relay_sent > out;
	uint8_t packet [ 1003 ] = { static_cast < uint8_t > ( net::note_kind::CARRY ) };

	relay_luck = stock::random_seeded ( 81, 1 );
	settings.entropy = relay_entropy;
	settings.rooms_most = 3;
	settings.rooms_each = 2;
	settings.guests_most = 2;
	settings.room_rate = 10030;
	net::rooms_start ( relay, settings, why );
	asked.hosting = true;

	os::net_address first = relay_home ( 1 );
	net::note host = relay_asked ( relay, asked, first, RELAY_TEST_START );

	relay_asked ( relay, asked, os::address_moved ( first, 5001 ), RELAY_TEST_START );
	report.expect ( relay_asked ( relay, asked, os::address_moved ( first, 5002 ), RELAY_TEST_START ).refusal == net::note_refusal::RELAY_FULL, "one address opens two games, not three" );
	relay_asked ( relay, asked, relay_home ( 2 ), RELAY_TEST_START );
	report.expect ( relay_asked ( relay, asked, relay_home ( 3 ), RELAY_TEST_START ).refusal == net::note_refusal::RELAY_FULL && net::rooms_count ( relay ) == 3, "and all together three, not four" );
	asked.hosting = false;
	stock::bytes_copy ( asked.code, host.code, NOTES_CODE_LETTERS );
	relay_asked ( relay, asked, relay_home ( 11 ), RELAY_TEST_START );
	relay_asked ( relay, asked, relay_home ( 12 ), RELAY_TEST_START );
	report.expect ( relay_asked ( relay, asked, relay_home ( 13 ), RELAY_TEST_START ).refusal == net::note_refusal::ROOM_FULL, "a game takes two guests, not three" );

	for ( int32_t i = 0; i < 20; i++ )
		net::rooms_take ( relay, packet, 1003, relay_home ( 11 ), RELAY_TEST_START, out );

	report.same ( out.count ( ), 10, "of 20 packets of 1003 bytes at once, 10 fit in 10030 bytes a second" );
	net::rooms_take ( relay, packet, 1003, relay_home ( 11 ), RELAY_TEST_START + 100000000ll, out );
	net::rooms_take ( relay, packet, 1003, relay_home ( 11 ), RELAY_TEST_START + 100000000ll, out );
	report.same ( out.count ( ), 11, "and one more a tenth of a second later" );
	report.expect ( os::address_same ( out [ 0 ].to, first ) && stock::read_le16 ( out [ 0 ].bytes.data ( ) + 1 ) == 1, "each goes to the host with the guest's number" );
	out.clear ( );
	net::rooms_update ( relay, RELAY_TEST_START + ROOMS_IDLE_MOST + 1, out );
	report.expect ( net::rooms_count ( relay ) == 0 && relay.spots.empty ( ), "games nobody was heard from for 30 seconds are gone" );

}

void tests::a_relay_answers_strangers_with_no_more_than_they_sent ( check& report ) {

	net::relay relay;
	net::relay_settings settings;
	stock::text why;
	stock::random_state luck = stock::random_seeded ( 82, 1 );
	int32_t larger = 0;
	int32_t several = 0;

	relay_luck = stock::random_seeded ( 82, 2 );
	settings.entropy = relay_entropy;
	net::rooms_start ( relay, settings, why );

	for ( int32_t round = 0; round < 20000; round++ ) {

		net::note made;
		stock::list < uint8_t > bytes;
		stock::list < net::relay_sent > out;

		made.kind = static_cast < net::note_kind > ( NOTES_FIRST + stock::random_below ( luck, static_cast < uint32_t > ( net::note_kind::END ) - NOTES_FIRST ) );
		made.salt = stock::random_next ( luck );
		made.hosting = round % 2 == 0;
		made.cards.resize ( 1 );
		net::notes_write ( made, bytes );

		if ( round % 3 != 0 )
			bytes [ static_cast < int32_t > ( stock::random_below ( luck, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( luck ) );

		net::rooms_take ( relay, bytes.data ( ), bytes.count ( ), relay_home ( round ), RELAY_TEST_START, out );
		several += out.count ( ) > 1 ? 1 : 0;
		larger += !out.empty ( ) && out [ 0 ].bytes.count ( ) > bytes.count ( ) ? 1 : 0;

	}

	report.expect ( larger == 0 && several == 0, "no packet from an address that has not answered the relay's check gets more bytes than it sent, or two answers" );
	report.expect ( net::rooms_count ( relay ) == 0 && relay.tries.empty ( ) && relay.seekers.empty ( ), "nor opens a game, nor takes any memory" );

}

void tests::relay_board_play ( relay_board& board, double seconds ) {

	for ( int64_t until = board.now + static_cast < int64_t > ( seconds * 1.0e9 ); board.now < until; board.now += RELAY_TEST_STEP ) {

		net::lobby_update ( board.seen, board.now );
		program::relaying_pass ( board.relay, board.post, board.now );

	}

}

void tests::shared_games_are_found_by_those_who_can_play_them ( check& report ) {

	relay_board board;
	net::relay_settings settings;
	net::note asked;
	net::note card;
	os::socket_error failed = os::socket_error::NONE;
	stock::text why;
	char codes [ 9 ] [ NOTES_CODE_LETTERS + 1 ] = { };

	relay_luck = stock::random_seeded ( 84, 1 );
	settings.entropy = relay_entropy;
	settings.rooms_most = 40;

	if ( !report.expect ( net::rooms_start ( board.relay, settings, why ) && net::wire_open_socket ( board.post, os::address_loopback ( os::address_family::V4, 0 ), failed ), "a relay opens on this computer" ) )
		return;

	asked.hosting = true;
	card.kind = net::note_kind::CARD;
	card.cards.resize ( 1 );
	card.cards [ 0 ].most = 10;
	card.cards [ 0 ].locked = true;
	card.cards [ 0 ].details = stock::text ( "bombs, first to 13" );
	card.cards [ 0 ].level = stock::text ( "arena/dust" );

	for ( int32_t i = 0; i < 9; i++ ) {

		net::note host = relay_asked ( board.relay, asked, relay_home ( i ), board.now );

		stock::bytes_copy ( codes [ i ], host.code, NOTES_CODE_LETTERS );
		card.game = i == 8 ? 6 : 5;
		card.cards [ 0 ].players = static_cast < uint16_t > ( i );
		card.cards [ 0 ].name = stock::writer ( ).add ( "Room " ).number ( i ).take ( );

		if ( i != 3 )
			relay_answer ( board.relay, card, relay_home ( i ), board.now );

	}

	net::lobby_look ( board.seen, board.post.address, 5, board.now );
	relay_board_play ( board, 0.5 );

	if ( !report.expect ( board.seen.state == net::lobby_state::LISTED && board.seen.found.count ( ) == 7, "of nine shared games a player finds the seven that asked to be listed and are of its own game, more than one packet holds" ) )
		return;

	const net::relay_card& last = board.seen.found [ 6 ];

	report.expect ( stock::equal ( last.code, codes [ 7 ] ) && last.players == 7 && last.most == 10 && last.locked && last.name == stock::text ( "Room 7" ) && last.details == stock::text ( "bombs, first to 13" ) && last.level == stock::text ( "arena/dust" ), "each with its code, players, password, name, details and level" );
	card.game = 5;
	card.cards [ 0 ].players = 9;
	relay_answer ( board.relay, card, relay_home ( 0 ), board.now );
	asked.kind = net::note_kind::LEAVE;
	relay_answer ( board.relay, asked, relay_home ( 1 ), board.now );
	asked.kind = net::note_kind::KEEP;
	relay_answer ( board.relay, asked, relay_home ( 2 ), board.now );
	relay_board_play ( board, 6.0 );
	report.expect ( board.seen.found.count ( ) == 5 && board.seen.found [ 0 ].players == 9, "five seconds later the list is new: one game has more players, one is over and one is no longer listed" );
	net::wire_close ( board.post );
	relay_board_play ( board, 12.0 );
	report.expect ( board.seen.state == net::lobby_state::FAILED && board.seen.found.empty ( ) && board.seen.problem == stock::text ( net::notes_refusal_name ( net::note_refusal::NO_ANSWER ) ), "and when the relay is gone the player is told so" );

}

bool tests::relay_crowd_open ( relay_crowd& crowd, uint64_t luck ) {

	net::relay_settings settings;
	stock::text why;

	relay_luck = stock::random_seeded ( luck, 1 );
	settings.entropy = relay_entropy;

	return net::rooms_start ( crowd.relay, settings, why );

}

void tests::relay_crowd_add ( relay_crowd& crowd, int32_t skill, uint8_t players, uint64_t group, uint8_t group_players ) {

	net::relay_wish& made = crowd.wishes.emplace ( );

	made.kind = 9;
	made.players = players;
	made.skill = skill;
	made.group = group;
	made.group_players = group_players;
	crowd.told.emplace ( );

}

void tests::relay_crowd_play ( relay_crowd& crowd, double seconds ) {

	for ( int64_t until = crowd.now + static_cast < int64_t > ( seconds * 1.0e9 ); crowd.now < until; crowd.now += 500000000ll ) {

		stock::list < net::relay_sent > out;

		net::rooms_update ( crowd.relay, crowd.now, out );

		for ( int32_t i = 0; i < crowd.wishes.count ( ); i++ ) {

			net::note asked;

			if ( crowd.told [ i ].kind == net::note_kind::MATCHED )
				continue;

			asked.kind = net::note_kind::SEEK;
			asked.game = 5;
			asked.wish = crowd.wishes [ i ];
			stock::bytes_copy ( asked.check, relay_answer ( crowd.relay, asked, relay_home ( i ), crowd.now ).check, NOTES_SECRET_BYTES );
			crowd.told [ i ] = relay_answer ( crowd.relay, asked, relay_home ( i ), crowd.now );

		}

	}

}

int32_t tests::relay_crowd_matched ( const relay_crowd& crowd ) {

	int32_t count = 0;

	for ( const net::note& one : crowd.told )
		count += one.kind == net::note_kind::MATCHED ? 1 : 0;

	return count;

}

bool tests::relay_crowd_together ( const relay_crowd& crowd, int32_t a, int32_t b ) {

	return crowd.told [ a ].kind == net::note_kind::MATCHED && crowd.told [ b ].kind == net::note_kind::MATCHED && stock::equal ( crowd.told [ a ].code, crowd.told [ b ].code );

}

net::note tests::relay_crowd_host ( relay_crowd& crowd, int32_t which, uint64_t kind ) {

	net::note asked;
	os::net_address at = os::address_moved ( relay_home ( which ), 6000 );

	asked.hosting = true;

	if ( kind == 0 )
		stock::bytes_copy ( asked.code, crowd.told [ which ].code, NOTES_CODE_LETTERS );

	net::note seated = relay_asked ( crowd.relay, asked, at, crowd.now );

	asked.kind = net::note_kind::CARD;
	asked.game = 5;
	asked.cards.resize ( 1 );
	asked.cards [ 0 ].most = 10;
	asked.cards [ 0 ].kind = kind;
	relay_answer ( crowd.relay, asked, at, crowd.now );

	return seated;

}

void tests::players_near_in_skill_are_matched ( check& report ) {

	relay_crowd crowd;

	if ( !report.expect ( relay_crowd_open ( crowd, 85 ), "a relay starts" ) )
		return;

	relay_crowd_add ( crowd, 1000, 4 );
	relay_crowd_add ( crowd, 1050, 4 );
	relay_crowd_add ( crowd, 2000, 4 );
	relay_crowd_add ( crowd, 1080, 4 );
	relay_crowd_play ( crowd, 2.0 );
	report.expect ( relay_crowd_matched ( crowd ) == 0 && crowd.told [ 0 ].kind == net::note_kind::WAITING && crowd.told [ 0 ].number == 4, "four players wait for a match of four, since one is 1000 above the others" );
	relay_crowd_add ( crowd, 990, 4 );
	relay_crowd_play ( crowd, 2.0 );
	report.expect ( crowd.told [ 0 ].kind == net::note_kind::MATCHED && crowd.told [ 0 ].hosting && relay_crowd_matched ( crowd ) == 1, "when a fifth near the three comes, the one who waited longest is told to host, and the others wait until the game is open" );

	net::note opened = relay_crowd_host ( crowd, 0 );

	relay_crowd_play ( crowd, 1.0 );
	report.expect ( stock::equal ( opened.code, crowd.told [ 0 ].code ) && relay_crowd_matched ( crowd ) == 4 && relay_crowd_together ( crowd, 0, 1 ) && relay_crowd_together ( crowd, 0, 3 ) && relay_crowd_together ( crowd, 0, 4 ) && !crowd.told [ 1 ].hosting, "then the three get the code it opened with" );
	report.expect ( crowd.told [ 2 ].kind == net::note_kind::WAITING && crowd.told [ 2 ].number == 1, "and the one far above waits on alone" );

	relay_crowd pair;

	relay_crowd_open ( pair, 86 );
	relay_crowd_add ( pair, 0, 2 );
	relay_crowd_add ( pair, 150, 2 );
	relay_crowd_play ( pair, 5.0 );
	report.same ( relay_crowd_matched ( pair ), 0, "two players 150 apart, who would take 100, are not matched in the first five seconds" );
	relay_crowd_play ( pair, 1.0 );
	report.same ( relay_crowd_matched ( pair ), 1, "but after them, since what they take grows by its own size every ten seconds" );

}

void tests::friends_are_matched_together ( check& report ) {

	relay_crowd crowd;

	if ( !report.expect ( relay_crowd_open ( crowd, 87 ), "a relay starts" ) )
		return;

	relay_crowd_add ( crowd, 0, 4, 77, 3 );
	relay_crowd_add ( crowd, 0, 4, 77, 3 );
	relay_crowd_add ( crowd, 0, 4 );
	relay_crowd_add ( crowd, 0, 4 );
	relay_crowd_play ( crowd, 2.0 );
	report.same ( relay_crowd_matched ( crowd ), 0, "two of three friends and two others make no match of four while the third friend is missing" );
	relay_crowd_add ( crowd, 0, 4, 77, 3 );
	relay_crowd_play ( crowd, 1.0 );
	report.expect ( crowd.told [ 0 ].hosting, "when it comes there is a match" );
	relay_crowd_host ( crowd, 0 );
	relay_crowd_play ( crowd, 1.0 );
	report.expect ( relay_crowd_matched ( crowd ) == 4 && relay_crowd_together ( crowd, 0, 1 ) && relay_crowd_together ( crowd, 0, 4 ) && relay_crowd_together ( crowd, 0, 2 ), "of the three friends and the player who waited longer of the other two" );

}

void tests::a_match_whose_host_never_opens_is_made_again ( check& report ) {

	relay_crowd crowd;

	if ( !report.expect ( relay_crowd_open ( crowd, 88 ), "a relay starts" ) )
		return;

	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_play ( crowd, 0.5 );
	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_play ( crowd, 10.0 );
	report.expect ( crowd.told [ 0 ].hosting && crowd.told [ 1 ].kind == net::note_kind::WAITING, "a player told to host never opens the game, so the other waits" );
	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_play ( crowd, 8.0 );
	report.expect ( crowd.told [ 1 ].kind == net::note_kind::MATCHED && crowd.told [ 1 ].hosting && !stock::equal ( crowd.told [ 1 ].code, crowd.told [ 0 ].code ), "after 15 seconds it is matched with the next player and hosts under another code" );

}

void tests::a_waiting_server_takes_a_match_before_a_player_has_to_host ( check& report ) {

	relay_crowd crowd;

	if ( !report.expect ( relay_crowd_open ( crowd, 89 ), "a relay starts" ) )
		return;

	net::note other = relay_crowd_host ( crowd, 100, 8 );
	net::note server = relay_crowd_host ( crowd, 101, 9 );

	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_play ( crowd, 1.0 );
	report.expect ( relay_crowd_together ( crowd, 0, 1 ) && !crowd.told [ 0 ].hosting && !crowd.told [ 1 ].hosting && stock::equal ( crowd.told [ 0 ].code, server.code ) && !stock::equal ( other.code, server.code ), "two players are led to the empty server that takes their kind of match, and neither hosts" );
	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_add ( crowd, 0, 2 );
	relay_crowd_play ( crowd, 1.0 );
	report.expect ( crowd.told [ 2 ].hosting && !stock::equal ( crowd.told [ 2 ].code, server.code ), "the next two do not get it while the first are on their way, so one of them hosts" );

}

void tests::damaged_notes_are_refused ( check& report ) {

	relay_street street;
	net::relay_settings settings;
	stock::text why;
	stock::random_state luck = stock::random_seeded ( 83, 1 );

	relay_luck = stock::random_seeded ( 83, 2 );
	settings.entropy = relay_entropy;
	net::rooms_start ( street.relay, settings, why );
	street.at = relay_home ( 900 );
	street.homes [ 0 ] = relay_home ( 1 );
	street.homes [ 1 ] = relay_home ( 2 );
	net::routes_host ( street.ways [ 0 ], street.at, false, "", 5, street.now );
	relay_street_play ( street, 0.5 );
	net::routes_join ( street.ways [ 1 ], street.at, street.ways [ 0 ].code, 6, street.now );
	relay_street_play ( street, 1.0 );

	for ( int32_t round = 0; round < 40000; round++ ) {

		uint8_t bytes [ 160 ] = { };
		int32_t size = 1 + static_cast < int32_t > ( stock::random_below ( luck, 160 ) );
		os::net_address from = round % 2 == 0 ? street.at : relay_home ( 77 );
		stock::list < net::relay_sent > out;

		for ( int32_t i = 1; i < size; i++ )
			bytes [ i ] = static_cast < uint8_t > ( stock::random_next ( luck ) );

		bytes [ 0 ] = static_cast < uint8_t > ( NOTES_FIRST + stock::random_below ( luck, 24 ) );
		net::routes_take ( street.ways [ round / 2 % 2 ], bytes, size, from, out );

	}

	report.expect ( street.ways [ 0 ].state == net::route_state::OPEN && street.ways [ 1 ].state == net::route_state::OPEN && street.ways [ 0 ].peers.count ( ) == 2, "40,000 random notes from the relay's address and a stranger's change nothing" );
	report.expect ( relay_street_say ( street, 0, "still" ) && relay_street_say ( street, 1, "here" ), "and both players still hear each other" );

	net::note made;
	net::note back;
	stock::list < uint8_t > bytes;
	int32_t taken = 0;

	made.kind = net::note_kind::SEATED;
	made.number = 7;
	made.place = os::address_loopback ( os::address_family::V6, 12 );
	net::notes_write ( made, bytes );
	report.expect ( net::notes_read ( bytes.data ( ), bytes.count ( ), back ) && back.number == 7 && os::address_same ( back.place, made.place ), "a whole note reads back" );

	for ( int32_t cut = 0; cut < bytes.count ( ); cut++ )
		taken += net::notes_read ( bytes.data ( ), cut, back ) ? 1 : 0;

	report.same ( taken, 0, "none cut short is taken" );
	made.kind = net::note_kind::CARD;
	made.cards.resize ( 1 );
	made.cards [ 0 ].name = stock::text ( "a room whose name ends in \xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9" );
	net::notes_write ( made, bytes );
	report.expect ( net::notes_read ( bytes.data ( ), bytes.count ( ), back ) && back.cards [ 0 ].name == stock::text ( "a room whose name ends in \xC3\xA9\xC3\xA9\xC3\xA9" ), "a name over 32 bytes is cut between letters" );
	made.cards [ 0 ].name = stock::text ( "two\nlines" );
	net::notes_write ( made, bytes );
	report.expect ( !net::notes_read ( bytes.data ( ), bytes.count ( ), back ), "one with a line break is refused" );
	made.cards [ 0 ].name = stock::text ( "\xFF" );
	net::notes_write ( made, bytes );
	report.expect ( !net::notes_read ( bytes.data ( ), bytes.count ( ), back ), "and so is one that is not UTF-8" );

}

void tests::relay_tests ( suite& into ) {

	into.add ( "players_meet_by_a_code_and_then_talk_straight", players_meet_by_a_code_and_then_talk_straight );
	into.add ( "a_hidden_game_tells_nobody_an_address", a_hidden_game_tells_nobody_an_address );
	into.add ( "a_blocked_path_goes_back_through_the_relay", a_blocked_path_goes_back_through_the_relay );
	into.add ( "a_game_keeps_its_code_when_the_relay_starts_again", a_game_keeps_its_code_when_the_relay_starts_again );
	into.add ( "a_player_whose_address_changes_keeps_its_place", a_player_whose_address_changes_keeps_its_place );
	into.add ( "codes_cannot_be_guessed_quickly", codes_cannot_be_guessed_quickly );
	into.add ( "a_relay_keeps_to_its_limits", a_relay_keeps_to_its_limits );
	into.add ( "a_relay_answers_strangers_with_no_more_than_they_sent", a_relay_answers_strangers_with_no_more_than_they_sent );
	into.add ( "shared_games_are_found_by_those_who_can_play_them", shared_games_are_found_by_those_who_can_play_them );
	into.add ( "players_near_in_skill_are_matched", players_near_in_skill_are_matched );
	into.add ( "friends_are_matched_together", friends_are_matched_together );
	into.add ( "a_match_whose_host_never_opens_is_made_again", a_match_whose_host_never_opens_is_made_again );
	into.add ( "a_waiting_server_takes_a_match_before_a_player_has_to_host", a_waiting_server_takes_a_match_before_a_player_has_to_host );
	into.add ( "damaged_notes_are_refused", damaged_notes_are_refused );

}