#include "content/depot/speaking/speaking.h"
#include "content/importing/importing.h"
#include "os/files/files/files.h"
#include "os/network/naming/naming.h"
#include "os/process/environment/environment.h"
#include "stock/codecs/hmac/hmac.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void content::speaking_write ( const speaking_head& head, uint8_t* out ) {

	stock::write_le32 ( out, SPEAKING_MARK );
	stock::write_le16 ( out + 4, SPEAKING_VERSION );
	out [ 6 ] = static_cast < uint8_t > ( head.kind );
	out [ 7 ] = static_cast < uint8_t > ( head.state );
	stock::write_le64 ( out + 8, head.key.high );
	stock::write_le64 ( out + 16, head.key.low );
	stock::write_le64 ( out + 24, static_cast < uint64_t > ( head.size ) );

}

bool content::speaking_read ( const uint8_t* bytes, speaking_head& out ) {

	uint64_t size = stock::read_le64 ( bytes + 24 );

	if ( stock::read_le32 ( bytes ) != SPEAKING_MARK || stock::read_le16 ( bytes + 4 ) != SPEAKING_VERSION )
		return false;

	if ( bytes [ 6 ] >= static_cast < uint8_t > ( speaking_kind::COUNT ) || bytes [ 7 ] >= static_cast < uint8_t > ( speaking_state::COUNT ) || size > static_cast < uint64_t > ( SPEAKING_BODY_MOST ) )
		return false;

	out.kind = static_cast < speaking_kind > ( bytes [ 6 ] );
	out.state = static_cast < speaking_state > ( bytes [ 7 ] );
	out.key.high = stock::read_le64 ( bytes + 8 );
	out.key.low = stock::read_le64 ( bytes + 16 );
	out.size = static_cast < int64_t > ( size );

	return true;

}

void content::speaking_figures_write ( const speaking_figures& from, uint8_t* out ) {

	stock::write_le64 ( out, static_cast < uint64_t > ( from.files ) );
	stock::write_le64 ( out + 8, static_cast < uint64_t > ( from.bytes ) );
	stock::write_le64 ( out + 16, static_cast < uint64_t > ( from.room ) );
	stock::write_le64 ( out + 24, static_cast < uint64_t > ( from.given ) );
	stock::write_le64 ( out + 32, static_cast < uint64_t > ( from.taken ) );

}

void content::speaking_figures_read ( const uint8_t* bytes, speaking_figures& out ) {

	out.files = static_cast < int64_t > ( stock::read_le64 ( bytes ) );
	out.bytes = static_cast < int64_t > ( stock::read_le64 ( bytes + 8 ) );
	out.room = static_cast < int64_t > ( stock::read_le64 ( bytes + 16 ) );
	out.given = static_cast < int64_t > ( stock::read_le64 ( bytes + 24 ) );
	out.taken = static_cast < int64_t > ( stock::read_le64 ( bytes + 32 ) );

}

bool content::speaking_is ( const stock::text& place ) {

	return place.starts ( SPEAKING_START );

}

stock::text content::speaking_shown ( const stock::text& place ) {

	int32_t start = speaking_is ( place ) ? stock::length ( SPEAKING_START ) : 0;
	int32_t end = place.size ( ) - ( place.ends ( "/" ) ? 1 : 0 );

	return place.part ( start, stock::max ( end - start, 0 ) );

}

bool content::speaking_address ( const stock::text& place, os::net_address& out, stock::text& name, stock::text& why ) {

	stock::text whole = speaking_shown ( place );
	int32_t colon = whole.find ( ":" );
	uint16_t port = SPEAKING_PORT;

	name = stock::text ( );

	if ( os::address_parse ( whole.get ( ), whole.size ( ), out ) ) {

		if ( out.port == 0 )
			out.port = SPEAKING_PORT;

		return true;

	}

	name = whole.part ( 0, colon < 0 ? whole.size ( ) : colon );

	if ( os::naming_allows ( name ) && ( colon < 0 || os::address_parse_port ( whole.get ( ) + colon + 1, whole.size ( ) - colon - 1, port ) ) ) {

		out = os::net_address ( );
		out.port = port;

		return true;

	}

	why = stock::writer ( ).add ( place ).add ( " is no address; write it as " SPEAKING_START "10.0.0.5 or " SPEAKING_START "build-pc:" ).number ( SPEAKING_PORT ).take ( );

	return false;

}

void content::speaking_key ( const stock::text& word, uint8_t* out ) {

	stock::sha256_of ( word.get ( ), word.size ( ), out );

}

void content::speaking_prove ( const uint8_t* key, const uint8_t* servers, const uint8_t* clients, uint8_t* out ) {

	stock::hmac_sha256 made;

	made.start ( key, SPEAKING_KEY );
	made.add ( servers, SPEAKING_NONCE );
	made.add ( clients, SPEAKING_NONCE );
	made.finish ( out );

}

stock::text content::speaking_word ( const stock::text& root ) {

	stock::text word;
	stock::list < uint8_t > held;

	if ( os::environment_get ( SPEAKING_WORD_VARIABLE, word ) && !word.empty ( ) )
		return word;

	if ( os::file_load ( stock::path_join ( root, SPEAKING_WORD_FILE ), held ) != os::file_error::NONE || held.count ( ) > SPEAKING_WORD_MOST )
		return stock::text ( );

	return stock::text ( reinterpret_cast < const char* > ( held.data ( ) ), held.count ( ) );

}

bool content::speaking_word_keep ( const stock::text& root, const stock::text& word, stock::text& why ) {

	stock::text path = stock::path_join ( root, SPEAKING_WORD_FILE );

	if ( word.size ( ) > SPEAKING_WORD_MOST ) {

		why = stock::writer ( ).add ( "a word has at most " ).number ( SPEAKING_WORD_MOST ).add ( " letters" ).take ( );

		return false;

	}

	cache_ignore ( stock::path_join ( root, CACHE_FOLDER ) );

	if ( word.empty ( ) ? !os::file_exists ( path ) || os::file_remove ( path ) == os::file_error::NONE : importing_folders ( stock::path_parent ( path ) ) && os::file_replace ( path, word.get ( ), word.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}