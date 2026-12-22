#include "physics/geometry/fields/fields.h"
#include "stock/math/scalar/scalar.h"

bool physics::fields_build ( const field_definition& made, mesh& out, stock::text& why ) {

	out = mesh ( );

	if ( made.columns < 1 || made.rows < 1 || made.columns > FIELDS_CELLS_MOST || made.rows > FIELDS_CELLS_MOST || !( made.cell.x > 0.0f && made.cell.y > 0.0f ) ) {

		why = "a height field has 1 to 16384 cells each way, and cells wider than nothing";

		return false;

	}

	mesh_field& field = out.field;

	field.columns = made.columns;
	field.rows = made.rows;
	field.cell = made.cell;
	field.heights.add ( made.heights, ( made.columns + 1 ) * ( made.rows + 1 ) );

	if ( made.holes )
		field.holes.add ( made.holes, made.columns * made.rows );

	fields_level ( field, 0 );

	while ( field.levels.back ( ).columns > 1 || field.levels.back ( ).rows > 1 )
		fields_level ( field, field.levels.count ( ) );

	mesh_reach whole = field.spans.back ( );

	out.half = { static_cast < float > ( made.columns ) * made.cell.x * 0.5f, ( whole.high - whole.low ) * 0.5f, static_cast < float > ( made.rows ) * made.cell.y * 0.5f };
	out.center = { out.half.x, ( whole.high + whole.low ) * 0.5f, out.half.z };

	return true;

}

void physics::fields_level ( mesh_field& of, int32_t level ) {

	mesh_level made { of.spans.count ( ), ( of.columns + ( 1 << level ) - 1 ) >> level, ( of.rows + ( 1 << level ) - 1 ) >> level };

	of.levels.push ( made );
	of.spans.reserve ( of.spans.count ( ) + made.columns * made.rows );

	for ( int32_t z = 0; z < made.rows; z++ ) {

		for ( int32_t x = 0; x < made.columns; x++ ) {

			mesh_reach here;

			for ( int32_t i = 0; i < 4; i++ ) {

				int32_t at_x = level == 0 ? x + i % 2 : x * 2 + i % 2;
				int32_t at_z = level == 0 ? z + i / 2 : z * 2 + i / 2;
				mesh_reach part;

				if ( level == 0 )
					part = mesh_reach { of.heights [ at_z * ( of.columns + 1 ) + at_x ], of.heights [ at_z * ( of.columns + 1 ) + at_x ] };
				else if ( at_x < of.levels [ level - 1 ].columns && at_z < of.levels [ level - 1 ].rows )
					part = fields_reach ( of, level - 1, at_x, at_z );

				here.low = stock::min ( here.low, part.low );
				here.high = stock::max ( here.high, part.high );

			}

			of.spans.push ( here );

		}

	}

}

physics::mesh_reach physics::fields_reach ( const mesh_field& of, int32_t level, int32_t x, int32_t z ) {

	return of.spans [ of.levels [ level ].first + z * of.levels [ level ].columns + x ];

}

physics::bounds physics::fields_box ( const mesh& of, int32_t level, int32_t x, int32_t z ) {

	mesh_reach reach = fields_reach ( of.field, level, x, z );
	bounds made;

	made.least = stock::vector3 { static_cast < float > ( x << level ) * of.field.cell.x, reach.low, static_cast < float > ( z << level ) * of.field.cell.y } - of.center;
	made.most = stock::vector3 { static_cast < float > ( stock::min ( ( x + 1 ) << level, of.field.columns ) ) * of.field.cell.x, reach.high, static_cast < float > ( stock::min ( ( z + 1 ) << level, of.field.rows ) ) * of.field.cell.y } - of.center;

	return made;

}

stock::vector3 physics::fields_point ( const mesh& of, int32_t point ) {

	int32_t side = of.field.columns + 1;

	return stock::vector3 { static_cast < float > ( point % side ) * of.field.cell.x, of.field.heights [ point ], static_cast < float > ( point / side ) * of.field.cell.y } - of.center;

}

void physics::fields_corners ( const mesh_field& of, int32_t face, int32_t* out ) {

	int32_t side = of.columns + 1;
	int32_t cell = face / 2;
	int32_t near = cell / of.columns * side + cell % of.columns;

	out [ 0 ] = near;
	out [ 1 ] = face % 2 == 0 ? near + side : near + side + 1;
	out [ 2 ] = face % 2 == 0 ? near + side + 1 : near + 1;

}

bool physics::fields_normal ( const mesh& of, int32_t x, int32_t z, int32_t half, stock::vector3& out ) {

	int32_t corners [ 3 ];
	int32_t cell = z * of.field.columns + x;

	if ( x < 0 || z < 0 || x >= of.field.columns || z >= of.field.rows || ( !of.field.holes.empty ( ) && of.field.holes [ cell ] ) )
		return false;

	fields_corners ( of.field, cell * 2 + half, corners );

	stock::vector3 a = fields_point ( of, corners [ 0 ] );

	out = stock::normalize ( stock::cross ( fields_point ( of, corners [ 1 ] ) - a, fields_point ( of, corners [ 2 ] ) - a ) );

	return true;

}

void physics::fields_face ( const mesh& of, int32_t face, mesh_face& out ) {

	const int32_t beside [ 2 ] [ 3 ] [ 2 ] = { { { -1, 0 }, { 0, 1 }, { 0, 0 } }, { { 0, 0 }, { 1, 0 }, { 0, -1 } } };
	int32_t half = face % 2;
	int32_t x = face / 2 % of.field.columns;
	int32_t z = face / 2 / of.field.columns;
	stock::vector3 corners [ 3 ];

	fields_corners ( of.field, face, out.corners );

	for ( int32_t c = 0; c < 3; c++ )
		corners [ c ] = fields_point ( of, out.corners [ c ] );

	out.source = face;
	out.normal = stock::normalize ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ) );
	out.offset = stock::dot ( out.normal, corners [ 0 ] );

	for ( int32_t s = 0; s < 3; s++ ) {

		stock::vector3 along = stock::normalize ( corners [ ( s + 1 ) % 3 ] - corners [ s ] );
		stock::vector3 other;

		out.sides [ s ] = stock::cross ( along, out.normal );
		out.edges [ s ] = mesh_edge::OPEN;
		out.far [ s ] = out.sides [ s ];
		out.past [ s ] = -out.normal;

		if ( !fields_normal ( of, x + beside [ half ] [ s ] [ 0 ], z + beside [ half ] [ s ] [ 1 ], 1 - half, other ) )
			continue;

		out.edges [ s ] = meshes_edge ( out.normal, other, along );
		out.far [ s ] = other;
		out.past [ s ] = stock::cross ( along, other );

	}

}

void physics::fields_find ( const mesh& of, const bounds& area, stock::list < int32_t >& out ) {

	fields_visit ( of, [ & ] ( const bounds& box ) {

		return bounds_overlap ( box, area );

	}, out );

}

void physics::fields_find_along ( const mesh& of, stock::vector3 from, stock::vector3 way, stock::list < int32_t >& out ) {

	fields_visit ( of, [ & ] ( const bounds& box ) {

		return bounds_ray ( bounds_grow ( box, MESHES_LEAN ), from, way, 1.0f );

	}, out );

}