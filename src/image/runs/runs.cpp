#include "image/runs/runs.h"

bool image::runs_unpack ( const uint8_t* from, int64_t size, int64_t want, stock::list < uint8_t >& out, int64_t& used, int32_t unit ) {

	int64_t start = out.count ( );

	used = 0;

	while ( out.count ( ) - start < want && used < size ) {

		int32_t head = static_cast < int8_t > ( from [ used++ ] );

		if ( head == -128 )
			continue;

		int64_t times = head >= 0 ? 1 : 1 - head;
		int64_t bytes = head >= 0 ? ( head + 1ll ) * unit : unit;

		if ( bytes > size - used || out.count ( ) - start + bytes * times > want )
			return false;

		for ( int64_t i = 0; i < times; i++ )
			out.add ( from + used, static_cast < int32_t > ( bytes ) );

		used += bytes;

	}

	return out.count ( ) - start == want;

}