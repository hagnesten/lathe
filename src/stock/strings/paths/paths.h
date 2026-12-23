#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace stock {

	text path_join ( const text& folder, const text& name );

	text path_parent ( const text& path );

	text path_name ( const text& path );

	text path_stem ( const text& path );

	text path_extension ( const text& path );

	text path_normalize ( const text& path );

	text path_under ( const text& folder, const text& named );

	bool path_is_absolute ( const text& path );

	bool path_relative_to ( const text& path, const text& base, text& out );

	bool path_holds ( const text& folder, const text& path );

	bool path_within ( const text& path, const text& folder, text& out );

	int32_t path_root ( const text& path );

	bool path_root_same ( const text& a, int32_t a_size, const text& b, int32_t b_size );

	void path_split ( const text& path, int32_t from, list < text >& out );

}