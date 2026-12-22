#include "world/assets/assets.h"
#include "stock/memory/bytes/bytes.h"

void world::assets_places ( const type_registry& types, stock::list < asset_place >& out ) {

	out.clear ( );

	for ( int32_t type = 0; type < types.types.count ( ); type++ )
		if ( types.types [ type ].role == type_role::COMPONENT )
			assets_offsets ( types, types.types [ type ], type, 0, out );

}

void world::assets_offsets ( const type_registry& types, const type_record& record, int32_t type, int32_t base, stock::list < asset_place >& out ) {

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( types, field.record ) : nullptr;
		int32_t step = nested ? nested->size : field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ ) {

			if ( nested )
				assets_offsets ( types, *nested, type, base + field.offset + i * step, out );
			else if ( field.kind == field_kind::TEXT && field.asset != TYPES_ASSET_NONE )
				out.push ( asset_place { type, base + field.offset + i * step } );

		}

	}

}

stock::text world::assets_value ( const world& in, entity one, const asset_place& place ) {

	const uint8_t* cell = world_has ( in, one, place.type ) ? world_read ( in, one, place.type ) : nullptr;
	store_handle handle;

	if ( cell )
		stock::bytes_copy ( &handle, cell + place.offset, sizeof ( handle ) );

	return stock::text ( store_text ( in.data, handle ) );

}

int32_t world::assets_follow ( world& in, asset_lookup look, const void* given ) {

	stock::list < asset_place > places;
	stock::table < stock::text, stock::text > known;
	int32_t followed = 0;

	assets_places ( in.types, places );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) )
			continue;

		for ( const asset_place& place : places ) {

			stock::text value = assets_value ( in, one, place );
			const stock::text* before = in.asset_ids.find ( value );
			stock::text id = before ? *before : stock::text ( );
			stock::text now = value;

			if ( value.empty ( ) || !look ( given, value, id, now ) )
				continue;

			known.set ( now, id );

			if ( now == value )
				continue;

			uint8_t* cell = world_write ( in, one, place.type );
			store_handle handle;

			stock::bytes_copy ( &handle, cell + place.offset, sizeof ( handle ) );
			store_text_set ( in.data, handle, now.get ( ) );
			stock::bytes_copy ( cell + place.offset, &handle, sizeof ( handle ) );
			followed++;

		}

	}

	in.asset_ids = stock::move ( known );

	return followed;

}