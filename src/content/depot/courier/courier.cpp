#include "content/depot/courier/courier.h"
#include "os/network/naming/naming.h"
#include "os/network/steady/steady.h"
#include "os/random/entropy/entropy.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit content::courier_state content::courier_now;

void content::courier_close ( ) {

	os::lock_hold hold ( courier_now.lock );

	if ( !courier_now.idle )
		return;

	for ( courier_line& one : *courier_now.idle )
		os::tcp_close ( one.socket );

	stock::destroy ( courier_now.idle );
	courier_now.idle = nullptr;
	courier_now.said.store ( static_cast < int32_t > ( courier_said::UNUSED ) );

}

content::courier_said content::courier_take ( const stock::text& place, const stock::text& root, const cache_key& key, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > held;
	speaking_head head;

	head.kind = speaking_kind::TAKE;
	head.key = key;

	courier_said said = courier_ask ( place, root, head, nullptr, 0, held );

	if ( said != courier_said::FINE )
		return said;

	if ( held.count ( ) < CACHE_HEAD || stock::hash_bytes ( held.data ( ) + CACHE_HEAD, held.count ( ) - CACHE_HEAD ) != stock::read_le64 ( held.data ( ) ) )
		return courier_said::MISSING;

	out.clear ( );
	out.add ( held.data ( ) + CACHE_HEAD, held.count ( ) - CACHE_HEAD );

	return courier_said::FINE;

}

content::courier_said content::courier_put ( const stock::text& place, const stock::text& root, const cache_key& key, const stock::list < uint8_t >& bytes ) {

	stock::list < uint8_t > held;
	stock::list < uint8_t > answer;
	speaking_head head;

	if ( bytes.count ( ) > SPEAKING_BODY_MOST - CACHE_HEAD )
		return courier_said::FULL;

	held.resize ( CACHE_HEAD );
	stock::write_le64 ( held.data ( ), stock::hash_bytes ( bytes.data ( ), bytes.count ( ) ) );
	held.add ( bytes.data ( ), bytes.count ( ) );
	head.kind = speaking_kind::PUT;
	head.key = key;

	return courier_ask ( place, root, head, held.data ( ), held.count ( ), answer );

}

content::courier_said content::courier_figures ( const stock::text& place, const stock::text& root, speaking_figures& out ) {

	stock::list < uint8_t > held;
	speaking_head head;

	head.kind = speaking_kind::FIGURES;

	courier_said said = courier_ask ( place, root, head, nullptr, 0, held );

	if ( said != courier_said::FINE )
		return said;

	if ( held.count ( ) != SPEAKING_FIGURES )
		return courier_said::AWAY;

	speaking_figures_read ( held.data ( ), out );

	return said;

}

content::courier_said content::courier_ask ( const stock::text& place, const stock::text& root, const speaking_head& head, const uint8_t* body, int32_t size, stock::list < uint8_t >& out ) {

	courier_line line;
	courier_said said = courier_said::AWAY;

	while ( courier_find ( place, root, line ) ) {

		said = courier_talk ( line, head, body, size, out );

		if ( said != courier_said::AWAY )
			break;

		os::tcp_close ( line.socket );

	}

	if ( line.socket.state != os::tcp_state::OPEN ) {

		line.place = place;
		line.root = root;
		said = courier_open ( line );

		if ( said == courier_said::FINE )
			said = courier_talk ( line, head, body, size, out );

	}

	courier_now.said.store ( static_cast < int32_t > ( said == courier_said::AWAY || said == courier_said::REFUSED ? said : courier_said::FINE ) );

	if ( said == courier_said::AWAY || said == courier_said::REFUSED )
		os::tcp_close ( line.socket );
	else
		courier_keep ( line );

	return said;

}

content::courier_said content::courier_talk ( courier_line& line, const speaking_head& head, const uint8_t* body, int32_t size, stock::list < uint8_t >& out ) {

	uint8_t bytes [ SPEAKING_HEAD ];
	speaking_head asked = head;
	speaking_head answer;

	asked.size = size;
	speaking_write ( asked, bytes );
	out.clear ( );

	if ( os::steady_send ( line.socket, bytes, SPEAKING_HEAD, COURIER_STUCK ) != os::socket_error::NONE || os::steady_send ( line.socket, body, size, COURIER_STUCK ) != os::socket_error::NONE || os::steady_receive_all ( line.socket, bytes, SPEAKING_HEAD, COURIER_STUCK ) != os::socket_error::NONE )
		return courier_said::AWAY;

	if ( !speaking_read ( bytes, answer ) || answer.kind != head.kind || !( answer.key == head.key ) )
		return courier_said::AWAY;

	for ( int32_t left = static_cast < int32_t > ( answer.size ); left > 0; ) {

		int32_t before = out.count ( );
		int32_t part = stock::min ( left, COURIER_CHUNK );

		out.resize ( before + part );

		if ( os::steady_receive_all ( line.socket, out.data ( ) + before, part, COURIER_STUCK ) != os::socket_error::NONE )
			return courier_said::AWAY;

		left -= part;

	}

	if ( answer.state == speaking_state::FINE )
		return courier_said::FINE;

	return answer.state == speaking_state::MISSING ? courier_said::MISSING : answer.state == speaking_state::FULL ? courier_said::FULL : courier_said::REFUSED;

}

bool content::courier_join ( courier_line& line, const stock::list < os::net_address >& places, uint16_t port ) {

	for ( const os::net_address& one : places )
		if ( os::steady_connect ( line.socket, os::address_moved ( one, port ), COURIER_CONNECT ) == os::socket_error::NONE )
			return true;

	return false;

}

content::courier_said content::courier_open ( courier_line& line ) {

	os::net_address at;
	stock::list < os::net_address > places;
	stock::text why;
	uint8_t bytes [ SPEAKING_HEAD + SPEAKING_NONCE ];
	uint8_t ours [ SPEAKING_NONCE ];
	uint8_t key [ SPEAKING_KEY ];
	speaking_head head;
	stock::text name;

	if ( !speaking_address ( line.place, at, name, why ) )
		return courier_said::AWAY;

	if ( name.empty ( ) )
		places.push ( at );
	else
		os::naming_find ( name, places );

	if ( !os::entropy_fill ( ours, SPEAKING_NONCE ) || !courier_join ( line, places, at.port ) )
		return courier_said::AWAY;

	courier_now.opened.add ( 1 );
	head.size = SPEAKING_NONCE;
	speaking_write ( head, bytes );
	stock::bytes_copy ( bytes + SPEAKING_HEAD, ours, SPEAKING_NONCE );

	if ( os::steady_send ( line.socket, bytes, SPEAKING_HEAD + SPEAKING_NONCE, COURIER_STUCK ) != os::socket_error::NONE || os::steady_receive_all ( line.socket, bytes, SPEAKING_HEAD, COURIER_STUCK ) != os::socket_error::NONE || !speaking_read ( bytes, head ) || head.kind != speaking_kind::HELLO || head.size != SPEAKING_NONCE || os::steady_receive_all ( line.socket, bytes + SPEAKING_HEAD, SPEAKING_NONCE, COURIER_STUCK ) != os::socket_error::NONE )
		return courier_said::AWAY;

	if ( head.state == speaking_state::FINE )
		return courier_said::FINE;

	stock::text word = speaking_word ( line.root );

	if ( head.state != speaking_state::LOCKED || word.empty ( ) )
		return courier_said::REFUSED;

	uint8_t theirs [ SPEAKING_NONCE ];

	stock::bytes_copy ( theirs, bytes + SPEAKING_HEAD, SPEAKING_NONCE );
	speaking_key ( word, key );
	head = speaking_head ( );
	head.kind = speaking_kind::PROVE;
	head.size = SPEAKING_PROOF;
	speaking_write ( head, bytes );
	speaking_prove ( key, theirs, ours, bytes + SPEAKING_HEAD );

	if ( os::steady_send ( line.socket, bytes, SPEAKING_HEAD + SPEAKING_PROOF, COURIER_STUCK ) != os::socket_error::NONE || os::steady_receive_all ( line.socket, bytes, SPEAKING_HEAD, COURIER_STUCK ) != os::socket_error::NONE || !speaking_read ( bytes, head ) || head.kind != speaking_kind::PROVE || head.size != 0 )
		return courier_said::AWAY;

	return head.state == speaking_state::FINE ? courier_said::FINE : courier_said::REFUSED;

}

bool content::courier_find ( const stock::text& place, const stock::text& root, courier_line& out ) {

	os::lock_hold hold ( courier_now.lock );

	for ( int32_t i = courier_now.idle ? courier_now.idle->count ( ) - 1 : -1; i >= 0; i-- ) {

		courier_line& one = ( *courier_now.idle ) [ i ];

		if ( !( one.place == place ) || !( one.root == root ) )
			continue;

		out = one;
		courier_now.idle->remove ( i );

		return true;

	}

	return false;

}

void content::courier_keep ( const courier_line& line ) {

	os::lock_hold hold ( courier_now.lock );

	if ( !courier_now.idle )
		courier_now.idle = stock::create < stock::list < courier_line > > ( stock::memory_tag::NET );

	courier_now.idle->push ( line );

	while ( courier_now.idle->count ( ) > COURIER_KEPT_MOST ) {

		os::tcp_close ( ( *courier_now.idle ) [ 0 ].socket );
		courier_now.idle->remove ( 0 );

	}

}

stock::text content::courier_words ( const stock::text& place ) {

	courier_said said = static_cast < courier_said > ( courier_now.said.load ( ) );
	os::net_address at;
	stock::text name;
	stock::text why;
	stock::text shown = speaking_shown ( place );

	if ( !speaking_address ( place, at, name, why ) )
		return why;

	if ( said == courier_said::AWAY )
		return stock::writer ( ).add ( shown ).add ( " does not answer; Lathe goes on without it" ).take ( );

	if ( said == courier_said::REFUSED )
		return stock::writer ( ).add ( shown ).add ( " wants its word; set it with cache_word or " SPEAKING_WORD_VARIABLE ).take ( );

	return said == courier_said::FINE ? stock::writer ( ).add ( shown ).add ( " answers" ).take ( ) : stock::text ( );

}