#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

namespace program {

	int32_t modding_run ( const stock::list < stock::text >& arguments );

	bool modding_asked ( const stock::list < stock::text >& arguments );

	int32_t modding_switch ( const stock::text& game, const stock::list < stock::text >& arguments, stock::writer& out );

}