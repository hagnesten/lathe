#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "workshop/actions/actions.h"
#include "sdk/lathe/lathe.h"

#define CONTOURING_LEAST 2
#define CONTOURING_TOLERANCE "1.5"
#define CONTOURING_COARSER 1.25f

namespace workshop {

	void contouring_register ( action_registry& registry );

	bool contouring_read ( const world::world& in, world::entity one, lathe::outline_2d& out );

	bool contouring_write ( document& doc, uint64_t id, const lathe::outline_2d& outline );

	stock::vector2 contouring_between ( const lathe::outline_2d& outline, int32_t index );

	void contouring_insert ( lathe::outline_2d& outline, int32_t index, stock::vector2 point );

	void contouring_remove ( lathe::outline_2d& outline, int32_t index );

	bool contouring_fit ( const stock::list < stock::vector2 >& traced, float tolerance, float coarsest, stock::list < stock::vector2 >& out );

	bool contouring_add ( action_context& at, const action_values& given, action_result& out );

	bool contouring_point ( action_context& at, const action_values& given, action_result& out );

	bool contouring_ribbon ( action_context& at, const action_values& given, action_result& out );

	bool contouring_load ( const stock::text& root, const char* picture, image::picture& out );

	bool contouring_trace ( action_context& at, const action_values& given, action_result& out );

}