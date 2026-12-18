#pragma once

#include "stock/essentials/integers/integers.h"

extern "C" {

	void* memcpy ( void* to, const void* from, size_t size );

	void* memmove ( void* to, const void* from, size_t size );

	void* memset ( void* to, int value, size_t size );

	int memcmp ( const void* a, const void* b, size_t size );

}

namespace stock {

	typedef uint64_t __attribute__ ( ( may_alias, aligned ( 1 ) ) ) loose_word;

	inline void bytes_copy ( void* to, const void* from, int64_t size ) {

		memcpy ( to, from, static_cast < size_t > ( size ) );

	}

	inline void bytes_move ( void* to, const void* from, int64_t size ) {

		memmove ( to, from, static_cast < size_t > ( size ) );

	}

	inline void bytes_fill ( void* to, uint8_t value, int64_t size ) {

		memset ( to, value, static_cast < size_t > ( size ) );

	}

	inline void bytes_zero ( void* to, int64_t size ) {

		memset ( to, 0, static_cast < size_t > ( size ) );

	}

	inline int32_t bytes_compare ( const void* a, const void* b, int64_t size ) {

		return memcmp ( a, b, static_cast < size_t > ( size ) );

	}

	inline bool bytes_equal ( const void* a, const void* b, int64_t size ) {

		return memcmp ( a, b, static_cast < size_t > ( size ) ) == 0;

	}

}