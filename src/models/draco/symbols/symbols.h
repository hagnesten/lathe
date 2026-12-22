#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define DRACO_TAGGED 0
#define DRACO_RAW 1
#define DRACO_TAG_PRECISION 4096
#define DRACO_TAG_BITS_MOST 32
#define DRACO_PRECISION_LEAST 12
#define DRACO_PRECISION_MOST 20
#define DRACO_SYMBOL_BITS_MOST 18
#define DRACO_FLAG_BASE 4096

namespace models {

	struct draco_bytes {

		const uint8_t* data = nullptr;
		int64_t at = 0;
		int64_t end = 0;
		bool broken = false;

		uint8_t byte ( );

		uint32_t word ( );

		float real ( );

		uint64_t number ( );

		int32_t count ( int64_t most );

		draco_bytes part ( uint64_t size );

		int64_t left ( ) const;

	};

	struct draco_bits {

		draco_bytes from;
		uint32_t held = 0;
		int32_t room = 0;

		uint32_t take ( int32_t bits );

	};

	struct draco_flags {

		draco_bytes from;
		uint32_t state = 0;
		uint32_t zero = 0;

		bool take ( );

	};

	struct draco_coder {

		draco_bytes from;
		uint32_t state = 0;
		uint32_t precision = 0;
		stock::list < uint32_t > chances;
		stock::list < uint32_t > firsts;
		stock::list < int32_t > symbol_at;

		int32_t take ( );

	};

	bool draco_state ( draco_bytes& from, uint32_t base, uint32_t& state );

	bool draco_flags_open ( draco_bytes& in, draco_flags& out );

	bool draco_coder_open ( draco_bytes& in, uint32_t precision, draco_coder& out );

	bool draco_symbols ( draco_bytes& in, int32_t count, int32_t parts, stock::list < uint32_t >& out );

	int32_t draco_signed ( uint32_t symbol );

}