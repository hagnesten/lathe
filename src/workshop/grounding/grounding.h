#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/vectors/vectors.h"
#include "play/forming/forming.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

namespace workshop {

	struct ground_plot {

		world::entity one;
		world::placed_transform placed;
		stock::vector3 size;
		stock::shared < play::forming_relief > relief;

	};

	void grounding_plots ( const world::world& in, uint32_t scene, stock::list < ground_plot >& out );

	bool grounding_height ( const stock::list < ground_plot >& plots, double x, double z, double& height, stock::vector3& normal );

	bool grounding_ray ( const stock::list < ground_plot >& plots, const double* from, stock::vector3 toward, float& distance );

	stock::vector3d grounding_out ( const world::placed_transform& placed, stock::vector3 point );

	stock::vector3 grounding_into ( const world::placed_transform& placed, const stock::vector3d& point );

}