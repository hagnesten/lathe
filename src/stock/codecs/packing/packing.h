#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define PACKING_VARINT_MOST 10

namespace stock {

	struct pack_writer {

		list < uint8_t > bytes;
		uint64_t scratch = 0;
		int32_t pending = 0;

		void bits ( uint32_t value, int32_t count );

		void flag ( bool value );

		void u8 ( uint8_t value );

		void u16 ( uint16_t value );

		void u32 ( uint32_t value );

		void u64 ( uint64_t value );

		void varint ( uint64_t value );

		void signed_varint ( int64_t value );

		void f32 ( float value );

		void f64 ( double value );

		void raw ( const void* from, int32_t size );

		void add ( const pack_writer& more );

		void finish ( );

		void clear ( );

		int32_t bit_count ( ) const;

		int32_t byte_count ( ) const;

	};

	struct pack_reader {

		const uint8_t* bytes = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		uint64_t scratch = 0;
		int32_t pending = 0;
		bool failed = false;

		pack_reader ( ) = default;

		pack_reader ( const uint8_t* from, int32_t count );

		uint32_t bits ( int32_t count );

		bool flag ( );

		uint8_t u8 ( );

		uint16_t u16 ( );

		uint32_t u32 ( );

		uint64_t u64 ( );

		uint64_t varint ( );

		int64_t signed_varint ( );

		float f32 ( );

		double f64 ( );

		bool raw ( void* into, int32_t count );

		bool skip ( int32_t count );

		int32_t left_bits ( ) const;

		int32_t left_bytes ( ) const;

	};

	int32_t pack_varint_size ( uint64_t value );

	uint64_t pack_zigzag ( int64_t value );

	int64_t pack_unzigzag ( uint64_t value );

}