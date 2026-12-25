#include "net/replication/spawns/spawns.h"
#include "net/replication/messages/messages.h"
#include "net/replication/parentage/parentage.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

bool net::spawn_skipped ( const world::type_registry& types, int32_t type ) {

	const int32_t kept [ 9 ] = { types.parent, types.children, types.scene_entry, types.scene_made, types.pattern_member, types.world_transform, types.resting, types.switched_off, types.net_part };

	for ( int32_t one : kept )
		if ( one == type )
			return true;

	return false;

}

void net::spawn_write ( const world::world& in, world::entity which, uint32_t net, int32_t owner, const id_map& ids, stock::pack_writer& out ) {

	const world::entity_slot* slot = world::entities_slot ( in.entities, which );

	out.u8 ( MESSAGES_SPAWN );
	out.varint ( net );
	out.signed_varint ( owner );

	entity_link link = parentage_read ( in, which, ids );

	parentage_put ( link, out );
	out.u8 ( static_cast < uint8_t > ( ( parentage_part ( in, which ) ? SPAWNS_PART : 0 ) | ( parentage_off ( in, which, link ) ? SPAWNS_OFF : 0 ) ) );

	if ( !slot ) {

		out.varint ( 0 );

		return;

	}

	const world::table& rows = in.tables [ slot->table ];
	int32_t count = 0;

	for ( const world::table_column& column : rows.columns )
		if ( !spawn_skipped ( in.types, column.type ) && world::types_at ( in.types, column.type ) )
			count++;

	out.varint ( static_cast < uint64_t > ( count ) );

	stock::list < uint8_t > copy;

	for ( int32_t c = 0; c < rows.columns.count ( ); c++ ) {

		const world::table_column& column = rows.columns [ c ];
		const world::type_record* record = spawn_skipped ( in.types, column.type ) ? nullptr : world::types_at ( in.types, column.type );

		if ( !record )
			continue;

		out.varint ( static_cast < uint64_t > ( record->name.size ( ) ) );
		out.raw ( record->name.get ( ), record->name.size ( ) );
		out.varint ( static_cast < uint64_t > ( column.size ) );

		if ( column.size == 0 ) {

			out.varint ( 0 );

			continue;

		}

		stock::pack_writer handles;
		int32_t handle_count = 0;

		copy.clear ( );
		copy.add ( world::table_cell ( rows, slot->chunk, slot->row, c ), column.size );
		spawn_scrub ( in, *record, copy.data ( ), 0, ids, handles, handle_count );
		out.raw ( copy.data ( ), copy.count ( ) );
		out.varint ( static_cast < uint64_t > ( handle_count ) );
		handles.finish ( );
		out.raw ( handles.bytes.data ( ), handles.bytes.count ( ) );

	}

}

void net::spawn_scrub ( const world::world& in, const world::type_record& record, uint8_t* cell, int32_t base, const id_map& ids, stock::pack_writer& handles, int32_t& count ) {

	for ( const world::field_record& field : record.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( in.types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : world::field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ ) {

			int32_t offset = base + field.offset + i * width;

			if ( nested ) {

				spawn_scrub ( in, *nested, cell, offset, ids, handles, count );

				continue;

			}

			if ( field.kind == world::field_kind::ENTITY ) {

				world::entity link;
				uint32_t mapped [ 2 ] = { 0, 0 };

				stock::bytes_copy ( &link, cell + offset, 8 );
				mapped [ 0 ] = link.valid ( ) ? ids_net ( ids, link ) : 0;
				stock::bytes_copy ( cell + offset, mapped, 8 );

				continue;

			}

			if ( field.kind != world::field_kind::TEXT && field.kind != world::field_kind::BUFFER )
				continue;

			world::store_handle handle;

			stock::bytes_copy ( &handle, cell + offset, 8 );
			stock::bytes_zero ( cell + offset, 8 );

			if ( field.kind == world::field_kind::BUFFER && field.replicate == TYPES_REPLICATE_OFF )
				continue;

			const uint8_t* bytes = world::store_bytes ( in.data, handle );
			int32_t size = world::store_size ( in.data, handle );

			if ( !bytes || size <= 0 || size > MESSAGES_HANDLE_MOST )
				continue;

			if ( field.kind == world::field_kind::TEXT ) {

				const char* letters = world::store_text ( in.data, handle );

				size = static_cast < int32_t > ( stock::length ( letters ) );
				bytes = reinterpret_cast < const uint8_t* > ( letters );

			}

			handles.varint ( static_cast < uint64_t > ( offset ) );
			handles.u8 ( static_cast < uint8_t > ( field.kind ) );
			handles.varint ( static_cast < uint64_t > ( size ) );
			handles.raw ( bytes, size );
			count++;

		}

	}

}

bool net::spawn_read ( stock::pack_reader& in, world::world& into, const id_map& ids, spawned& out, stock::list < unmet_link >& unmet ) {

	out = spawned ( );

	if ( in.u8 ( ) != MESSAGES_SPAWN )
		return false;

	uint64_t net_wide = in.varint ( );

	out.owner = static_cast < int32_t > ( in.signed_varint ( ) );

	bool linked = parentage_take ( in, out.link );

	out.facts = in.u8 ( );

	uint64_t count = in.varint ( );

	if ( in.failed || !linked || net_wide == 0 || net_wide > 0xFFFFFFFFull || count > MESSAGES_COMPONENTS_MOST )
		return false;

	out.net = static_cast < uint32_t > ( net_wide );
	out.made = world::world_create ( into );

	stock::list < uint8_t > bytes;
	char name [ MESSAGES_NAME_MOST + 1 ] = { };

	for ( uint64_t c = 0; c < count; c++ ) {

		uint64_t length = in.varint ( );

		if ( in.failed || length == 0 || length > MESSAGES_NAME_MOST || !in.raw ( name, static_cast < int32_t > ( length ) ) )
			return false;

		name [ length ] = 0;

		uint64_t size = in.varint ( );

		if ( in.failed || size > TYPES_SIZE_MOST )
			return false;

		bytes.resize ( static_cast < int32_t > ( size ) );

		if ( size > 0 && !in.raw ( bytes.data ( ), static_cast < int32_t > ( size ) ) )
			return false;

		uint64_t handles = in.varint ( );

		if ( in.failed || handles > MESSAGES_COMPONENTS_MOST )
			return false;

		int32_t type = world::types_find ( into.types, name );
		const world::type_record* record = world::types_at ( into.types, type );
		bool usable = record && !spawn_skipped ( into.types, type ) && ( ( record->role == world::type_role::COMPONENT && record->size == static_cast < int32_t > ( size ) ) || ( record->role == world::type_role::TAG && size == 0 ) );
		uint8_t* cell = nullptr;

		if ( usable ) {

			uint8_t* added = world::world_add ( into, out.made, type );

			cell = size > 0 ? added : nullptr;

		}

		if ( cell ) {

			stock::bytes_copy ( cell, bytes.data ( ), static_cast < int64_t > ( size ) );
			spawn_links ( into, *record, cell, 0, ids, { out.made, type }, unmet );

		}

		for ( uint64_t h = 0; h < handles; h++ ) {

			uint64_t offset = in.varint ( );
			uint8_t kind = in.u8 ( );
			uint64_t amount = in.varint ( );

			if ( in.failed || amount > MESSAGES_HANDLE_MOST || offset + 8 > size )
				return false;

			bytes.resize ( static_cast < int32_t > ( amount ) );

			if ( amount > 0 && !in.raw ( bytes.data ( ), static_cast < int32_t > ( amount ) ) )
				return false;

			if ( cell )
				spawn_handle ( into, cell, static_cast < int32_t > ( size ), static_cast < uint32_t > ( offset ), kind, bytes.data ( ), static_cast < int32_t > ( amount ) );

		}

	}

	return !in.failed;

}

void net::spawn_links ( const world::world& in, const world::type_record& record, uint8_t* cell, int32_t base, const id_map& ids, unmet_link from, stock::list < unmet_link >& unmet ) {

	for ( const world::field_record& field : record.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( in.types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : world::field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ ) {

			int32_t offset = base + field.offset + i * width;

			if ( nested ) {

				spawn_links ( in, *nested, cell, offset, ids, from, unmet );

				continue;

			}

			if ( field.kind == world::field_kind::TEXT || field.kind == world::field_kind::BUFFER ) {

				stock::bytes_zero ( cell + offset, 8 );

				continue;

			}

			if ( field.kind != world::field_kind::ENTITY )
				continue;

			uint32_t mapped [ 2 ] = { 0, 0 };

			stock::bytes_copy ( mapped, cell + offset, 8 );

			world::entity local = ids_local ( ids, mapped [ 0 ] );

			stock::bytes_copy ( cell + offset, &local, 8 );
			from.offset = offset;
			from.net = mapped [ 0 ];
			ids_miss ( ids, from, unmet );

		}

	}

}

bool net::spawn_handle ( world::world& into, uint8_t* cell, int32_t size, uint32_t offset, uint8_t kind, const uint8_t* bytes, int32_t length ) {

	if ( static_cast < int64_t > ( offset ) + 8 > size )
		return false;

	world::store_handle handle;

	if ( kind == static_cast < uint8_t > ( world::field_kind::TEXT ) ) {

		stock::text letters ( reinterpret_cast < const char* > ( bytes ), length );

		if ( !world::store_text_set ( into.data, handle, letters.get ( ) ) )
			return false;

	} else if ( kind == static_cast < uint8_t > ( world::field_kind::BUFFER ) ) {

		if ( !world::store_put ( into.data, handle, bytes, length ) )
			return false;

	} else {

		return false;

	}

	stock::bytes_copy ( cell + offset, &handle, 8 );

	return true;

}