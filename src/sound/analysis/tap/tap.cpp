#include "sound/analysis/tap/tap.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

sound::tap::~tap ( ) {

	stock::release ( memory );

}

bool sound::tap_make ( tap& one, int32_t channels ) {

	stock::release ( one.memory );
	one.channels = stock::clamp ( channels, 1, TAP_CHANNELS_MOST );
	one.memory = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( one.channels ) * TAP_FRAMES * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );
	one.written.store ( 0 );
	one.started.store ( 0 );
	one.read = 0;

	return one.memory != nullptr;

}

void sound::tap_write ( tap& one, const float* const* planes, int32_t frames ) {

	int64_t from = one.written.load ( );
	int32_t first = static_cast < int32_t > ( from % TAP_FRAMES );
	int32_t head = stock::min ( frames, TAP_FRAMES - first );

	for ( int32_t c = 0; c < one.channels; c++ ) {

		float* ring = one.memory + static_cast < int64_t > ( c ) * TAP_FRAMES;

		stock::bytes_copy ( ring + first, planes [ c ], static_cast < int64_t > ( head ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_copy ( ring, planes [ c ] + head, static_cast < int64_t > ( frames - head ) * static_cast < int64_t > ( sizeof ( float ) ) );

	}

	one.written.store ( from + frames );

}

int32_t sound::tap_read ( tap& one, float* const* into, int32_t room ) {

	int64_t have = one.written.load ( );

	if ( have - one.read > TAP_BEHIND )
		one.read = have - TAP_BEHIND;

	int32_t count = static_cast < int32_t > ( stock::min ( have - one.read, static_cast < int64_t > ( room ) ) );
	int32_t first = static_cast < int32_t > ( one.read % TAP_FRAMES );
	int32_t head = stock::min ( count, TAP_FRAMES - first );

	for ( int32_t c = 0; c < one.channels; c++ ) {

		const float* ring = one.memory + static_cast < int64_t > ( c ) * TAP_FRAMES;

		stock::bytes_copy ( into [ c ], ring + first, static_cast < int64_t > ( head ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_copy ( into [ c ] + head, ring, static_cast < int64_t > ( count - head ) * static_cast < int64_t > ( sizeof ( float ) ) );

	}

	one.read += count;

	return count;

}