#include "world/layouts/listing/listing.h"
#include "world/layouts/drawing/drawing.h"
#include "world/layouts/drawing_2d/drawing_2d.h"
#include "world/layouts/hearing/hearing.h"
#include "world/layouts/physics/physics.h"
#include "world/layouts/navigation/navigation.h"
#include "world/layouts/animation_2d/animation_2d.h"
#include "world/layouts/network/network.h"
#include "world/layouts/skeletal/skeletal.h"
#include "world/layouts/flattening/flattening.h"

constinit const world::type_row world::listing_rows [ ] = {

	ROWS_TYPE ( lathe::mesh_3d, mesh_3d ),
	ROWS_TYPE ( lathe::camera_3d, camera_3d ),
	ROWS_TYPE ( lathe::light_3d, light_3d ),
	ROWS_TYPE ( lathe::model_3d, model_3d ),
	ROWS_TYPE ( lathe::animation_3d, animation_3d ),
	ROWS_TYPE ( lathe::post_3d, post_3d ),
	ROWS_TYPE ( lathe::sky_3d, sky_3d ),
	ROWS_TYPE ( lathe::sprite_3d, sprite_3d ),
	ROWS_TYPE ( lathe::sound_3d, sound_3d ),
	ROWS_TYPE ( lathe::particles_3d, particles_3d ),
	ROWS_TYPE ( lathe::sprite_2d, sprite_2d ),
	ROWS_TYPE ( lathe::flipbook, flipbook ),
	ROWS_TYPE ( lathe::rigid_body_3d, rigid_body_3d ),
	ROWS_TYPE ( lathe::collider_3d, collider_3d ),
	ROWS_TYPE ( lathe::rigid_body_2d, rigid_body_2d ),
	ROWS_TYPE ( lathe::collider_2d, collider_2d ),
	ROWS_TYPE ( lathe::collision_3d, collision_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::collision_2d, collision_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::physics_settings, physics_settings, .role = type_role::RESOURCE ),
	ROWS_TYPE ( own_physics_state, physics_state, .role = type_role::RESOURCE, .inner = true ),
	ROWS_TYPE ( lathe::tile_map_2d, tile_map_2d ),
	ROWS_TYPE ( lathe::light_2d, light_2d ),
	ROWS_TYPE ( lathe::object_2d, object_2d ),
	ROWS_TYPE ( lathe::nav_mesh_3d, nav_mesh_3d ),
	ROWS_TYPE ( lathe::nav_agent_3d, nav_agent_3d ),
	ROWS_TYPE ( lathe::nav_area_3d, nav_area_3d ),
	ROWS_TYPE ( lathe::nav_link_3d, nav_link_3d ),
	ROWS_TYPE ( lathe::bone_2d, bone_2d ),
	ROWS_TYPE ( lathe::skin_2d, skin_2d ),
	ROWS_TYPE ( lathe::ik_2d, ik_2d ),
	ROWS_TYPE ( lathe::clip_2d, clip_2d ),
	ROWS_TYPE ( lathe::animator_2d, animator_2d ),
	ROWS_TYPE ( lathe::animation_event_2d, animation_event_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::net_entity, net_entity, .replicated = true ),
	ROWS_TYPE ( lathe::net_input, net_input ),
	ROWS_TYPE ( lathe::network, network, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::net_peer, net_peer, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::skeleton_3d, skeleton_3d ),
	ROWS_TYPE ( lathe::animator_3d, animator_3d ),
	ROWS_TYPE ( lathe::animation_event_3d, animation_event_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::ik_3d, ik_3d ),
	ROWS_TYPE ( lathe::feet_3d, feet_3d ),
	ROWS_TYPE ( lathe::ragdoll_3d, ragdoll_3d ),
	ROWS_TYPE ( lathe::hit_3d, hit_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::flatten_3d, flatten_3d ),
	ROWS_TYPE ( lathe::plane_3d, plane_3d ),
	ROWS_TYPE ( lathe::handover_2d, handover_2d ),
	ROWS_TYPE ( lathe::flat_3d, flat_3d ),
	ROWS_TYPE ( lathe::depth_3d, depth_3d )

};

constinit const int32_t world::listing_count = static_cast < int32_t > ( sizeof ( listing_rows ) / sizeof ( type_row ) );