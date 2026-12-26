#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/transforms/transforms.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define LEVELING_BODY 50
#define LEVELING_CIRCLE 58
#define LEVELING_POLYGON 60
#define LEVELING_BOX 61
#define LEVELING_COMPOSITE 66
#define LEVELING_EDGE 68
#define LEVELING_CAPSULE 70
#define LEVELING_PLATFORM 251
#define LEVELING_GROUP 210
#define LEVELING_POINTS 32
#define LEVELING_POINTS_MOST 65536

namespace content {

	bool leveling_flat ( const guest_cast& cast );

	bool leveling_place ( guest_turn& turn, const guest_part& place, uint64_t key );

	void leveling_camera ( guest_turn& turn, const guest_part& part, uint64_t key );

	bool leveling_known ( const guest_part& part );

	bool leveling_collides ( const guest_part& part );

	bool leveling_body ( guest_turn& turn, const guest_stand& stand, uint64_t key );

	void leveling_solids ( guest_turn& turn, const guest_stand& stand, uint64_t key, bool moved );

	void leveling_solid ( guest_turn& turn, const guest_part& part, uint64_t key, bool part_of );

	void leveling_outlines ( guest_turn& turn, const guest_part& part, uint64_t key, bool& taken, bool body, bool moved );

	void leveling_points ( const guest_turn& turn, const guest_part& part, int32_t list, stock::list < stock::vector2 >& out );

	bool leveling_fewer ( stock::list < stock::vector2 >& points, bool closed );

	void leveling_turn ( stock::list < stock::vector2 >& points );

	double leveling_area ( const stock::list < stock::vector2 >& points );

	bool leveling_inside ( const stock::list < stock::vector2 >& points, const stock::vector2& at );

	void leveling_ends ( guest_turn& turn, const guest_part& part, uint64_t key, bool part_of );

}