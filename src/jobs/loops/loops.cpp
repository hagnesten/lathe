#include "jobs/loops/loops.h"

int64_t jobs::piece_count ( int64_t count, int64_t grain ) {

	if ( count <= 0 )
		return 0;

	if ( grain <= 0 )
		grain = 1;

	return ( count + grain - 1 ) / grain;

}

jobs::piece jobs::piece_at ( int64_t count, int64_t grain, int64_t index ) {

	piece part;

	if ( grain <= 0 )
		grain = 1;

	part.index = index;
	part.begin = index * grain;
	part.end = part.begin + grain < count ? part.begin + grain : count;

	return part;

}