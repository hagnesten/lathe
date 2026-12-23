#include "tests/talking_tests/talking_tests.h"
#include "tests/speech_tests/speech_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "net/replication/messages/messages.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

bool tests::talking_party::open ( check& report, double range ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		each [ i ] = &people [ i ];
		people [ i ].game.game.rules.voice_range = range;

		if ( !people [ i ].open ( report ) )
			return false;

	}

	people [ 0 ].host ( each, 3, now, nullptr );

	stock::text door = people [ 0 ].door ( );

	for ( int32_t i = 1; i < 3; i++ ) {

		people [ i ].ask ( lathe::online_act::JOIN, door, nullptr );
		online_steps ( each, 3, now, 300 );

	}

	for ( online_bench& one : people ) {

		if ( !report.expect ( one.game.playing, one.game.problem.empty ( ) ? "three players are in one game" : one.game.problem.get ( ) ) )
			return false;

		play::hearing_state& ears = one.game.player->play->hearing;

		if ( !ears.mixer.started ( ) && !report.expect ( play::hearing_start ( ears, false ), "each has a mixer that no device plays" ) )
			return false;

		one.game.talk.own = stock::create < match::voice_sender > ( stock::memory_tag::SOUND );
		one.game.talk.own->from.sample_rate = SPEECH_RATE;
		one.game.talk.own->last = now;
		sound::talking_begin ( one.game.talk.own->mouth );

	}

	return true;

}

void tests::talking_party::talk ( int32_t who, int32_t frames ) {

	lathe::online_request asking;

	asking.act = lathe::online_act::TALK;
	asking.shown = true;
	match::online_hear ( &people [ who ].game, asking );

	for ( int32_t i = 0; i < frames; i++ ) {

		talking_tone ( people [ who ].game.talk.own->from, said, static_cast < int32_t > ( ONLINE_TEST_FRAME * SPEECH_RATE / 1000000000ll ), 440.0 );
		online_steps ( each, 3, now, 1 );

	}

}

bool tests::talking_party::hears ( int32_t who ) const {

	float loudest = 0.0f;

	for ( float one : people [ who ].game.player->play->hearing.unheard )
		loudest = stock::max ( loudest, stock::abs ( one ) );

	return loudest > 0.05f;

}

void tests::talking_party::hush ( ) {

	lathe::online_request asking;

	asking.act = lathe::online_act::TALK;

	for ( online_bench& one : people )
		match::online_hear ( &one.game, asking );

	online_steps ( each, 3, now, 100 );

}

void tests::talking_tone ( sound::microphone& into, int64_t& at, int32_t frames, double hertz ) {

	stock::list < float > made;

	made.resize ( frames );

	for ( int32_t i = 0; i < frames; i++ )
		made [ i ] = static_cast < float > ( stock::sin ( stock::tau * hertz * static_cast < double > ( at + i ) / into.sample_rate ) * 0.25 );

	at += frames;
	sound::microphone_take ( &into, made.data ( ), frames, 1 );

}

void tests::a_microphone_at_any_rate_gives_speech_frames ( check& report ) {

	const int32_t rates [ 4 ] = { 16000, 24000, 44100, 96000 };

	for ( int32_t rate : rates ) {

		sound::microphone* from = stock::create < sound::microphone > ( stock::memory_tag::SOUND );
		float samples [ SPEECH_HOP ] = { };
		int64_t at = 0;
		int32_t frames = 0;
		double worst = 0.0;

		sound::resampler_prepare ( );
		from->sample_rate = rate;

		for ( int32_t i = 0; i < 100; i++ ) {

			talking_tone ( *from, at, rate / 100, 440.0 );

			while ( sound::microphone_frame ( *from, samples ) ) {

				for ( int32_t s = 0; s < SPEECH_HOP && frames > 0; s++ )
					worst = stock::max ( worst, stock::abs ( samples [ s ] - 0.25 * stock::sin ( stock::tau * 440.0 * ( frames * SPEECH_HOP + s ) / SPEECH_RATE ) ) );

				frames++;

			}

		}

		report.expect ( frames == 46 && worst < 0.001, stock::writer ( ).number ( rate ).add ( " samples a second become 46 whole frames a second, and a tone stays itself: off by at most " ).fixed ( worst, 5 ).get ( ) );
		stock::destroy ( from );

	}

}

int64_t tests::talking_carry ( sound::speech_line& to, int64_t uneven, int32_t lost_every ) {

	sound::talker from;
	stock::list < float > said;
	stock::list < stock::list < uint8_t > > sent;
	stock::list < int64_t > due;
	stock::random_state random = stock::random_seeded ( 12 );
	int64_t missed = to.missed;

	speech_made ( said );
	sound::talking_begin ( from );

	for ( int32_t i = 0; i < TALKING_TEST_SENT; i++ ) {

		stock::list < uint8_t > bytes;

		sound::talking_frame ( from, said.data ( ) + i % SPEECH_FRAMES * SPEECH_HOP, 64, bytes );
		sent.push ( stock::move ( bytes ) );
		due.push ( lost_every > 0 && i % lost_every == lost_every - 1 ? -1 : i * 1000000000ll * SPEECH_HOP / SPEECH_RATE + ( uneven > 0 ? static_cast < int64_t > ( stock::random_next ( random ) ) % uneven : 0 ) );

	}

	for ( int64_t now = 0; now < 6000000000ll; now += TALKING_TEST_FRAME ) {

		for ( int32_t i = 0; i < due.count ( ); i++ )
			if ( due [ i ] >= now && due [ i ] < now + TALKING_TEST_FRAME )
				sound::line_take ( to, static_cast < uint32_t > ( i + 1000 ), sent [ i ], now );

		sound::line_fill ( to, now );
		sound::stream_release ( to.out, to.out.taken.load ( ) + SPEECH_RATE * TALKING_TEST_FRAME / 1000000000ll );

	}

	return to.missed - missed;

}

void tests::speech_waits_as_long_as_its_connection_is_uneven ( check& report ) {

	sound::speech_line even;
	sound::speech_line lossy;
	sound::speech_line rough;

	if ( !report.expect ( sound::line_open ( even ) && sound::line_open ( lossy ) && sound::line_open ( rough ), "three voices arrive" ) )
		return;

	int64_t still = talking_carry ( even, 0, 0 );
	int64_t holes = talking_carry ( lossy, 0, 10 );
	int64_t first = talking_carry ( rough, 90000000ll, 0 );

	report.expect ( still <= LISTENING_MISSED_MOST + 1 && !even.going && even.held == 0, "an even connection plays every frame, and falls silent after the last" );
	report.expect ( holes >= TALKING_TEST_SENT / 10 - 1 && holes <= TALKING_TEST_SENT / 10 + LISTENING_MISSED_MOST + 1, stock::writer ( ).add ( "one in ten lost is covered one for one: " ).number ( holes ).get ( ) );
	report.expect ( rough.hold > LINE_HOLD_LEAST && first < 40, stock::writer ( ).add ( "arrivals uneven by 90 ms are held longer, " ).number ( rough.hold ).add ( " frames, and " ).number ( first ).add ( " of 200 had to be covered" ).get ( ) );
	sound::line_take ( even, 5000, stock::list < uint8_t > ( ), 7000000000ll );
	sound::line_take ( even, 4999, stock::list < uint8_t > ( ), 7000000000ll );
	sound::line_take ( even, 5000 + LINE_ROOM - 1, stock::list < uint8_t > ( ), 7000000000ll );
	report.expect ( even.held == 2 && even.next == 5000, "a frame from before the first that came is dropped" );
	sound::line_take ( even, 4000000000u, stock::list < uint8_t > ( ), 7000000000ll );
	report.expect ( even.held == 1 && even.next == 4000000000u, "and a number out of reach begins again" );

}

void tests::damaged_and_hurried_speech_is_not_passed_on ( check& report ) {

	net::spoken one;
	net::spoken read;
	stock::pack_writer out;
	int32_t taken = 0;

	one.slot = 3;
	one.number = 77;
	one.away = 128;
	one.bytes.fill ( SPEAKING_BYTES_MOST, 9 );
	net::speaking_write ( one, out );

	stock::pack_reader whole ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::speaking_read ( whole, read ) && read.slot == 3 && read.number == 77 && read.away == 128 && read.bytes.count ( ) == SPEAKING_BYTES_MOST && read.bytes [ 239 ] == 9, "a frame of speech is read as it was written" );

	bool refused = true;

	for ( int32_t size = 0; size < out.bytes.count ( ); size++ ) {

		stock::pack_reader cut ( out.bytes.data ( ), size );

		refused = refused && !net::speaking_read ( cut, read );

	}

	one.bytes.push ( 9 );
	out.clear ( );
	net::speaking_write ( one, out );

	stock::pack_reader large ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( refused && !net::speaking_read ( large, read ), "one that is cut short or too large is not" );

	net::seat_voice seat;

	for ( int32_t i = 0; i < 1000; i++ )
		taken += net::speaking_takes ( seat, 1000000000ll + i * 2000000ll ) ? 1 : 0;

	report.expect ( taken >= 110 && taken <= 117, stock::writer ( ).add ( "of 500 a second for two seconds, sixteen at once and fifty a second are taken: " ).number ( taken ).get ( ) );

}

void tests::players_hear_whom_the_server_lets_them ( check& report ) {

	talking_party party;

	if ( !party.open ( report, 0.0 ) )
		return;

	const int32_t slot = party.people [ 1 ].game.player->session.slot;
	net::server_side& server = party.people [ 0 ].game.served->server;
	lathe::seat_request rule;

	party.talk ( 1, 100 );
	report.expect ( party.hears ( 0 ) && party.hears ( 2 ) && !party.hears ( 1 ), "both others hear a player who talks, and the player does not" );
	report.expect ( match::online_speaking ( &party.people [ 0 ].game, slot ) && match::online_speaking ( &party.people [ 1 ].game, slot ) && !match::online_speaking ( &party.people [ 0 ].game, party.people [ 2 ].game.player->session.slot ), "each game can show who speaks" );
	party.hush ( );
	report.expect ( !party.hears ( 0 ) && !match::online_speaking ( &party.people [ 0 ].game, slot ), "until the player stops" );

	rule.act = lathe::seat_act::VOICE;
	rule.slot = slot;
	rule.talks = 2;
	rule.hears = 2;
	net::server_side_seat_ask ( &server, rule );
	rule.slot = party.people [ 0 ].game.player->session.slot;
	net::server_side_seat_ask ( &server, rule );
	party.talk ( 1, 100 );
	report.expect ( party.hears ( 0 ) && !party.hears ( 2 ), "a team that has its own line is not heard by others" );
	report.expect ( party.people [ 2 ].game.player->session.spoken_by.empty ( ) && !play::speakers_speaks ( party.people [ 2 ].game.player->play->hearing.speakers, slot ), "whose games are sent nothing of it" );
	party.hush ( );

	lathe::online_request asking;

	asking.act = lathe::online_act::MUTE;
	asking.slot = slot;
	asking.shown = true;
	match::online_hear ( &party.people [ 0 ].game, asking );
	party.talk ( 1, 100 );
	report.expect ( !party.hears ( 0 ), "and a player can mute another" );

}

void tests::a_voice_carries_as_far_as_the_project_says ( check& report ) {

	talking_party party;

	if ( !party.open ( report, 20.0 ) )
		return;

	world::world& in = *party.people [ 0 ].game.served->play.in;
	net::publisher& replicas = party.people [ 0 ].game.served->server.replicas;
	const double places [ 3 ] [ 3 ] = { { 0.0, 0.0, 0.0 }, { 4.0, 0.0, 0.0 }, { 25.0, 0.0, 0.0 } };

	for ( int32_t i = 0; i < 3; i++ ) {

		net::client_side& session = party.people [ i ].game.player->session;
		world::entity who = net::ids_local ( replicas.ids, net::ids_net ( session.replicas.ids, net::client_side_owned ( session ) ) );

		stock::bytes_copy ( world::world_write ( in, who, in.types.position ), places [ i ], 24 );

	}

	online_steps ( party.each, 3, party.now, 100 );
	party.talk ( 1, 100 );

	const play::speaker* near = play::speakers_find ( party.people [ 0 ].game.player->play->hearing.speakers, party.people [ 1 ].game.player->session.slot );

	report.expect ( party.hears ( 0 ) && near && near->away == 51, "a player 4 of the 20 meters away hears it" );
	report.expect ( near && stock::abs ( near->gain - 0.5f ) < 0.01f, near ? stock::writer ( ).add ( "at the volume of 4 meters, half that of 2: " ).fixed ( static_cast < double > ( near->gain ), 3 ).get ( ) : "at the volume of 4 meters" );
	report.expect ( !party.hears ( 2 ) && !play::speakers_find ( party.people [ 2 ].game.player->play->hearing.speakers, party.people [ 1 ].game.player->session.slot ), "one 21 meters away is sent nothing" );

}

void tests::a_server_cannot_open_a_voice_for_every_number ( check& report ) {

	talking_party party;
	const double heard [ 3 ] = { 128.0, 128.0, 2.0 };
	net::spoken said;

	for ( int32_t i = 0; i < 3; i++ ) {

		party.people [ i ].game.game.rules.players = 5.0;
		party.people [ i ].game.game.rules.voices_heard = heard [ i ];

	}

	if ( !party.open ( report, 0.0 ) )
		return;

	match::joined& roomy = *party.people [ 1 ].game.player;
	match::joined& few = *party.people [ 2 ].game.player;
	stock::list < play::speaker* >& lines = roomy.play->hearing.speakers.lines;

	report.expect ( lines.empty ( ), "nobody talks, so no voice is held" );
	said.bytes.push ( 0 );

	for ( int32_t i = 0; i < 1000; i++ ) {

		said.slot = i;
		roomy.session.spoken_by.push ( said );
		few.session.spoken_by.push ( said );

	}

	match::voices_play ( roomy, party.now );
	match::voices_play ( few, party.now );
	report.same ( lines.count ( ), 5, "of a thousand players named at once, as many are heard as the server has room for" );
	report.same ( few.play->hearing.speakers.lines.count ( ), 2, "or as many as the project lets a player hear" );
	said.away = 9;
	said.slot = 3;
	roomy.session.spoken_by.push ( said );
	match::voices_play ( roomy, party.now );
	report.expect ( lines.count ( ) == 5 && play::speakers_find ( roomy.play->hearing.speakers, 3 )->away == 9, "one who is heard already goes on" );

}

void tests::voices_that_fall_silent_make_room ( check& report ) {

	play::speakers_state* ears = stock::create < play::speakers_state > ( stock::memory_tag::SOUND );
	sound::mixer* mixer = stock::create < sound::mixer > ( stock::memory_tag::SOUND );
	stock::list < uint8_t > bytes;

	bytes.push ( 0 );

	for ( int32_t slot = 0; slot < 4; slot++ )
		play::speakers_hear ( *ears, slot, 1, 0, bytes, 3, slot == 1 ? 1 : 0 );

	report.expect ( ears->lines.count ( ) == 3 && !play::speakers_find ( *ears, 3 ), "a fourth voice waits where three fit" );
	play::speakers_play ( *ears, *mixer, MIXER_MASTER, SPEAKERS_KEPT + 1 );
	play::speakers_hear ( *ears, 3, 1, 0, bytes, 3, SPEAKERS_KEPT + 1 );
	report.expect ( ears->lines.count ( ) == 2 && play::speakers_find ( *ears, 1 ) && play::speakers_find ( *ears, 3 ), "and is heard once the others have been silent for over ten seconds" );
	play::speakers_stop ( *ears );
	stock::destroy ( mixer );
	stock::destroy ( ears );

}

void tests::talking_tests ( suite& into ) {

	into.add ( "a_microphone_at_any_rate_gives_speech_frames", a_microphone_at_any_rate_gives_speech_frames );
	into.add ( "speech_waits_as_long_as_its_connection_is_uneven", speech_waits_as_long_as_its_connection_is_uneven );
	into.add ( "damaged_and_hurried_speech_is_not_passed_on", damaged_and_hurried_speech_is_not_passed_on );
	into.add ( "players_hear_whom_the_server_lets_them", players_hear_whom_the_server_lets_them );
	into.add ( "a_voice_carries_as_far_as_the_project_says", a_voice_carries_as_far_as_the_project_says );
	into.add ( "a_server_cannot_open_a_voice_for_every_number", a_server_cannot_open_a_voice_for_every_number );
	into.add ( "voices_that_fall_silent_make_room", voices_that_fall_silent_make_room );

}