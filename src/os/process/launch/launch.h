#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace os {

	bool launch ( const stock::text& program, const stock::text& arguments, stock::text& why );

}