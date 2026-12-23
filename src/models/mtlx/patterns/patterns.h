#pragma once

#include "models/mtlx/steps/steps.h"

namespace models {

	mtlx_value mtlx_ramps ( const mtlx_call& at );

	mtlx_value mtlx_checks ( const mtlx_call& at );

	mtlx_value mtlx_noises ( const mtlx_call& at );

	mtlx_value mtlx_noise ( mtlx_weave& weave, const mtlx_value& place, const mtlx_value& detail );

	mtlx_value mtlx_chance ( mtlx_weave& weave, const mtlx_value& place );

	mtlx_value mtlx_cells ( mtlx_weave& weave, const mtlx_value& place, bool solid );

}