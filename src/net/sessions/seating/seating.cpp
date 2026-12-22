#include "net/sessions/seating/seating.h"
#include "net/replication/messages/messages.h"
#include "stock/codecs/hmac/hmac.h"

void net::seating_write ( const join_message& given, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_JOIN );
	out.flag ( given.watching );
	out.flag ( given.returning );
	out.flag ( given.fetching );

	if ( given.returning )
		out.raw ( given.ticket, SEATING_TICKET_BYTES );

	out.raw ( given.proof, SHA256_SIZE );
	out.raw ( given.level, SHA256_SIZE );
	out.finish ( );

}

bool net::seating_read ( stock::pack_reader& in, join_message& out ) {

	if ( in.u8 ( ) != MESSAGES_JOIN )
		return false;

	out.watching = in.flag ( );
	out.returning = in.flag ( );
	out.fetching = in.flag ( );

	if ( out.returning && !in.raw ( out.ticket, SEATING_TICKET_BYTES ) )
		return false;

	return in.raw ( out.proof, SHA256_SIZE ) && in.raw ( out.level, SHA256_SIZE );

}

void net::seating_refuse_write ( link_end why, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_REFUSED );
	out.u8 ( static_cast < uint8_t > ( why ) );
	out.finish ( );

}

bool net::seating_refuse_read ( stock::pack_reader& in, link_end& out ) {

	if ( in.u8 ( ) != MESSAGES_REFUSED )
		return false;

	link_end why = static_cast < link_end > ( in.u8 ( ) );

	if ( in.failed || ( why != link_end::WRONG_PASSWORD && why != link_end::DENIED_FULL && why != link_end::REMOVED ) )
		return false;

	out = why;

	return true;

}

void net::seating_proof ( const stock::text& password, const handshake_script& said, uint8_t* out ) {

	stock::hmac_sha256 made;

	made.start ( password.get ( ), password.size ( ) );
	made.add ( SEATING_PROOF_LABEL, sizeof ( SEATING_PROOF_LABEL ) - 1 );
	made.add ( said.client, PACKETS_KEY_BYTES );
	made.add ( said.server, PACKETS_KEY_BYTES );
	made.add ( said.fresh, PACKETS_KEY_BYTES );
	made.finish ( out );

}