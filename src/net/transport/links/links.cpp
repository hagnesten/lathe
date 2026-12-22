#include "net/transport/links/links.h"
#include "stock/codecs/packing/packing.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/memory/bytes/bytes.h"

void net::link_begin ( link& of, int64_t now, const link_settings& settings ) {

	of.state = link_state::CONNECTED;
	of.ended = link_end::NONE;
	of.last_received = now;
	of.last_sent = 0;
	of.next_number = 0;
	of.newest_number = 0;
	of.received = received_window ( );
	of.ack_pending = true;
	of.unacked = 0;
	of.records.clear ( );
	of.records.resize ( ACKS_RECORDS );
	of.rtt = rtt_state ( );
	pace_start ( of.pace, settings.rate_start, now );
	of.rate_most = 0;
	reliable_start ( of.reliable_out );
	reliable_start ( of.reliable_in );
	of.sequenced_out = sequenced_sender ( );
	of.sequenced_in = sequenced_receiver ( );
	of.unreliable_out.clear ( );
	of.unreliable_read = 0;
	of.inbox.clear ( );
	of.inbox_read = 0;
	of.rates = link_rates ( );
	of.rates.from = now;

}

bool net::link_has_messages ( const link& of, int64_t now ) {

	if ( of.sequenced_out.waiting || of.unreliable_read < of.unreliable_out.count ( ) )
		return true;

	if ( of.reliable_out.slots.count ( ) != CHANNELS_WINDOW )
		return false;

	int64_t wait = rtt_resend_wait ( of.rtt );

	for ( uint16_t id = of.reliable_out.oldest; id != of.reliable_out.next_id; id++ ) {

		const reliable_slot& slot = of.reliable_out.slots [ id % CHANNELS_WINDOW ];

		if ( slot.used && !slot.acked && ( slot.sends == 0 || now - slot.last_sent >= wait ) )
			return true;

	}

	return false;

}

uint64_t net::link_number ( uint64_t newest, uint16_t sequence ) {

	int16_t ahead = static_cast < int16_t > ( sequence - static_cast < uint16_t > ( newest ) );

	if ( ahead < 0 && newest < static_cast < uint64_t > ( -static_cast < int64_t > ( ahead ) ) )
		return newest + static_cast < uint64_t > ( 65536 + ahead );

	return newest + static_cast < uint64_t > ( static_cast < int64_t > ( ahead ) );

}

void net::link_seal ( const link& of, stock::list < uint8_t >& bytes ) {

	uint8_t nonce [ SEALING_NONCE_BYTES ] = { };
	uint8_t tag [ PACKETS_TAG_BYTES ] = { };

	stock::sealing_nonce ( of.next_number, nonce );
	stock::sealing_close ( of.keys.sending, nonce, bytes.data ( ), PACKETS_HEADER_BYTES, bytes.data ( ) + PACKETS_HEADER_BYTES, bytes.count ( ) - PACKETS_HEADER_BYTES, tag );
	bytes.add ( tag, PACKETS_TAG_BYTES );

}

void net::link_build ( link& of, int64_t now, bool messages, stock::list < uint8_t >& out ) {

	stock::pack_writer packet;
	packet_header header;

	header.kind = packet_kind::PAYLOAD;
	header.sequence = static_cast < uint16_t > ( of.next_number );
	header.ack = of.received.latest;
	header.ack_bits = of.received.bits;
	header_write ( packet, header );

	sent_record& record = of.records [ of.next_number % ACKS_RECORDS ];

	if ( record.used && !record.acked && !record.lost && record.eliciting ) {

		loss_note ( of.rtt, true );
		pace_outcome ( of.pace, true, record.time );
		of.counters.lost++;

	}

	record = sent_record ( );
	record.used = true;
	record.sequence = header.sequence;
	record.time = now;

	int32_t room = PACKETS_SIZE_MOST - PACKETS_TAG_BYTES - packet.bytes.count ( );

	if ( messages && of.reliable_out.slots.count ( ) == CHANNELS_WINDOW ) {

		int64_t wait = rtt_resend_wait ( of.rtt );

		for ( uint16_t id = of.reliable_out.oldest; id != of.reliable_out.next_id && room > 4 && record.reliable_count < ACKS_RELIABLE_MOST; id++ ) {

			reliable_slot& slot = of.reliable_out.slots [ id % CHANNELS_WINDOW ];

			if ( !slot.used || slot.acked || ( slot.sends > 0 && now - slot.last_sent < wait ) )
				continue;

			bool parted = slot.parts > 1;
			int32_t size = channel_message_size ( channel::RELIABLE, parted, slot.part, slot.parts, slot.bytes.count ( ) );

			if ( size > room )
				continue;

			packet.u8 ( static_cast < uint8_t > ( static_cast < uint8_t > ( channel::RELIABLE ) | ( parted ? CHANNELS_TAG_PARTS : 0 ) ) );
			packet.u16 ( slot.id );

			if ( parted ) {

				packet.varint ( slot.part );
				packet.varint ( slot.parts );

			}

			packet.varint ( static_cast < uint64_t > ( slot.bytes.count ( ) ) );
			packet.raw ( slot.bytes.data ( ), slot.bytes.count ( ) );

			if ( slot.sends > 0 ) {

				of.counters.resent++;
				of.reliable_out.resent++;

			}

			slot.sends++;
			slot.last_sent = now;
			record.reliable [ record.reliable_count++ ] = slot.id;
			room -= size;

		}

	}

	if ( messages && of.sequenced_out.waiting ) {

		int32_t size = channel_message_size ( channel::SEQUENCED, false, 0, 1, of.sequenced_out.bytes.count ( ) );

		if ( size <= room ) {

			packet.u8 ( static_cast < uint8_t > ( channel::SEQUENCED ) );
			packet.u16 ( of.sequenced_out.next++ );
			packet.varint ( static_cast < uint64_t > ( of.sequenced_out.bytes.count ( ) ) );
			packet.raw ( of.sequenced_out.bytes.data ( ), of.sequenced_out.bytes.count ( ) );
			of.sequenced_out.waiting = false;
			room -= size;

		}

	}

	while ( messages && of.unreliable_read < of.unreliable_out.count ( ) ) {

		stock::list < uint8_t >& next = of.unreliable_out [ of.unreliable_read ];
		int32_t size = channel_message_size ( channel::UNRELIABLE, false, 0, 1, next.count ( ) );

		if ( size > room )
			break;

		packet.u8 ( static_cast < uint8_t > ( channel::UNRELIABLE ) );
		packet.varint ( static_cast < uint64_t > ( next.count ( ) ) );
		packet.raw ( next.data ( ), next.count ( ) );
		next = stock::list < uint8_t > ( );
		of.unreliable_read++;
		room -= size;

	}

	if ( of.unreliable_read > 0 && of.unreliable_read == of.unreliable_out.count ( ) ) {

		of.unreliable_out.clear ( );
		of.unreliable_read = 0;

	}

	packet.finish ( );
	record.eliciting = packet.bytes.count ( ) > PACKETS_HEADER_BYTES;
	out = stock::move ( packet.bytes );
	link_seal ( of, out );
	record.size = out.count ( );
	of.next_number++;
	of.ack_pending = false;
	of.unacked = 0;

}

void net::link_build_end ( const link& of, stock::list < uint8_t >& out ) {

	stock::pack_writer packet;
	packet_header header;

	header.kind = packet_kind::DISCONNECT;
	header.sequence = static_cast < uint16_t > ( of.next_number );
	header.ack = of.received.latest;
	header.ack_bits = of.received.bits;
	header_write ( packet, header );
	out = stock::move ( packet.bytes );
	link_seal ( of, out );

}

bool net::link_parse ( const uint8_t* body, int32_t size, stock::list < message_view >& out ) {

	stock::pack_reader in ( body, size );

	out.clear ( );

	while ( in.left_bytes ( ) > 0 ) {

		uint8_t tag = in.u8 ( );
		message_view view;

		if ( ( tag & CHANNELS_TAG_UNUSED ) != 0 || ( tag & CHANNELS_TAG_KIND ) >= CHANNELS_KINDS )
			return false;

		view.on = static_cast < channel > ( tag & CHANNELS_TAG_KIND );

		if ( ( tag & CHANNELS_TAG_PARTS ) != 0 && view.on != channel::RELIABLE )
			return false;

		if ( view.on != channel::UNRELIABLE )
			view.id = in.u16 ( );

		if ( ( tag & CHANNELS_TAG_PARTS ) != 0 ) {

			uint64_t part = in.varint ( );
			uint64_t parts = in.varint ( );

			if ( parts < 2 || parts > FRAGMENTS_PARTS_MOST || part >= parts )
				return false;

			view.part = static_cast < uint16_t > ( part );
			view.parts = static_cast < uint16_t > ( parts );

		}

		uint64_t length = in.varint ( );

		if ( in.failed || length > static_cast < uint64_t > ( in.left_bytes ( ) ) )
			return false;

		view.from = in.at;
		view.size = static_cast < int32_t > ( length );
		in.skip ( view.size );
		out.push ( view );

		if ( out.count ( ) > LINKS_MESSAGES_MOST )
			return false;

	}

	return !in.failed;

}

bool net::link_read ( link& of, const uint8_t* bytes, int32_t size, int64_t now, const link_settings& settings ) {

	int32_t hidden = size - PACKETS_HEADER_BYTES - PACKETS_TAG_BYTES;
	stock::pack_reader in ( bytes, PACKETS_HEADER_BYTES );
	packet_header header;

	if ( hidden < 0 || hidden > PACKETS_BODY_MOST || !header_read ( in, header ) ) {

		of.counters.malformed++;

		return false;

	}

	uint64_t number = link_number ( of.newest_number, header.sequence );
	uint8_t nonce [ SEALING_NONCE_BYTES ] = { };
	uint8_t body [ PACKETS_BODY_MOST ];

	stock::sealing_nonce ( number, nonce );
	stock::bytes_copy ( body, bytes + PACKETS_HEADER_BYTES, hidden );

	if ( !stock::sealing_open ( of.keys.receiving, nonce, bytes, PACKETS_HEADER_BYTES, body, hidden, bytes + PACKETS_HEADER_BYTES + hidden ) ) {

		of.counters.forged++;

		return false;

	}

	if ( header.kind == packet_kind::DISCONNECT ) {

		if ( hidden != 0 ) {

			of.counters.malformed++;

			return false;

		}

		of.state = link_state::ENDED;
		of.ended = link_end::DISCONNECTED;
		of.last_received = now;

		return true;

	}

	stock::list < message_view > views;

	if ( !link_parse ( body, hidden, views ) ) {

		of.counters.malformed++;

		return false;

	}

	of.counters.received_packets++;
	of.counters.received_bytes += size;
	of.rates.received += size + PACKETS_WIRE_OVERHEAD;

	if ( !received_note ( of.received, header.sequence ) ) {

		of.counters.duplicates++;

		return true;

	}

	of.last_received = now;

	if ( number > of.newest_number )
		of.newest_number = number;

	of.ack_pending = of.ack_pending || !views.empty ( );
	of.unacked++;
	link_acks ( of, header.ack, header.ack_bits, now );

	for ( const message_view& view : views ) {

		if ( view.on == channel::UNRELIABLE || ( view.on == channel::SEQUENCED && sequenced_take ( of.sequenced_in, view.id ) ) ) {

			delivered made;

			made.on = view.on;
			made.bytes.add ( body + view.from, view.size );
			of.inbox.push ( stock::move ( made ) );

			continue;

		}

		if ( view.on == channel::RELIABLE && reliable_take ( of.reliable_in, view.id, view.part, view.parts, body + view.from, view.size, settings.message_most, of.inbox ) == take_result::BROKEN )
			of.counters.malformed++;

	}

	return true;

}

void net::link_acks ( link& of, uint16_t ack, uint32_t bits, int64_t now ) {

	if ( of.records.count ( ) != ACKS_RECORDS )
		return;

	for ( int32_t i = 0; i <= ACKS_BITS; i++ ) {

		if ( i > 0 && ( bits & ( 1u << ( i - 1 ) ) ) == 0 )
			continue;

		uint16_t sequence = static_cast < uint16_t > ( ack - i );
		sent_record& record = of.records [ sequence % ACKS_RECORDS ];

		if ( !record.used || record.acked || record.sequence != sequence )
			continue;

		record.acked = true;

		if ( record.eliciting ) {

			rtt_note ( of.rtt, now - record.time );
			loss_note ( of.rtt, false );
			of.counters.lost -= record.lost ? 1 : 0;

			if ( !record.lost )
				pace_outcome ( of.pace, false, record.time );

		}

		for ( int32_t r = 0; r < record.reliable_count; r++ )
			reliable_acked ( of.reliable_out, record.reliable [ r ] );

	}

}

void net::link_resolve ( link& of, int64_t now, const link_settings& settings ) {

	if ( of.state != link_state::CONNECTED )
		return;

	int64_t wait = rtt_loss_wait ( of.rtt, settings.keep_alive );

	for ( sent_record& record : of.records ) {

		if ( !record.used || record.acked || record.lost || now - record.time < wait )
			continue;

		record.lost = true;

		if ( !record.eliciting )
			continue;

		loss_note ( of.rtt, true );
		pace_outcome ( of.pace, true, record.time );
		of.counters.lost++;

	}

	pace_judge ( of.pace, now, rtt_value ( of.rtt ), settings.rate_least, of.rate_most > 0 ? of.rate_most : settings.rate_most );

	if ( now - of.rates.from >= LINKS_RATE_WINDOW ) {

		double seconds = static_cast < double > ( now - of.rates.from ) / 1.0e9;

		of.rates.sent_rate = static_cast < double > ( of.rates.sent ) / seconds;
		of.rates.received_rate = static_cast < double > ( of.rates.received ) / seconds;
		of.rates.sent = 0;
		of.rates.received = 0;
		of.rates.from = now;

	}

}

void net::link_note_sent ( link& of, int64_t now, int32_t size ) {

	of.last_sent = now;
	of.counters.sent_packets++;
	of.counters.sent_bytes += size;
	of.rates.sent += size + PACKETS_WIRE_OVERHEAD;
	pace_spend ( of.pace, size + PACKETS_WIRE_OVERHEAD );

}

void net::link_drop_unsent ( link& of ) {

	of.counters.dropped += of.unreliable_out.count ( ) - of.unreliable_read;
	of.unreliable_out.clear ( );
	of.unreliable_read = 0;

}

bool net::link_send ( link& of, channel on, const uint8_t* bytes, int32_t size, const link_settings& settings ) {

	if ( of.state != link_state::CONNECTED || size < 0 || ( size > 0 && !bytes ) )
		return false;

	if ( on == channel::RELIABLE )
		return reliable_queue ( of.reliable_out, bytes, size, settings.message_most );

	if ( size > LINKS_SINGLE_MOST )
		return false;

	if ( on == channel::SEQUENCED ) {

		of.sequenced_out.bytes.clear ( );
		of.sequenced_out.bytes.add ( bytes, size );
		of.sequenced_out.waiting = true;

		return true;

	}

	stock::list < uint8_t > made;

	made.add ( bytes, size );
	of.unreliable_out.push ( stock::move ( made ) );

	return true;

}

bool net::link_receive ( link& of, delivered& out ) {

	if ( of.inbox_read >= of.inbox.count ( ) ) {

		if ( of.inbox_read > 0 ) {

			of.inbox.clear ( );
			of.inbox_read = 0;

		}

		return false;

	}

	out = stock::move ( of.inbox [ of.inbox_read++ ] );

	return true;

}

const char* net::link_end_name ( link_end reason ) {

	switch ( reason ) {

		case link_end::CLOSED: return "closed here";
		case link_end::DISCONNECTED: return "the other side disconnected";
		case link_end::TIMED_OUT: return "timed out";
		case link_end::DENIED_FULL: return "the server is full";
		case link_end::DENIED_VERSION: return "the server runs another version";
		case link_end::WRONG_SERVER: return "the server does not have the expected key";
		case link_end::WRONG_PASSWORD: return "the password is wrong";
		case link_end::REMOVED: return "the server removed this player";
		case link_end::OTHER_LEVEL: return "the server plays another level";
		case link_end::WRONG_CODE: return "no game has that code";
		default: return "still open";

	}

}