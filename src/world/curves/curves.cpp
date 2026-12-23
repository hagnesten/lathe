#include "world/curves/curves.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"

static_assert ( sizeof ( world::curve ) == sizeof ( lathe::curve ) && __builtin_offsetof ( world::curve, at ) == __builtin_offsetof ( lathe::curve, at ) && __builtin_offsetof ( world::curve, level ) == __builtin_offsetof ( lathe::curve, level ), "a curve is laid out like the SDK's" );

void world::curve_read ( const uint8_t* bytes, curve& out ) {

	stock::bytes_copy ( &out, bytes, sizeof ( curve ) );

}

void world::curve_write ( const curve& from, uint8_t* bytes ) {

	stock::bytes_copy ( bytes, &from, sizeof ( curve ) );

}

int32_t world::curve_count ( const curve& from ) {

	return from.keys > TYPES_CURVE_KEYS ? TYPES_CURVE_KEYS : static_cast < int32_t > ( from.keys );

}

float world::curve_sample ( const curve& from, float at ) {

	lathe::curve given;

	stock::bytes_copy ( &given, &from, sizeof ( given ) );

	return lathe::curve_level ( given, at );

}