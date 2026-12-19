#include "net/transport/channels/channels.h"
#include "net/transport/acks/acks.h"
#include "stock/codecs/packing/packing.h"

void net::reliable_start ( reliable_sender& of ) {

	of = reliable_sender ( );
	of.slots.resize ( CHANNELS_WINDOW );

}

void net::reliable_start ( reliable_receiver& of ) {

	of = reliable_receiver ( );
	of.slots.resize ( CHANNELS_WINDOW );

}

bool net::reliable_queue ( reliable_sender& into, const uint8_t* bytes, int32_t size, int32_t most ) {

	if ( !fragments_fit ( size, most ) || ( size > 0 && !bytes ) )
		return false;

	int32_t parts = fragments_count ( size );

	for ( int32_t p = 0; p < parts; p++ ) {

		reliable_part made;
		int32_t from = p * FRAGMENTS_PART_BYTES;
		int32_t amount = parts == 1 ? size : ( p + 1 < parts ? FRAGMENTS_PART_BYTES : size - from );

		made.part = static_cast < uint16_t > ( p );
		made.parts = static_cast < uint16_t > ( parts );
		made.bytes.add ( bytes + from, amount );
		into.backlog.push ( stock::move ( made ) );

	}

	reliable_admit ( into );

	return true;

}

void net::reliable_admit ( reliable_sender& of ) {

	if ( of.slots.count ( ) != CHANNELS_WINDOW )
		return;

	while ( of.backlog_read < of.backlog.count ( ) && static_cast < uint16_t > ( of.next_id - of.oldest ) < CHANNELS_WINDOW ) {

		reliable_part& waiting = of.backlog [ of.backlog_read++ ];
		reliable_slot& slot = of.slots [ of.next_id % CHANNELS_WINDOW ];

		slot.used = true;
		slot.acked = false;
		slot.id = of.next_id;
		slot.part = waiting.part;
		slot.parts = waiting.parts;
		slot.last_sent = 0;
		slot.sends = 0;
		slot.bytes = stock::move ( waiting.bytes );
		of.next_id++;

	}

	if ( of.backlog_read > 0 && of.backlog_read == of.backlog.count ( ) ) {

		of.backlog.clear ( );
		of.backlog_read = 0;

	} else if ( of.backlog_read > 4096 ) {

		stock::list < reliable_part > rest;

		for ( int32_t i = of.backlog_read; i < of.backlog.count ( ); i++ )
			rest.push ( stock::move ( of.backlog [ i ] ) );

		of.backlog = stock::move ( rest );
		of.backlog_read = 0;

	}

}

void net::reliable_acked ( reliable_sender& of, uint16_t id ) {

	if ( of.slots.count ( ) != CHANNELS_WINDOW || static_cast < uint16_t > ( id - of.oldest ) >= static_cast < uint16_t > ( of.next_id - of.oldest ) )
		return;

	reliable_slot& slot = of.slots [ id % CHANNELS_WINDOW ];

	if ( !slot.used || slot.id != id )
		return;

	slot.acked = true;
	slot.bytes.clear ( );

	while ( of.oldest != of.next_id ) {

		reliable_slot& first = of.slots [ of.oldest % CHANNELS_WINDOW ];

		if ( !first.used || !first.acked )
			break;

		first.used = false;
		of.oldest++;

	}

	reliable_admit ( of );

}

int32_t net::reliable_waiting ( const reliable_sender& of ) {

	int32_t count = of.backlog.count ( ) - of.backlog_read;

	for ( uint16_t id = of.oldest; id != of.next_id; id++ )
		if ( !of.slots [ id % CHANNELS_WINDOW ].acked )
			count++;

	return count;

}

net::take_result net::reliable_take ( reliable_receiver& into, uint16_t id, uint16_t part, uint16_t parts, const uint8_t* bytes, int32_t size, int32_t most, stock::list < delivered >& out ) {

	if ( into.slots.count ( ) != CHANNELS_WINDOW || parts == 0 || part >= parts || parts > FRAGMENTS_PARTS_MOST || size < 0 || size > ( parts > 1 ? FRAGMENTS_PART_BYTES : most ) )
		return take_result::BROKEN;

	if ( static_cast < uint16_t > ( id - into.next ) >= CHANNELS_WINDOW )
		return take_result::DUPLICATE;

	reliable_slot& slot = into.slots [ id % CHANNELS_WINDOW ];

	if ( slot.used && slot.id == id )
		return take_result::DUPLICATE;

	slot.used = true;
	slot.id = id;
	slot.part = part;
	slot.parts = parts;
	slot.bytes.clear ( );
	slot.bytes.add ( bytes, size );

	take_result result = take_result::FINE;

	for ( ;; ) {

		reliable_slot& ready = into.slots [ into.next % CHANNELS_WINDOW ];

		if ( !ready.used || ready.id != into.next )
			break;

		ready.used = false;
		into.next++;

		if ( ready.parts == 1 ) {

			if ( into.assembly.open ) {

				fragments_reset ( into.assembly );
				result = take_result::BROKEN;

			}

			delivered made;

			made.on = channel::RELIABLE;
			made.bytes = stock::move ( ready.bytes );
			out.push ( stock::move ( made ) );

			continue;

		}

		fragment_result added = fragments_add ( into.assembly, ready.part, ready.parts, ready.bytes.data ( ), ready.bytes.count ( ), most );

		ready.bytes.clear ( );

		if ( added == fragment_result::BROKEN ) {

			result = take_result::BROKEN;

			continue;

		}

		if ( added == fragment_result::DONE ) {

			delivered made;

			made.on = channel::RELIABLE;
			made.bytes = stock::move ( into.assembly.bytes );
			out.push ( stock::move ( made ) );
			fragments_reset ( into.assembly );

		}

	}

	return result;

}

bool net::sequenced_take ( sequenced_receiver& into, uint16_t sequence ) {

	if ( into.any && !sequence_newer ( sequence, into.last ) )
		return false;

	into.any = true;
	into.last = sequence;

	return true;

}

int32_t net::channel_message_size ( channel on, bool parted, uint16_t part, uint16_t parts, int32_t size ) {

	int32_t total = 1 + stock::pack_varint_size ( static_cast < uint64_t > ( size ) ) + size;

	if ( on == channel::SEQUENCED )
		total += 2;

	if ( on == channel::RELIABLE ) {

		total += 2;

		if ( parted )
			total += stock::pack_varint_size ( part ) + stock::pack_varint_size ( parts );

	}

	return total;

}