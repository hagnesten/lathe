#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define INSPECT_MOST_SECTIONS 96
#define INSPECT_MOST_NAMES 1048576

namespace code {

	struct inspect_section {

		stock::text name;
		int64_t rva = 0;
		int64_t virtual_size = 0;
		int64_t file_at = 0;
		int64_t raw_size = 0;
		uint32_t flags = 0;

	};

	struct inspect_export {

		stock::text name;
		int64_t rva = 0;
		int32_t ordinal = 0;

	};

	struct inspect_import {

		stock::text dll;
		stock::text name;
		int32_t ordinal = -1;
		int64_t slot = 0;

	};

	struct inspect_image {

		bool dll = false;
		uint16_t machine = 0;
		uint64_t base = 0;
		int64_t entry = 0;
		int64_t image_size = 0;
		int64_t headers = 0;
		uint16_t subsystem = 0;
		uint16_t dll_flags = 0;
		uint32_t checksum = 0;
		int64_t directories [ 32 ] = { };
		stock::list < inspect_section > sections;
		stock::list < inspect_export > exports;
		stock::list < inspect_import > imports;
		stock::list < int64_t > relocations;
		int32_t functions = 0;

	};

	bool inspect_read ( const uint8_t* bytes, int64_t size, inspect_image& out, stock::writer& why );

	const uint8_t* inspect_at ( const inspect_image& image, const uint8_t* bytes, int64_t size, int64_t rva, int64_t amount );

	bool inspect_text_at ( const inspect_image& image, const uint8_t* bytes, int64_t size, int64_t rva, stock::text& out );

	int64_t inspect_export_rva ( const inspect_image& image, const char* name );

	void inspect_describe ( const inspect_image& image, stock::writer& out );

}