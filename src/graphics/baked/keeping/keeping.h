#pragma once

#include "graphics/baked/baking/baking.h"
#include "stock/codecs/packing/packing.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define KEEPING_MARK 0x314B4142454C4854ull
#define KEEPING_ENDING ".baked"
#define KEEPING_WIDEST 8192
#define KEEPING_PARTS_MOST 0x08000000
#define KEEPING_COUNT_MOST 0x04000000
#define KEEPING_NAME_MOST 4096

namespace graphics {

	struct kept_light {

		int32_t width = 0;
		int32_t height = 0;
		float fine = 0.0f;
		stock::list < baked_shape > shapes;
		stock::list < baked_item > items;
		stock::list < uint32_t > corners;
		stock::list < uint8_t > texels;

	};

	bool keeping_write ( const baked_light& from, stock::list < uint8_t >& out );

	bool keeping_read ( const uint8_t* bytes, int64_t size, kept_light& out, stock::text& why );

	void keeping_body ( const baked_light& from, stock::pack_writer& out );

	void keeping_texels ( const baked_light& from, stock::list < uint8_t >& out );

	bool keeping_parts ( stock::pack_reader& from, kept_light& out );

	bool keeping_shape ( stock::pack_reader& from, baked_shape& out );

	bool keeping_sound ( const kept_light& made );

	bool keeping_numbers ( stock::pack_reader& from, int64_t count, stock::list < uint32_t >& out );

}