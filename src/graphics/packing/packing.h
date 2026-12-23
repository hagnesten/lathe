#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/packs/packs.h"
#include "models/materials/materials.h"

namespace graphics {

	void packing_add ( pack_crew& crew, const stock::list < uint8_t >& bytes, bool shown, models::material_packing how, stock::list < stock::text >& keys, float cut = 0.0f );

	void packing_picture ( pack_crew& crew, const stock::text& root, const stock::text& path, bool shown, models::material_packing how, stock::list < stock::text >& keys );

	void packing_material ( pack_crew& crew, const stock::text& root, const stock::text& path, stock::list < stock::text >& keys );

	void packing_model ( pack_crew& crew, const stock::text& root, const stock::text& path, stock::list < stock::text >& keys );

}