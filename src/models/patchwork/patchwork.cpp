#include "models/patchwork/patchwork.h"
#include "models/fixtures/fixtures.h"
#include "models/forms/space/space.h"

int64_t models::patch_effort ( const form_quilt& patch, int64_t corners ) {

	return corners * ( patch.surface.degrees [ 0 ] + 1 ) * ( patch.surface.degrees [ 1 ] + 1 );

}

void models::patch_weave ( const form_quilt& patch, const form_mesh& mesh, const patch_values& values, gathering& shape ) {

	const form_surface& surface = patch.surface;
	int32_t first = shape.positions.count ( ) / 3;
	int32_t first_normal = shape.normals.count ( ) / 3;
	int32_t first_uv = shape.uvs.count ( ) / 2;
	int32_t first_tint = shape.tints.count ( );
	bool colored = false;

	for ( const form_corner& one : mesh.corners ) {

		double by = values.against ? -1.0 : 1.0;
		double uv [ 2 ] = { };
		double color [ 3 ] = { };
		double open = 1.0;
		const float place [ 3 ] = { fixture_real ( one.point.x, 0.0f ), fixture_real ( one.point.y, 0.0f ), fixture_real ( one.point.z, 0.0f ) };
		const float normal [ 3 ] = { fixture_real ( one.normal.x * by, 0.0f ), fixture_real ( one.normal.y * by, 0.0f ), fixture_real ( one.normal.z * by, 0.0f ) };

		if ( values.uvs.empty ( ) || !form_quilt_spread ( patch, values.uvs, 2, one.at, uv ) ) {

			uv [ 0 ] = ( one.at.u - surface.lows [ 0 ] ) / ( surface.highs [ 0 ] - surface.lows [ 0 ] );
			uv [ 1 ] = ( one.at.v - surface.lows [ 1 ] ) / ( surface.highs [ 1 ] - surface.lows [ 1 ] );

		}

		shape.positions.add ( place, 3 );
		shape.normals.add ( normal, 3 );
		shape.uvs.push ( fixture_real ( uv [ 0 ], 0.0f ) );
		shape.uvs.push ( fixture_real ( uv [ 1 ], 0.0f ) );

		if ( values.colors.empty ( ) || !form_quilt_spread ( patch, values.colors, 3, one.at, color ) )
			continue;

		if ( !values.opacity.empty ( ) && !form_quilt_spread ( patch, values.opacity, 1, one.at, &open ) )
			open = 1.0;

		shape.tints.push ( { fixture_real ( color [ 0 ], 1.0f ), fixture_real ( color [ 1 ], 1.0f ), fixture_real ( color [ 2 ], 1.0f ), fixture_real ( open, 1.0f ) } );
		colored = true;

	}

	for ( int32_t i = 0; i + 2 < mesh.triangles.count ( ); i += 3 ) {

		shape.face.clear ( );

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t at = mesh.triangles [ i + ( values.turned && k > 0 ? 3 - k : k ) ];
			gathered_corner one;

			one.position = first + at;
			one.uv = first_uv + at;
			one.normal = form_length ( mesh.corners [ at ].normal ) > 0.5 ? first_normal + at : -1;
			one.tint = colored ? first_tint + at : -1;
			shape.face.push ( one );

		}

		gather_face ( shape );

	}

}