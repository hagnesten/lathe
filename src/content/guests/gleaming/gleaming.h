#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define GLEAMING_SIDES 0
#define GLEAMING_FREE 1
#define GLEAMING_SPRITE 2
#define GLEAMING_POINT 3
#define GLEAMING_WHOLE 4
#define GLEAMING_POINTS_MOST 256
#define GLEAMING_SIDES_MOST 64
#define GLEAMING_PIXELS 192
#define GLEAMING_EDGE 2.0f
#define GLEAMING_CORE 0.02
#define GLEAMING_SQUARE 1.05
#define GLEAMING_NO_NORMALS 2

namespace content {

	bool gleaming_known ( const guest_part& part );

	bool gleaming_casts ( const guest_part& part );

	bool gleaming_put ( guest_turn& turn, const guest_part& part, uint64_t key );

	void gleaming_common ( guest_turn& turn, const guest_part& part, uint64_t key );

	void gleaming_point ( guest_turn& turn, const guest_part& part, uint64_t key );

	void gleaming_sprite ( guest_turn& turn, const guest_part& part, uint64_t key );

	bool gleaming_picture ( guest_turn& turn, const guest_part& part, uint64_t key, double ( &size ) [ 2 ] );

	void gleaming_shape ( guest_turn& turn, const guest_part& part, uint64_t key, bool free );

	void gleaming_draw ( guest_turn& turn, uint64_t key, const stock::list < stock::vector2 >& points, float core, float fade );

	float gleaming_away ( const stock::list < stock::vector2 >& points, stock::vector2 at );

	bool gleaming_shadowed ( const guest_cast& cast );

	void gleaming_shade ( guest_turn& turn, const guest_stand& stand, uint64_t key );

	void gleaming_rest ( guest_turn& turn, uint64_t key );

}