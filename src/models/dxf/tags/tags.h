#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define DXF_BINARY_MARK "AutoCAD Binary DXF\r\n\x1a"
#define DXF_BINARY_HEAD 22

namespace models {

	enum class dxf_form : uint8_t {

		WORDS,
		REAL,
		SHORT,
		WHOLE,
		LONG,
		SWITCH,
		BYTES

	};

	struct dxf_tag {

		int32_t code = 0;
		int32_t from = 0;
		int32_t size = 0;
		dxf_form form = dxf_form::WORDS;

	};

	struct dxf_document {

		const uint8_t* bytes = nullptr;
		bool binary = false;
		stock::list < dxf_tag > tags;

	};

	dxf_form dxf_form_of ( int32_t code );

	bool dxf_tags_read ( const uint8_t* bytes, int64_t size, dxf_document& out, stock::text& why );

	bool dxf_words_read ( const uint8_t* bytes, int64_t size, dxf_document& out, stock::text& why );

	bool dxf_binary_read ( const uint8_t* bytes, int64_t size, dxf_document& out, stock::text& why );

	bool dxf_is ( const dxf_document& from, int32_t tag, int32_t code, const char* words );

	stock::text dxf_words ( const dxf_document& from, int32_t tag );

	double dxf_real ( const dxf_document& from, int32_t tag );

	int32_t dxf_whole ( const dxf_document& from, int32_t tag );

}