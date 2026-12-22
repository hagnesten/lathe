#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

namespace stock {

	struct lines_scan {

		const lines_document* document = nullptr;
		int32_t line = 0;
		int32_t token = 0;
		text problem;

	};

	bool scan_fail ( lines_scan& reader, const char* what );

	bool scan_more ( const lines_scan& reader );

	bool scan_word ( lines_scan& reader, text& out );

	bool scan_file ( lines_scan& reader, text& out );

	bool scan_is ( const lines_scan& reader, const char* word );

	bool scan_number ( lines_scan& reader, float least, float most, const char* what, float& out );

	bool scan_whole ( lines_scan& reader, int32_t least, int32_t most, const char* what, int32_t& out );

}