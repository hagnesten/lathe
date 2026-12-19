#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/fbx/document/document.h"

#define FBX_BINARY_HEAD 27
#define FBX_BINARY_MAGIC 21
#define FBX_NARROW_RECORD 13
#define FBX_WIDE_RECORD 25

namespace models {

	struct fbx_binary_run {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		bool wide = false;
		fbx_document* out = nullptr;
		stock::list < uint8_t > unpacked;

	};

	bool fbx_binary_is ( const uint8_t* bytes, int64_t size );

	bool fbx_binary_read ( const uint8_t* bytes, int64_t size, fbx_document& out, stock::text& why );

	bool fbx_binary_list ( fbx_binary_run& run, int64_t at, int64_t end, int32_t parent, int32_t depth, bool top, stock::text& why );

	bool fbx_binary_value ( fbx_binary_run& run, int32_t element, int64_t& at, int64_t end, stock::text& why );

	bool fbx_binary_array ( fbx_binary_run& run, int32_t element, char kind, int64_t& at, int64_t end, stock::text& why );

	bool fbx_binary_fail ( int64_t at, const char* what, stock::text& why );

}