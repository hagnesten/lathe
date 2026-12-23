#include "world/keyed/keyed.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"

bool world::keyed_before ( field_kind kind, const uint8_t* a, const uint8_t* b ) {

	int32_t size = field_size ( kind );
	bool sign = kind == field_kind::INT8 || kind == field_kind::INT16 || kind == field_kind::INT32 || kind == field_kind::INT64 || kind == field_kind::ENUM;
	uint64_t one = 0;
	uint64_t other = 0;

	if ( kind == field_kind::ENTITY && !stock::bytes_equal ( a, b, 4 ) )
		size = 4;

	stock::bytes_copy ( &one, a, size );
	stock::bytes_copy ( &other, b, size );

	if ( kind == field_kind::ENTITY )
		return size == 4 ? one < other : one >> 32 < other >> 32;

	if ( !sign )
		return one < other;

	int32_t spare = 64 - size * 8;

	return static_cast < int64_t > ( one << spare ) < static_cast < int64_t > ( other << spare );

}

bool world::keyed_sort ( const type_registry& registry, const field_record& field, uint8_t* bytes, int32_t size ) {

	const type_record* entry = types_at ( registry, field.item_record );
	int32_t step = field_item_size ( registry, field );

	if ( !field.keyed || !entry || entry->fields.empty ( ) || step <= 0 )
		return true;

	field_kind kind = entry->fields [ 0 ].kind;
	int32_t count = size / step;
	stock::list < int32_t > order;
	stock::list < uint8_t > sorted;
	bool ready = true;

	for ( int32_t i = 1; i < count && ready; i++ )
		ready = keyed_before ( kind, bytes + ( i - 1 ) * step, bytes + i * step );

	if ( ready )
		return true;

	for ( int32_t i = 0; i < count; i++ )
		order.push ( i );

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return keyed_before ( kind, bytes + a * step, bytes + b * step );

	} );

	for ( int32_t one : order )
		sorted.add ( bytes + one * step, step );

	stock::bytes_copy ( bytes, sorted.data ( ), sorted.count ( ) );

	for ( int32_t i = 1; i < count; i++ )
		if ( !keyed_before ( kind, bytes + ( i - 1 ) * step, bytes + i * step ) )
			return false;

	return true;

}

bool world::keyed_names ( const world& in, const field_record& field, const uint8_t* entry ) {

	const type_record* record = types_at ( in.types, field.item_record );
	entity key;

	if ( !record || record->fields.empty ( ) || record->fields [ 0 ].kind != field_kind::ENTITY )
		return true;

	stock::bytes_copy ( &key, entry, 8 );

	return !key.valid ( ) || entities_alive ( in.entities, key );

}

bool world::keyed_settle ( world& in, const field_record& field, store_handle handle, bool nobody ) {

	uint8_t* bytes = store_bytes ( in.data, handle );
	int32_t size = store_size ( in.data, handle );
	int32_t step = field_item_size ( in.types, field );
	int32_t kept = 0;
	const type_record* entry = types_at ( in.types, field.item_record );
	bool linked = entry && !entry->fields.empty ( ) && entry->fields [ 0 ].kind == field_kind::ENTITY;

	if ( step <= 0 || size < step )
		return true;

	for ( int32_t from = 0; from + step <= size; from += step ) {

		entity key;

		if ( linked )
			stock::bytes_copy ( &key, bytes + from, 8 );

		if ( !keyed_names ( in, field, bytes + from ) || ( linked && !nobody && !key.valid ( ) ) )
			continue;

		if ( kept != from )
			stock::bytes_copy ( bytes + kept, bytes + from, step );

		kept += step;

	}

	if ( kept != size )
		store_resize ( in.data, handle, kept );

	return keyed_sort ( in.types, field, store_bytes ( in.data, handle ), kept );

}

int32_t world::keyed_place ( const type_registry& registry, const field_record& field, const uint8_t* bytes, int32_t size, const uint8_t* key, bool& known ) {

	const type_record* entry = types_at ( registry, field.item_record );
	int32_t step = field_item_size ( registry, field );
	int32_t from = 0;
	int32_t to = step > 0 ? size / step : 0;
	int32_t count = to;

	known = false;

	if ( !field.keyed || !entry || entry->fields.empty ( ) )
		return 0;

	while ( from < to ) {

		int32_t middle = from + ( to - from ) / 2;

		if ( keyed_before ( entry->fields [ 0 ].kind, bytes + middle * step, key ) )
			from = middle + 1;
		else
			to = middle;

	}

	known = from < count && !keyed_before ( entry->fields [ 0 ].kind, key, bytes + from * step );

	return from;

}