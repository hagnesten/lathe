#include "workshop/sharing/session/session.h"
#include "workshop/thinning/thinning.h"
#include "net/relay/notes/notes.h"
#include "net/sessions/levels/levels.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "world/links/transforms/transforms.h"

bool workshop::sharing_begin ( share_session& of, document& doc, const share_opening& how, net::link_settings& linking ) {

	uint64_t fresh = 0;

	if ( !how.entropy ( &fresh, sizeof ( fresh ) ) )
		return false;

	of.doc = &doc;
	of.name = how.name;
	of.file = how.file;
	of.open = how.open;
	of.given = how.given;
	of.ended = share_refusal::NONE;
	of.problem = stock::text ( );
	of.people.clear ( );
	of.heard.clear ( );
	of.activity.clear ( );
	of.waiting = 0;
	of.number = 0;
	of.checked = 0;
	of.next_person = 1;
	doc.set->ids = stock::random_seeded ( fresh, SHARING_PORT );
	doc.sent.clear ( );
	doc.shared = true;

	while ( doc.steps.count ( ) > doc.at )
		doc.steps.pop ( );

	if ( !thinning_fill ( doc ) ) {

		doc.steps.clear ( );
		doc.saved = doc.saved == doc.at ? 0 : JOURNAL_LOST;
		doc.at = 0;

	}

	if ( doc.saved > doc.at )
		doc.saved = JOURNAL_LOST;

	linking.protocol = SHARING_PROTOCOL;
	linking.version = SHARING_VERSION;
	linking.links_most = SHARING_PEOPLE_MOST;
	linking.timeout = SHARING_TIMEOUT;
	linking.rate_most = SHARING_RATE;
	linking.message_most = SHARING_SCENE_MOST;
	linking.seed = how.seed;
	linking.entropy = how.entropy;

	return true;

}

bool workshop::sharing_host ( share_session& of, document& doc, const share_opening& how, int64_t now, stock::text& why ) {

	net::link_settings linking;
	os::net_address relay;
	os::net_address at = how.everywhere ? os::address_every ( os::address_family::V4, static_cast < uint16_t > ( how.port ) ) : os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( how.port ) );
	bool relayed = !how.relay.empty ( );

	sharing_stop ( of, share_refusal::CLOSED, now );

	if ( relayed && !os::address_parse ( how.relay.get ( ), relay ) ) {

		why = stock::writer ( ).add ( how.relay ).add ( " is not the address of a relay" ).take ( );

		return false;

	}

	if ( relayed )
		at = os::address_toward ( relay );

	if ( !sharing_secret ( how.entropy, of.secret ) || !sharing_begin ( of, doc, how, linking ) ) {

		why = stock::text ( ENDPOINT_NO_RANDOM );

		return false;

	}

	bool fine = how.hub ? net::endpoint_open_hub ( of.link, linking, *how.hub, why ) : net::endpoint_open_socket ( of.link, linking, at, why );

	if ( fine )
		net::endpoint_serve ( of.link );

	if ( !fine || ( relayed && !net::endpoint_offer ( of.link, relay, false, stock::text ( ), now, why ) ) ) {

		sharing_stop ( of, share_refusal::CLOSED, now );

		return false;

	}

	of.hosting = true;
	of.editing = true;
	of.me = 0;
	of.state = share_state::OPEN;
	of.place = relayed ? stock::text ( ) : os::address_print ( net::endpoint_address ( of.link ) );

	stock::text invite = sharing_invite ( of );

	if ( !how.note.empty ( ) && os::file_replace ( how.note, invite.get ( ), invite.size ( ) ) == os::file_error::NONE )
		of.note = how.note;

	return true;

}

bool workshop::sharing_join ( share_session& of, document& doc, const char* invite, const share_opening& how, int64_t now, stock::text& why ) {

	net::link_settings linking;
	os::net_address at;
	stock::text place;
	char code [ NOTES_CODE_LETTERS + 1 ] = { };

	sharing_stop ( of, share_refusal::CLOSED, now );

	if ( !words_invite ( stock::text ( invite ), place, of.secret ) ) {

		why = stock::text ( "an invitation is a code or an address, a slash and twelve letters and digits" );

		return false;

	}

	bool coded = net::notes_code_read ( place.get ( ), code );

	if ( coded ? !os::address_parse ( how.relay.get ( ), at ) : !os::address_parse ( place.get ( ), at ) ) {

		why = coded ? stock::text ( "joining by a code needs the address of the relay it came from" ) : stock::writer ( ).add ( place ).add ( " is neither an address nor a code" ).take ( );

		return false;

	}

	if ( !sharing_begin ( of, doc, how, linking ) ) {

		why = stock::text ( ENDPOINT_NO_RANDOM );

		return false;

	}

	linking.links_most = 1;

	if ( coded )
		linking.code = stock::text ( code );

	bool fine = how.hub ? net::endpoint_open_hub ( of.link, linking, *how.hub, why ) : net::endpoint_open_socket ( of.link, linking, os::address_toward ( at ), why );

	if ( !fine || !net::endpoint_connect ( of.link, at, now, why ) ) {

		sharing_stop ( of, share_refusal::CLOSED, now );

		return false;

	}

	of.hosting = false;
	of.editing = false;
	of.state = share_state::KNOCKING;

	return true;

}

void workshop::sharing_stop ( share_session& of, share_refusal why, int64_t now ) {

	if ( of.state == share_state::OFF && !of.doc )
		return;

	net::endpoint_close ( of.link, now );
	of.link.links.clear ( );
	of.state = share_state::OFF;
	of.ended = why;
	of.people.clear ( );
	of.heard.clear ( );
	of.arriving.clear ( );
	of.place = stock::text ( );
	of.welcome = stock::text ( );
	of.welcomed = 0;
	of.watched = -1;

	if ( !of.note.empty ( ) )
		os::file_remove ( of.note );

	of.note = stock::text ( );

	if ( of.doc ) {

		of.doc->shared = false;
		of.doc->sent.clear ( );

	}

	of.doc = nullptr;

}

bool workshop::sharing_settled ( const share_session& of ) {

	if ( of.state != share_state::OPEN )
		return true;

	if ( of.waiting > 0 || !of.doc->sent.empty ( ) )
		return false;

	for ( const net::link& one : of.link.links )
		if ( net::reliable_waiting ( one.reliable_out ) > 0 )
			return false;

	return true;

}

void workshop::sharing_finish ( share_session& of ) {

	int64_t until = os::clock_now ( ) + SHARING_FINISH_MOST;

	while ( !sharing_settled ( of ) && os::clock_now ( ) < until ) {

		sharing_update ( of, os::clock_now ( ) );
		os::clock_rest ( SHARING_FINISH_STEP );

	}

	sharing_stop ( of, share_refusal::NONE, os::clock_now ( ) );

}

stock::text workshop::sharing_invite ( const share_session& of ) {

	return sharing_invite_with ( of, of.secret );

}

bool workshop::sharing_welcome ( share_session& of, stock::text& invite ) {

	of.welcomed = 0;

	if ( !sharing_secret ( os::entropy_fill, of.welcome ) )
		return false;

	invite = sharing_invite_with ( of, of.welcome );

	return !invite.empty ( );

}

void workshop::sharing_welcome_end ( share_session& of, int64_t now ) {

	of.welcome = stock::text ( );

	if ( of.welcomed )
		sharing_remove ( of, of.welcomed, now );

	of.welcomed = 0;

}

stock::text workshop::sharing_invite_with ( const share_session& of, const stock::text& secret ) {

	const net::route& through = of.link.wire.through;
	stock::text place = through.state == net::route_state::OPEN ? words_grouped ( through.code, NOTES_CODE_LETTERS ) : of.place;

	if ( !of.hosting || of.state != share_state::OPEN || place.empty ( ) )
		return stock::text ( );

	return stock::writer ( ).add ( place ).letter ( '/' ).add ( words_grouped ( secret.get ( ), secret.size ( ) ) ).take ( );

}

bool workshop::sharing_let_in ( share_session& of, uint32_t person, bool editing ) {

	share_person* one = sharing_person ( of, person );
	stock::pack_writer made;

	if ( !of.hosting || !one || one->leaving || ( one->state != share_state::WAITING && one->state != share_state::OPEN ) )
		return false;

	bool fresh = one->state == share_state::WAITING;

	one->state = share_state::OPEN;
	one->editing = editing;
	made.u8 ( static_cast < uint8_t > ( share_word::LET_IN ) );
	made.varint ( one->id );
	made.u8 ( editing ? 1 : 0 );
	words_text ( made, of.file, LEVELS_PATH_MOST );
	sharing_send ( of, one->link, made );

	if ( fresh )
		sharing_send_scene ( of, *one );

	sharing_send_people ( of );

	return true;

}

bool workshop::sharing_remove ( share_session& of, uint32_t person, int64_t now ) {

	share_person* one = sharing_person ( of, person );
	stock::pack_writer made;

	if ( !of.hosting || !one || one->leaving )
		return false;

	made.u8 ( static_cast < uint8_t > ( share_word::REFUSED ) );
	made.u8 ( static_cast < uint8_t > ( share_refusal::NOT_WANTED ) );
	sharing_send ( of, one->link, made );
	one->leaving = now + SHARING_GOODBYE;
	one->editing = false;

	return true;

}

bool workshop::sharing_look ( share_session& of, uint32_t person, bool follow ) {

	const share_person* one = sharing_person ( of, person );

	if ( !one || one->state != share_state::OPEN || ( !of.hosting && person == of.me ) )
		return false;

	of.watched = person;
	of.following = follow;
	of.shown = false;

	return true;

}

const workshop::share_place* workshop::sharing_look_next ( share_session& of ) {

	if ( of.watched < 0 )
		return nullptr;

	const share_person* one = sharing_person ( of, static_cast < uint32_t > ( of.watched ) );

	if ( !one || one->state != share_state::OPEN ) {

		of.watched = -1;

		return nullptr;

	}

	const share_place& at = one->place;
	bool ready = at.reach > 0.0f || ( !at.chosen.empty ( ) && journal_entity ( *of.doc, at.chosen [ 0 ] ).valid ( ) );

	if ( !ready || ( of.shown && sharing_place_same ( at, of.seen ) ) )
		return nullptr;

	of.seen = at;
	of.shown = true;

	if ( !of.following )
		of.watched = -1;

	return &of.seen;

}

bool workshop::sharing_place_same ( const share_place& a, const share_place& b ) {

	bool same = a.space == b.space && a.yaw == b.yaw && a.pitch == b.pitch && a.reach == b.reach && a.chosen.count ( ) == b.chosen.count ( );

	for ( int32_t i = 0; i < 3; i++ )
		same = same && a.at [ i ] == b.at [ i ];

	for ( int32_t i = 0; same && i < a.chosen.count ( ); i++ )
		same = a.chosen [ i ] == b.chosen [ i ];

	return same;

}

void workshop::sharing_place_changed ( share_session& of ) {

	if ( !of.doc || of.doc->sent.empty ( ) )
		return;

	of.mine.chosen.clear ( );

	for ( const journal_op& op : of.doc->sent.back ( ).ops )
		if ( op.id && of.mine.chosen.find ( op.id ) < 0 && of.mine.chosen.count ( ) < SHARING_CHOSEN_MOST )
			of.mine.chosen.push ( op.id );

	world::entity first = of.mine.chosen.empty ( ) ? world::entity ( ) : journal_entity ( *of.doc, of.mine.chosen [ 0 ] );

	if ( first.valid ( ) ) {

		stock::vector3d at = world::transforms_world ( *of.doc->in, first ).position;

		of.mine.at [ 0 ] = at.x;
		of.mine.at [ 1 ] = at.y;
		of.mine.at [ 2 ] = at.z;

	}

}

bool workshop::sharing_editable ( const share_session& of ) {

	return of.state == share_state::OFF || ( of.state == share_state::OPEN && of.editing );

}

void workshop::sharing_tell ( share_session& of, const share_activity& one ) {

	share_activity mine = one;
	stock::pack_writer made;

	if ( of.state != share_state::OPEN )
		return;

	mine.person = of.me;
	sharing_keep_activity ( of, mine );
	made.u8 ( static_cast < uint8_t > ( share_word::ACTIVITY ) );
	words_activity ( made, mine );
	sharing_send_all ( of, made );

}

void workshop::sharing_update ( share_session& of, int64_t now ) {

	if ( of.state == share_state::OFF )
		return;

	if ( !of.doc->shared ) {

		sharing_stop ( of, share_refusal::CLOSED, now );
		of.problem = stock::text ( "another scene was opened" );

		return;

	}

	net::endpoint_update ( of.link, now );
	sharing_events ( of, now );

	if ( of.state == share_state::OFF )
		return;

	if ( of.hosting && of.link.wire.through.state == net::route_state::FAILED ) {

		of.problem = stock::text ( net::notes_refusal_name ( of.link.wire.through.refusal ) );
		sharing_stop ( of, share_refusal::CLOSED, now );

		return;

	}

	for ( int32_t link = 0; link < of.link.links.count ( ); link++ ) {

		net::delivered got;

		while ( of.state != share_state::OFF && net::endpoint_receive ( of.link, link, got ) )
			sharing_hear ( of, link, got, now );

	}

	if ( of.state == share_state::OFF )
		return;

	for ( int32_t i = of.people.count ( ) - 1; of.hosting && i >= 0; i-- ) {

		share_person& one = of.people [ i ];
		bool late = one.state == share_state::KNOCKING && now - one.since > SHARING_KNOCK_MOST;
		bool behind = one.link < of.link.links.count ( ) && net::reliable_waiting ( of.link.links [ one.link ].reliable_out ) > SHARING_BEHIND_MOST;

		if ( !late && !behind && !( one.leaving && now >= one.leaving ) )
			continue;

		net::endpoint_disconnect ( of.link, one.link, now );
		sharing_forget ( of, i );

	}

	if ( of.state != share_state::OPEN )
		return;

	if ( !of.doc->open ) {

		sharing_own_steps ( of );
		sharing_heard_steps ( of );

	}

	if ( now >= of.places_due ) {

		of.places_due = now + SHARING_PLACES_EVERY;
		sharing_send_places ( of );

	}

	if ( of.hosting && now >= of.check_due && of.checked != of.number && !of.doc->open ) {

		of.check_due = now + SHARING_CHECK_EVERY;
		of.checked = of.number;
		sharing_send_check ( of );

	}

}

void workshop::sharing_events ( share_session& of, int64_t now ) {

	stock::list < net::link_event > events = stock::move ( of.link.events );

	of.link.events = stock::list < net::link_event > ( );

	for ( const net::link_event& one : events ) {

		if ( one.kind == net::link_event_kind::CONNECTED && of.hosting ) {

			share_person made;

			made.id = of.next_person++;
			made.link = one.link;
			made.since = now;
			of.people.push ( made );

			continue;

		}

		if ( one.kind == net::link_event_kind::CONNECTED ) {

			uint8_t proof [ SHA256_SIZE ] = { };
			stock::pack_writer made;

			words_proof ( of.secret, SHARING_GUEST_LABEL, net::endpoint_link ( of.link, one.link )->script, proof );
			made.u8 ( static_cast < uint8_t > ( share_word::KNOCK ) );
			made.raw ( proof, SHA256_SIZE );
			words_text ( made, of.name, SHARING_NAME_MOST );
			sharing_send ( of, one.link, made );

			continue;

		}

		if ( !of.hosting ) {

			sharing_stop ( of, one.why == net::link_end::DENIED_VERSION ? share_refusal::VERSION : one.why == net::link_end::DISCONNECTED ? share_refusal::CLOSED : share_refusal::LOST, now );

			return;

		}

		for ( int32_t i = of.people.count ( ) - 1; i >= 0; i-- )
			if ( of.people [ i ].link == one.link )
				sharing_forget ( of, i );

	}

}

void workshop::sharing_hear ( share_session& of, int32_t link, const net::delivered& got, int64_t now ) {

	stock::pack_reader in ( got.bytes.data ( ), got.bytes.count ( ) );
	share_word word = static_cast < share_word > ( in.u8 ( ) );

	if ( in.failed )
		return;

	if ( !of.hosting ) {

		sharing_guest_hears ( of, word, in, now );

		return;

	}

	share_person* from = sharing_linked ( of, link );

	if ( from && !from->leaving )
		sharing_host_hears ( of, *from, word, in, now );

}

void workshop::sharing_knocked ( share_session& of, share_person& from, stock::pack_reader& in, int64_t now ) {

	const net::handshake_script& said = net::endpoint_link ( of.link, from.link )->script;
	uint8_t given [ SHA256_SIZE ] = { };
	uint8_t proof [ SHA256_SIZE ] = { };
	stock::pack_writer made;
	bool whole = in.raw ( given, SHA256_SIZE ) && words_text ( in, from.name, SHARING_NAME_MOST );

	words_proof ( of.welcome, SHARING_GUEST_LABEL, said, proof );

	bool welcome = !of.welcome.empty ( ) && stock::sealing_same ( given, proof, SHA256_SIZE );

	words_proof ( of.secret, SHARING_GUEST_LABEL, said, proof );

	if ( !whole || ( !welcome && !stock::sealing_same ( given, proof, SHA256_SIZE ) ) ) {

		made.u8 ( static_cast < uint8_t > ( share_word::REFUSED ) );
		made.u8 ( static_cast < uint8_t > ( share_refusal::SECRET ) );
		sharing_send ( of, from.link, made );
		from.leaving = now + SHARING_GOODBYE;

		return;

	}

	from.state = share_state::WAITING;
	words_proof ( welcome ? of.welcome : of.secret, SHARING_HOST_LABEL, said, proof );
	made.u8 ( static_cast < uint8_t > ( share_word::OPENED ) );
	made.raw ( proof, SHA256_SIZE );
	sharing_send ( of, from.link, made );

	if ( !welcome )
		return;

	of.welcome = stock::text ( );
	of.welcomed = from.id;
	sharing_let_in ( of, from.id, true );

}

void workshop::sharing_host_hears ( share_session& of, share_person& from, share_word word, stock::pack_reader& in, int64_t now ) {

	if ( from.state == share_state::KNOCKING && word == share_word::KNOCK ) {

		sharing_knocked ( of, from, in, now );

		return;

	}

	if ( from.state != share_state::OPEN )
		return;

	if ( word == share_word::STEP ) {

		share_heard given;
		uint32_t claimed = 0;

		given.person = from.id;

		if ( !words_step ( in, claimed, given.step ) || !from.editing )
			given.step.ops.clear ( );

		of.heard.push ( stock::move ( given ) );

	}

	if ( word == share_word::PLACES ) {

		share_place place;

		if ( words_place ( in, place ) ) {

			place.person = from.id;
			from.place = place;

		}

	}

	if ( word == share_word::ACTIVITY ) {

		share_activity one;
		stock::pack_writer made;

		if ( !words_activity ( in, one ) )
			return;

		one.person = from.id;
		sharing_keep_activity ( of, one );
		made.u8 ( static_cast < uint8_t > ( share_word::ACTIVITY ) );
		words_activity ( made, one );
		sharing_send_all ( of, made );

	}

	if ( word == share_word::AGAIN && net::reliable_waiting ( of.link.links [ from.link ].reliable_out ) == 0 )
		sharing_send_scene ( of, from );

}

void workshop::sharing_guest_hears ( share_session& of, share_word word, stock::pack_reader& in, int64_t now ) {

	if ( word == share_word::REFUSED ) {

		uint8_t why = in.u8 ( );

		sharing_stop ( of, why == static_cast < uint8_t > ( share_refusal::SECRET ) ? share_refusal::SECRET : share_refusal::NOT_WANTED, now );

		return;

	}

	if ( of.state == share_state::KNOCKING ) {

		uint8_t given [ SHA256_SIZE ] = { };
		uint8_t proof [ SHA256_SIZE ] = { };

		words_proof ( of.secret, SHARING_HOST_LABEL, net::endpoint_link ( of.link, 0 )->script, proof );

		if ( word == share_word::OPENED && in.raw ( given, SHA256_SIZE ) && stock::sealing_same ( given, proof, SHA256_SIZE ) )
			of.state = share_state::WAITING;
		else
			sharing_stop ( of, share_refusal::SECRET, now );

		return;

	}

	if ( word == share_word::LET_IN ) {

		stock::text file;

		of.me = static_cast < uint32_t > ( in.varint ( ) );
		of.editing = in.u8 ( ) != 0;

		if ( of.state != share_state::WAITING )
			return;

		if ( !words_text ( in, file, LEVELS_PATH_MOST ) || !sharing_open_file ( of, file ) ) {

			sharing_stop ( of, share_refusal::LOST, now );

			return;

		}

		of.state = share_state::LOADING;

		return;

	}

	if ( of.state == share_state::WAITING )
		return;

	if ( word == share_word::SCENE ) {

		uint64_t whole = in.varint ( );
		int64_t number = static_cast < int64_t > ( in.varint ( ) );
		bool first = in.u8 ( ) != 0;

		if ( in.failed || whole > SHARING_SCENE_MOST )
			return;

		if ( first ) {

			of.arriving.clear ( );
			of.arriving_size = static_cast < int32_t > ( whole );
			of.heard.clear ( );

		}

		if ( of.arriving.count ( ) + in.left_bytes ( ) > of.arriving_size )
			return;

		of.arriving.add ( reinterpret_cast < const char* > ( in.bytes + in.at ), in.left_bytes ( ) );

		if ( of.arriving.count ( ) < of.arriving_size )
			return;

		journal_cancel ( *of.doc );

		if ( !sharing_load ( *of.doc, of.arriving.data ( ), of.arriving.count ( ), of.problem ) ) {

			sharing_stop ( of, share_refusal::LOST, now );

			return;

		}

		of.arriving.clear ( );
		of.number = number;
		of.waiting = 0;
		of.loads++;
		of.state = share_state::OPEN;

	}

	if ( word == share_word::STEP ) {

		share_heard given;

		if ( words_step ( in, given.person, given.step ) )
			of.heard.push ( stock::move ( given ) );
		else
			sharing_ask_again ( of );

	}

	if ( word == share_word::PEOPLE ) {

		uint8_t count = in.u8 ( );
		stock::list < share_person > people;

		for ( uint8_t i = 0; i < count && i <= SHARING_PEOPLE_MOST; i++ ) {

			share_person one;

			one.id = static_cast < uint32_t > ( in.varint ( ) );
			one.editing = in.u8 ( ) != 0;
			one.state = share_state::OPEN;

			if ( !words_text ( in, one.name, SHARING_NAME_MOST ) )
				return;

			if ( const share_person* known = sharing_person ( of, one.id ) )
				one.place = known->place;

			people.push ( stock::move ( one ) );

		}

		of.people = stock::move ( people );

	}

	if ( word == share_word::PLACES ) {

		uint8_t count = in.u8 ( );

		for ( uint8_t i = 0; i < count; i++ ) {

			share_place place;

			if ( !words_place ( in, place ) )
				return;

			if ( share_person* one = sharing_person ( of, place.person ) )
				one->place = place;

		}

	}

	if ( word == share_word::ACTIVITY ) {

		share_activity one;

		if ( words_activity ( in, one ) && one.person != of.me )
			sharing_keep_activity ( of, one );

	}

	if ( word == share_word::CHECK ) {

		int64_t number = static_cast < int64_t > ( in.varint ( ) );
		uint64_t hash = in.u64 ( );

		if ( in.failed || of.doc->open )
			return;

		sharing_own_steps ( of );
		sharing_heard_steps ( of );

		if ( number == of.number && of.waiting == 0 && hash != sharing_hash ( *of.doc ) )
			sharing_ask_again ( of );

	}

}

void workshop::sharing_send ( share_session& of, int32_t link, stock::pack_writer& made, net::channel on ) {

	made.finish ( );
	net::endpoint_send ( of.link, link, on, made.bytes.data ( ), made.bytes.count ( ) );

}

void workshop::sharing_send_all ( share_session& of, stock::pack_writer& made, net::channel on ) {

	if ( !of.hosting ) {

		sharing_send ( of, 0, made, on );

		return;

	}

	for ( const share_person& one : of.people )
		if ( one.state == share_state::OPEN && !one.leaving )
			sharing_send ( of, one.link, made, on );

}

void workshop::sharing_send_scene ( share_session& of, const share_person& to ) {

	stock::text whole = sharing_scene ( *of.doc );

	for ( int32_t at = 0; at < whole.size ( ); at += SHARING_PART ) {

		stock::pack_writer made;

		made.u8 ( static_cast < uint8_t > ( share_word::SCENE ) );
		made.varint ( static_cast < uint64_t > ( whole.size ( ) ) );
		made.varint ( static_cast < uint64_t > ( of.number ) );
		made.u8 ( at == 0 ? 1 : 0 );
		made.raw ( whole.get ( ) + at, ( whole.size ( ) - at < SHARING_PART ? whole.size ( ) - at : SHARING_PART ) );
		sharing_send ( of, to.link, made );

	}

}

void workshop::sharing_ask_again ( share_session& of ) {

	stock::pack_writer made;

	made.u8 ( static_cast < uint8_t > ( share_word::AGAIN ) );
	sharing_send ( of, 0, made );

}

void workshop::sharing_send_people ( share_session& of ) {

	stock::pack_writer body;
	stock::pack_writer made;
	uint8_t count = 1;

	body.varint ( 0 );
	body.u8 ( 1 );
	words_text ( body, of.name, SHARING_NAME_MOST );

	for ( const share_person& one : of.people ) {

		if ( one.state != share_state::OPEN || one.leaving )
			continue;

		body.varint ( one.id );
		body.u8 ( one.editing ? 1 : 0 );
		words_text ( body, one.name, SHARING_NAME_MOST );
		count++;

	}

	made.u8 ( static_cast < uint8_t > ( share_word::PEOPLE ) );
	made.u8 ( count );
	made.add ( body );
	sharing_send_all ( of, made );

}

void workshop::sharing_send_places ( share_session& of ) {

	stock::pack_writer made;

	made.u8 ( static_cast < uint8_t > ( share_word::PLACES ) );

	if ( !of.hosting ) {

		words_place ( made, of.mine );
		sharing_send_all ( of, made, net::channel::SEQUENCED );

		return;

	}

	stock::pack_writer body;
	uint8_t count = 1;

	of.mine.person = 0;
	words_place ( body, of.mine );

	for ( const share_person& one : of.people ) {

		stock::pack_writer more;

		if ( one.state != share_state::OPEN || one.leaving )
			continue;

		words_place ( more, one.place );

		if ( body.byte_count ( ) + more.byte_count ( ) > LINKS_SINGLE_MOST - 2 )
			break;

		body.add ( more );
		count++;

	}

	made.u8 ( count );
	made.add ( body );
	sharing_send_all ( of, made, net::channel::SEQUENCED );

}

void workshop::sharing_send_check ( share_session& of ) {

	stock::pack_writer made;

	made.u8 ( static_cast < uint8_t > ( share_word::CHECK ) );
	made.varint ( static_cast < uint64_t > ( of.number ) );
	made.u64 ( sharing_hash ( *of.doc ) );
	sharing_send_all ( of, made );

}

void workshop::sharing_keep_activity ( share_session& of, const share_activity& one ) {

	if ( of.activity.count ( ) >= SHARING_ACTIVITY_MOST )
		of.activity.remove ( 0 );

	of.activity.push ( one );
	of.activities++;

}

void workshop::sharing_own_steps ( share_session& of ) {

	for ( journal_step& step : of.doc->sent ) {

		stock::pack_writer made;

		if ( step.actor.empty ( ) )
			step.actor = of.name;

		made.u8 ( static_cast < uint8_t > ( share_word::STEP ) );
		words_step ( made, of.me, step );
		sharing_send_all ( of, made );

		if ( of.hosting )
			of.number++;
		else
			of.waiting++;

	}

	of.doc->sent.clear ( );

}

void workshop::sharing_heard_steps ( share_session& of ) {

	for ( share_heard& given : of.heard ) {

		if ( !of.hosting ) {

			sharing_guest_takes ( of, given );

			continue;

		}

		stock::pack_writer made;

		journal_rebase ( *of.doc, given.step, false );
		given.step.own = of.welcomed != 0 && given.person == of.welcomed;
		of.number++;
		made.u8 ( static_cast < uint8_t > ( share_word::STEP ) );
		words_step ( made, given.person, given.step );
		sharing_send_all ( of, made );

		if ( given.step.ops.empty ( ) )
			continue;

		of.doc->steps.push ( stock::move ( given.step ) );
		of.doc->at = of.doc->steps.count ( );

	}

	of.heard.clear ( );

}

void workshop::sharing_guest_takes ( share_session& of, share_heard& given ) {

	document& doc = *of.doc;
	int32_t first = doc.steps.count ( ) - of.waiting;
	bool mine = given.person == of.me && of.waiting > 0;

	of.number++;

	if ( mine && given.step.ops.empty ( ) )
		of.undone++;

	if ( mine && sharing_same_ops ( doc.steps [ first ], given.step ) ) {

		of.waiting--;

		if ( doc.steps [ first ].ops.empty ( ) )
			doc.steps.remove ( first );

		doc.at = doc.steps.count ( );

		return;

	}

	for ( int32_t i = doc.steps.count ( ) - 1; i >= first; i-- )
		for ( int32_t op = doc.steps [ i ].ops.count ( ) - 1; op >= 0; op-- )
			journal_apply ( doc, doc.steps [ i ].ops [ op ], false );

	for ( const journal_op& op : given.step.ops )
		journal_apply ( doc, op, true );

	bool nothing = given.step.ops.empty ( );

	if ( mine ) {

		doc.steps [ first ].ops = stock::move ( given.step.ops );
		of.waiting--;

	} else if ( !nothing ) {

		given.step.own = false;
		doc.steps.insert ( first, stock::move ( given.step ) );

	}

	if ( mine && nothing )
		doc.steps.remove ( first );

	for ( int32_t i = doc.steps.count ( ) - of.waiting; i < doc.steps.count ( ); i++ )
		journal_rebase ( doc, doc.steps [ i ], false );

	doc.at = doc.steps.count ( );

}

bool workshop::sharing_same_ops ( const journal_step& a, const journal_step& b ) {

	if ( a.ops.count ( ) != b.ops.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.ops.count ( ); i++ ) {

		const journal_op& one = a.ops [ i ];
		const journal_op& other = b.ops [ i ];

		if ( one.id != other.id || one.type != other.type || one.file != other.file || one.after != other.after )
			return false;

	}

	return true;

}

bool workshop::sharing_load ( document& doc, const char* letters, int32_t size, stock::text& why ) {

	stock::text whole ( letters, size );
	int32_t line = whole.find ( "\n" );
	stock::list < world::entity > leaving;

	if ( line < 0 )
		return false;

	for ( int32_t index = 0; index < doc.in->entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( doc.in->entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::scene_of ( *doc.in, one ) == doc.scene )
			leaving.push ( one );

	}

	for ( world::entity one : leaving )
		world::world_destroy ( *doc.in, one );

	doc.steps.clear ( );
	doc.sent.clear ( );
	doc.at = 0;
	doc.saved = JOURNAL_LOST;

	return world::scene_apply ( *doc.in, doc.scene, whole.get ( ) + line + 1, whole.size ( ) - line - 1, why );

}

bool workshop::sharing_open_file ( share_session& of, const stock::text& file ) {

	if ( !of.open )
		return true;

	if ( !words_scene_fine ( file ) ) {

		of.problem = stock::text ( "the host's scene has no name that can be used here" );

		return false;

	}

	of.doc->shared = false;

	bool fine = of.open ( of.given, file, of.problem );

	of.doc->shared = true;
	of.doc->sent.clear ( );
	of.file = file;

	return fine;

}

stock::text workshop::sharing_scene ( const document& doc ) {

	stock::lines_writer out;

	world::scenes_save ( *doc.in, doc.scene, out );

	return out.out.take ( );

}

uint64_t workshop::sharing_hash ( const document& doc ) {

	uint64_t sum = 0;

	for ( int32_t index = 0; index < doc.in->entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( doc.in->entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::scene_of ( *doc.in, one ) == doc.scene )
			sum += stock::hash_of ( journal_capture ( *doc.in, one, TYPES_NONE ) );

	}

	return sum;

}

workshop::share_person* workshop::sharing_person ( share_session& of, uint32_t id ) {

	for ( share_person& one : of.people )
		if ( one.id == id )
			return &one;

	return nullptr;

}

workshop::share_person* workshop::sharing_linked ( share_session& of, int32_t link ) {

	for ( share_person& one : of.people )
		if ( one.link == link )
			return &one;

	return nullptr;

}

void workshop::sharing_forget ( share_session& of, int32_t index ) {

	bool known = of.people [ index ].state == share_state::OPEN;

	of.people.remove ( index );

	if ( known )
		sharing_send_people ( of );

}

bool workshop::sharing_secret ( bool ( *entropy ) ( void* into, int64_t size ), stock::text& out ) {

	stock::writer letters;

	while ( letters.size ( ) < SHARING_SECRET_LETTERS ) {

		uint8_t drawn = 0;

		if ( !entropy ( &drawn, 1 ) )
			return false;

		drawn &= 31;

		if ( drawn < NOTES_CODE_CHOICES )
			letters.letter ( NOTES_CODE_FROM [ drawn ] );

	}

	out = letters.take ( );

	return true;

}