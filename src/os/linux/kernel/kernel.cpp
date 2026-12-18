#include "os/linux/kernel/kernel.h"

#if defined ( __linux__ )

int64_t os::linux_write_all ( int32_t file, const void* data, int64_t size ) {

	const uint8_t* from = static_cast < const uint8_t* > ( data );
	int64_t sent = 0;

	while ( sent < size ) {

		int64_t written = linux_call ( LINUX_CALL_WRITE, file, from + sent, size - sent > 0x40000000 ? 0x40000000ll : size - sent );

		if ( written == -LINUX_EINTR )
			continue;

		if ( written < 0 )
			return written;

		if ( written == 0 )
			return -LINUX_ENOSPC;

		sent += written;

	}

	return sent;

}

int64_t os::linux_text_length ( const char* text ) {

	int64_t length = 0;

	while ( text && text [ length ] )
		length++;

	return length;

}

void os::linux_words_split ( const stock::text& line, stock::list < stock::text >& out ) {

	stock::list < char > word;
	bool quoted = false;
	bool any = false;

	for ( int32_t i = 0; i <= line.size ( ); i++ ) {

		char letter = i < line.size ( ) ? line [ i ] : 0;

		if ( letter == '"' ) {

			quoted = !quoted;
			any = true;

			continue;

		}

		if ( letter != 0 && ( quoted || ( letter != ' ' && letter != '\t' ) ) ) {

			word.push ( letter );
			any = true;

			continue;

		}

		if ( any )
			out.push ( stock::text ( word.data ( ), word.count ( ) ) );

		word.clear ( );
		any = false;

	}

}

#endif