#pragma once

#include "models/mtlx/steps/steps.h"

namespace models {

	mtlx_value mtlx_mixing ( const mtlx_call& at );

	mtlx_value mtlx_blending ( const mtlx_call& at );

	mtlx_value mtlx_masking ( const mtlx_call& at );

	mtlx_value mtlx_covering ( const mtlx_call& at );

	mtlx_value mtlx_choosing ( const mtlx_call& at );

	mtlx_value mtlx_picking ( const mtlx_call& at );

}