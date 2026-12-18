#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define STAMPING_RT_ICON 3u
#define STAMPING_RT_GROUP_ICON 14u
#define STAMPING_LANGUAGE 1033u
#define STAMPING_GROUP_ID 1u
#define STAMPING_SECTION ".rsrc2"
#define STAMPING_HEADER_AT 0x3C
#define STAMPING_SECTION_BYTES 40u
#define STAMPING_DEPTH_MOST 3
#define STAMPING_LEAVES_MOST 4096
#define STAMPING_NAMED 0x80000000u
#define STAMPING_PE32_PLUS 0x20Bu
#define STAMPING_SECTION_FLAGS 0x40000040u
#define STAMPING_SIZES_MOST 8

namespace ship {

	struct resource_leaf {

		uint32_t type = 0;
		stock::list < uint16_t > type_name;
		uint32_t name = 0;
		stock::list < uint16_t > name_text;
		uint32_t language = 0;
		uint32_t code_page = 0;
		stock::list < uint8_t > data;

	};

	struct pe_layout {

		uint32_t header = 0;
		uint32_t optional = 0;
		uint32_t sections = 0;
		uint32_t table = 0;
		uint32_t section_align = 0;
		uint32_t file_align = 0;
		uint32_t headers_size = 0;

	};

	struct stamp_image {

		int32_t size = 0;
		stock::list < uint32_t > pixels;

	};

	bool stamping_icon ( stock::list < uint8_t >& program, const stock::list < stamp_image >& images, stock::text& why );

	bool stamping_file_icon ( const stock::text& path, const stock::list < stamp_image >& images, stock::text& why );

	bool stamping_layout ( const stock::list < uint8_t >& program, pe_layout& out );

	bool stamping_offset ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t rva, uint32_t& offset );

	bool stamping_read ( const stock::list < uint8_t >& program, const pe_layout& layout, stock::list < resource_leaf >& out );

	bool stamping_walk ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t base, uint32_t at, int32_t depth, resource_leaf& path, stock::list < resource_leaf >& out );

	bool stamping_string ( const stock::list < uint8_t >& program, uint32_t at, stock::list < uint16_t >& out );

	void stamping_dib ( const stamp_image& image, stock::list < uint8_t >& out );

	bool stamping_png ( const stamp_image& image, stock::list < uint8_t >& out );

	int32_t stamping_order ( const resource_leaf& a, const resource_leaf& b );

	int32_t stamping_compare ( uint32_t a_id, const stock::list < uint16_t >& a_name, uint32_t b_id, const stock::list < uint16_t >& b_name );

	void stamping_build ( const stock::list < resource_leaf >& leaves, uint32_t base_rva, stock::list < uint8_t >& out );

	bool stamping_section ( stock::list < uint8_t >& program, pe_layout& layout, const stock::list < resource_leaf >& leaves, stock::text& why );

	uint32_t stamping_read32 ( const stock::list < uint8_t >& bytes, uint32_t at );

	uint16_t stamping_read16 ( const stock::list < uint8_t >& bytes, uint32_t at );

	void stamping_put32 ( stock::list < uint8_t >& bytes, uint32_t at, uint32_t value );

	void stamping_put16 ( stock::list < uint8_t >& bytes, uint32_t at, uint16_t value );

	uint32_t stamping_align ( uint32_t value, uint32_t step );

}