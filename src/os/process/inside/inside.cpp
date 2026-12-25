#include "os/process/inside/inside.h"
#include "stock/memory/bytes/bytes.h"

bool os::inside_read ( const uint8_t* bytes, int64_t size, inside_mark& out ) {

	int64_t tail = static_cast < int64_t > ( sizeof ( inside_mark ) );

	if ( size < tail )
		return false;

	stock::bytes_copy ( &out, bytes + size - tail, tail );

	return inside_fits ( out, size );

}

bool os::inside_fits ( const inside_mark& mark, int64_t size ) {

	int64_t room = size - static_cast < int64_t > ( sizeof ( inside_mark ) );

	return mark.name == INSIDE_NAME && mark.offset > 0 && mark.size > 0 && mark.offset < room && mark.size == room - mark.offset;

}

os::file_error os::inside_load ( const stock::text& path, stock::list < uint8_t >& out ) {

	file from;
	inside_mark mark;
	int64_t tail = static_cast < int64_t > ( sizeof ( mark ) );
	int64_t size = 0;
	int64_t got = 0;

	out.clear ( );

	file_error bad = from.open ( path, file_mode::READ );

	if ( bad == file_error::NONE )
		bad = from.size ( size );

	if ( bad == file_error::NONE && size >= tail )
		bad = from.read_at ( size - tail, &mark, tail, got );

	if ( bad != file_error::NONE )
		return bad;

	if ( got != tail || !inside_fits ( mark, size ) ) {

		mark.offset = 0;
		mark.size = size;

	}

	if ( mark.size > FILES_LOAD_MOST )
		return file_error::TOO_LARGE;

	out.resize ( static_cast < int32_t > ( mark.size ) );
	bad = from.read_at ( mark.offset, out.data ( ), mark.size, got );
	out.cut ( bad == file_error::NONE ? static_cast < int32_t > ( got ) : 0 );

	return bad;

}