#pragma once

#include "stock/strings/text/text.h"
#include "content/database/database.h"

namespace content {

	bool naming_look ( const void* given, const stock::text& value, stock::text& id, stock::text& now );

	stock::text naming_value ( const asset_database& base, const asset_record& record );

}