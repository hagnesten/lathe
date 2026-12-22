#include "world/assets/assets.h"
#include "world/rosters/rosters.h"
#include "stock/codecs/hex/hex.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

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
				out.push ( asset_place { type, base + field.offset + i * step, false } );
			else if ( field.kind == field_kind::ASSET )
				out.push ( asset_place { type, base + field.offset + i * step, true } );

		}

	}

}

stock::text world::assets_value ( const world& in, entity one, const asset_place& place ) {

	const uint8_t* cell = world_has ( in, one, place.type ) ? world_read ( in, one, place.type ) : nullptr;
	store_handle handle;
	uint64_t key = 0;

	if ( cell && place.handle )
		stock::bytes_copy ( &key, cell + place.offset, 8 );
	else if ( cell )
		stock::bytes_copy ( &handle, cell + place.offset, sizeof ( handle ) );

	return stock::text ( place.handle ? assets_path ( in, key ) : store_text ( in.data, handle ) );

}

uint64_t world::assets_key ( const stock::text& path, const stock::text& id ) {

	int32_t mark = path.find_last ( ASSETS_PART );
	stock::list < uint8_t > bytes;

	if ( path.empty ( ) )
		return 0;

	if ( id.size ( ) < ASSETS_KEY_LETTERS || !stock::hex_read ( id.get ( ), ASSETS_KEY_LETTERS, bytes ) )
		return stock::max ( stock::hash_of ( path ), static_cast < uint64_t > ( 1 ) );

	uint64_t key = stock::read_be64 ( bytes.data ( ) );

	if ( mark > 0 )
		key ^= stock::hash_of ( path.part ( mark, path.size ( ) - mark ) );

	return stock::max ( key, static_cast < uint64_t > ( 1 ) );

}

uint64_t world::assets_find ( const world& in, const stock::text& path ) {

	const stock::text* id = in.asset_ids.find ( path );
	uint64_t key = assets_key ( path, id ? *id : stock::text ( ) );

	return in.asset_paths.has ( key ) ? key : 0;

}

const char* world::assets_path ( const world& in, uint64_t key ) {

	const stock::text* path = in.asset_paths.find ( key );

	return path ? path->get ( ) : "";

}

void world::assets_learn ( world& into, const stock::text& path, const stock::text& id ) {

	into.asset_ids.set ( path, id );
	into.asset_paths.set ( assets_key ( path, id ), path );

}

void world::assets_share ( const world& from, world& into ) {

	into.asset_ids = from.asset_ids;
	into.asset_paths = from.asset_paths;
	rosters_share ( from, into );

}

stock::text world::assets_write ( const world& in, uint64_t key ) {

	const stock::text* path = in.asset_paths.find ( key );

	if ( path || key == 0 )
		return path ? *path : stock::text ( );

	return stock::writer ( ).add ( ASSETS_UNKNOWN ).hex ( key, ASSETS_KEY_LETTERS ).take ( );

}

uint64_t world::assets_read ( world& into, const stock::text& written ) {

	int32_t head = stock::length ( ASSETS_UNKNOWN );
	stock::list < uint8_t > bytes;

	if ( written.empty ( ) )
		return 0;

	if ( written.starts ( ASSETS_UNKNOWN ) && written.size ( ) == head + ASSETS_KEY_LETTERS && stock::hex_read ( written.get ( ) + head, ASSETS_KEY_LETTERS, bytes ) )
		return stock::read_be64 ( bytes.data ( ) );

	const stock::text* id = into.asset_ids.find ( written );
	uint64_t key = assets_key ( written, id ? *id : stock::text ( ) );

	into.asset_paths.set ( key, written );

	return key;

}

int32_t world::assets_follow ( world& in, asset_lookup look, const void* given ) {

	stock::list < asset_place > places;
	stock::table < stock::text, stock::text > known;
	stock::table < uint64_t, stock::text > moved;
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

			if ( place.handle ) {

				uint64_t key = assets_key ( now, id );

				moved.set ( key, now );

				if ( key != assets_find ( in, value ) )
					stock::bytes_copy ( world_write ( in, one, place.type ) + place.offset, &key, 8 );

			}

			if ( now == value )
				continue;

			followed++;

			if ( place.handle )
				continue;

			uint8_t* cell = world_write ( in, one, place.type );
			store_handle handle;

			stock::bytes_copy ( &handle, cell + place.offset, sizeof ( handle ) );
			store_text_set ( in.data, handle, now.get ( ) );
			stock::bytes_copy ( cell + place.offset, &handle, sizeof ( handle ) );

		}

	}

	in.asset_ids = stock::move ( known );

	for ( int32_t i = 0; i < moved.count ( ); i++ )
		in.asset_paths.set ( moved.keys [ i ], moved.values [ i ] );

	return followed;

}