#include "sound/sources/supply/supply.h"

sound::supply::~supply ( ) {

	close ( );

}

void sound::supply::close ( ) {

	if ( drops )
		drops ( owner );

	file.close ( );
	owner = nullptr;
	reads = nullptr;
	drops = nullptr;
	length = 0;

}

os::file_error sound::supply::size ( int64_t& out ) const {

	if ( !reads )
		return file.size ( out );

	out = length;

	return os::file_error::NONE;

}

os::file_error sound::supply::read_at ( int64_t offset, void* into, int64_t size, int64_t& got ) const {

	return reads ? reads ( owner, offset, into, size, got ) : file.read_at ( offset, into, size, got );

}