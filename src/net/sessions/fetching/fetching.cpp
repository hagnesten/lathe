#include "net/sessions/fetching/fetching.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool net::fetching_open ( level_fetch& of, const link_settings& settings, const os::net_address& server, wire_hub* hub, int64_t now ) {

	link_settings linking = settings;

	linking.links_most = 1;

	if ( ( hub ? endpoint_open_hub ( of.link, linking, *hub, of.problem ) : endpoint_open_socket ( of.link, linking, os::address_toward ( server ), of.problem ) ) && endpoint_connect ( of.link, server, now, of.problem ) )
		return true;

	of.state = fetch_state::FAILED;

	return false;

}

void net::fetching_update ( level_fetch& of, int64_t now ) {

	if ( of.state == fetch_state::DONE || of.state == fetch_state::FAILED )
		return;

	delivered got;

	endpoint_update ( of.link, now );

	for ( const link_event& happened : of.link.events ) {

		if ( happened.kind == link_event_kind::CONNECTED ) {

			join_message asking;
			stock::pack_writer message;

			asking.fetching = true;
			seating_proof ( of.password, endpoint_link ( of.link, 0 )->script, asking.proof );
			seating_write ( asking, message );
			endpoint_send ( of.link, 0, channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) );

			continue;

		}

		if ( of.ended == link_end::NONE )
			of.ended = happened.why;

		fetching_fail ( of, stock::text ( link_end_name ( of.ended ) ) );

	}

	of.link.events.clear ( );

	while ( of.state != fetch_state::DONE && of.state != fetch_state::FAILED && endpoint_receive ( of.link, 0, got ) )
		fetching_message ( of, got.bytes );

	if ( of.state == fetch_state::FETCHING )
		fetching_ask ( of );

	endpoint_update ( of.link, now );

	if ( of.state == fetch_state::DONE || of.state == fetch_state::FAILED )
		endpoint_close ( of.link, now );

}

void net::fetching_message ( level_fetch& of, const stock::list < uint8_t >& bytes ) {

	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );

	if ( of.state == fetch_state::JOINING ) {

		level_pack told;

		if ( seating_refuse_read ( reader, of.ended ) ) {

			fetching_fail ( of, stock::text ( link_end_name ( of.ended ) ) );

			return;

		}

		reader = stock::pack_reader ( bytes.data ( ), bytes.count ( ) );

		if ( !levels_read ( reader, told ) || !stock::bytes_equal ( told.hash, of.wanted.hash, SHA256_SIZE ) )
			fetching_fail ( of, stock::text ( "the server has gone on to another level" ) );
		else
			of.state = fetch_state::FETCHING;

		return;

	}

	stock::list < uint8_t > piece;
	level_place where;

	if ( !levels_piece_read ( reader, of.wanted, where, piece ) || of.next >= of.missing.count ( ) || where.file != of.missing [ of.next ] || where.at != of.bytes.count ( ) || where.at >= of.asked ) {

		fetching_fail ( of, stock::text ( "the server sent something else than was asked for" ) );

		return;

	}

	of.bytes.add ( piece.data ( ), piece.count ( ) );

	if ( of.bytes.count ( ) == of.wanted.files [ where.file ].size )
		fetching_keep ( of );

}

void net::fetching_ask ( level_fetch& of ) {

	while ( of.next < of.missing.count ( ) && of.wanted.files [ of.missing [ of.next ] ].size == 0 )
		fetching_keep ( of );

	if ( of.next >= of.missing.count ( ) ) {

		of.state = of.state == fetch_state::FAILED ? of.state : fetch_state::DONE;

		return;

	}

	int32_t file = of.missing [ of.next ];

	while ( of.asked < of.wanted.files [ file ].size && of.asked - of.bytes.count ( ) < LEVELS_AHEAD * LEVELS_PIECE ) {

		stock::pack_writer message;

		levels_ask_write ( { file, of.asked }, message );

		if ( !endpoint_send ( of.link, 0, channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) ) )
			return;

		of.asked += LEVELS_PIECE;

	}

}

void net::fetching_keep ( level_fetch& of ) {

	const level_file& one = of.wanted.files [ of.missing [ of.next ] ];
	stock::text path = stock::path_join ( of.root, one.path );
	uint8_t hash [ SHA256_SIZE ] = { };

	stock::sha256_of ( of.bytes.data ( ), of.bytes.count ( ), hash );

	if ( !stock::bytes_equal ( hash, one.hash, SHA256_SIZE ) ) {

		fetching_fail ( of, stock::writer ( ).add ( one.path ).add ( " arrived damaged" ).take ( ) );

		return;

	}

	if ( !os::folder_ready ( stock::path_parent ( path ) ) || os::file_replace ( path, of.bytes ) != os::file_error::NONE ) {

		fetching_fail ( of, stock::writer ( ).add ( "cannot write " ).add ( path ).take ( ) );

		return;

	}

	of.kept += one.size;
	of.bytes.clear ( );
	of.asked = 0;
	of.next++;

}

void net::fetching_fail ( level_fetch& of, const stock::text& why ) {

	of.problem = why;
	of.state = fetch_state::FAILED;

}

int64_t net::fetching_got ( const level_fetch& of ) {

	return of.kept + of.bytes.count ( );

}