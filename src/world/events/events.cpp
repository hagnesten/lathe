#include "world/events/events.h"
#include "stock/memory/bytes/bytes.h"

world::event_queue* world::events_queue ( world& in, int32_t type ) {

	int32_t* at = in.event_index.find ( type );

	if ( at )
		return &in.events [ *at ];

	const type_record* record = types_at ( in.types, type );

	if ( !record || record->role != type_role::EVENT || record->size <= 0 )
		return nullptr;

	event_queue made;

	made.type = type;
	made.size = record->size;
	made.told = record->told;
	made.waits = record->waits;
	in.events.push ( stock::move ( made ) );
	in.event_index.set ( type, in.events.count ( ) - 1 );

	return &in.events.back ( );

}

bool world::events_post ( world& in, int32_t type, const void* bytes, int32_t size ) {

	event_queue* queue = events_queue ( in, type );

	if ( !queue || size != queue->size )
		return false;

	queue->next.add ( static_cast < const uint8_t* > ( bytes ), size );

	return true;

}

void world::events_gained ( world& in, entity who, int32_t type ) {

	const type_record* record = types_at ( in.types, type );

	if ( !in.telling || !record )
		return;

	for ( int32_t queue : record->gained )
		events_post ( in, queue, &who, sizeof ( who ) );

}

void world::events_lost ( world& in, entity who, int32_t type, const uint8_t* was ) {

	const type_record* record = types_at ( in.types, type );

	if ( !in.telling || !record )
		return;

	for ( int32_t told : record->lost ) {

		event_queue* queue = events_queue ( in, told );
		const stock::list < field_record >& fields = in.types.types [ told ].fields;

		if ( !queue )
			continue;

		int32_t from = queue->next.count ( );

		queue->next.resize ( from + queue->size );
		stock::bytes_copy ( queue->next.data ( ) + from, &who, sizeof ( who ) );

		if ( was && fields.count ( ) > 1 )
			stock::bytes_copy ( queue->next.data ( ) + from + fields [ 1 ].offset, was, record->size );

	}

}

void world::events_turn ( world& in, const stock::list < int32_t >& types, bool on ) {

	for ( int32_t type : types ) {

		const type_record* record = types_at ( in.types, type );
		event_queue* queue = record && record->told ? events_queue ( in, type ) : nullptr;

		if ( !queue )
			continue;

		stock::swap ( queue->now, queue->next );
		queue->next.clear ( );

		if ( !on )
			queue->now.clear ( );

	}

}
const uint8_t* world::events_read ( const world& in, int32_t type, int32_t& count ) {

	const int32_t* at = in.event_index.find ( type );

	count = 0;

	if ( !at )
		return nullptr;

	const event_queue& queue = in.events [ *at ];

	count = queue.size > 0 ? queue.now.count ( ) / queue.size : 0;

	return count > 0 ? queue.now.data ( ) : nullptr;

}

void world::events_advance ( world& in, bool ticks ) {

	for ( event_queue& queue : in.events ) {

		if ( queue.told )
			continue;

		if ( queue.waits && !ticks ) {

			queue.now.clear ( );

			continue;

		}

		stock::swap ( queue.now, queue.next );
		queue.next.clear ( );

	}

}