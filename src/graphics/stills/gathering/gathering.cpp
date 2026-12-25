#include "graphics/stills/gathering/gathering.h"

#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

graphics::still_gathering::~still_gathering ( ) {

	gathering_stop ( *this );

}

int32_t graphics::gathering_round ( int32_t gathered, int32_t wanted ) {

	return stock::min ( stock::clamp ( gathered, 1, GATHERING_ROUND_MOST ), wanted - gathered );

}

void graphics::gathering_add ( still_gathering& to, const image::picture& round, int32_t samples ) {

	stock::spin_hold hold ( to.held );
	float share = static_cast < float > ( samples ) / static_cast < float > ( to.gathered + samples );

	for ( int32_t y = 0; y < round.height; y++ ) {

		const uint8_t* from = round.row ( y );
		uint8_t* into = to.sum.row ( y );

		for ( int32_t x = 0; x < round.width * 4; x++ ) {

			float before = image::load_float ( into + x * 4 );

			image::store_float ( into + x * 4, before + ( image::load_float ( from + x * 4 ) - before ) * share );

		}

	}

	to.gathered += samples;

}

void graphics::gathering_main ( void* given ) {

	still_gathering& made = *static_cast < still_gathering* > ( given );
	path_settings how = made.how;
	image::picture round;
	int32_t gathered = 0;

	how.stopping = &made.stopping;

	while ( gathered < made.how.samples && made.stopping.load ( ) == 0 ) {

		how.samples = gathering_round ( gathered, made.how.samples );
		how.seed = stock::hash_bytes ( &gathered, sizeof ( gathered ), made.how.seed );

		if ( !paths_draw ( made.scene, how, made.crew, round ) ) {

			made.failed.store ( 1 );

			break;

		}

		if ( made.stopping.load ( ) != 0 )
			break;

		gathering_add ( made, round, how.samples );
		gathered += how.samples;

	}

	made.done.store ( 1 );

}

bool graphics::gathering_start ( still_gathering& made ) {

	os::thread_settings how;

	how.name = "still";
	how.priority = os::thread_priority::LOW;

	return made.sum.create ( made.how.width, made.how.height, image::layout::RGBA32F ) && made.crew.start ( stock::max ( jobs::pool_default_size ( ) - GATHERING_CORES_LEFT, 1 ) ) && made.thread.start ( gathering_main, &made, how );

}

bool graphics::gathering_read ( still_gathering& from, int32_t& seen, image::picture& out ) {

	stock::spin_hold hold ( from.held );

	if ( from.gathered == seen )
		return false;

	seen = from.gathered;
	out = from.sum;

	return true;

}

void graphics::gathering_stop ( still_gathering& made ) {

	made.stopping.store ( 1 );

	if ( made.thread.started ( ) )
		made.thread.join ( );

	made.thread = os::thread ( );

	if ( made.crew.running ( ) )
		made.crew.stop ( );

}