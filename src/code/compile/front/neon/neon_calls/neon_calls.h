#pragma once

#include "code/compile/front/neon/neon_rows/neon_rows.h"
#include "code/compile/front/unit/unit.h"

#define NEON_HALF 8
#define NEON_WHOLE 16
#define NEON_LAST 9
#define NEON_READY "__lathe_neon"

namespace code {

	enum class neon_form : uint8_t {

		NOTHING,
		LANES,
		HELD,
		PLAIN,
		NUMBER,
		POINTER

	};

	struct neon_value {

		neon_form form = neon_form::NOTHING;
		char kind = 0;
		int32_t bytes = 0;
		int32_t value = -1;
		int64_t number = 0;

	};

	struct neon_match {

		const neon_row* row = nullptr;
		char kind = 0;
		char way = 0;
		bool whole = false;

	};

	char neon_kind ( const char* letters, int32_t size );

	int32_t neon_kind_size ( char kind );

	char neon_kind_wide ( char kind );

	char neon_kind_narrow ( char kind );

	char neon_kind_signed ( char kind );

	char neon_kind_unsigned ( char kind );

	char neon_kind_real ( char kind );

	bool neon_kind_is_signed ( char kind );

	int32_t neon_type ( translation& t, const neon_value& one );

	ir_type neon_width ( const neon_value& one );

	bool neon_fits ( const char* pattern, const char* name, int32_t size, neon_match& out );

	bool neon_find ( const stock::text& name, neon_match& out );

	bool neon_known ( const translation& t, int32_t name );

	neon_value neon_shape ( const neon_match& found, char letter );

	void neon_write_operand ( const neon_value& one, int32_t number, char modifier, const neon_value& base, stock::writer& out );

	int32_t neon_emit ( translation& t, const char* text, const char* end, const stock::list < neon_value >& values, const neon_value& base, bool is_signed, int32_t place );

	neon_value neon_take ( translation& t, const operand& given, const neon_value& wanted, int32_t place );

	int32_t neon_lane ( translation& t, const neon_value& from, const neon_value& to, int64_t lane, int32_t place );

	int32_t neon_hold ( translation& t, ir_type part, int32_t value );

	operand neon_give ( translation& t, const neon_value& one );

	operand neon_run ( translation& t, const neon_match& found, const stock::list < operand >& given, int32_t place );

	operand neon_renamed ( translation& t, const stock::text& name, const stock::list < operand >& given, int32_t place );

	operand neon_special ( translation& t, const stock::text& name, const neon_match& found, const stock::list < operand >& given, int32_t place );

	operand neon_wrong ( translation& t, const stock::text& name, int32_t place );

	operand neon_call ( translation& t, int32_t name, int32_t place );

}