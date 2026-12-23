#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define FAX_RUNS 91
#define FAX_LONG 13
#define FAX_BITS 13
#define FAX_NONE 0xFFFF
#define FAX_QUIET 11

namespace image {

	enum class fax_form : int32_t {

		ROWS,
		LINES,
		LINES_MIXED,
		SHEET

	};

	struct fax_code {

		uint16_t bits = 0;
		uint8_t length = 0;

	};

	struct fax_look {

		uint16_t run = FAX_NONE;
		uint8_t length = 0;

	};

	struct fax_reader {

		const uint8_t* from = nullptr;
		int64_t bits = 0;
		int64_t at = 0;
		int32_t across = 0;
		bool turned = false;
		stock::list < fax_look > looks [ 2 ];
		stock::list < int32_t > above;
		stock::list < int32_t > line;

	};

	extern const fax_code fax_white [ FAX_RUNS ];

	extern const fax_code fax_black [ FAX_RUNS ];

	extern const fax_code fax_long [ FAX_LONG ];

	bool fax_unpack ( const uint8_t* from, int64_t size, int32_t across, int64_t rows, fax_form form, bool turned, stock::list < uint8_t >& out );

	void fax_looks ( fax_reader& reader );

	void fax_looks_add ( stock::list < fax_look >& looks, const fax_code& code, int32_t run );

	uint32_t fax_peek ( const fax_reader& reader, int32_t count );

	bool fax_run ( fax_reader& reader, bool black, int32_t& out );

	bool fax_line_start ( fax_reader& reader );

	bool fax_line_alone ( fax_reader& reader );

	bool fax_line_from_above ( fax_reader& reader );

	bool fax_put ( fax_reader& reader, int32_t place );

	void fax_paint ( const fax_reader& reader, stock::list < uint8_t >& out );

}