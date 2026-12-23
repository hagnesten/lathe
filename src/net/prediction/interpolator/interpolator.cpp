#include "net/prediction/interpolator/interpolator.h"
#include "net/replication/parentage/parentage.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool net::interpolator_pose ( const net_catalog& catalog, const world::type_registry& types, const entity_state& state, pose_sample& out ) {

	out = pose_sample ( );
	out.link = state.link;

	int32_t position = catalog_of ( catalog, types.position );
	int32_t rotation = catalog_of ( catalog, types.rotation );
	int32_t at = position >= 0 ? state_values_of ( catalog, state, position ) : -1;

	if ( at >= 0 && catalog.types [ position ].fields.count ( ) == 3 && at + 3 <= state.values.count ( ) ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			const net_field& field = catalog.types [ position ].fields [ i ];
			int64_t value = state.values [ at + i ];

			if ( field.codec == net_codec::QUANTIZED ) {

				out.place [ i ] = static_cast < double > ( value ) * field.step;

			} else {

				double raw = 0.0;

				stock::bytes_copy ( &raw, &value, 8 );
				out.place [ i ] = raw;

			}

		}

		out.has_place = true;

	}

	at = rotation >= 0 ? state_values_of ( catalog, state, rotation ) : -1;

	if ( at >= 0 && catalog.types [ rotation ].fields.count ( ) == 1 && catalog.types [ rotation ].fields [ 0 ].codec == net_codec::ROTATION && at < state.values.count ( ) ) {

		state_rotation_unpack ( state.values [ at ], out.turn );
		out.has_turn = true;

	}

	return out.has_place || out.has_turn;

}

void net::interpolator_feed ( interpolator& of, uint32_t net, const pose_sample& one ) {

	int32_t* row = of.index.find ( net );
	int32_t at = 0;

	if ( row ) {

		at = *row;

	} else if ( !of.free_rows.empty ( ) ) {

		at = of.free_rows.back ( );
		of.free_rows.pop ( );
		of.entities [ at ] = interpolated ( );
		of.entities [ at ].net = net;
		of.index.set ( net, at );

	} else {

		at = of.entities.count ( );
		of.entities.push ( interpolated ( ) );
		of.entities [ at ].net = net;
		of.index.set ( net, at );

	}

	stock::list < pose_sample >& samples = of.entities [ at ].samples;
	int32_t place = samples.count ( );

	while ( place > 0 && samples [ place - 1 ].tick > one.tick )
		place--;

	if ( place > 0 && samples [ place - 1 ].tick == one.tick )
		return;

	samples.insert ( place, one );

	if ( samples.count ( ) > of.kept )
		samples.remove ( 0 );

}

bool net::interpolator_sample ( const interpolator& of, uint32_t net, double time, pose_sample& out ) {

	const int32_t* row = of.index.find ( net );

	if ( !row || of.entities [ *row ].samples.empty ( ) )
		return false;

	const stock::list < pose_sample >& samples = of.entities [ *row ].samples;

	if ( time <= static_cast < double > ( samples [ 0 ].tick ) ) {

		out = samples [ 0 ];

		return true;

	}

	if ( time > static_cast < double > ( samples.back ( ).tick ) ) {

		out = samples.back ( );

		return true;

	}

	int32_t after = samples.count ( ) - 1;

	while ( time <= static_cast < double > ( samples [ after - 1 ].tick ) )
		after--;

	if ( !parentage_same ( samples [ after - 1 ].link, samples [ after ].link ) ) {

		out = samples [ time < static_cast < double > ( samples [ after ].tick ) ? after - 1 : after ];

		return true;

	}

	double span = static_cast < double > ( samples [ after ].tick - samples [ after - 1 ].tick );

	interpolator_blend ( samples [ after - 1 ], samples [ after ], ( time - static_cast < double > ( samples [ after - 1 ].tick ) ) / span, out );

	return true;

}

void net::interpolator_blend ( const pose_sample& a, const pose_sample& b, double part, pose_sample& out ) {

	out = b;
	out.tick = a.tick;

	for ( int32_t i = 0; i < 3; i++ )
		out.place [ i ] = a.place [ i ] + ( b.place [ i ] - a.place [ i ] ) * part;

	double dot = 0.0;

	for ( int32_t i = 0; i < 4; i++ )
		dot += static_cast < double > ( a.turn [ i ] ) * static_cast < double > ( b.turn [ i ] );

	double sign = dot < 0.0 ? -1.0 : 1.0;
	double mixed [ 4 ] = { };
	double size = 0.0;

	for ( int32_t i = 0; i < 4; i++ ) {

		mixed [ i ] = static_cast < double > ( a.turn [ i ] ) + ( static_cast < double > ( b.turn [ i ] ) * sign - static_cast < double > ( a.turn [ i ] ) ) * part;
		size += mixed [ i ] * mixed [ i ];

	}

	size = size > 0.0 ? stock::sqrt ( size ) : 1.0;

	for ( int32_t i = 0; i < 4; i++ )
		out.turn [ i ] = static_cast < float > ( mixed [ i ] / size );

	out.has_place = a.has_place && b.has_place;
	out.has_turn = a.has_turn && b.has_turn;

}

void net::interpolator_forget ( interpolator& of, uint32_t net ) {

	int32_t* row = of.index.find ( net );

	if ( !row )
		return;

	int32_t at = *row;

	of.entities [ at ] = interpolated ( );
	of.index.remove ( net );
	of.free_rows.push ( at );

}