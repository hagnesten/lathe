#include "code/live/checks/checks.h"
#include "world/tables/tables.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool code::live_finite ( const world::world& in, stock::text& where ) {

	for ( const world::table& rows : in.tables ) {

		for ( int32_t c = 0; c < rows.columns.count ( ); c++ ) {

			const world::table_column& column = rows.columns [ c ];

			for ( int32_t k = 0; k < rows.chunks.count ( ); k++ ) {

				for ( int32_t r = 0; r < rows.chunks [ k ].rows; r++ ) {

					if ( live_finite_value ( in, column.type, world::table_cell ( rows, k, r, c ), 0 ) )
						continue;

					live_place ( in, column.type, "an entity's ", where );

					return false;

				}

			}

		}

	}

	for ( const world::world_resource& resource : in.resources ) {

		if ( live_finite_value ( in, resource.type, resource.bytes.data ( ), 0 ) )
			continue;

		live_place ( in, resource.type, "the resource ", where );

		return false;

	}

	return true;

}

bool code::live_finite_value ( const world::world& in, int32_t type, const uint8_t* bytes, int32_t depth ) {

	const world::type_record* record = world::types_at ( in.types, type );

	if ( !record || !bytes || depth > LIVE_CHECK_DEPTH )
		return true;

	for ( const world::field_record& field : record->fields ) {

		for ( int32_t i = 0; i < field.count; i++ ) {

			if ( field.kind == world::field_kind::FLOAT32 ) {

				float value = 0.0f;

				stock::bytes_copy ( &value, bytes + field.offset + i * 4, 4 );

				if ( !stock::is_finite ( value ) )
					return false;

			} else if ( field.kind == world::field_kind::FLOAT64 ) {

				double value = 0.0;

				stock::bytes_copy ( &value, bytes + field.offset + i * 8, 8 );

				if ( !stock::is_finite ( value ) )
					return false;

			} else if ( field.kind == world::field_kind::RECORD ) {

				const world::type_record* nested = world::types_at ( in.types, field.record );

				if ( nested && !live_finite_value ( in, field.record, bytes + field.offset + i * nested->size, depth + 1 ) )
					return false;

			}

		}

	}

	return true;

}

void code::live_place ( const world::world& in, int32_t type, const char* what, stock::text& where ) {

	const world::type_record* record = world::types_at ( in.types, type );
	stock::writer said;

	said.add ( what ).add ( record ? record->name.get ( ) : "unknown type" ).add ( " holds a number that is not finite" );
	where = stock::text ( said.get ( ), said.size ( ) );

}