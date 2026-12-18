#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "ship/bundle/bundle.h"

namespace workshop {

	bool shipping_request ( const project& game, const document& doc, const char* folder, ship::ship_request& asked, stock::text& why );

	bool shipping_game ( action_context& at, const action_values& given, action_result& out );

}