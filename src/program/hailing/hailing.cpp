#include "program/hailing/hailing.h"
#include "os/process/schemes/schemes.h"
#include "workshop/calling/calling.h"
#include "workshop/beckoning/beckoning.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/network/steady/steady.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/hex/hex.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

program::hail_door::~hail_door ( ) {

	hailing_close ( *this );

}

bool program::hailing_folder ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, HAILING_FOLDER );

	return true;

}

bool program::hailing_open ( hail_door& door, const stock::text& folder, const stock::text& project, stock::text& why ) {

	uint8_t key [ HAILING_KEY ] = { };

	hailing_close ( door );

	if ( !os::folder_ready ( folder ) || !os::entropy_fill ( key, HAILING_KEY ) ) {

		why = stock::text ( "cannot make a key for commands from outside" );

		return false;

	}

	if ( os::tcp_listen ( door.listener, os::address_loopback ( os::address_family::V4, 0 ) ) != os::socket_error::NONE || os::tcp_local ( door.listener, door.place ) != os::socket_error::NONE ) {

		why = stock::text ( "cannot listen for commands from this computer" );
		hailing_close ( door );

		return false;

	}

	door.key = stock::hex_write ( key, HAILING_KEY );
	door.note = stock::path_join ( folder, stock::writer ( ).natural ( os::process_id ( ) ).letter ( '-' ).natural ( door.place.port ).add ( HAILING_ENDING ).take ( ) );
	door.project = project;

	if ( hailing_write ( door ) )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( door.note ).take ( );
	hailing_close ( door );

	return false;

}

bool program::hailing_write ( const hail_door& door ) {

	stock::writer said;

	said.add ( HAILING_NOTE "\n" ).natural ( door.place.port ).letter ( '\n' ).add ( door.key ).letter ( '\n' ).add ( door.project ).letter ( '\n' );

	return os::file_save_private ( door.note, said.get ( ), said.size ( ) ) == os::file_error::NONE;

}

void program::hailing_project ( hail_door& door, const stock::text& project ) {

	if ( door.note.empty ( ) || door.project == project )
		return;

	door.project = project;
	hailing_write ( door );

}

void program::hailing_close ( hail_door& door ) {

	for ( hail_client* one : door.clients ) {

		os::tcp_close ( one->socket );
		stock::destroy ( one );

	}

	door.clients.clear ( );
	os::tcp_close ( door.listener );

	if ( !door.note.empty ( ) )
		os::file_remove ( door.note );

	door.note = stock::text ( );
	door.key = stock::text ( );

}

void program::hailing_poll ( hail_door& door, int64_t now, hail_answer answer, void* given ) {

	if ( door.note.empty ( ) )
		return;

	hailing_welcome ( door, now );

	for ( int32_t i = door.clients.count ( ) - 1; i >= 0; i-- ) {

		hail_client* one = door.clients [ i ];
		bool stays = one->out.empty ( ) ? hailing_hear ( door, *one, now, answer, given ) : true;

		if ( stays && !one->out.empty ( ) )
			stays = hailing_send ( *one, os::clock_now ( ) );

		if ( stays && now - one->heard <= HAILING_IDLE )
			continue;

		os::tcp_close ( one->socket );
		stock::destroy ( one );
		door.clients.remove ( i );

	}

}

void program::hailing_welcome ( hail_door& door, int64_t now ) {

	for ( ;; ) {

		os::tcp_socket socket;
		os::net_address from;

		if ( os::tcp_accept ( door.listener, socket, from ) != os::socket_error::NONE )
			return;

		if ( door.clients.count ( ) >= HAILING_CLIENTS ) {

			os::tcp_close ( socket );

			continue;

		}

		hail_client* made = stock::create < hail_client > ( stock::memory_tag::NET );

		made->socket = socket;
		made->heard = now;
		door.clients.push ( made );

	}

}

bool program::hailing_hear ( const hail_door& door, hail_client& client, int64_t now, hail_answer answer, void* given ) {

	int32_t size = 0;
	int32_t needed = HAILING_ASK;

	for ( ;; ) {

		int32_t before = client.in.count ( );

		if ( before >= HAILING_ASK ) {

			if ( !hailing_known ( door, client, size ) )
				return false;

			needed = HAILING_ASK + size;

		}

		if ( before >= needed )
			break;

		int32_t room = stock::min ( needed - before, HAILING_CHUNK );
		int32_t got = 0;

		client.in.resize ( before + room );

		os::socket_error said = os::tcp_receive ( client.socket, client.in.data ( ) + before, room, got );

		client.in.resize ( before + stock::max ( got, 0 ) );

		if ( said == os::socket_error::EMPTY )
			return true;

		if ( said != os::socket_error::NONE )
			return false;

		client.heard = now;

	}

	workshop::action_result done = answer ( given, stock::text ( reinterpret_cast < const char* > ( client.in.data ( ) ) + HAILING_ASK, size ) );

	client.heard = os::clock_now ( );
	hailing_say ( client, done );

	return true;

}

bool program::hailing_known ( const hail_door& door, const hail_client& client, int32_t& size ) {

	const uint8_t* at = client.in.data ( );

	return stock::text ( reinterpret_cast < const char* > ( at ), HAILING_HEAD_SIZE ) == HAILING_HEAD && door.key.size ( ) == HAILING_KEY_LETTERS && stock::sealing_same ( at + HAILING_HEAD_SIZE, reinterpret_cast < const uint8_t* > ( door.key.get ( ) ), HAILING_KEY_LETTERS ) && at [ HAILING_HEAD_SIZE + HAILING_KEY_LETTERS ] == ' ' && at [ HAILING_ASK - 1 ] == '\n' && hailing_size ( at + HAILING_HEAD_SIZE + HAILING_KEY_LETTERS + 1, size );

}

void program::hailing_say ( hail_client& client, const workshop::action_result& done ) {

	stock::writer said;

	said.add ( done.fine ? "+ " : "- " ).hex ( static_cast < uint64_t > ( done.message.size ( ) ), HAILING_DIGITS ).letter ( ' ' ).hex ( static_cast < uint64_t > ( done.value.size ( ) ), HAILING_DIGITS ).letter ( '\n' ).add ( done.message ).add ( done.value );
	client.out.clear ( );
	client.out.add ( reinterpret_cast < const uint8_t* > ( said.get ( ) ), said.size ( ) );
	client.sent = 0;

}

bool program::hailing_send ( hail_client& client, int64_t now ) {

	while ( client.sent < client.out.count ( ) ) {

		int32_t sent = 0;
		os::socket_error said = os::tcp_send ( client.socket, client.out.data ( ) + client.sent, client.out.count ( ) - client.sent, sent );

		client.sent += sent;

		if ( sent > 0 ) {

			client.heard = now;

			continue;

		}

		return said == os::socket_error::NONE || said == os::socket_error::NO_ROOM;

	}

	os::tcp_finish ( client.socket );

	return false;

}

bool program::hailing_size ( const uint8_t* letters, int32_t& out ) {

	uint32_t value = 0;
	stock::scanned read = stock::scan_hex ( reinterpret_cast < const char* > ( letters ), HAILING_DIGITS, value );

	if ( !read.fine || read.used != HAILING_DIGITS || value > HAILING_MOST )
		return false;

	out = static_cast < int32_t > ( value );

	return true;

}

bool program::hailing_read ( const stock::text& path, hail_editor& out ) {

	stock::list < uint8_t > bytes;
	stock::text lines [ 4 ];
	int32_t line = 0;
	int32_t from = 0;
	int32_t port = 0;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	for ( int32_t i = 0; i < bytes.count ( ) && line < 4; i++ ) {

		if ( bytes [ i ] != '\n' )
			continue;

		lines [ line++ ] = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ) + from, i - from );
		from = i + 1;

	}

	if ( line < 4 || !( lines [ 0 ] == HAILING_NOTE ) || !stock::scan_number ( lines [ 1 ].get ( ), lines [ 1 ].size ( ), port ).fine || port <= 0 || port > 65535 || lines [ 2 ].size ( ) != HAILING_KEY_LETTERS )
		return false;

	out.note = path;
	out.port = static_cast < uint16_t > ( port );
	out.key = lines [ 2 ];
	out.project = lines [ 3 ];

	return true;

}

void program::hailing_find ( const stock::text& folder, stock::list < hail_editor >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( os::folder_list ( folder, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : found ) {

		hail_editor read;

		if ( one.folder || !one.name.ends ( HAILING_ENDING ) || !hailing_read ( stock::path_join ( folder, one.name ), read ) )
			continue;

		int32_t at = 0;

		read.since = one.modified;

		while ( at < out.count ( ) && out [ at ].since >= read.since )
			at++;

		out.insert ( at, read );

	}

}

bool program::hailing_there ( const hail_editor& of ) {

	os::tcp_socket socket;
	bool there = os::steady_connect ( socket, os::address_loopback ( os::address_family::V4, of.port ), HAILING_REACH ) == os::socket_error::NONE;

	os::tcp_close ( socket );

	return there;

}

bool program::hailing_ask ( const hail_editor& of, const stock::text& line, workshop::action_result& out ) {

	os::tcp_socket socket;
	uint8_t head [ HAILING_SAID ] = { };
	stock::list < uint8_t > body;
	stock::writer asked;
	int32_t message = 0;
	int32_t value = 0;

	out = workshop::action_result ( );

	if ( line.size ( ) > static_cast < int32_t > ( HAILING_MOST ) || os::steady_connect ( socket, os::address_loopback ( os::address_family::V4, of.port ), HAILING_REACH ) != os::socket_error::NONE )
		return false;

	asked.add ( HAILING_HEAD ).add ( of.key ).letter ( ' ' ).hex ( static_cast < uint64_t > ( line.size ( ) ), HAILING_DIGITS ).letter ( '\n' ).add ( line );

	bool fine = os::steady_send ( socket, asked.get ( ), asked.size ( ), HAILING_REACH ) == os::socket_error::NONE && os::steady_receive_all ( socket, head, HAILING_SAID, HAILING_WAIT ) == os::socket_error::NONE;

	fine = fine && ( head [ 0 ] == '+' || head [ 0 ] == '-' ) && hailing_size ( head + 2, message ) && hailing_size ( head + 3 + HAILING_DIGITS, value );

	if ( fine ) {

		body.resize ( message + value );
		fine = body.empty ( ) || os::steady_receive_all ( socket, body.data ( ), body.count ( ), HAILING_REACH ) == os::socket_error::NONE;

	}

	os::tcp_close ( socket );

	if ( !fine )
		return false;

	out.fine = head [ 0 ] == '+';
	out.message = stock::text ( reinterpret_cast < const char* > ( body.data ( ) ), message );
	out.value = stock::text ( reinterpret_cast < const char* > ( body.data ( ) ) + message, value );

	return true;

}

bool program::hailing_pick ( const stock::list < hail_editor >& open, const stock::text& project, hail_editor& out, stock::text& why ) {

	stock::writer said;
	int32_t several = 0;

	for ( const hail_editor& one : open ) {

		if ( !project.empty ( ) && !( one.project == project ) )
			continue;

		if ( !hailing_there ( one ) ) {

			os::file_remove ( one.note );

			continue;

		}

		if ( several++ == 0 )
			out = one;

		if ( !project.empty ( ) )
			return true;

		said.add ( "\n  " ).add ( one.project.empty ( ) ? "(no project)" : one.project );

	}

	if ( several == 1 )
		return true;

	if ( several > 1 )
		why = stock::writer ( ).add ( "several editors are open; name one's project with --project:" ).add ( said.get ( ), said.size ( ) ).take ( );
	else if ( project.empty ( ) )
		why = stock::text ( "no editor is open" );
	else
		why = stock::writer ( ).add ( "no editor has " ).add ( project ).add ( " open" ).take ( );

	return false;

}

int32_t program::hailing_run ( const stock::list < stock::text >& arguments ) {

	stock::text line = doing_line ( arguments, 3 );
	stock::writer out;

	if ( line.empty ( ) ) {

		out.add ( "usage: lathe do --open <action> [name=value ...] [--project <file>]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	return hailing_hand ( line, option_value ( arguments, "--project" ) );

}

int32_t program::hailing_link ( const stock::list < stock::text >& arguments ) {

	workshop::lead read;
	stock::text why;
	stock::writer out;
	bool registers = arguments.count ( ) == 3 && arguments [ 2 ] == "--register";
	bool fine = arguments.count ( ) == 3 && ( registers ? os::schemes_register ( "lathe", "link", why ) : workshop::beckoning_read ( arguments [ 2 ], read, why ) );

	if ( fine && !registers )
		return hailing_hand ( workshop::action_line ( "link_open" ).text ( "link", arguments [ 2 ] ).take ( ), nullptr );

	out.add ( fine ? "lathe: links now open with this Lathe" : why.empty ( ) ? "usage: lathe link <lathe:link>\n       lathe link --register" : why.get ( ) ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}

int32_t program::hailing_hand ( const stock::text& line, const char* project ) {

	stock::list < hail_editor > open;
	workshop::action_result done;
	hail_editor picked;
	stock::text folder;
	stock::text why;
	stock::writer out;

	if ( hailing_folder ( folder ) )
		hailing_find ( folder, open );

	if ( !hailing_pick ( open, project ? code::build_absolute ( stock::text ( project ) ) : stock::text ( ), picked, why ) )
		done.message = why;
	else if ( !hailing_ask ( picked, line, done ) )
		done.message = stock::text ( "the editor closed before it answered" );

	out.add ( done.fine ? "" : "refused: " ).add ( done.message );

	if ( !done.value.empty ( ) )
		out.letter ( ' ' ).add ( done.value );

	out.letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return done.fine ? 0 : 1;

}