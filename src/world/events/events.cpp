#include "world/events/events.h"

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

const uint8_t* world::events_read ( const world& in, int32_t type, int32_t& count ) {

	const int32_t* at = in.event_index.find ( type );

	count = 0;

	if ( !at )
		return nullptr;

	const event_queue& queue = in.events [ *at ];

	count = queue.size > 0 ? queue.now.count ( ) / queue.size : 0;

	return count > 0 ? queue.now.data ( ) : nullptr;

}

void world::events_advance ( world& in ) {

	for ( event_queue& queue : in.events ) {

		queue.now = stock::move ( queue.next );
		queue.next.clear ( );

	}

}