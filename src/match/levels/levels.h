#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "net/sessions/levels/levels.h"

#define LEVEL_FETCHED "fetched"

namespace match {

	stock::text level_folder ( const stock::text& root, const stock::text& name );

	bool level_carries ( const stock::text& path );

	bool level_hash ( const stock::text& root, net::level_file& of );

	bool level_make ( const stock::text& root, const stock::text& name, net::level_pack& out, stock::text& why );

	bool level_check ( const stock::text& root, const net::level_pack& of, stock::list < int32_t >& missing, stock::text& why );

	bool level_mark ( const stock::text& root, const stock::text& name );

}