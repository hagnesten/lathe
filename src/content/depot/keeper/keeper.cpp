#include "content/depot/keeper/keeper.h"
#include "content/importing/importing.h"
#include "os/files/folders/folders.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

content::keeper::~keeper ( ) {

	keeper_close ( *this );

}

bool content::keeper_open ( keeper& of, const stock::text& folder, const os::net_address& at, const stock::text& word, stock::text& why ) {

	keeper_close ( of );

	if ( !os::folder_ready ( folder ) ) {

		why = stock::writer ( ).add ( "cannot make the folder " ).add ( folder ).take ( );

		return false;

	}

	os::socket_error said = os::tcp_listen ( of.listener, at );

	if ( said != os::socket_error::NONE || os::tcp_local ( of.listener, of.place ) != os::socket_error::NONE ) {

		why = stock::writer ( ).add ( "cannot listen on " ).add ( os::address_print ( at ) ).add ( ": " ).add ( os::socket_error_name ( said ) ).take ( );
		os::tcp_close ( of.listener );

		return false;

	}

	of.folder = folder;
	of.locked = !word.empty ( );
	of.saved = os::clock_now ( );

	if ( of.locked )
		speaking_key ( word, of.key );

	keeper_index ( of );
	keeper_trim ( of );

	return true;

}

void content::keeper_close ( keeper& of ) {

	if ( of.changed )
		keeper_uses_save ( of );

	for ( keeper_client* one : of.clients ) {

		os::tcp_close ( one->socket );
		stock::destroy ( one );

	}

	of.clients.clear ( );
	os::tcp_close ( of.listener );
	of.held = 0;

}

void content::keeper_index ( keeper& of ) {

	stock::list < os::folder_entry > groups;
	stock::list < uint8_t > uses;
	int32_t digits = 32;

	of.entries = stock::table < cache_key, keeper_entry > ( );
	of.total = 0;
	os::folder_list ( of.folder, groups );

	for ( const os::folder_entry& group : groups ) {

		stock::list < os::folder_entry > files;

		if ( !group.folder || os::folder_list ( stock::path_join ( of.folder, group.name ), files ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& one : files ) {

			cache_key key;

			if ( one.folder || one.size < CACHE_HEAD || one.name.size ( ) != digits + stock::length ( CACHE_ENDING ) || !one.name.ends ( CACHE_ENDING ) )
				continue;

			stock::scanned high = stock::scan_hex ( one.name.get ( ), digits / 2, key.high );
			stock::scanned low = stock::scan_hex ( one.name.get ( ) + digits / 2, digits / 2, key.low );

			if ( !high.fine || !low.fine || high.used != digits / 2 || low.used != digits / 2 || !( cache_path ( of.folder, key ) == stock::path_join ( stock::path_join ( of.folder, group.name ), one.name ) ) )
				continue;

			of.entries.set ( key, keeper_entry { one.size, one.modified } );
			of.total += one.size;

		}

	}

	if ( os::file_load ( stock::path_join ( of.folder, KEEPER_USES ), uses ) != os::file_error::NONE || uses.count ( ) < KEEPER_USES_HEAD || stock::read_le32 ( uses.data ( ) ) != KEEPER_USES_MARK )
		return;

	for ( int32_t at = KEEPER_USES_HEAD; at + KEEPER_USES_EACH <= uses.count ( ); at += KEEPER_USES_EACH ) {

		const uint8_t* from = uses.data ( ) + at;
		keeper_entry* found = of.entries.find ( cache_key { stock::read_le64 ( from ), stock::read_le64 ( from + 8 ) } );

		if ( found )
			found->used = stock::max ( found->used, static_cast < int64_t > ( stock::read_le64 ( from + 16 ) ) );

	}

}

void content::keeper_uses_save ( keeper& of ) {

	stock::list < uint8_t > out;

	out.resize ( KEEPER_USES_HEAD + of.entries.count ( ) * KEEPER_USES_EACH );
	stock::write_le32 ( out.data ( ), KEEPER_USES_MARK );
	stock::write_le32 ( out.data ( ) + 4, 1 );

	for ( int32_t i = 0; i < of.entries.count ( ); i++ ) {

		uint8_t* to = out.data ( ) + KEEPER_USES_HEAD + i * KEEPER_USES_EACH;

		stock::write_le64 ( to, of.entries.keys [ i ].high );
		stock::write_le64 ( to + 8, of.entries.keys [ i ].low );
		stock::write_le64 ( to + 16, static_cast < uint64_t > ( of.entries.values [ i ].used ) );

	}

	os::file_replace ( stock::path_join ( of.folder, KEEPER_USES ), out.data ( ), out.count ( ), false );
	of.changed = false;
	of.saved = os::clock_now ( );

}

void content::keeper_trim ( keeper& of ) {

	stock::list < keeper_use > order;
	int64_t wanted = of.room - of.room / 10;

	if ( of.total <= of.room )
		return;

	for ( int32_t i = 0; i < of.entries.count ( ); i++ )
		order.push ( keeper_use { of.entries.keys [ i ], of.entries.values [ i ].used } );

	stock::sort_stable ( order, [ ] ( const keeper_use& a, const keeper_use& b ) {

		return a.used < b.used;

	} );

	for ( int32_t i = 0; i < order.count ( ) && of.total > wanted; i++ ) {

		stock::text path = cache_path ( of.folder, order [ i ].key );

		if ( os::file_exists ( path ) && os::file_remove ( path ) != os::file_error::NONE )
			continue;

		of.total -= of.entries.find ( order [ i ].key )->size;
		of.entries.remove ( order [ i ].key );
		of.dropped++;
		of.changed = true;

	}

}

void content::keeper_step ( keeper& of, int64_t nanoseconds ) {

	stock::list < os::socket_watch > watches;
	int32_t count = of.clients.count ( );

	watches.push ( os::tcp_watch ( of.listener, true, false ) );

	for ( const keeper_client* one : of.clients ) {

		bool telling = one->sent < one->out.count ( ) || one->left > 0;

		watches.push ( os::tcp_watch ( one->socket, !telling, telling ) );

	}

	for ( int32_t at = 0; at < watches.count ( ); at += SOCKETS_WAIT_MOST ) {

		int32_t here = stock::min ( SOCKETS_WAIT_MOST, watches.count ( ) - at );
		int32_t groups = ( watches.count ( ) + SOCKETS_WAIT_MOST - 1 ) / SOCKETS_WAIT_MOST;

		os::sockets_wait ( watches.data ( ) + at, here, groups == 1 ? nanoseconds : stock::min ( nanoseconds, 1000000ll ) );

	}

	int64_t now = os::clock_now ( );

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		keeper_client& one = *of.clients [ i ];
		const os::socket_watch& watch = watches [ i + 1 ];
		bool fine = ( !watch.can_read || keeper_hear ( of, one, now ) ) && ( !watch.can_write || keeper_tell ( of, one, now ) );

		if ( fine && !keeper_late ( one, now ) )
			continue;

		of.held -= one.booked;
		os::tcp_close ( one.socket );
		stock::destroy ( &one );
		of.clients.remove_fast ( i );

	}

	if ( watches [ 0 ].can_read )
		keeper_welcome ( of, now );

	if ( of.changed && now - of.saved > KEEPER_SAVE_EVERY )
		keeper_uses_save ( of );

}

bool content::keeper_late ( const keeper_client& client, int64_t now ) {

	bool busy = client.headed || !client.in.empty ( ) || !client.out.empty ( ) || client.left > 0 || !client.known;

	return now - client.heard > ( busy ? KEEPER_STUCK : KEEPER_IDLE );

}

void content::keeper_welcome ( keeper& of, int64_t now ) {

	for ( ;; ) {

		os::tcp_socket socket;
		os::net_address from;

		if ( os::tcp_accept ( of.listener, socket, from ) != os::socket_error::NONE )
			return;

		if ( of.clients.count ( ) >= KEEPER_CLIENTS_MOST ) {

			os::tcp_close ( socket );
			of.refused++;

			continue;

		}

		keeper_client* made = stock::create < keeper_client > ( stock::memory_tag::NET );

		made->socket = socket;
		made->heard = now;
		of.clients.push ( made );

	}

}

bool content::keeper_hear ( keeper& of, keeper_client& client, int64_t now ) {

	int64_t needed = SPEAKING_HEAD + ( client.headed ? client.head.size : 0 );

	while ( client.in.count ( ) < needed ) {

		int32_t before = client.in.count ( );
		int32_t room = static_cast < int32_t > ( stock::min ( needed - before, static_cast < int64_t > ( KEEPER_CHUNK ) ) );
		int32_t got = 0;

		client.in.resize ( before + room );

		os::socket_error said = os::tcp_receive ( client.socket, client.in.data ( ) + before, room, got );

		client.in.resize ( before + stock::max ( got, 0 ) );

		if ( said == os::socket_error::EMPTY )
			return true;

		if ( said != os::socket_error::NONE )
			return false;

		client.heard = now;

		if ( client.headed || client.in.count ( ) < SPEAKING_HEAD )
			continue;

		if ( !speaking_read ( client.in.data ( ), client.head ) || client.head.state != speaking_state::ASKING )
			return false;

		if ( client.head.size > ( client.known ? SPEAKING_BODY_MOST : SPEAKING_NONCE ) || ( client.known && client.head.kind != speaking_kind::PUT && client.head.size > 0 ) || of.held + client.head.size > KEEPER_HELD_MOST ) {

			of.refused++;

			return false;

		}

		client.headed = true;
		client.booked = client.head.size;
		of.held += client.booked;
		needed += client.head.size;

	}

	return keeper_answer ( of, client ) && keeper_tell ( of, client, now );

}

bool content::keeper_answer ( keeper& of, keeper_client& client ) {

	speaking_head head = client.head;
	stock::list < uint8_t > body;

	body.add ( client.in.data ( ) + SPEAKING_HEAD, client.in.count ( ) - SPEAKING_HEAD );
	client.in = stock::list < uint8_t > ( );
	client.headed = false;
	of.held -= client.booked;
	client.booked = 0;

	if ( head.kind == speaking_kind::HELLO ) {

		if ( client.greeted || body.count ( ) != SPEAKING_NONCE || !os::entropy_fill ( client.ours, SPEAKING_NONCE ) )
			return false;

		client.greeted = true;
		client.known = !of.locked;
		stock::bytes_copy ( client.theirs, body.data ( ), SPEAKING_NONCE );
		keeper_say ( client, of.locked ? speaking_state::LOCKED : speaking_state::FINE, client.ours, SPEAKING_NONCE );

		return true;

	}

	if ( head.kind == speaking_kind::PROVE ) {

		uint8_t proof [ SPEAKING_PROOF ];

		if ( !client.greeted || client.known || body.count ( ) != SPEAKING_PROOF )
			return false;

		speaking_prove ( of.key, client.ours, client.theirs, proof );
		client.known = stock::sealing_same ( proof, body.data ( ), SPEAKING_PROOF );
		client.greeted = client.known;
		of.refused += client.known ? 0 : 1;
		keeper_say ( client, client.known ? speaking_state::FINE : speaking_state::REFUSED, nullptr, 0 );

		return true;

	}

	if ( !client.known )
		return false;

	if ( head.kind == speaking_kind::TAKE ) {

		keeper_give ( of, client );

	} else if ( head.kind == speaking_kind::PUT ) {

		keeper_say ( client, keeper_take ( of, head.key, body ), nullptr, 0 );

	} else {

		uint8_t figures [ SPEAKING_FIGURES ];

		speaking_figures_write ( speaking_figures { of.entries.count ( ), of.total, of.room, of.given, of.taken }, figures );
		keeper_say ( client, speaking_state::FINE, figures, SPEAKING_FIGURES );

	}

	return true;

}

void content::keeper_say ( keeper_client& client, speaking_state state, const uint8_t* body, int32_t size ) {

	speaking_head head = client.head;

	head.state = state;
	head.size = size;
	client.out.resize ( SPEAKING_HEAD );
	client.sent = 0;
	speaking_write ( head, client.out.data ( ) );
	client.out.add ( body, size );

}

void content::keeper_give ( keeper& of, keeper_client& client ) {

	keeper_entry* found = of.entries.find ( client.head.key );
	int64_t size = 0;

	if ( !found || client.giving.open ( cache_path ( of.folder, client.head.key ), os::file_mode::READ, os::file_share::ALL ) != os::file_error::NONE || client.giving.size ( size ) != os::file_error::NONE || size < CACHE_HEAD || size > SPEAKING_BODY_MOST ) {

		client.giving.close ( );
		of.missed++;

		if ( found ) {

			of.total -= found->size;
			of.entries.remove ( client.head.key );

		}

		keeper_say ( client, speaking_state::MISSING, nullptr, 0 );

		return;

	}

	found->used = os::calendar_now ( );
	of.changed = true;
	of.given++;
	client.at = 0;
	client.left = size;
	client.head.size = size;
	client.head.state = speaking_state::FINE;
	client.sent = 0;
	client.out.resize ( SPEAKING_HEAD );
	speaking_write ( client.head, client.out.data ( ) );

}

content::speaking_state content::keeper_take ( keeper& of, const cache_key& key, const stock::list < uint8_t >& bytes ) {

	keeper_entry* found = of.entries.find ( key );
	stock::text path = cache_path ( of.folder, key );

	if ( bytes.count ( ) < CACHE_HEAD || stock::hash_bytes ( bytes.data ( ) + CACHE_HEAD, bytes.count ( ) - CACHE_HEAD ) != stock::read_le64 ( bytes.data ( ) ) ) {

		of.refused++;

		return speaking_state::REFUSED;

	}

	if ( found && os::file_exists ( path ) ) {

		found->used = os::calendar_now ( );
		of.changed = true;

		return speaking_state::FINE;

	}

	if ( bytes.count ( ) > of.room || !importing_folders ( stock::path_parent ( path ) ) || os::file_replace ( path, bytes.data ( ), bytes.count ( ), false ) != os::file_error::NONE )
		return speaking_state::FULL;

	of.total += bytes.count ( ) - ( found ? found->size : 0 );
	of.entries.set ( key, keeper_entry { bytes.count ( ), os::calendar_now ( ) } );
	of.taken++;
	of.changed = true;
	keeper_trim ( of );

	return speaking_state::FINE;

}

bool content::keeper_tell ( keeper&, keeper_client& client, int64_t now ) {

	for ( ;; ) {

		if ( client.sent == client.out.count ( ) ) {

			int64_t got = 0;

			client.out.clear ( );
			client.sent = 0;

			if ( client.left == 0 ) {

				client.giving.close ( );

				return client.known || client.greeted;

			}

			client.out.resize ( static_cast < int32_t > ( stock::min ( client.left, static_cast < int64_t > ( KEEPER_CHUNK ) ) ) );

			if ( client.giving.read_at ( client.at, client.out.data ( ), client.out.count ( ), got ) != os::file_error::NONE || got != client.out.count ( ) )
				return false;

			client.at += got;
			client.left -= got;

		}

		int32_t sent = 0;
		os::socket_error said = os::tcp_send ( client.socket, client.out.data ( ) + client.sent, client.out.count ( ) - client.sent, sent );

		client.sent += sent;

		if ( sent > 0 )
			client.heard = now;

		if ( said == os::socket_error::NO_ROOM || ( said == os::socket_error::NONE && client.sent < client.out.count ( ) ) )
			return true;

		if ( said != os::socket_error::NONE )
			return false;

	}

}