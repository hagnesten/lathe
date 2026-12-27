#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/herding/herding.h"
#include "graphics/liquids/liquids.h"
#include "graphics/living/living.h"
#include "graphics/paints/paints.h"
#include "jobs/loops/loops.h"
#include "models/materials/materials.h"

namespace graphics {

	struct mesh_drawer;

	struct ready_wish {

		stock::list < stock::text > materials;
		stock::list < stock::text > coats;
		stock::list < stock::text > shines;
		stock::list < int32_t > samples;
		stock::list < stock::text > filters;
		stock::list < stock::text > passes;
		stock::list < living_item > living;
		stock::list < herd_item > herds;
		bool liquids = false;
		bool decals = false;
		bool splats = false;
		bool mixed = false;
		bool surfaces = false;
		bool traced = false;
		bool surrounds = false;
		bool clouds = false;
		bool reliefs = false;
		bool trails = false;
		bool lights = false;
		bool skins = false;
		bool stencils = false;
		bool coarse = false;
		bool thin = false;

	};

	struct ready_plain {

		sampled_pipeline* plain = nullptr;
		bool liquid = false;
		liquid_faces faces = liquid_faces::ALL;

	};

	struct ready_work {

		stock::list < paint_program >* programs = nullptr;
		const stock::text* root = nullptr;

		void operator ( ) ( const jobs::piece& part ) const;

	};

	bool readying_make ( mesh_drawer& drawer, const ready_wish& wish );

	void readying_programs ( mesh_drawer& drawer, const stock::list < models::material >& looks );

	void readying_plains ( mesh_drawer& drawer, const models::material& look, stock::list < ready_plain >& out );

	void readying_pipelines ( mesh_drawer& drawer, const models::material& look, const ready_wish& wish );

}