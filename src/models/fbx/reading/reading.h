#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/fbx/document/document.h"
#include "models/fbx/objects/objects.h"

namespace models {

	bool fbx_load ( const stock::text& path, model& out, stock::text& why );

	bool fbx_within ( const model& made );

	bool fbx_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why );

	bool fbx_parse ( const uint8_t* bytes, int64_t size, fbx_document& out, stock::text& why );

	bool fbx_bytes ( const stock::text& path, stock::list < uint8_t >& out );

	void fbx_side_files ( const stock::text& path, stock::list < stock::text >& out );

}