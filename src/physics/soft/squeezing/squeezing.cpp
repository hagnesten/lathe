#include "physics/soft/squeezing/squeezing.h"
#include "stock/math/scalar/scalar.h"

void physics::squeezing_pack ( soft_form& of, float stiffness, float bulge ) {

	float held = stock::clamp ( bulge, 0.0f, SQUEEZING_BULGE_MOST );
	float shape = stock::max ( stiffness, SQUEEZING_STIFF_LEAST ) / ( 1.0f + held );
	float volume = shape * stock::max ( held / ( 1.0f - 2.0f * held ), SQUEEZING_BULK_LEAST );

	forms_pack < soft_cell, cell_lanes, 4 > ( of.cells, of.rest.count ( ), of.cell_rows, [ & ] ( const soft_cell& one, int32_t lane, cell_lanes& made ) {

		for ( int32_t c = 0; c < 3; c++ )
			stock::wide_set ( made.back [ c ], lane, one.back [ c ] );

		float firm = forms_treat ( of, one.points, 4, &soft_treat::firm );

		made.shape_give [ lane ] = 1.0f / ( shape * one.volume * firm );
		made.volume_give [ lane ] = 1.0f / ( volume * one.volume * firm );

	} );

}

void physics::squeezing_cells ( const stock::list < cell_lanes >& rows, soft_run& run ) {

	soft_point* points = run.points.data ( );
	stock::wide_float scale = stock::wide_all ( 1.0f / ( run.slice * run.slice ) );
	stock::wide_float tiny = stock::wide_all ( SOFTNESS_TINY );

	for ( const cell_lanes& row : rows ) {

		stock::wide_vector3 at [ 4 ];
		stock::wide_vector3 shaped [ 4 ];
		stock::wide_vector3 filled [ 4 ];
		stock::wide_vector3 pulled [ 3 ];
		stock::wide_vector3 turned [ 3 ];
		stock::wide_float light [ 4 ];

		for ( int32_t c = 0; c < 4; c++ )
			light [ c ] = forms_take ( points, row.points [ c ], at [ c ] );

		stock::wide_vector3 a = at [ 1 ] - at [ 0 ];
		stock::wide_vector3 b = at [ 2 ] - at [ 0 ];
		stock::wide_vector3 c = at [ 3 ] - at [ 0 ];

		pulled [ 0 ] = a * row.back [ 0 ].x + b * row.back [ 1 ].x + c * row.back [ 2 ].x;
		pulled [ 1 ] = a * row.back [ 0 ].y + b * row.back [ 1 ].y + c * row.back [ 2 ].y;
		pulled [ 2 ] = a * row.back [ 0 ].z + b * row.back [ 1 ].z + c * row.back [ 2 ].z;
		squeezing_turn ( pulled, turned );

		const stock::wide_vector3 sides [ 3 ] = { cross ( pulled [ 1 ], pulled [ 2 ] ), cross ( pulled [ 2 ], pulled [ 0 ] ), cross ( pulled [ 0 ], pulled [ 1 ] ) };
		stock::wide_float over = dot ( pulled [ 0 ], sides [ 0 ] ) - 1.0f;

		for ( int32_t k = 0; k < 3; k++ )
			turned [ k ] = pulled [ k ] - turned [ k ];

		stock::wide_float size = stock::wide_max ( stock::wide_sqrt ( dot ( turned [ 0 ], turned [ 0 ] ) + dot ( turned [ 1 ], turned [ 1 ] ) + dot ( turned [ 2 ], turned [ 2 ] ) ), tiny );

		for ( int32_t k = 0; k < 3; k++ ) {

			shaped [ k + 1 ] = ( turned [ 0 ] * row.back [ k ].x + turned [ 1 ] * row.back [ k ].y + turned [ 2 ] * row.back [ k ].z ) * ( 1.0f / size );
			filled [ k + 1 ] = sides [ 0 ] * row.back [ k ].x + sides [ 1 ] * row.back [ k ].y + sides [ 2 ] * row.back [ k ].z;
			shaped [ 0 ] = shaped [ 0 ] - shaped [ k + 1 ];
			filled [ 0 ] = filled [ 0 ] - filled [ k + 1 ];

		}
		stock::wide_float shape_held = row.shape_give * scale;
		stock::wide_float volume_held = row.volume_give * scale;
		stock::wide_float both = { };

		for ( int32_t k = 0; k < 4; k++ ) {

			shape_held = shape_held + light [ k ] * dot ( shaped [ k ], shaped [ k ] );
			volume_held = volume_held + light [ k ] * dot ( filled [ k ], filled [ k ] );
			both = both + light [ k ] * dot ( shaped [ k ], filled [ k ] );

		}

		stock::wide_float whole = shape_held * volume_held - both * both;
		stock::wide_float share = 1.0f / stock::wide_max ( whole, tiny );
		stock::wide_float shape_push = ( over * both - size * volume_held ) * share;
		stock::wide_float volume_push = ( size * both - over * shape_held ) * share;

		for ( int32_t k = 0; k < 4; k++ )
			forms_give ( points, row.points [ k ], at [ k ] + ( shaped [ k ] * shape_push + filled [ k ] * volume_push ) * light [ k ], light [ k ] );

	}

}

void physics::squeezing_turn ( const stock::wide_vector3* from, stock::wide_vector3* out ) {

	stock::wide_float tiny = stock::wide_all ( SOFTNESS_TINY );

	out [ 0 ] = from [ 0 ] * ( 1.0f / stock::wide_max ( stock::wide_sqrt ( dot ( from [ 0 ], from [ 0 ] ) ), tiny ) );
	out [ 1 ] = from [ 1 ] - out [ 0 ] * dot ( out [ 0 ], from [ 1 ] );
	out [ 1 ] = out [ 1 ] * ( 1.0f / stock::wide_max ( stock::wide_sqrt ( dot ( out [ 1 ], out [ 1 ] ) ), tiny ) );
	out [ 2 ] = cross ( out [ 0 ], out [ 1 ] );

	for ( int32_t i = 0; i < SQUEEZING_TURNS; i++ ) {

		stock::wide_float along = dot ( out [ 0 ], from [ 0 ] ) + dot ( out [ 1 ], from [ 1 ] ) + dot ( out [ 2 ], from [ 2 ] );
		stock::wide_vector3 half = ( cross ( out [ 0 ], from [ 0 ] ) + cross ( out [ 1 ], from [ 1 ] ) + cross ( out [ 2 ], from [ 2 ] ) ) * ( 0.75f / stock::wide_max ( stock::wide_max ( along, -along ), tiny ) );
		stock::wide_float share = 2.0f / ( 1.0f + dot ( half, half ) );

		for ( int32_t k = 0; k < 3; k++ ) {

			stock::wide_vector3 way = cross ( half, out [ k ] );

			out [ k ] = out [ k ] + ( way + cross ( half, way ) ) * share;

		}

	}

}

physics::far_pose physics::squeezing_fit ( const soft_form& form, const soft_state& of, stock::quaternion near ) {

	pose made;
	stock::vector3 middle;
	stock::vector3 rest;
	stock::vector3 mixed [ 3 ];
	float mass = 0.0f;

	made.rotation = near;

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		float heavy = form.light [ i ] > 0.0f ? 1.0f / form.light [ i ] : 0.0f;

		middle = middle + of.points [ i ] * heavy;
		rest = rest + form.rest [ i ] * heavy;
		mass += heavy;

	}

	middle = middle / mass;
	rest = rest / mass;

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		stock::vector3 now = ( of.points [ i ] - middle ) * ( form.light [ i ] > 0.0f ? 1.0f / form.light [ i ] : 0.0f );
		stock::vector3 was = form.rest [ i ] - rest;

		mixed [ 0 ] = mixed [ 0 ] + now * was.x;
		mixed [ 1 ] = mixed [ 1 ] + now * was.y;
		mixed [ 2 ] = mixed [ 2 ] + now * was.z;

	}

	for ( int32_t i = 0; i < SQUEEZING_FIT_STEPS; i++ ) {

		stock::vector3 x = stock::rotate ( made.rotation, { 1.0f, 0.0f, 0.0f } );
		stock::vector3 y = stock::rotate ( made.rotation, { 0.0f, 1.0f, 0.0f } );
		stock::vector3 z = stock::rotate ( made.rotation, { 0.0f, 0.0f, 1.0f } );
		stock::vector3 off = stock::cross ( x, mixed [ 0 ] ) + stock::cross ( y, mixed [ 1 ] ) + stock::cross ( z, mixed [ 2 ] );
		float along = stock::abs ( stock::dot ( x, mixed [ 0 ] ) + stock::dot ( y, mixed [ 1 ] ) + stock::dot ( z, mixed [ 2 ] ) );

		made.rotation = frames_integrate ( made.rotation, off / stock::max ( along, SOFTNESS_TINY ), 1.0f );

	}

	stock::vector3 block = frames_block ( stock::precise ( of.from ) );

	made.position = middle - stock::rotate ( made.rotation, rest ) + ( of.from - block );

	return { block, made };

}