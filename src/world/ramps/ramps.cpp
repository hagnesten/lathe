#include "world/ramps/ramps.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"

static_assert ( sizeof ( world::ramp ) == sizeof ( lathe::gradient ) && __builtin_offsetof ( world::ramp, at ) == __builtin_offsetof ( lathe::gradient, at ) && __builtin_offsetof ( world::ramp, colors ) == __builtin_offsetof ( lathe::gradient, colors ), "a ramp is laid out like the SDK's gradient" );

void world::ramp_read ( const uint8_t* bytes, ramp& out ) {

	stock::bytes_copy ( &out, bytes, sizeof ( ramp ) );

}

void world::ramp_write ( const ramp& from, uint8_t* bytes ) {

	stock::bytes_copy ( bytes, &from, sizeof ( ramp ) );

}

int32_t world::ramp_count ( const ramp& from ) {

	return from.keys > TYPES_GRADIENT_KEYS ? TYPES_GRADIENT_KEYS : static_cast < int32_t > ( from.keys );

}

void world::ramp_sample ( const ramp& from, float at, float* rgba ) {

	lathe::gradient given;

	stock::bytes_copy ( &given, &from, sizeof ( given ) );

	lathe::vector4 color = lathe::gradient_color ( given, at );

	stock::bytes_copy ( rgba, &color, sizeof ( color ) );

}