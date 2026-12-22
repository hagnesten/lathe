#include "world/layouts/listing/listing.h"
#include "world/layouts/physics/physics.h"

constinit const world::type_row world::listing_rows [ ] = {

	ROWS_TYPE ( lathe::rigid_body_3d, rigid_body_3d ),
	ROWS_TYPE ( lathe::collider_3d, collider_3d ),
	ROWS_TYPE ( lathe::rigid_body_2d, rigid_body_2d ),
	ROWS_TYPE ( lathe::collider_2d, collider_2d ),
	ROWS_TYPE ( lathe::collision_3d, collision_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::collision_2d, collision_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::physics_settings, physics_settings, .role = type_role::RESOURCE ),
	ROWS_TYPE ( own_physics_state, physics_state, .role = type_role::RESOURCE, .inner = true )

};

constinit const int32_t world::listing_count = static_cast < int32_t > ( sizeof ( listing_rows ) / sizeof ( type_row ) );