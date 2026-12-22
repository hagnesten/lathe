#include "sound/mixing/stretches/stretches.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"

sound::stretch_pool::~stretch_pool ( ) {

	clear ( );

}

void sound::stretch_pool::make ( int32_t wanted ) {

	clear ( );
	count = wanted;
	slots = static_cast < stretch* > ( stock::allocate ( static_cast < int64_t > ( count ) * static_cast < int64_t > ( sizeof ( stretch ) ), stock::memory_tag::SOUND ) );

	for ( int32_t i = 0; i < count; i++ )
		stock::construct < stretch > ( slots + i );

}

void sound::stretch_pool::clear ( ) {

	for ( int32_t i = 0; i < count; i++ )
		slots [ i ].~stretch ( );

	stock::release ( slots );
	slots = nullptr;
	count = 0;

}

int32_t sound::stretch_pool::take ( int32_t channels, int32_t sample_rate ) {

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t open = 0;

		if ( !slots [ i ].taken.swap_if ( open, 1 ) )
			continue;

		if ( slots [ i ].unit.channels == channels || slots [ i ].unit.make ( channels, sample_rate ) )
			return i;

		give ( i );

		return STRETCHES_NONE;

	}

	return STRETCHES_NONE;

}

void sound::stretch_pool::give ( int32_t slot ) {

	if ( slot >= 0 && slot < count )
		slots [ slot ].taken.store ( 0 );

}

double sound::stretches_semitones ( float speed ) {

	return -12.0 * stock::log2 ( static_cast < double > ( speed ) );

}