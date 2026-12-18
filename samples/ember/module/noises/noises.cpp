#include "noises/noises.h"

void ember::noises_ring ( lathe::events < happened > heard, lathe::sounds noise ) {

	const float steps [ EMBER_COMBO_MOST ] = { 1.0f, 1.12246f, 1.25992f, 1.33484f, 1.49831f };

	for ( const happened& one : heard ) {

		if ( one.what == EMBER_SPARK )
			noise.play ( "spark", 0.45f, steps [ lathe::max ( 0, lathe::min ( one.combo - 1, EMBER_COMBO_MOST - 1 ) ) ] );
		else if ( one.what == EMBER_HIT )
			noise.play ( "hit", 0.8f );
		else if ( one.what == EMBER_DASH )
			noise.play ( "dash", 0.4f );
		else if ( one.what == EMBER_LEVEL )
			noise.play ( "level", 0.5f );
		else if ( one.what == EMBER_OVER )
			noise.play ( "over", 0.7f );

	}

}