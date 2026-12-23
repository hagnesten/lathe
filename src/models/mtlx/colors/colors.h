#pragma once

#include "models/mtlx/steps/steps.h"

namespace models {

	mtlx_value mtlx_contrast ( const mtlx_call& at );

	mtlx_value mtlx_gray ( const mtlx_call& at );

	mtlx_value mtlx_hues ( const mtlx_call& at );

	mtlx_value mtlx_to_hue ( mtlx_weave& weave, const mtlx_value& of );

	mtlx_value mtlx_from_hue ( mtlx_weave& weave, const mtlx_value& of );

}