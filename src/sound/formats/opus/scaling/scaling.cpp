#include "sound/formats/opus/scaling/scaling.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"

int32_t sound::opus_limited ( int32_t value, int32_t by ) {

	if ( by >= 32 )
		return value > 0 ? 2147483647 : value < 0 ? -2147483647 - 1 : 0;

	int64_t moved = static_cast < int64_t > ( value ) * ( 1ll << by );

	return static_cast < int32_t > ( stock::clamp < int64_t > ( moved, -2147483648ll, 2147483647ll ) );

}

int32_t sound::opus_seventh ( int32_t value, int32_t& zeros ) {

	uint32_t bits = static_cast < uint32_t > ( value );

	zeros = 32 - stock::bit_width ( bits );

	return static_cast < int32_t > ( stock::rotate_left_32 ( bits, zeros + 8 ) & 127 );

}

int32_t sound::opus_power ( int32_t value ) {

	if ( value < 0 )
		return 0;

	int32_t whole = 1 << ( value >> 7 );
	int32_t part = value & 127;
	int32_t bent = part + opus_scale ( part * ( 128 - part ), -174 );

	return value < 2048 ? whole + ( whole * bent >> 7 ) : whole + ( whole >> 7 ) * bent;

}

int32_t sound::opus_root ( int32_t value ) {

	int32_t zeros = 0;

	if ( value <= 0 )
		return 0;

	int32_t part = opus_seventh ( value, zeros );
	int32_t root = ( zeros & 1 ? 32768 : 46214 ) >> ( zeros >> 1 );

	return root + opus_scale ( root, 213 * part );

}

int32_t sound::opus_over ( int32_t value, int32_t bits ) {

	int32_t room = 31 - stock::bit_width ( static_cast < uint32_t > ( stock::abs ( value ) ) );
	int32_t whole = opus_shift ( value, room );
	int32_t turned = 536870911 / ( whole >> 16 );
	int32_t missing = opus_shift ( 536870912 - opus_scale ( whole, turned ), 3 );
	int32_t result = opus_add ( opus_shift ( turned, 16 ), opus_scale ( missing, turned ) );
	int32_t down = 61 - room - bits;

	return down <= 0 ? opus_limited ( result, -down ) : down < 32 ? result >> down : 0;

}

int32_t sound::opus_divide ( int32_t value, int32_t by, int32_t bits ) {

	int32_t room = stock::max ( 31 - stock::bit_width ( static_cast < uint32_t > ( stock::abs ( value ) ) ), 0 );
	int32_t by_room = 31 - stock::bit_width ( static_cast < uint32_t > ( stock::abs ( by ) ) );
	int32_t top = opus_shift ( value, room );
	int32_t whole = opus_shift ( by, by_room );
	int32_t turned = 536870911 / ( whole >> 16 );
	int32_t result = opus_scale ( top, turned );
	int32_t rest = opus_add ( top, -opus_shift ( static_cast < int32_t > ( static_cast < int64_t > ( whole ) * result >> 32 ), 3 ) );

	result = opus_add ( result, opus_scale ( rest, turned ) );

	int32_t down = 29 + room - by_room - bits;

	return down < 0 ? opus_limited ( result, -down ) : down < 32 ? result >> down : 0;

}