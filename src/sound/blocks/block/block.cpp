#include "sound/blocks/block/block.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

sound::block_unit::~block_unit ( ) {

	stock::release ( memory );

}

bool sound::block_named ( const stock::text& path ) {

	return path.ends ( BLOCK_EXTENSION );

}

int32_t sound::block_find_knob ( const block_kind& kind, const char* name ) {

	for ( int32_t k = 0; k < kind.knob_count; k++ )
		if ( kind.knobs [ k ].name == name )
			return k;

	return -1;

}

float sound::block_fit ( const block_kind& kind, int32_t knob, float value ) {

	return stock::clamp ( value, kind.knobs [ knob ].least, kind.knobs [ knob ].most );

}

void sound::block_adopt ( block_kind& kind, block_kind& from ) {

	stock::spin_hold hold ( kind.busy );

	kind.version.add ( 1 );
	kind.channels = from.channels;
	kind.defaults = stock::move ( from.defaults );
	kind.shared = stock::move ( from.shared );
	kind.seed = from.seed;
	kind.knob_count = from.knob_count;
	kind.run = from.run;

	for ( int32_t k = 0; k < from.knob_count; k++ ) {

		block_knob& knob = kind.knobs [ k ];

		knob.name = from.knobs [ k ].name;
		knob.offset = from.knobs [ k ].offset;
		knob.least = from.knobs [ k ].least;
		knob.most = from.knobs [ k ].most;
		knob.usual = from.knobs [ k ].usual;
		knob.wanted.store ( stock::float_bits ( knob.usual ) );
		knob.glide.store ( 0 );

	}

}

bool sound::block_make ( block_unit& unit, block_kind& kind ) {

	stock::release ( unit.memory );
	unit.memory = static_cast < uint8_t* > ( stock::allocate ( kind.defaults.count ( ), stock::memory_tag::SOUND ) );

	if ( !unit.memory )
		return false;

	unit.kind = &kind;
	unit.version = kind.version.load ( );

	for ( int32_t k = 0; k < kind.knob_count; k++ )
		unit.values [ k ] = kind.knobs [ k ].usual;

	block_reset ( unit );

	return true;

}

void sound::block_reset ( block_unit& unit ) {

	if ( !unit.memory || !unit.kind->busy.try_lock ( ) )
		return;

	if ( unit.version == unit.kind->version.load ( ) )
		stock::bytes_copy ( unit.memory, unit.kind->defaults.data ( ), unit.kind->defaults.count ( ) );

	unit.kind->busy.unlock ( );
	unit.frame = 0;

}

bool sound::block_run ( block_unit& unit, float* const* planes, int32_t channels, int32_t frames, float rate, bool& ended ) {

	if ( !unit.memory || !unit.kind->busy.try_lock ( ) )
		return false;

	bool runs = unit.kind->run && unit.version == unit.kind->version.load ( );

	if ( runs ) {

		lathe::sound_span span;

		for ( int32_t k = 0; k < unit.kind->knob_count; k++ )
			stock::bytes_copy ( unit.memory + unit.kind->knobs [ k ].offset, &unit.values [ k ], sizeof ( float ) );

		span.samples = planes;
		span.channels = channels;
		span.frames = frames;
		span.rate = rate;
		span.frame = unit.frame;
		unit.kind->run ( unit.memory, span );
		ended = span.ended;

	}

	unit.kind->busy.unlock ( );

	if ( !runs )
		return false;

	unit.frame += frames;
	block_clean ( planes, channels, frames );

	return true;

}

void sound::block_clean ( float* const* planes, int32_t channels, int32_t frames ) {

	for ( int32_t c = 0; c < channels; c++ )
		for ( int32_t i = 0; i < frames; i++ )
			if ( !stock::is_finite ( planes [ c ] [ i ] ) )
				planes [ c ] [ i ] = 0.0f;

}