#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/meshes/meshes.h"

#define FIELDS_CELLS_MOST 16384

namespace physics {

	struct field_definition {

		int32_t columns = 0;
		int32_t rows = 0;
		stock::vector2 cell = { 1.0f, 1.0f };
		const float* heights = nullptr;
		const uint8_t* holes = nullptr;

	};

	bool fields_build ( const field_definition& made, mesh& out, stock::text& why );

	void fields_level ( mesh_field& of, int32_t level );

	mesh_reach fields_reach ( const mesh_field& of, int32_t level, int32_t x, int32_t z );

	bounds fields_box ( const mesh& of, int32_t level, int32_t x, int32_t z );

	stock::vector3 fields_point ( const mesh& of, int32_t point );

	void fields_corners ( const mesh_field& of, int32_t face, int32_t* out );

	bool fields_normal ( const mesh& of, int32_t x, int32_t z, int32_t half, stock::vector3& out );

	void fields_face ( const mesh& of, int32_t face, mesh_face& out );

	void fields_find ( const mesh& of, const bounds& area, stock::list < int32_t >& out );

	void fields_find_along ( const mesh& of, stock::vector3 from, stock::vector3 way, stock::list < int32_t >& out );

	template < typename keeps > void fields_visit ( const mesh& of, keeps&& keep, stock::list < int32_t >& out ) {

		struct place {

			int32_t level = 0;
			int32_t x = 0;
			int32_t z = 0;

		};

		stock::list < place > open;

		open.push ( place { of.field.levels.count ( ) - 1, 0, 0 } );

		while ( !open.empty ( ) ) {

			place now = open.back ( );

			open.pop ( );

			if ( !keep ( fields_box ( of, now.level, now.x, now.z ) ) )
				continue;

			if ( now.level > 0 ) {

				const mesh_level& below = of.field.levels [ now.level - 1 ];

				for ( int32_t i = 3; i >= 0; i-- )
					if ( now.x * 2 + i % 2 < below.columns && now.z * 2 + i / 2 < below.rows )
						open.push ( place { now.level - 1, now.x * 2 + i % 2, now.z * 2 + i / 2 } );

				continue;

			}

			int32_t cell = now.z * of.field.columns + now.x;

			if ( !of.field.holes.empty ( ) && of.field.holes [ cell ] )
				continue;

			for ( int32_t half = 0; half < 2; half++ ) {

				int32_t corners [ 3 ];
				bounds box;

				fields_corners ( of.field, cell * 2 + half, corners );

				for ( int32_t corner : corners )
					box = bounds_add ( box, fields_point ( of, corner ) );

				if ( keep ( box ) )
					out.push ( cell * 2 + half );

			}

		}

	}

}