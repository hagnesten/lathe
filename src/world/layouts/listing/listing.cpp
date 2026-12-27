#include "world/layouts/listing/listing.h"
#include "world/layouts/values/values.h"
#include "world/layouts/placing/placing.h"
#include "world/layouts/building/building.h"
#include "world/layouts/timing/timing.h"
#include "world/layouts/drawing/drawing.h"
#include "world/layouts/drawing_2d/drawing_2d.h"
#include "world/layouts/hearing/hearing.h"
#include "world/layouts/filming/filming.h"
#include "world/layouts/physics/physics.h"
#include "world/layouts/navigation/navigation.h"
#include "world/layouts/parts/parts.h"
#include "world/layouts/animation_2d/animation_2d.h"
#include "world/layouts/network/network.h"
#include "world/layouts/skeletal/skeletal.h"
#include "world/layouts/flattening/flattening.h"
#include "world/layouts/camerawork/camerawork.h"

constinit const world::type_row world::listing_rows [ ] = {

	ROWS_TYPE ( lathe::vector2, vector2, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::vector3, vector3, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::vector4, vector4, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::quaternion, quaternion, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::vector2d, vector2d, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::vector3d, vector3d, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::gradient, gradient, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::curve, curve, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::input_event, input_event, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::input_mark, input_mark, .role = type_role::VALUE ),
	ROWS_TYPE ( own_parent, parent, .inner = true ),
	ROWS_TYPE ( own_children, children, .inner = true ),
	ROWS_TYPE ( lathe::position, position, .replicated = true ),
	ROWS_TYPE ( lathe::rotation, rotation, .replicated = true ),
	ROWS_TYPE ( lathe::scale, scale, .replicated = true ),
	ROWS_TYPE ( lathe::position_2d, position_2d, .replicated = true ),
	ROWS_TYPE ( lathe::rotation_2d, rotation_2d, .replicated = true ),
	ROWS_TYPE ( lathe::scale_2d, scale_2d, .replicated = true ),
	ROWS_TYPE ( placed_transform, world_transform, .clock = type_clock::FRAME, .inner = true ),
	ROWS_TYPE ( lathe::tick, tick, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::last_crash, last_crash, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::input, input, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::local_inputs, local_inputs, .role = type_role::RESOURCE ),
	ROWS_TYPE ( own_scene_entry, scene_entry, .inner = true ),
	ROWS_TYPE ( own_pattern_member, pattern_member, .inner = true ),
	ROWS_TYPE ( lathe::view, view, .role = type_role::RESOURCE, .clock = type_clock::FRAME ),
	ROWS_TYPE ( lathe::shape_2d, shape_2d ),
	ROWS_TYPE ( lathe::camera_2d, camera_2d ),
	ROWS_TYPE ( own_name, name, .inner = true ),
	ROWS_TYPE ( lathe::mesh_3d, mesh_3d ),
	ROWS_TYPE ( lathe::camera_3d, camera_3d ),
	ROWS_TYPE ( lathe::light_3d, light_3d ),
	ROWS_TYPE ( lathe::model_3d, model_3d ),
	ROWS_TYPE ( lathe::animation_3d, animation_3d ),
	ROWS_TYPE ( lathe::post_3d, post_3d ),
	ROWS_TYPE ( lathe::sky_3d, sky_3d ),
	ROWS_TYPE ( lathe::atmosphere_3d, atmosphere_3d ),
	ROWS_TYPE ( lathe::day_3d, day_3d ),
	ROWS_TYPE ( lathe::trail_3d, trail_3d ),
	ROWS_TYPE ( lathe::shaped_3d, shaped_3d ),
	ROWS_TYPE ( lathe::line_3d, line_3d ),
	ROWS_TYPE ( lathe::sprite_3d, sprite_3d ),
	ROWS_TYPE ( lathe::sound_3d, sound_3d ),
	ROWS_TYPE ( lathe::particles_3d, particles_3d ),
	ROWS_TYPE ( lathe::sprite_2d, sprite_2d ),
	ROWS_TYPE ( lathe::flipbook, flipbook ),
	ROWS_TYPE ( lathe::cels_2d, cels_2d ),
	ROWS_TYPE ( lathe::peg_2d, peg_2d ),
	ROWS_TYPE ( lathe::cels_event_2d, cels_event_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::rigid_body_3d, rigid_body_3d ),
	ROWS_TYPE ( lathe::collider_3d, collider_3d ),
	ROWS_TYPE ( lathe::rigid_body_2d, rigid_body_2d ),
	ROWS_TYPE ( lathe::collider_2d, collider_2d ),
	ROWS_TYPE ( lathe::collision_3d, collision_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::collision_2d, collision_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::physics_settings, physics_settings, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::scene_physics, scene_physics ),
	ROWS_TYPE ( own_physics_state, physics_state, .role = type_role::RESOURCE, .inner = true ),
	ROWS_TYPE ( lathe::joint_3d, joint_3d ),
	ROWS_TYPE ( lathe::joint_2d, joint_2d ),
	ROWS_TYPE ( lathe::joint_axes_3d, joint_axes_3d ),
	ROWS_TYPE ( lathe::joint_pose_3d, joint_pose_3d ),
	ROWS_TYPE ( lathe::servo, servo ),
	ROWS_TYPE ( lathe::servo_reach, servo_reach ),
	ROWS_TYPE ( lathe::joint_break, joint_break, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::breakable_3d, breakable_3d ),
	ROWS_TYPE ( lathe::broken_3d, broken_3d ),
	ROWS_TYPE ( lathe::break_3d, break_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::voxels_3d, voxels_3d, .clock = type_clock::TICK ),
	ROWS_TYPE ( lathe::carve_3d, carve_3d, .role = type_role::EVENT, .waits = true ),
	ROWS_TYPE ( lathe::fill_3d, fill_3d, .role = type_role::EVENT, .waits = true ),
	ROWS_TYPE ( lathe::carved_3d, carved_3d, .role = type_role::EVENT, .flow = TYPES_FLOW_TO_CLIENTS ),
	ROWS_TYPE ( lathe::take_3d, take_3d ),
	ROWS_TYPE ( lathe::taken_3d, taken_3d ),
	ROWS_TYPE ( lathe::take_event, take_event, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::rope_3d, rope_3d ),
	ROWS_TYPE ( lathe::rope_2d, rope_2d ),
	ROWS_TYPE ( lathe::outline_2d, outline_2d ),
	ROWS_TYPE ( lathe::heights_3d, heights_3d ),
	ROWS_TYPE ( lathe::ribbon_2d, ribbon_2d ),
	ROWS_TYPE ( lathe::conveyor_3d, conveyor_3d ),
	ROWS_TYPE ( lathe::conveyor_2d, conveyor_2d ),
	ROWS_TYPE ( lathe::one_way_3d, one_way_3d ),
	ROWS_TYPE ( lathe::one_way_2d, one_way_2d ),
	ROWS_TYPE ( lathe::vehicle, vehicle ),
	ROWS_TYPE ( lathe::vehicle_wheel, vehicle_wheel ),
	ROWS_TYPE ( lathe::cloth_3d, cloth_3d ),
	ROWS_TYPE ( lathe::soft_body_3d, soft_body_3d ),
	ROWS_TYPE ( lathe::hair_3d, hair_3d ),
	ROWS_TYPE ( lathe::soft_pin_3d, soft_pin_3d ),
	ROWS_TYPE ( lathe::drops_3d, drops_3d ),
	ROWS_TYPE ( lathe::liquid_spout_3d, liquid_spout_3d ),
	ROWS_TYPE ( lathe::liquid_meter_3d, liquid_meter_3d ),
	ROWS_TYPE ( lathe::enclosure, enclosure ),
	ROWS_TYPE ( lathe::enclosure_event, enclosure_event, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::force_zone_3d, force_zone_3d ),
	ROWS_TYPE ( lathe::force_zone_2d, force_zone_2d ),
	ROWS_TYPE ( lathe::walker_order, walker_order, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::walker, walker ),
	ROWS_TYPE ( lathe::walker_event, walker_event, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::thrown, thrown ),
	ROWS_TYPE ( lathe::thrown_event, thrown_event, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::tile_map_2d, tile_map_2d ),
	ROWS_TYPE ( lathe::light_2d, light_2d ),
	ROWS_TYPE ( lathe::object_2d, object_2d ),
	ROWS_TYPE ( lathe::nav_mesh_3d, nav_mesh_3d ),
	ROWS_TYPE ( lathe::nav_agent_3d, nav_agent_3d ),
	ROWS_TYPE ( lathe::mind, mind ),
	ROWS_TYPE ( lathe::deeds, deeds ),
	ROWS_TYPE ( lathe::interface_page, interface_page ),
	ROWS_TYPE ( lathe::interface_panel, interface_panel ),
	ROWS_TYPE ( lathe::deed_sent, deed_sent, .role = type_role::EVENT, .waits = true ),
	ROWS_TYPE ( lathe::nav_agent_2d, nav_agent_2d ),
	ROWS_TYPE ( lathe::nav_flyer_3d, nav_flyer_3d ),
	ROWS_TYPE ( lathe::nav_spot, nav_spot ),
	ROWS_TYPE ( lathe::sensed, sensed, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::senses, senses ),
	ROWS_TYPE ( lathe::noticed, noticed ),
	ROWS_TYPE ( lathe::noise_made, noise_made, .role = type_role::EVENT, .waits = true ),
	ROWS_TYPE ( lathe::camera_rig, camera_rig ),
	ROWS_TYPE ( lathe::hands_3d, hands_3d ),
	ROWS_TYPE ( lathe::bag_slot, bag_slot, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::bag, bag, .replicated = true ),
	ROWS_TYPE ( lathe::pickup, pickup, .replicated = true ),
	ROWS_TYPE ( lathe::attack_rule, attack_rule, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::stat, stat, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::stats, stats, .replicated = true ),
	ROWS_TYPE ( lathe::effect, effect, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::effects, effects, .replicated = true ),
	ROWS_TYPE ( lathe::ability, ability, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::abilities, abilities, .replicated = true ),
	ROWS_TYPE ( lathe::facts, facts, .replicated = true ),
	ROWS_TYPE ( lathe::quest, quest, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::quests, quests, .replicated = true ),
	ROWS_TYPE ( lathe::talk, talk, .replicated = true ),
	ROWS_TYPE ( lathe::nav_area_3d, nav_area_3d ),
	ROWS_TYPE ( lathe::nav_costs_3d, nav_costs_3d ),
	ROWS_TYPE ( lathe::nav_leap, nav_leap, .role = type_role::VALUE ),
	ROWS_TYPE ( lathe::nav_leaps_3d, nav_leaps_3d ),
	ROWS_TYPE ( lathe::nav_link_3d, nav_link_3d ),
	ROWS_TYPE ( lathe::bone_2d, bone_2d ),
	ROWS_TYPE ( lathe::skin_2d, skin_2d ),
	ROWS_TYPE ( lathe::ik_2d, ik_2d ),
	ROWS_TYPE ( lathe::clip_2d, clip_2d ),
	ROWS_TYPE ( lathe::animator_2d, animator_2d ),
	ROWS_TYPE ( lathe::animation_event_2d, animation_event_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::net_entity, net_entity, .replicated = true ),
	ROWS_TYPE ( own_net_part, net_part, .inner = true ),
	ROWS_TYPE ( own_open_scene, open_scene, .role = type_role::RESOURCE, .inner = true ),
	ROWS_TYPE ( lathe::net_input, net_input ),
	ROWS_TYPE ( lathe::input_past, input_past ),
	ROWS_TYPE ( lathe::network, network, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::net_peer, net_peer, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::guess_answer, guess_answer, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::net_sight, net_sight ),
	ROWS_TYPE ( lathe::net_wall, net_wall ),
	ROWS_TYPE ( lathe::net_ahead, net_ahead, .replicated = true ),
	ROWS_TYPE ( lathe::net_soft, net_soft, .replicated = true ),
	ROWS_TYPE ( lathe::net_lent, net_lent, .replicated = true ),
	ROWS_TYPE ( lathe::net_away, net_away, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::net_odd, net_odd, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::skeleton_3d, skeleton_3d ),
	ROWS_TYPE ( lathe::animator_3d, animator_3d ),
	ROWS_TYPE ( lathe::gesture_3d, gesture_3d ),
	ROWS_TYPE ( lathe::arrive_3d, arrive_3d ),
	ROWS_TYPE ( lathe::stepped_3d, stepped_3d ),
	ROWS_TYPE ( lathe::morph_3d, morph_3d ),
	ROWS_TYPE ( lathe::animation_event_3d, animation_event_3d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::ik_3d, ik_3d ),
	ROWS_TYPE ( lathe::feet_3d, feet_3d ),
	ROWS_TYPE ( lathe::legs_3d, legs_3d ),
	ROWS_TYPE ( lathe::pace_3d, pace_3d ),
	ROWS_TYPE ( lathe::pace_budget, pace_budget, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::rig_3d, rig_3d ),
	ROWS_TYPE ( lathe::stances_3d, stances_3d ),
	ROWS_TYPE ( lathe::wear_3d, wear_3d, .replicated = true ),
	ROWS_TYPE ( lathe::rove_3d, rove_3d ),
	ROWS_TYPE ( lathe::tie_3d, tie_3d ),
	ROWS_TYPE ( lathe::sway_3d, sway_3d ),
	ROWS_TYPE ( lathe::ragdoll_3d, ragdoll_3d ),
	ROWS_TYPE ( lathe::hit_3d, hit_3d, .role = type_role::EVENT, .waits = true ),
	ROWS_TYPE ( lathe::flatten_3d, flatten_3d ),
	ROWS_TYPE ( lathe::plane_3d, plane_3d ),
	ROWS_TYPE ( lathe::handover_2d, handover_2d ),
	ROWS_TYPE ( lathe::flat_3d, flat_3d ),
	ROWS_TYPE ( lathe::depth_3d, depth_3d ),
	ROWS_TYPE ( lathe::pixel_3d, pixel_3d ),
	ROWS_TYPE ( lathe::flow, flow, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::random_settings, random_settings, .role = type_role::RESOURCE ),
	ROWS_TYPE ( lathe::exposure_3d, exposure_3d ),
	ROWS_TYPE ( lathe::photo_3d, photo_3d ),
	ROWS_TYPE ( lathe::grading_3d, grading_3d ),
	ROWS_TYPE ( lathe::hues_3d, hues_3d ),
	ROWS_TYPE ( lathe::lens_3d, lens_3d ),
	ROWS_TYPE ( lathe::listener_3d, listener_3d ),
	ROWS_TYPE ( lathe::surface_3d, surface_3d ),
	ROWS_TYPE ( lathe::air_3d, air_3d ),
	ROWS_TYPE ( lathe::echoes_3d, echoes_3d ),
	ROWS_TYPE ( lathe::echo_point_3d, echo_point_3d ),
	ROWS_TYPE ( lathe::ambience_3d, ambience_3d ),
	ROWS_TYPE ( lathe::ambience_layer_3d, ambience_layer_3d ),
	ROWS_TYPE ( lathe::crease_3d, crease_3d ),
	ROWS_TYPE ( lathe::focus_3d, focus_3d ),
	ROWS_TYPE ( lathe::motion_3d, motion_3d ),
	ROWS_TYPE ( lathe::detail_3d, detail_3d ),
	ROWS_TYPE ( lathe::resolution_3d, resolution_3d ),
	ROWS_TYPE ( lathe::quality_3d, quality_3d ),
	ROWS_TYPE ( lathe::quality_for, quality_for ),
	ROWS_TYPE ( lathe::zone_3d, zone_3d ),
	ROWS_TYPE ( lathe::mirror_3d, mirror_3d ),
	ROWS_TYPE ( lathe::spill_3d, spill_3d ),
	ROWS_TYPE ( lathe::material_3d, material_3d ),
	ROWS_TYPE ( lathe::shared_value, shared_value ),
	ROWS_TYPE ( lathe::liquid_3d, liquid_3d ),
	ROWS_TYPE ( lathe::wind_3d, wind_3d ),
	ROWS_TYPE ( lathe::fog_3d, fog_3d ),
	ROWS_TYPE ( lathe::light_layers, light_layers ),
	ROWS_TYPE ( lathe::cloud_3d, cloud_3d ),
	ROWS_TYPE ( lathe::water_3d, water_3d ),
	ROWS_TYPE ( lathe::beam_3d, beam_3d ),
	ROWS_TYPE ( lathe::mist_3d, mist_3d ),
	ROWS_TYPE ( lathe::surround_3d, surround_3d ),
	ROWS_TYPE ( lathe::light_grid_3d, light_grid_3d ),
	ROWS_TYPE ( lathe::flat_mirror_3d, flat_mirror_3d ),
	ROWS_TYPE ( lathe::decal_3d, decal_3d ),
	ROWS_TYPE ( lathe::splats_3d, splats_3d ),
	ROWS_TYPE ( lathe::lit_3d, lit_3d ),
	ROWS_TYPE ( lathe::order_3d, order_3d ),
	ROWS_TYPE ( lathe::mark_3d, mark_3d ),
	ROWS_TYPE ( lathe::materials_3d, materials_3d ),
	ROWS_TYPE ( lathe::values_3d, values_3d ),
	ROWS_TYPE ( lathe::filter_3d, filter_3d ),
	ROWS_TYPE ( lathe::pass_3d, pass_3d ),
	ROWS_TYPE ( lathe::camera_picture, camera_picture ),
	ROWS_TYPE ( lathe::live_picture, live_picture ),
	ROWS_TYPE ( lathe::live_buffer, live_buffer ),
	ROWS_TYPE ( lathe::flare_3d, flare_3d ),
	ROWS_TYPE ( lathe::finish_3d, finish_3d ),
	ROWS_TYPE ( lathe::bake_3d, bake_3d ),
	ROWS_TYPE ( lathe::baked_3d, baked_3d ),
	ROWS_TYPE ( lathe::film, film ),
	ROWS_TYPE ( lathe::follow, follow ),
	ROWS_TYPE ( lathe::view_layer, view_layer ),
	ROWS_TYPE ( lathe::camera_layers, camera_layers ),
	ROWS_TYPE ( lathe::switched_off, switched_off, .role = type_role::TAG ),
	ROWS_TYPE ( lathe::resting, resting, .role = type_role::TAG ),
	ROWS_TYPE ( lathe::stays, stays, .role = type_role::TAG ),
	ROWS_TYPE ( lathe::still, still ),
	ROWS_TYPE ( lathe::earth_place, earth_place ),
	ROWS_TYPE ( lathe::unseen, unseen, .replicated = true ),
	ROWS_TYPE ( lathe::cutscene, cutscene ),
	ROWS_TYPE ( lathe::cut_part, cut_part ),
	ROWS_TYPE ( lathe::path_3d, path_3d ),
	ROWS_TYPE ( lathe::scatter_3d, scatter_3d ),
	ROWS_TYPE ( lathe::snap_3d, snap_3d ),
	ROWS_TYPE ( lathe::blockout_3d, blockout_3d ),
	ROWS_TYPE ( lathe::text_3d, text_3d ),
	ROWS_TYPE ( lathe::overhead_3d, overhead_3d ),
	ROWS_TYPE ( lathe::rows_3d, rows_3d ),
	ROWS_TYPE ( lathe::push_3d, push_3d ),
	ROWS_TYPE ( lathe::block_3d, block_3d ),
	ROWS_TYPE ( lathe::scene_region, scene_region ),
	ROWS_TYPE ( lathe::scene_visitor, scene_visitor, .role = type_role::TAG ),
	ROWS_TYPE ( lathe::built, built ),
	ROWS_TYPE ( lathe::built_gone, built_gone ),
	ROWS_TYPE ( lathe::nested_scene, nested_scene ),
	ROWS_TYPE ( lathe::scene_note, scene_note ),
	ROWS_TYPE ( lathe::cursor, cursor, .role = type_role::RESOURCE, .clock = type_clock::FRAME ),
	ROWS_TYPE ( lathe::lay_2d, lay_2d, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::tile_object_2d, tile_object_2d ),
	ROWS_TYPE ( lathe::follow_2d, follow_2d ),
	ROWS_TYPE ( lathe::room_2d, room_2d ),
	ROWS_TYPE ( lathe::gather_2d, gather_2d ),
	ROWS_TYPE ( lathe::gathered_2d, gathered_2d ),
	ROWS_TYPE ( lathe::parallax_2d, parallax_2d ),
	ROWS_TYPE ( lathe::shot, shot ),
	ROWS_TYPE ( lathe::parting, parting ),
	ROWS_TYPE ( lathe::shake, shake ),
	ROWS_TYPE ( lathe::kick, kick ),
	ROWS_TYPE ( lathe::jolt, jolt, .role = type_role::EVENT ),
	ROWS_TYPE ( lathe::glow_2d, glow_2d ),
	ROWS_TYPE ( lathe::flood_2d, flood_2d ),
	ROWS_TYPE ( lathe::grains_2d, grains_2d, .clock = type_clock::TICK ),
	ROWS_TYPE ( lathe::pour_2d, pour_2d, .role = type_role::EVENT, .clock = type_clock::TICK ),
	ROWS_TYPE ( lathe::order_2d, order_2d ),
	ROWS_TYPE ( lathe::stretch_2d, stretch_2d ),
	ROWS_TYPE ( lathe::stencil_2d, stencil_2d ),
	ROWS_TYPE ( lathe::cut_2d, cut_2d ),
	ROWS_TYPE ( lathe::material_2d, material_2d ),
	ROWS_TYPE ( lathe::morph_2d, morph_2d ),
	ROWS_TYPE ( lathe::shadow_2d, shadow_2d ),
	ROWS_TYPE ( own_beside, beside, .role = type_role::RESOURCE, .inner = true ),
	ROWS_TYPE ( own_scene_made, scene_made, .inner = true )

};

constinit const int32_t world::listing_count = static_cast < int32_t > ( sizeof ( listing_rows ) / sizeof ( type_row ) );

static_assert ( TYPES_COLLIDER_3D_SIZE == sizeof ( lathe::collider_3d ), "the size of collider_3d" );
static_assert ( TYPES_COLLIDER_2D_SIZE == sizeof ( lathe::collider_2d ), "the size of collider_2d" );
static_assert ( TYPES_COLLISION_3D_SIZE == sizeof ( lathe::collision_3d ), "the size of collision_3d" );
static_assert ( TYPES_COLLISION_2D_SIZE == sizeof ( lathe::collision_2d ), "the size of collision_2d" );
static_assert ( TYPES_PHYSICS_SETTINGS_SIZE == sizeof ( lathe::physics_settings ), "the size of physics_settings" );
static_assert ( TYPES_GRADIENT_SIZE == sizeof ( lathe::gradient ), "the size of gradient" );
static_assert ( TYPES_CURVE_SIZE == sizeof ( lathe::curve ), "the size of curve" );
static_assert ( TYPES_TILE_MAP_2D_SIZE == sizeof ( lathe::tile_map_2d ), "the size of tile_map_2d" );
static_assert ( TYPES_LAY_2D_SIZE == sizeof ( lathe::lay_2d ), "the size of lay_2d" );
static_assert ( TYPES_ANIMATION_EVENT_2D_SIZE == sizeof ( lathe::animation_event_2d ), "the size of animation_event_2d" );
static_assert ( TYPES_SKELETON_3D_SIZE == sizeof ( lathe::skeleton_3d ), "the size of skeleton_3d" );
static_assert ( TYPES_ANIMATION_EVENT_3D_SIZE == sizeof ( lathe::animation_event_3d ), "the size of animation_event_3d" );
static_assert ( TYPES_HIT_3D_SIZE == sizeof ( lathe::hit_3d ), "the size of hit_3d" );
static_assert ( TYPES_NET_ENTITY_SIZE == sizeof ( lathe::net_entity ), "the size of net_entity" );
static_assert ( TYPES_NET_INPUT_SIZE == sizeof ( lathe::net_input ), "the size of net_input" );
static_assert ( TYPES_NETWORK_SIZE == sizeof ( lathe::network ), "the size of network" );
static_assert ( TYPES_NET_PEER_SIZE == sizeof ( lathe::net_peer ), "the size of net_peer" );
static_assert ( TYPES_GUESS_ANSWER_SIZE == sizeof ( lathe::guess_answer ), "the size of guess_answer" );
static_assert ( TYPES_NET_SIGHT_SIZE == sizeof ( lathe::net_sight ), "the size of net_sight" );
static_assert ( TYPES_NET_WALL_SIZE == sizeof ( lathe::net_wall ), "the size of net_wall" );
static_assert ( TYPES_NET_LENT_SIZE == sizeof ( lathe::net_lent ), "the size of net_lent" );
static_assert ( TYPES_NET_AWAY_SIZE == sizeof ( lathe::net_away ), "the size of net_away" );
static_assert ( TYPES_NET_ODD_SIZE == sizeof ( lathe::net_odd ), "the size of net_odd" );
static_assert ( TYPES_FLATTEN_3D_SIZE == sizeof ( lathe::flatten_3d ), "the size of flatten_3d" );
static_assert ( TYPES_HANDOVER_2D_SIZE == sizeof ( lathe::handover_2d ), "the size of handover_2d" );
static_assert ( TYPES_FLAT_3D_SIZE == sizeof ( lathe::flat_3d ), "the size of flat_3d" );
static_assert ( TYPES_DEPTH_3D_SIZE == sizeof ( lathe::depth_3d ), "the size of depth_3d" );

static_assert ( TYPES_SOUND_3D_BUS == __builtin_offsetof ( lathe::sound_3d, bus ), "the place of sound_3d.bus" );
static_assert ( TYPES_SOUND_3D_LEVELS == __builtin_offsetof ( lathe::sound_3d, levels ), "the place of sound_3d.levels" );
static_assert ( TYPES_PARTICLES_OVER_LIFE == __builtin_offsetof ( lathe::particles_3d, color_over_life ), "the place of particles_3d.color_over_life" );
static_assert ( TYPES_GRADIENT_COLORS == __builtin_offsetof ( lathe::gradient, colors ), "the place of gradient.colors" );
static_assert ( TYPES_SKELETON_3D_JOINTS == __builtin_offsetof ( lathe::skeleton_3d, joints ), "the place of skeleton_3d.joints" );
static_assert ( TYPES_SKELETON_3D_MOVED == __builtin_offsetof ( lathe::skeleton_3d, moved ), "the place of skeleton_3d.moved" );
static_assert ( TYPES_ANIMATOR_3D_STATE == __builtin_offsetof ( lathe::animator_3d, state ), "the place of animator_3d.state" );
static_assert ( TYPES_IK_3D_ORDER == __builtin_offsetof ( lathe::ik_3d, order ), "the place of ik_3d.order" );
static_assert ( TYPES_LEGS_3D_STATE == __builtin_offsetof ( lathe::legs_3d, state ), "the place of legs_3d.state" );
static_assert ( TYPES_TIE_3D_ORDER == __builtin_offsetof ( lathe::tie_3d, order ), "the place of tie_3d.order" );
static_assert ( TYPES_SWAY_3D_ORDER == __builtin_offsetof ( lathe::sway_3d, order ), "the place of sway_3d.order" );
static_assert ( TYPES_SWAY_3D_STATE == __builtin_offsetof ( lathe::sway_3d, state ), "the place of sway_3d.state" );

static_assert ( TYPES_LIGHT_SUN == lathe::LIGHT_3D_SUN, "the value of LIGHT_3D_SUN" );
static_assert ( TYPES_LIGHT_POINT == lathe::LIGHT_3D_POINT, "the value of LIGHT_3D_POINT" );
static_assert ( TYPES_LIGHT_SPOT == lathe::LIGHT_3D_SPOT, "the value of LIGHT_3D_SPOT" );
static_assert ( TYPES_LIGHT_AREA == lathe::LIGHT_3D_AREA, "the value of LIGHT_3D_AREA" );
static_assert ( TYPES_BODY_DYNAMIC == lathe::BODY_DYNAMIC, "the value of BODY_DYNAMIC" );
static_assert ( TYPES_BODY_KINEMATIC == lathe::BODY_KINEMATIC, "the value of BODY_KINEMATIC" );
static_assert ( TYPES_BODY_STATIC == lathe::BODY_STATIC, "the value of BODY_STATIC" );
static_assert ( TYPES_COLLIDER_BOX == lathe::COLLIDER_BOX, "the value of COLLIDER_BOX" );
static_assert ( TYPES_COLLIDER_SPHERE == lathe::COLLIDER_SPHERE, "the value of COLLIDER_SPHERE" );
static_assert ( TYPES_COLLIDER_CAPSULE == lathe::COLLIDER_CAPSULE, "the value of COLLIDER_CAPSULE" );
static_assert ( TYPES_COLLIDER_CYLINDER == lathe::COLLIDER_CYLINDER, "the value of COLLIDER_CYLINDER" );
static_assert ( TYPES_COLLIDER_CONE == lathe::COLLIDER_CONE, "the value of COLLIDER_CONE" );
static_assert ( TYPES_PARTICLES_ALPHA == lathe::PARTICLES_3D_ALPHA, "the value of PARTICLES_3D_ALPHA" );
static_assert ( TYPES_PARTICLES_ADD == lathe::PARTICLES_3D_ADD, "the value of PARTICLES_3D_ADD" );
static_assert ( TYPES_LIGHT_2D_POINT == lathe::LIGHT_2D_POINT, "the value of LIGHT_2D_POINT" );
static_assert ( TYPES_LIGHT_2D_GLOBAL == lathe::LIGHT_2D_GLOBAL, "the value of LIGHT_2D_GLOBAL" );
static_assert ( TYPES_SPRITE_FLAT == lathe::SPRITE_3D_FLAT, "the value of SPRITE_3D_FLAT" );
static_assert ( TYPES_SPRITE_CAMERA == lathe::SPRITE_3D_CAMERA, "the value of SPRITE_3D_CAMERA" );
static_assert ( TYPES_SPRITE_UPRIGHT == lathe::SPRITE_3D_UPRIGHT, "the value of SPRITE_3D_UPRIGHT" );
static_assert ( TYPES_NAV_FROM_CHILDREN == lathe::NAV_MESH_3D_CHILDREN, "the value of NAV_MESH_3D_CHILDREN" );
static_assert ( TYPES_NAV_FROM_STILL == lathe::NAV_MESH_3D_STILL, "the value of NAV_MESH_3D_STILL" );
static_assert ( TYPES_IK_TWO_BONE == lathe::IK_2D_TWO_BONE, "the value of IK_2D_TWO_BONE" );
static_assert ( TYPES_IK_CCD == lathe::IK_2D_CCD, "the value of IK_2D_CCD" );
static_assert ( TYPES_NET_OFFLINE == lathe::NETWORK_OFFLINE, "the value of NETWORK_OFFLINE" );
static_assert ( TYPES_NET_SERVER == lathe::NETWORK_SERVER, "the value of NETWORK_SERVER" );
static_assert ( TYPES_NET_CLIENT == lathe::NETWORK_CLIENT, "the value of NETWORK_CLIENT" );