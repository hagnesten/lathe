#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	typedef uint16_t __attribute__ ( ( may_alias, aligned ( 1 ) ) ) loose_16;
	typedef uint32_t __attribute__ ( ( may_alias, aligned ( 1 ) ) ) loose_32;
	typedef uint64_t __attribute__ ( ( may_alias, aligned ( 1 ) ) ) loose_64;

	constexpr uint16_t flip_16 ( uint16_t value ) {

		return static_cast < uint16_t > ( ( value >> 8 ) | ( value << 8 ) );

	}

	constexpr uint32_t flip_32 ( uint32_t value ) {

		return __builtin_bswap32 ( value );

	}

	constexpr uint64_t flip_64 ( uint64_t value ) {

		return __builtin_bswap64 ( value );

	}

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

	inline uint16_t read_le16 ( const void* at ) {

		return *static_cast < const loose_16* > ( at );

	}

	inline uint32_t read_le32 ( const void* at ) {

		return *static_cast < const loose_32* > ( at );

	}

	inline uint64_t read_le64 ( const void* at ) {

		return *static_cast < const loose_64* > ( at );

	}

	inline uint16_t read_be16 ( const void* at ) {

		return flip_16 ( *static_cast < const loose_16* > ( at ) );

	}

	inline uint32_t read_be32 ( const void* at ) {

		return flip_32 ( *static_cast < const loose_32* > ( at ) );

	}

	inline uint64_t read_be64 ( const void* at ) {

		return flip_64 ( *static_cast < const loose_64* > ( at ) );

	}

	inline void write_le16 ( void* at, uint16_t value ) {

		*static_cast < loose_16* > ( at ) = value;

	}

	inline void write_le32 ( void* at, uint32_t value ) {

		*static_cast < loose_32* > ( at ) = value;

	}

	inline void write_le64 ( void* at, uint64_t value ) {

		*static_cast < loose_64* > ( at ) = value;

	}

	inline void write_be16 ( void* at, uint16_t value ) {

		*static_cast < loose_16* > ( at ) = flip_16 ( value );

	}

	inline void write_be32 ( void* at, uint32_t value ) {

		*static_cast < loose_32* > ( at ) = flip_32 ( value );

	}

	inline void write_be64 ( void* at, uint64_t value ) {

		*static_cast < loose_64* > ( at ) = flip_64 ( value );

	}

#else

	inline uint16_t read_le16 ( const void* at ) {

		return flip_16 ( *static_cast < const loose_16* > ( at ) );

	}

	inline uint32_t read_le32 ( const void* at ) {

		return flip_32 ( *static_cast < const loose_32* > ( at ) );

	}

	inline uint64_t read_le64 ( const void* at ) {

		return flip_64 ( *static_cast < const loose_64* > ( at ) );

	}

	inline uint16_t read_be16 ( const void* at ) {

		return *static_cast < const loose_16* > ( at );

	}

	inline uint32_t read_be32 ( const void* at ) {

		return *static_cast < const loose_32* > ( at );

	}

	inline uint64_t read_be64 ( const void* at ) {

		return *static_cast < const loose_64* > ( at );

	}

	inline void write_le16 ( void* at, uint16_t value ) {

		*static_cast < loose_16* > ( at ) = flip_16 ( value );

	}

	inline void write_le32 ( void* at, uint32_t value ) {

		*static_cast < loose_32* > ( at ) = flip_32 ( value );

	}

	inline void write_le64 ( void* at, uint64_t value ) {

		*static_cast < loose_64* > ( at ) = flip_64 ( value );

	}

	inline void write_be16 ( void* at, uint16_t value ) {

		*static_cast < loose_16* > ( at ) = value;

	}

	inline void write_be32 ( void* at, uint32_t value ) {

		*static_cast < loose_32* > ( at ) = value;

	}

	inline void write_be64 ( void* at, uint64_t value ) {

		*static_cast < loose_64* > ( at ) = value;

	}

#endif

}