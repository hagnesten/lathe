#include "graphics/eclipsing/sending/sending.h"
#include "gpu/frames/frames.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void graphics::sending_drop ( gpu::device on, sent_rows& of ) {

	gpu::buffer_destroy ( on, of.held );
	of = sent_rows ( );

}

bool graphics::sending_rows ( gpu::device on, gpu::commands list, sent_rows& of, const void* data, int64_t bytes, const char* name, eclipse_bound& into, int64_t& sent ) {

	const uint8_t* from = static_cast < const uint8_t* > ( data );
	gpu::buffer before = of.held;

	if ( !steps_room ( on, of.held, of.room, bytes, GPU_BUFFER_STORAGE | GPU_BUFFER_VERTEX | GPU_BUFFER_COPY_TARGET, name ) )
		return false;

	int64_t alike = of.held.value == before.value ? of.known.count ( ) : 0;
	int64_t start = -1;
	int64_t end = 0;
	bool fine = true;

	of.known.resize ( static_cast < int32_t > ( bytes ) );

	for ( int64_t at = 0; at < bytes; at += SENDING_BLOCK ) {

		int64_t size = stock::min < int64_t > ( bytes - at, SENDING_BLOCK );

		if ( at + size <= alike && stock::bytes_equal ( of.known.data ( ) + at, from + at, size ) )
			continue;

		if ( start >= 0 && at - end > SENDING_BLOCK * SENDING_GAP ) {

			fine = fine && gpu::upload_to_buffer ( list, of.held, start, from + start, end - start );
			sent += end - start;
			start = -1;

		}

		start = start < 0 ? at : start;
		end = at + size;

	}

	if ( start >= 0 ) {

		fine = fine && gpu::upload_to_buffer ( list, of.held, start, from + start, end - start );
		sent += end - start;

	}

	if ( fine )
		stock::bytes_copy ( of.known.data ( ), from, bytes );
	else
		of.known.clear ( );

	into.data = of.held;
	into.offset = 0;
	into.size = bytes;

	return fine;

}