#pragma once

#include "models/mtlx/steps/steps.h"

namespace models {

	mtlx_value mtlx_picture_value ( mtlx_weave& weave, const stock::text& path, const mtlx_value& uv, bool curved, int32_t count );

	mtlx_value mtlx_picture ( const mtlx_call& at );

	mtlx_value mtlx_bumps ( const mtlx_call& at );

	mtlx_value mtlx_placing ( const mtlx_call& at );

	mtlx_value mtlx_places ( const mtlx_call& at );

	mtlx_value mtlx_uv ( );

	mtlx_value mtlx_placed ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& pivot, const mtlx_value& scale, const mtlx_value& degrees, const mtlx_value& offset, bool offset_first );

	void mtlx_uv_give ( mtlx_weave& weave, wire_node& node, const mtlx_value& uv );

	mtlx_value mtlx_bumped ( mtlx_weave& weave, const mtlx_value& of, const mtlx_value& strength );

}