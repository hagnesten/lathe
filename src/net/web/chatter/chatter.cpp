#include "net/web/chatter/chatter.h"
#include "stock/codecs/base64/base64.h"
#include "stock/codecs/sha/sha.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "os/random/entropy/entropy.h"

stock::text net::chatter_answer ( const stock::text& key ) {

	stock::text joined = stock::writer ( ).add ( key ).add ( "258EAFA5-E914-47DA-95CA-C5AB0DC85B11" ).take ( );
	uint8_t digest [ SHA1_SIZE ] = { };

	stock::sha1_of ( joined.get ( ), joined.size ( ), digest );

	return stock::base64_write ( digest, SHA1_SIZE );

}

void net::chatter_frame ( chatter_kind kind, const uint8_t* bytes, int32_t size, const uint8_t* mask, stock::list < uint8_t >& out ) {

	uint8_t header [ 14 ] = { };
	uint8_t hidden = mask ? 0x80 : 0;
	int32_t used = 2;

	header [ 0 ] = static_cast < uint8_t > ( 0x80 | static_cast < uint8_t > ( kind ) );

	if ( size <= CHATTER_CONTROL_MOST ) {

		header [ 1 ] = static_cast < uint8_t > ( hidden | size );

	} else if ( size <= 0xFFFF ) {

		header [ 1 ] = hidden | 126;
		stock::write_be16 ( header + 2, static_cast < uint16_t > ( size ) );
		used = 4;

	} else {

		header [ 1 ] = hidden | 127;
		stock::write_be64 ( header + 2, static_cast < uint64_t > ( size ) );
		used = 10;

	}

	if ( !mask ) {

		out.add ( header, used );
		out.add ( bytes, size );

		return;

	}

	stock::bytes_copy ( header + used, mask, 4 );
	out.add ( header, used + 4 );
	out.reserve ( out.count ( ) + size );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( static_cast < uint8_t > ( bytes [ i ] ^ mask [ i & 3 ] ) );

}

void net::chatter_say ( chatter_kind kind, const uint8_t* bytes, int32_t size, stock::list < uint8_t >& out ) {

	uint8_t mask [ 4 ] = { };

	os::entropy_fill ( mask, 4 );
	chatter_frame ( kind, bytes, size, mask, out );

}

void net::chatter_reply ( chatter& of, chatter_kind kind, const uint8_t* bytes, int32_t size ) {

	if ( of.serving )
		chatter_frame ( kind, bytes, size, nullptr, of.replies );
	else
		chatter_say ( kind, bytes, size, of.replies );

}

void net::chatter_close ( chatter& of, chatter_fault why, const char* problem ) {

	uint8_t code [ 2 ] = { };

	if ( of.ended )
		return;

	stock::write_be16 ( code, static_cast < uint16_t > ( why ) );
	chatter_reply ( of, chatter_kind::CLOSE, code, 2 );
	of.ended = true;
	of.problem = stock::text ( problem );

}

void net::chatter_feed ( chatter& of, const uint8_t* bytes, int32_t size ) {

	of.received.add ( bytes, size );

	while ( !of.ended ) {

		int32_t step = chatter_next ( of );

		if ( step == 0 )
			return;

		int32_t used = of.received.count ( ) - step;
		stock::bytes_move ( of.received.data ( ), of.received.data ( ) + step, used );
		of.received.resize ( used );

	}

}

int32_t net::chatter_next ( chatter& of ) {

	uint8_t* at = of.received.data ( );
	int32_t have = of.received.count ( );

	if ( have < 2 )
		return 0;

	int64_t size = at [ 1 ] & 0x7F;
	int32_t counted = size == 126 ? 4 : size == 127 ? 10 : 2;
	int32_t header = counted + ( of.serving ? 4 : 0 );
	chatter_kind kind = static_cast < chatter_kind > ( at [ 0 ] & 0x0F );
	bool control = ( at [ 0 ] & 0x08 ) != 0;

	if ( ( at [ 0 ] & 0x70 ) != 0 || ( ( at [ 1 ] & 0x80 ) != 0 ) != of.serving || ( control && ( size > CHATTER_CONTROL_MOST || ( at [ 0 ] & 0x80 ) == 0 ) ) ) {

		chatter_close ( of, chatter_fault::PROTOCOL, "the other side broke the rules of the connection" );

		return 0;

	}

	if ( have < header )
		return 0;

	if ( counted > 2 ) {

		uint64_t given = counted == 4 ? stock::read_be16 ( at + 2 ) : stock::read_be64 ( at + 2 );

		size = given > static_cast < uint64_t > ( of.most ) ? of.most + 1 : static_cast < int64_t > ( given );

	}

	if ( size + of.building.bytes.count ( ) > of.most && !control ) {

		chatter_close ( of, chatter_fault::TOO_LARGE, "the other side sent a message larger than was allowed" );

		return 0;

	}

	if ( have - header < size )
		return 0;

	int32_t length = static_cast < int32_t > ( size );

	for ( int32_t i = 0; of.serving && i < length; i++ )
		at [ header + i ] ^= at [ counted + ( i & 3 ) ];

	bool fine = control ? chatter_control ( of, kind, at + header, length ) : chatter_take ( of, kind, ( at [ 0 ] & 0x80 ) != 0, at + header, length );

	if ( !fine )
		chatter_close ( of, chatter_fault::PROTOCOL, "the other side broke the rules of the connection" );

	return header + length;

}

bool net::chatter_take ( chatter& of, chatter_kind kind, bool last, const uint8_t* bytes, int32_t size ) {

	if ( of.inside != ( kind == chatter_kind::MORE ) || kind > chatter_kind::BYTES )
		return false;

	if ( !of.inside )
		of.building.words = kind == chatter_kind::WORDS;

	of.inside = !last;
	of.building.bytes.add ( bytes, size );

	if ( !last )
		return true;

	if ( of.building.words && !stock::utf8_valid ( reinterpret_cast < const char* > ( of.building.bytes.data ( ) ), of.building.bytes.count ( ) ) ) {

		chatter_close ( of, chatter_fault::LETTERS, "the other side sent words that are not UTF-8" );

		return true;

	}

	of.kept += of.building.bytes.count ( );
	of.messages.push ( stock::move ( of.building ) );
	of.building = web_message ( );

	return true;

}

bool net::chatter_control ( chatter& of, chatter_kind kind, const uint8_t* bytes, int32_t size ) {

	if ( kind > chatter_kind::PONG )
		return false;

	if ( kind == chatter_kind::PING )
		chatter_reply ( of, chatter_kind::PONG, bytes, size );

	if ( kind == chatter_kind::CLOSE ) {

		if ( size == 1 )
			return false;

		chatter_close ( of, chatter_fault::NORMAL, "" );

	}

	return true;

}