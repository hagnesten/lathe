#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/fbx/document/document.h"

#define FBX_TOKEN_MOST 4096

namespace models {

	struct fbx_ascii_run {

		const char* letters = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int32_t line = 1;
		fbx_document* out = nullptr;
		stock::list < double > reals;
		stock::list < int64_t > wholes;
		stock::list < uint8_t > text;

	};

	bool fbx_ascii_read ( const char* letters, int64_t size, fbx_document& out, stock::text& why );

	bool fbx_ascii_fail ( const fbx_ascii_run& run, const char* what, stock::text& why );

	void fbx_ascii_space ( fbx_ascii_run& run, bool lines );

	bool fbx_ascii_ends ( char letter );

	bool fbx_ascii_number_next ( const fbx_ascii_run& run );

	bool fbx_ascii_list ( fbx_ascii_run& run, int32_t parent, int32_t depth, bool braced, stock::text& why );

	bool fbx_ascii_element ( fbx_ascii_run& run, int32_t parent, int32_t depth, stock::text& why );

	bool fbx_ascii_value ( fbx_ascii_run& run, int32_t element, int64_t& marked, stock::text& why );

	bool fbx_ascii_number ( const char* letters, int32_t size, bool& whole, int64_t& integer, double& real );

	bool fbx_ascii_array ( fbx_ascii_run& run, int32_t element, int64_t marked, stock::text& why );

}