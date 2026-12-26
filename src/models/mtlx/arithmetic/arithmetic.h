#pragma once

#include "models/mtlx/steps/steps.h"

namespace models {

	mtlx_value mtlx_twos ( const mtlx_call& at );

	mtlx_value mtlx_signed_power ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& by );

	mtlx_value mtlx_sign ( mtlx_weave& weave, const mtlx_value& of );

	mtlx_value mtlx_ones ( const mtlx_call& at );

	mtlx_value mtlx_waves ( const mtlx_call& at );

	mtlx_value mtlx_rounding ( const mtlx_call& at );

	mtlx_value mtlx_growing ( const mtlx_call& at );

	mtlx_value mtlx_inverse ( const mtlx_call& at );

	mtlx_value mtlx_clamping ( const mtlx_call& at );

	mtlx_value mtlx_triangle ( const mtlx_call& at );

	mtlx_value mtlx_component ( const mtlx_call& at );

	mtlx_value mtlx_dots ( const mtlx_call& at );

	mtlx_value mtlx_crossing ( const mtlx_call& at );

	mtlx_value mtlx_lengths ( const mtlx_call& at );

	mtlx_value mtlx_turned ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& degrees );

	mtlx_value mtlx_turning ( const mtlx_call& at );

	mtlx_value mtlx_remapping ( const mtlx_call& at );

	mtlx_value mtlx_easing ( const mtlx_call& at );

	mtlx_value mtlx_extracting ( const mtlx_call& at );

	mtlx_value mtlx_separating ( const mtlx_call& at );

	mtlx_value mtlx_combining ( const mtlx_call& at );

	mtlx_value mtlx_converting ( const mtlx_call& at );

	mtlx_value mtlx_swizzling ( const mtlx_call& at );

	mtlx_value mtlx_passing ( const mtlx_call& at );

}