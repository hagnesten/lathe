#pragma once

#include "code/compile/middle/ir/ir.h"

#define LONG_REALS_WIDTH 128
#define LONG_REALS_TOP 63
#define LONG_REALS_MOST_TENS 6000

namespace code {

	enum class long_real_kind : uint8_t {

		ZERO,
		NUMBER,
		INFINITE,
		NONE

	};

	enum class long_order : uint8_t {

		SAME,
		LESS,
		MORE,
		NONE

	};

	struct long_real {

		uint64_t low = 0;
		uint64_t high = 0;
		int32_t exponent = 0;
		long_real_kind kind = long_real_kind::ZERO;
		bool negative = false;
		bool rest = false;

	};

	struct long_form {

		int32_t digits = 0;
		int32_t most = 0;
		int32_t width = 0;

	};

	long_form long_reals_form ( ir_type type );

	long_real long_reals_read ( ir_type type, int64_t low, int64_t high );

	void long_reals_write ( ir_type type, const long_real& value, int64_t& low, int64_t& high );

	long_real long_reals_settle ( uint64_t low, uint64_t high, int32_t exponent, bool negative, bool rest );

	long_real long_reals_whole ( uint64_t value, bool negative );

	bool long_reals_fits ( const long_real& value, int32_t size, bool is_signed );

	int64_t long_reals_trim ( const long_real& value, int32_t size, bool is_signed );

	long_real long_reals_opposite ( const long_real& value );

	long_real long_reals_sum ( const long_real& a, const long_real& b );

	long_real long_reals_product ( const long_real& a, const long_real& b );

	long_real long_reals_ratio ( const long_real& a, const long_real& b );

	long_real long_reals_root ( const long_real& value );

	long_real long_reals_made ( ir_op op, const long_real& a, const long_real& b );

	long_order long_reals_order ( const long_real& a, const long_real& b );

	bool long_reals_holds ( ir_op op, const long_real& a, const long_real& b );

	bool long_reals_scan ( const char* letters, int32_t size, long_real& out );

	bool long_reals_scan_hex ( const char* letters, int32_t size, long_real& out );

	double long_reals_double ( ir_type type, int64_t low, int64_t high );

}