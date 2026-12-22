#pragma once

#include "stock/essentials/integers/integers.h"

#define DER_BOOLEAN 0x01
#define DER_INTEGER 0x02
#define DER_BITS 0x03
#define DER_BYTES 0x04
#define DER_OBJECT 0x06
#define DER_UTC_TIME 0x17
#define DER_FULL_TIME 0x18
#define DER_SEQUENCE 0x30
#define DER_SET 0x31
#define DER_CHOICE 0x80
#define DER_NESTED 0xA0

namespace stock {

	struct der_piece {

		uint8_t tag = 0;
		const uint8_t* bytes = nullptr;
		int32_t size = 0;
		const uint8_t* whole = nullptr;
		int32_t whole_size = 0;

		bool is ( const char* object ) const;

	};

	struct der_reader {

		const uint8_t* bytes = nullptr;
		int32_t size = 0;
		int32_t at = 0;

		der_reader ( ) = default;

		der_reader ( const uint8_t* from, int32_t count );

		der_reader ( const der_piece& inside );

		bool more ( ) const;

		bool next ( der_piece& out );

		bool take ( uint8_t tag, der_piece& out );

		bool given ( uint8_t tag, der_piece& out );

	};

	bool der_number ( const der_piece& from, const uint8_t*& bytes, int32_t& size );

	bool der_small ( const der_piece& from, int32_t& out );

	bool der_whole_bits ( const der_piece& from, const uint8_t*& bytes, int32_t& size );

	bool der_time ( const der_piece& from, int64_t& out );

}