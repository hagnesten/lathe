#include "net/sessions/levels/levels.h"
#include "net/replication/messages/messages.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

stock::text net::levels_scene ( const stock::text& name ) {

	return stock::writer ( ).add ( LEVELS_FOLDER ).add ( name ).letter ( '/' ).add ( name ).add ( LEVELS_SCENE ).take ( );

}

bool net::levels_name_fine ( const stock::text& name ) {

	return name.size ( ) <= LEVELS_NAME_MOST && name.find ( "." ) < 0 && levels_part_fine ( name.get ( ), name.size ( ) );

}

bool net::levels_path_fine ( const stock::text& name, const stock::text& path ) {

	stock::text folder = stock::writer ( ).add ( LEVELS_FOLDER ).add ( name ).letter ( '/' ).take ( );
	int32_t from = folder.size ( );

	if ( path.size ( ) > LEVELS_PATH_MOST || !path.starts ( folder.get ( ) ) )
		return false;

	for ( int32_t i = from; i <= path.size ( ); i++ ) {

		if ( i < path.size ( ) && path [ i ] != '/' )
			continue;

		if ( !levels_part_fine ( path.get ( ) + from, i - from ) )
			return false;

		from = i + 1;

	}

	return true;

}

bool net::levels_part_fine ( const char* part, int32_t size ) {

	const char* devices [ 4 ] = { "con", "prn", "aux", "nul" };
	int32_t stem = 0;

	for ( int32_t i = 0; i < size; i++ ) {

		char one = part [ i ];
		bool letter = ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' );

		if ( !letter && one != '_' && one != '-' && one != ' ' && one != '.' )
			return false;

		stem += stem == i && one != '.' ? 1 : 0;

	}

	if ( size <= 0 || part [ 0 ] == '.' || part [ 0 ] == ' ' || part [ size - 1 ] == '.' || part [ size - 1 ] == ' ' || part [ stem - 1 ] == ' ' )
		return false;

	stock::text base ( part, stem );

	for ( const char* one : devices )
		if ( stock::equal_folded ( base.get ( ), one ) )
			return false;

	stock::text kind ( part, stock::min ( stem, 3 ) );

	return stem != 4 || part [ 3 ] < '0' || part [ 3 ] > '9' || !( stock::equal_folded ( kind.get ( ), "com" ) || stock::equal_folded ( kind.get ( ), "lpt" ) );

}

int64_t net::levels_bytes ( const level_pack& of ) {

	int64_t bytes = 0;

	for ( const level_file& one : of.files )
		bytes += one.size;

	return bytes;

}

bool net::levels_seal ( level_pack& of, stock::text& why ) {

	stock::sha256 all;
	stock::text scene = levels_scene ( of.name );
	int64_t bytes = 0;
	bool played = false;

	if ( !levels_name_fine ( of.name ) ) {

		why = stock::text ( "a level's name takes letters, digits, spaces, - and _" );

		return false;

	}

	if ( of.files.count ( ) > LEVELS_FILES_MOST ) {

		why = stock::writer ( ).add ( "a level takes at most " ).number ( LEVELS_FILES_MOST ).add ( " files" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < of.files.count ( ); i++ ) {

		const level_file& one = of.files [ i ];
		uint8_t size [ 8 ] = { };

		bytes += one.size;
		played = played || one.path == scene;

		if ( !levels_path_fine ( of.name, one.path ) || one.size < 0 || one.size > LEVELS_FILE_MOST || bytes > LEVELS_BYTES_MOST ) {

			why = stock::writer ( ).add ( one.path ).add ( " cannot be in a level: its name takes letters, digits, spaces, dots, - and _, and it is at most 256 MB, the level 2 GB" ).take ( );

			return false;

		}

		for ( int32_t k = 0; k < i; k++ ) {

			if ( stock::equal_folded ( of.files [ k ].path.get ( ), one.path.get ( ) ) ) {

				why = stock::writer ( ).add ( one.path ).add ( " is in the level twice" ).take ( );

				return false;

			}

		}

		stock::write_le64 ( size, static_cast < uint64_t > ( one.size ) );
		all.add ( one.path.get ( ), one.path.size ( ) + 1 );
		all.add ( size, 8 );
		all.add ( one.hash, SHA256_SIZE );

	}

	if ( !played )
		why = stock::writer ( ).add ( "the level has no " ).add ( scene ).take ( );

	all.finish ( of.hash );

	return played;

}

void net::levels_write ( const level_pack& of, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_LEVEL );
	out.varint ( static_cast < uint64_t > ( of.name.size ( ) ) );
	out.raw ( of.name.get ( ), of.name.size ( ) );
	out.varint ( static_cast < uint64_t > ( of.files.count ( ) ) );

	for ( const level_file& one : of.files ) {

		out.varint ( static_cast < uint64_t > ( one.path.size ( ) ) );
		out.raw ( one.path.get ( ), one.path.size ( ) );
		out.varint ( static_cast < uint64_t > ( one.size ) );
		out.raw ( one.hash, SHA256_SIZE );

	}

	out.finish ( );

}

bool net::levels_read ( stock::pack_reader& in, level_pack& out ) {

	char letters [ LEVELS_PATH_MOST ] = { };
	bool level = in.u8 ( ) == MESSAGES_LEVEL;
	uint64_t size = in.varint ( );
	stock::text why;

	out = level_pack ( );

	if ( !level || size > LEVELS_NAME_MOST || !in.raw ( letters, static_cast < int32_t > ( size ) ) )
		return false;

	out.name = stock::text ( letters, static_cast < int32_t > ( size ) );

	uint64_t files = in.varint ( );

	if ( in.failed || files > LEVELS_FILES_MOST )
		return false;

	for ( uint64_t i = 0; i < files; i++ ) {

		level_file one;

		size = in.varint ( );

		if ( size > LEVELS_PATH_MOST || !in.raw ( letters, static_cast < int32_t > ( size ) ) )
			return false;

		one.path = stock::text ( letters, static_cast < int32_t > ( size ) );
		size = in.varint ( );

		if ( size > LEVELS_FILE_MOST || !in.raw ( one.hash, SHA256_SIZE ) )
			return false;

		one.size = static_cast < int64_t > ( size );
		out.files.push ( stock::move ( one ) );

	}

	return levels_seal ( out, why );

}

void net::levels_ask_write ( const level_place& where, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_LEVEL_ASK );
	out.varint ( static_cast < uint64_t > ( where.file ) );
	out.varint ( static_cast < uint64_t > ( where.at / LEVELS_PIECE ) );
	out.finish ( );

}

bool net::levels_ask_read ( stock::pack_reader& in, const level_pack& of, level_place& out ) {

	bool ask = in.u8 ( ) == MESSAGES_LEVEL_ASK;
	uint64_t file = in.varint ( );
	uint64_t piece = in.varint ( );

	if ( !ask || in.failed || file >= static_cast < uint64_t > ( of.files.count ( ) ) || piece > LEVELS_FILE_MOST / LEVELS_PIECE )
		return false;

	out.file = static_cast < int32_t > ( file );
	out.at = static_cast < int64_t > ( piece ) * LEVELS_PIECE;

	return levels_piece_size ( of, out ) > 0;

}

int32_t net::levels_piece_size ( const level_pack& of, const level_place& where ) {

	return static_cast < int32_t > ( stock::clamp ( of.files [ where.file ].size - where.at, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( LEVELS_PIECE ) ) );

}

void net::levels_piece_write ( const level_place& where, const uint8_t* bytes, int32_t size, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_LEVEL_PIECE );
	out.varint ( static_cast < uint64_t > ( where.file ) );
	out.varint ( static_cast < uint64_t > ( where.at / LEVELS_PIECE ) );
	out.raw ( bytes, size );
	out.finish ( );

}

bool net::levels_piece_read ( stock::pack_reader& in, const level_pack& of, level_place& where, stock::list < uint8_t >& out ) {

	bool piece = in.u8 ( ) == MESSAGES_LEVEL_PIECE;
	uint64_t file = in.varint ( );
	uint64_t at = in.varint ( );

	if ( !piece || in.failed || file >= static_cast < uint64_t > ( of.files.count ( ) ) || at > LEVELS_FILE_MOST / LEVELS_PIECE )
		return false;

	where.file = static_cast < int32_t > ( file );
	where.at = static_cast < int64_t > ( at ) * LEVELS_PIECE;

	int32_t size = levels_piece_size ( of, where );

	if ( size <= 0 || in.left_bytes ( ) != size )
		return false;

	out.resize ( size );

	return in.raw ( out.data ( ), size );

}