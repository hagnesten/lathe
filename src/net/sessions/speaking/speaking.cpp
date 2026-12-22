#include "net/sessions/speaking/speaking.h"
#include "net/replication/messages/messages.h"
#include "stock/math/scalar/scalar.h"

void net::speaking_write ( const spoken& one, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_SPOKEN );
	out.varint ( static_cast < uint64_t > ( one.slot ) );
	out.u32 ( one.number );
	out.u8 ( one.away );
	out.varint ( static_cast < uint64_t > ( one.bytes.count ( ) ) );
	out.raw ( one.bytes.data ( ), one.bytes.count ( ) );
	out.finish ( );

}

bool net::speaking_read ( stock::pack_reader& in, spoken& out ) {

	if ( in.u8 ( ) != MESSAGES_SPOKEN )
		return false;

	uint64_t slot = in.varint ( );

	out.number = in.u32 ( );
	out.away = in.u8 ( );

	uint64_t count = in.varint ( );

	if ( in.failed || slot > 0xFFFF || count == 0 || count > SPEAKING_BYTES_MOST )
		return false;

	out.slot = static_cast < int32_t > ( slot );
	out.bytes.resize ( static_cast < int32_t > ( count ) );

	return in.raw ( out.bytes.data ( ), out.bytes.count ( ) );

}

bool net::speaking_takes ( seat_voice& of, int64_t now ) {

	of.left = stock::min ( of.left + static_cast < double > ( now - of.at ) / 1.0e9 * SPEAKING_FRAMES_SECOND, SPEAKING_BURST );
	of.at = now;

	if ( of.left < 1.0 )
		return false;

	of.left -= 1.0;

	return true;

}