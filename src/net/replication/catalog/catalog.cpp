#include "net/replication/catalog/catalog.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

void net::catalog_build ( const world::type_registry& types, net_catalog& out ) {

	out = net_catalog ( );
	out.net_entity = types.net_entity;
	out.net_input = types.net_input;
	out.network = types.network;

	stock::list < int32_t > chosen;
	stock::list < int32_t > flowing;

	for ( int32_t i = 0; i < types.types.count ( ); i++ ) {

		const world::type_record& record = types.types [ i ];

		if ( record.role == world::type_role::COMPONENT && catalog_wanted ( record ) )
			chosen.push ( i );

		if ( record.role == world::type_role::EVENT && record.flow != TYPES_FLOW_NONE && record.size > 0 )
			flowing.push ( i );

	}

	stock::sort_stable ( chosen, [ & ] ( int32_t a, int32_t b ) {

		return types.types [ a ].name < types.types [ b ].name;

	} );

	stock::sort_stable ( flowing, [ & ] ( int32_t a, int32_t b ) {

		return types.types [ a ].name < types.types [ b ].name;

	} );

	out.by_world.fill ( types.types.count ( ), CATALOG_NONE );
	out.events_by_world.fill ( types.types.count ( ), CATALOG_NONE );

	stock::writer facts;

	for ( int32_t i : chosen ) {

		const world::type_record& record = types.types [ i ];
		net_type made;

		made.type = i;
		made.name = record.name;
		made.size = record.size;
		catalog_fields ( types, record, 0, record.replicated, 0.0f, made );
		facts.add ( made.name ).letter ( ':' ).number ( made.size ).letter ( '{' );

		for ( const net_field& field : made.fields ) {

			uint64_t step_bits = 0;

			stock::bytes_copy ( &step_bits, &field.step, 8 );
			facts.number ( field.offset ).letter ( ',' ).number ( static_cast < int32_t > ( field.codec ) ).letter ( ',' ).number ( field.size ).letter ( field.is_signed ? 's' : 'u' ).hex ( step_bits, 16 ).letter ( ';' );

		}

		facts.letter ( '}' );
		out.by_world [ i ] = out.types.count ( );
		out.types.push ( stock::move ( made ) );

	}

	for ( int32_t i : flowing ) {

		const world::type_record& record = types.types [ i ];
		net_event made;

		made.type = i;
		made.name = record.name;
		made.size = record.size;
		made.flow = record.flow;
		made.unreliable = record.unreliable;
		made.sender = catalog_int_field ( record, "sender" );
		made.target = catalog_int_field ( record, "target" );
		made.guess = record.guessed && made.target >= 0 ? catalog_int_field ( record, "guess" ) : -1;
		made.needs = record.needs;
		out.guessing = out.guessing || made.guess >= 0;
		facts.add ( made.name ).letter ( ':' ).number ( made.size ).letter ( ':' ).number ( made.flow ).letter ( made.guess >= 0 ? 'g' : made.unreliable ? 'u' : 'r' ).add ( made.needs ).letter ( '|' );
		out.events_by_world [ i ] = out.events.count ( );
		out.events.push ( stock::move ( made ) );

	}

	out.hash = stock::hash_bytes ( facts.get ( ), facts.size ( ), 0x63617461ull );

}

void net::catalog_fields ( const world::type_registry& types, const world::type_record& record, int32_t base, bool whole, float step, net_type& into ) {

	for ( const world::field_record& field : record.fields ) {

		bool on = field.replicate == TYPES_REPLICATE_ON || ( field.replicate == TYPES_REPLICATE_FOLLOW && whole );

		if ( !on )
			continue;

		float own = field.step > 0.0f ? field.step : step;
		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : world::field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ )
			catalog_leaf ( types, field, base + field.offset + i * width, own, into );

	}

}

void net::catalog_leaf ( const world::type_registry& types, const world::field_record& field, int32_t offset, float step, net_type& into ) {

	if ( into.fields.count ( ) >= CATALOG_FIELDS_MOST )
		return;

	net_field made;

	made.offset = offset;
	made.step = static_cast < double > ( step );

	switch ( field.kind ) {

		case world::field_kind::BOOLEAN:
			made.codec = net_codec::BOOLEAN;
			made.size = 1;
			made.step = 0.0;
			break;

		case world::field_kind::INT8:
		case world::field_kind::INT16:
		case world::field_kind::INT32:
		case world::field_kind::INT64:
		case world::field_kind::ENUM:
			made.codec = net_codec::INTEGER;
			made.size = static_cast < uint8_t > ( world::field_size ( field.kind ) );
			made.is_signed = true;
			made.step = 0.0;
			break;

		case world::field_kind::UINT8:
		case world::field_kind::UINT16:
		case world::field_kind::UINT32:
		case world::field_kind::UINT64:
			made.codec = net_codec::INTEGER;
			made.size = static_cast < uint8_t > ( world::field_size ( field.kind ) );
			made.is_signed = false;
			made.step = 0.0;
			break;

		case world::field_kind::FLOAT32:
			made.codec = step > 0.0f ? net_codec::QUANTIZED : net_codec::RAW32;
			made.size = 4;
			break;

		case world::field_kind::FLOAT64:
			made.codec = step > 0.0f ? net_codec::QUANTIZED : net_codec::RAW64;
			made.size = 8;
			break;

		case world::field_kind::ENTITY:
			made.codec = net_codec::ENTITY;
			made.size = 8;
			made.step = 0.0;
			break;

		case world::field_kind::RECORD: {

			if ( field.record == types.quaternion ) {

				made.codec = net_codec::ROTATION;
				made.size = 16;
				made.step = 0.0;

				break;

			}

			const world::type_record* nested = world::types_at ( types, field.record );

			if ( nested )
				catalog_fields ( types, *nested, offset, true, step, into );

			return;

		}

		default:
			return;

	}

	into.fields.push ( made );

}

bool net::catalog_wanted ( const world::type_record& record ) {

	if ( record.replicated )
		return true;

	for ( const world::field_record& field : record.fields )
		if ( field.replicate == TYPES_REPLICATE_ON )
			return true;

	return false;

}

int32_t net::catalog_of ( const net_catalog& catalog, int32_t world_type ) {

	return world_type >= 0 && world_type < catalog.by_world.count ( ) ? catalog.by_world [ world_type ] : CATALOG_NONE;

}

int32_t net::catalog_event_of ( const net_catalog& catalog, int32_t world_type ) {

	return world_type >= 0 && world_type < catalog.events_by_world.count ( ) ? catalog.events_by_world [ world_type ] : CATALOG_NONE;

}

int32_t net::catalog_int_field ( const world::type_record& record, const char* name ) {

	for ( const world::field_record& field : record.fields )
		if ( field.name == name && field.kind == world::field_kind::INT32 && field.count == 1 )
			return field.offset;

	return -1;

}