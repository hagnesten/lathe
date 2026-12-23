#include "os/devices/pads/pad_rest/pad_rest.h"
#include "stock/math/scalar/scalar.h"

void os::pad_rest_correct ( pad_rest& of, int64_t time, pad_state& state ) {

	const float read [ 6 ] = { state.gyro [ 0 ], state.gyro [ 1 ], state.gyro [ 2 ], state.acceleration [ 0 ], state.acceleration [ 1 ], state.acceleration [ 2 ] };

	if ( of.reports == 0 )
		of.since = time;

	for ( int32_t i = 0; i < 6; i++ ) {

		of.least [ i ] = of.reports == 0 ? read [ i ] : stock::min ( of.least [ i ], read [ i ] );
		of.most [ i ] = of.reports == 0 ? read [ i ] : stock::max ( of.most [ i ], read [ i ] );

	}

	for ( int32_t i = 0; i < 3; i++ )
		of.sums [ i ] += static_cast < double > ( read [ i ] );

	of.reports++;

	bool moved = pad_rest_moved ( of );

	if ( !moved && of.reports >= PAD_REST_REPORTS && time - of.since >= PAD_REST_LENGTH )
		pad_rest_learn ( of );

	if ( moved || time - of.since >= PAD_REST_LENGTH ) {

		of.reports = 0;

		for ( double& sum : of.sums )
			sum = 0.0;

	}

	for ( int32_t i = 0; i < 3; i++ )
		state.gyro [ i ] -= of.bias [ i ];

}

bool os::pad_rest_moved ( const pad_rest& of ) {

	for ( int32_t i = 0; i < 6; i++ )
		if ( of.most [ i ] - of.least [ i ] > ( i < 3 ? PAD_REST_TURN_SPREAD : PAD_REST_PUSH_SPREAD ) )
			return true;

	return false;

}

void os::pad_rest_learn ( pad_rest& of ) {

	float found [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		found [ i ] = static_cast < float > ( of.sums [ i ] / static_cast < double > ( of.reports ) );

		if ( stock::abs ( found [ i ] ) > PAD_REST_MOST )
			return;

	}

	for ( int32_t i = 0; i < 3; i++ )
		of.bias [ i ] = found [ i ];

}