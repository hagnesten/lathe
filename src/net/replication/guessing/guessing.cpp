#include "net/replication/guessing/guessing.h"
#include "world/events/events.h"
#include "stock/memory/bytes/bytes.h"

void net::guessing_note ( guess_book& of, world::world& in, const net_catalog& catalog, int32_t event ) {

	const net_event& kind = catalog.events [ event ];
	world::event_queue* queue = world::events_queue ( in, kind.type );
	stock::list < uint8_t > kept;

	if ( !queue || queue->now.empty ( ) )
		return;

	for ( int32_t at = 0; at < queue->now.count ( ); at += kind.size ) {

		uint8_t* one = queue->now.data ( ) + at;
		int32_t id = 0;
		int32_t target = -1;

		stock::bytes_copy ( &id, one + kind.guess, 4 );
		stock::bytes_copy ( &target, one + kind.target, 4 );

		if ( id != GUESSING_FROM_SERVER ) {

			if ( ( target >= 0 && target != of.slot ) || of.tick <= of.answered || of.open.count ( ) >= GUESSING_OPEN_MOST )
				continue;

			guess made;

			id = 0;
			stock::bytes_copy ( one + kind.guess, &id, 4 );
			id = static_cast < int32_t > ( ++of.made & 0x7FFFFFFFu );
			made.id = id;
			made.event = event;
			made.tick = of.tick;
			made.bytes.add ( one, kind.size );
			of.open.push ( stock::move ( made ) );
			guessing_write ( of, { of.tick, of.tick, event, id } );

		} else {

			id = 0;

		}

		stock::bytes_copy ( one + kind.guess, &id, 4 );
		kept.add ( one, kind.size );

	}

	queue->now = stock::move ( kept );

}

bool net::guessing_met ( guess_book& of, world::world& in, const net_catalog& catalog, int32_t event, int64_t tick, const stock::list < uint8_t >& truth ) {

	of.heard++;

	for ( int32_t i = 0; i < of.open.count ( ); i++ ) {

		if ( of.open [ i ].event != event || of.open [ i ].tick != tick )
			continue;

		bool right = guessing_same ( in.types, in.types.types [ catalog.events [ event ].type ], of.open [ i ].bytes.data ( ), truth.data ( ) );

		guessing_answer ( of, in, i, right );

		if ( right )
			return true;

		break;

	}

	guessing_write ( of, { tick, of.tick, event, 0, guess_ruling::SENT } );

	return false;

}

void net::guessing_settle ( guess_book& of, world::world& in ) {

	if ( static_cast < int16_t > ( of.heard - of.told ) < 0 )
		return;

	of.answered = of.told_tick;

	for ( int32_t i = of.open.count ( ) - 1; i >= 0; i-- )
		if ( of.open [ i ].tick <= of.answered )
			guessing_answer ( of, in, i, false );

}

void net::guessing_answer ( guess_book& of, world::world& in, int32_t open, bool right ) {

	uint8_t bytes [ TYPES_GUESS_ANSWER_SIZE ] = { };

	for ( guess_note& one : of.notes ) {

		if ( one.id != of.open [ open ].id )
			continue;

		one.answered = of.tick;
		one.ruling = right ? guess_ruling::CONFIRMED : guess_ruling::WITHDRAWN;

	}

	stock::bytes_copy ( bytes, &of.open [ open ].id, 4 );
	bytes [ 4 ] = right ? 1 : 0;
	world::events_post ( in, in.types.guess_answer, bytes, TYPES_GUESS_ANSWER_SIZE );
	of.wrong += right ? 0 : 1;
	of.open.remove ( open );

}

void net::guessing_write ( guess_book& of, const guess_note& one ) {

	if ( !of.noting )
		return;

	if ( of.notes.count ( ) == GUESSING_KEPT )
		of.notes.remove ( 0 );

	of.notes.push ( one );

}

bool net::guessing_same ( const world::type_registry& types, const world::type_record& record, const uint8_t* a, const uint8_t* b ) {

	for ( const world::field_record& field : record.fields ) {

		if ( field.name == "guess" || field.kind == world::field_kind::FLOAT32 || field.kind == world::field_kind::FLOAT64 || field.kind == world::field_kind::TEXT || field.kind == world::field_kind::BUFFER )
			continue;

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : world::field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ ) {

			int32_t at = field.offset + i * width;

			if ( nested ? !guessing_same ( types, *nested, a + at, b + at ) : !stock::bytes_equal ( a + at, b + at, width ) )
				return false;

		}

	}

	return true;

}