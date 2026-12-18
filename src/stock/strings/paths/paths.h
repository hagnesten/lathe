#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace stock {

	text path_join ( const text& folder, const text& name );

	text path_parent ( const text& path );

	text path_name ( const text& path );

}