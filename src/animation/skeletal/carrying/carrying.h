#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace animation {

	void carrying_files ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out );

	void carrying_model ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out );

	void carrying_outfit ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out );

	void carrying_machine ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out );

	void carrying_add ( const stock::text& path, stock::list < stock::text >& out );

}