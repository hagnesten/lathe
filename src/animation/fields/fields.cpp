#include "animation/fields/fields.h"
#include "world/cells/cells.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool animation::fields_kind ( world::field_kind kind ) {

	switch ( kind ) {

		case world::field_kind::BOOLEAN:
		case world::field_kind::INT8:
		case world::field_kind::INT16:
		case world::field_kind::INT32:
		case world::field_kind::UINT8:
		case world::field_kind::UINT16:
		case world::field_kind::UINT32:
		case world::field_kind::FLOAT32:
		case world::field_kind::FLOAT64:
		case world::field_kind::ENUM:

			return true;

		default:

			return false;

	}

}

bool animation::fields_whole ( const field_place& place ) {

	return place.kind == world::field_kind::BOOLEAN || place.kind == world::field_kind::ENUM;

}

int32_t animation::fields_part ( const char* path, int32_t& at, stock::text& out ) {

	int32_t start = at;

	while ( path [ at ] && path [ at ] != '.' )
		at++;

	out = stock::text ( path + start, at - start );

	if ( path [ at ] == '.' )
		at++;

	return out.size ( );

}

bool animation::fields_find ( const world::type_registry& types, const char* path, field_place& out ) {

	stock::text part;
	int32_t at = 0;

	out = field_place ( );

	if ( !path || stock::length ( path ) > FIELDS_PATH_MOST || fields_part ( path, at, part ) == 0 )
		return false;

	out.type = world::types_find ( types, part.get ( ) );

	const world::type_record* record = world::types_at ( types, out.type );

	if ( !record || record->role != world::type_role::COMPONENT )
		return false;

	if ( fields_inside ( types, out.type, path, at, out ) )
		return true;

	if ( ( out.type != types.morph_3d && out.type != types.morph_2d && out.type != types.rig_3d && out.type != types.stances_3d ) || !path [ at ] )
		return false;

	for ( const world::field_record& field : record->fields ) {

		if ( stock::starts ( path + at, field.name.get ( ) ) && ( path [ at + field.name.size ( ) ] == 0 || path [ at + field.name.size ( ) ] == '.' ) )
			return false;

		if ( field.name == "keys" )
			out.offset = field.offset;

	}

	out.meaning = FIELDS_NAMED;
	out.kind = world::field_kind::FLOAT32;
	out.key = lathe::event_key ( path + at );

	return true;

}

bool animation::fields_inside ( const world::type_registry& types, int32_t record, const char* path, int32_t at, field_place& out ) {

	const char* turns [ 3 ] = { "yaw", "pitch", "roll" };

	for ( int32_t depth = 0; depth < FIELDS_DEPTH; depth++ ) {

		const world::type_record* held = world::types_at ( types, record );
		const world::field_record* found = nullptr;
		stock::text part;

		if ( !held || fields_part ( path, at, part ) == 0 )
			return false;

		if ( record == types.quaternion ) {

			for ( uint32_t t = 0; t < 3; t++ ) {

				if ( !( part == turns [ t ] ) || path [ at ] )
					continue;

				out.meaning = FIELDS_YAW + t;

				return true;

			}

			return false;

		}

		for ( const world::field_record& field : held->fields )
			if ( !found && field.name == part )
				found = &field;

		if ( !found )
			return false;

		bool nested = found->kind == world::field_kind::RECORD;
		const world::type_record* inside = nested ? world::types_at ( types, found->record ) : nullptr;
		int32_t step = inside ? inside->size : world::field_size ( found->kind );
		int32_t index = 0;

		if ( found->count > 1 ) {

			if ( fields_part ( path, at, part ) == 0 || part.size ( ) > 4 )
				return false;

			for ( int32_t i = 0; i < part.size ( ); i++ ) {

				if ( part [ i ] < '0' || part [ i ] > '9' )
					return false;

				index = index * 10 + part [ i ] - '0';

			}

			if ( index >= found->count )
				return false;

		}

		out.offset += found->offset + index * step;
		out.least = found->least;
		out.most = found->most;

		if ( !nested ) {

			out.kind = found->kind;

			return !path [ at ] && fields_kind ( found->kind );

		}

		record = found->record;

	}

	return false;

}

void animation::fields_list ( const world::type_registry& types, const char* path, stock::list < stock::text >& out ) {

	stock::text part;
	int32_t at = 0;

	out.clear ( );

	if ( !path || fields_part ( path, at, part ) == 0 )
		return;

	const world::type_record* record = world::types_at ( types, world::types_find ( types, part.get ( ) ) );

	if ( !record || record->role != world::type_role::COMPONENT )
		return;

	fields_part ( path, at, part );

	for ( const world::field_record& field : record->fields )
		if ( part.empty ( ) || field.name == part )
			fields_list_inside ( types, field, stock::text ( stock::writer ( ).add ( record->name ).letter ( '.' ).add ( field.name ).get ( ) ), 0, out );

}

void animation::fields_list_inside ( const world::type_registry& types, const world::field_record& field, const stock::text& path, int32_t depth, stock::list < stock::text >& out ) {

	const char* turns [ 3 ] = { "yaw", "pitch", "roll" };

	for ( int32_t i = 0; i < field.count; i++ ) {

		stock::writer one;

		one.add ( path );

		if ( field.count > 1 )
			one.letter ( '.' ).number ( i );

		if ( field.kind != world::field_kind::RECORD ) {

			if ( fields_kind ( field.kind ) )
				out.push ( stock::text ( one.get ( ) ) );

			continue;

		}

		const world::type_record* inside = world::types_at ( types, field.record );

		if ( !inside || depth >= FIELDS_DEPTH )
			continue;

		for ( int32_t t = 0; field.record == types.quaternion && t < 3; t++ )
			out.push ( stock::text ( stock::writer ( ).add ( one.get ( ) ).letter ( '.' ).add ( turns [ t ] ).get ( ) ) );

		if ( field.record == types.quaternion )
			continue;

		for ( const world::field_record& part : inside->fields )
			fields_list_inside ( types, part, stock::text ( stock::writer ( ).add ( one.get ( ) ).letter ( '.' ).add ( part.name ).get ( ) ), depth + 1, out );

	}

}

double animation::fields_number ( const uint8_t* bytes, world::field_kind kind ) {

	switch ( kind ) {

		case world::field_kind::BOOLEAN:

			return bytes [ 0 ] ? 1.0 : 0.0;

		case world::field_kind::INT8:

			return static_cast < double > ( static_cast < int8_t > ( bytes [ 0 ] ) );

		case world::field_kind::UINT8:

			return static_cast < double > ( bytes [ 0 ] );

		case world::field_kind::INT16: {

			int16_t value = 0;

			stock::bytes_copy ( &value, bytes, 2 );

			return static_cast < double > ( value );

		}

		case world::field_kind::UINT16: {

			uint16_t value = 0;

			stock::bytes_copy ( &value, bytes, 2 );

			return static_cast < double > ( value );

		}

		case world::field_kind::INT32: {

			int32_t value = 0;

			stock::bytes_copy ( &value, bytes, 4 );

			return static_cast < double > ( value );

		}

		case world::field_kind::UINT32:
		case world::field_kind::ENUM: {

			uint32_t value = 0;

			stock::bytes_copy ( &value, bytes, 4 );

			return static_cast < double > ( value );

		}

		case world::field_kind::FLOAT32: {

			float value = 0.0f;

			stock::bytes_copy ( &value, bytes, 4 );

			return static_cast < double > ( value );

		}

		case world::field_kind::FLOAT64: {

			double value = 0.0;

			stock::bytes_copy ( &value, bytes, 8 );

			return value;

		}

		default:

			return 0.0;

	}

}

void animation::fields_store ( uint8_t* bytes, world::field_kind kind, double value ) {

	double whole = stock::round ( value );

	switch ( kind ) {

		case world::field_kind::BOOLEAN:

			bytes [ 0 ] = value >= 0.5 ? 1 : 0;

			return;

		case world::field_kind::INT8:

			bytes [ 0 ] = static_cast < uint8_t > ( static_cast < int8_t > ( stock::to_int32 ( stock::clamp ( whole, -128.0, 127.0 ) ) ) );

			return;

		case world::field_kind::UINT8:

			bytes [ 0 ] = static_cast < uint8_t > ( stock::to_int32 ( stock::clamp ( whole, 0.0, 255.0 ) ) );

			return;

		case world::field_kind::INT16: {

			int16_t held = static_cast < int16_t > ( stock::to_int32 ( stock::clamp ( whole, -32768.0, 32767.0 ) ) );

			stock::bytes_copy ( bytes, &held, 2 );

			return;

		}

		case world::field_kind::UINT16: {

			uint16_t held = static_cast < uint16_t > ( stock::to_int32 ( stock::clamp ( whole, 0.0, 65535.0 ) ) );

			stock::bytes_copy ( bytes, &held, 2 );

			return;

		}

		case world::field_kind::INT32: {

			int32_t held = stock::to_int32 ( stock::clamp ( whole, -2147483648.0, 2147483647.0 ) );

			stock::bytes_copy ( bytes, &held, 4 );

			return;

		}

		case world::field_kind::UINT32:
		case world::field_kind::ENUM: {

			uint32_t held = stock::to_uint32 ( stock::clamp ( whole, 0.0, 4294967295.0 ) );

			stock::bytes_copy ( bytes, &held, 4 );

			return;

		}

		case world::field_kind::FLOAT32: {

			float held = static_cast < float > ( value );

			stock::bytes_copy ( bytes, &held, 4 );

			return;

		}

		case world::field_kind::FLOAT64:

			stock::bytes_copy ( bytes, &value, 8 );

			return;

		default:

			return;

	}

}

int32_t animation::fields_bytes ( const field_place& place ) {

	if ( place.meaning == FIELDS_NAMED )
		return 8;

	return place.meaning == FIELDS_PLAIN ? world::field_size ( place.kind ) : FIELDS_BYTES;

}

int32_t animation::fields_named ( const field_place& place, const uint8_t* cell, uint32_t key ) {

	for ( int32_t i = 0; i < FIELDS_NAMES; i++ ) {

		uint32_t kept = 0;

		stock::bytes_copy ( &kept, cell + place.offset + i * 4, 4 );

		if ( kept == key )
			return place.offset + i * 4;

	}

	return -1;

}

bool animation::fields_keep ( const world::world& in, world::entity one, const field_place& place, field_bits& out ) {

	const uint8_t* cell = place.type >= 0 ? world::world_read ( in, one, place.type ) : nullptr;

	out = field_bits ( );

	if ( !cell )
		return false;

	if ( place.meaning != FIELDS_NAMED ) {

		stock::bytes_copy ( out.bytes, cell + place.offset, fields_bytes ( place ) );

		return true;

	}

	int32_t at = fields_named ( place, cell, place.key );

	if ( at >= 0 ) {

		stock::bytes_copy ( out.bytes, &place.key, 4 );
		stock::bytes_copy ( out.bytes + 4, cell + at + FIELDS_NAMES * 4, 4 );

	}

	return true;

}

bool animation::fields_return ( world::world& in, world::entity one, const field_place& place, const field_bits& from ) {

	uint8_t* cell = place.type >= 0 && world::world_has ( in, one, place.type ) ? world::world_write ( in, one, place.type ) : nullptr;

	if ( !cell )
		return false;

	if ( place.meaning != FIELDS_NAMED ) {

		stock::bytes_copy ( cell + place.offset, from.bytes, fields_bytes ( place ) );

		return true;

	}

	int32_t at = fields_named ( place, cell, place.key );

	if ( at < 0 )
		return false;

	stock::bytes_copy ( cell + at, from.bytes, 4 );
	stock::bytes_copy ( cell + at + FIELDS_NAMES * 4, from.bytes + 4, 4 );

	return true;

}

bool animation::fields_get ( const world::world& in, world::entity one, const field_place& place, float& out ) {

	const uint8_t* cell = place.type >= 0 ? world::world_read ( in, one, place.type ) : nullptr;

	if ( !cell )
		return false;

	if ( place.meaning == FIELDS_NAMED ) {

		int32_t at = fields_named ( place, cell, place.key );

		out = 0.0f;

		if ( at >= 0 )
			stock::bytes_copy ( &out, cell + at + FIELDS_NAMES * 4, 4 );

		return true;

	}

	if ( place.meaning != FIELDS_PLAIN ) {

		stock::quaternion turn;
		float angles [ 3 ] = { };

		stock::bytes_copy ( &turn, cell + place.offset, sizeof ( turn ) );
		stock::to_euler ( turn, angles [ 0 ], angles [ 1 ], angles [ 2 ] );
		out = angles [ place.meaning - FIELDS_YAW ];

		return true;

	}

	out = static_cast < float > ( fields_number ( cell + place.offset, place.kind ) );

	return true;

}

bool animation::fields_set ( world::world& in, world::entity one, const field_place& place, float value ) {

	if ( !stock::is_finite ( value ) || place.type < 0 || !world::world_has ( in, one, place.type ) )
		return false;

	uint8_t* cell = world::world_write ( in, one, place.type );

	if ( !cell )
		return false;

	if ( place.meaning == FIELDS_NAMED ) {

		int32_t at = fields_named ( place, cell, place.key );

		if ( at < 0 )
			at = fields_named ( place, cell, 0 );

		if ( at < 0 )
			return false;

		stock::bytes_copy ( cell + at, &place.key, 4 );
		stock::bytes_copy ( cell + at + FIELDS_NAMES * 4, &value, 4 );

		return true;

	}

	if ( place.meaning != FIELDS_PLAIN ) {

		stock::quaternion turn;
		float angles [ 3 ] = { };

		stock::bytes_copy ( &turn, cell + place.offset, sizeof ( turn ) );
		stock::to_euler ( turn, angles [ 0 ], angles [ 1 ], angles [ 2 ] );
		angles [ place.meaning - FIELDS_YAW ] = value;
		turn = stock::from_euler ( angles [ 0 ], angles [ 1 ], angles [ 2 ] );
		stock::bytes_copy ( cell + place.offset, &turn, sizeof ( turn ) );

		return true;

	}

	double wide = static_cast < double > ( value );

	fields_store ( cell + place.offset, place.kind, place.most > place.least ? stock::clamp ( wide, place.least, place.most ) : wide );

	return true;

}