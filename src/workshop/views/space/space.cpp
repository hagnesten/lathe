#include "workshop/views/sketches/sketches.h"
#include "workshop/views/space/space.h"
#include "world/cells/cells.h"
#include "gpu/formats/formats.h"
#include "graphics/baked/dotting/dotting.h"
#include "match/hosted/hosted.h"
#include "match/joined/joined.h"
#include "play/sketch_looks/sketch_looks.h"
#include "play/doll_lines/doll_lines.h"
#include "play/joint_lines/joint_lines.h"
#include "play/break_looks/break_looks.h"
#include "play/carve_looks/carve_looks.h"
#include "play/ground_looks/ground_looks.h"
#include "play/drape_looks/drape_looks.h"
#include "play/draping/draping.h"
#include "play/pour_looks/pour_looks.h"
#include "play/rope_looks/rope_looks.h"
#include "play/region_lines/region_lines.h"
#include "play/rowing/rowing.h"
#include "play/zone_lines/zone_lines.h"
#include "play/reach_lines/reach_lines.h"
#include "play/enclosure_lines/enclosure_lines.h"
#include "play/vehicle_lines/vehicle_lines.h"
#include "play/surface_lines/surface_lines.h"
#include "play/moving_lines/moving_lines.h"
#include "play/take_lines/take_lines.h"
#include "workshop/browsing/browsing.h"
#include "workshop/choosing/choosing.h"
#include "workshop/views/notes/notes.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/grips/grips.h"
#include "workshop/views/doll/doll.h"
#include "workshop/views/chopping/chopping.h"
#include "workshop/views/hollowing/hollowing.h"
#include "workshop/views/landscaping/landscaping.h"
#include "workshop/views/paving/paving.h"
#include "workshop/plugging/plugging.h"
#include "workshop/views/game/game.h"
#include "workshop/playing/playing.h"
#include "workshop/views/blocking/blocking.h"
#include "workshop/views/plugging/plugging.h"
#include "workshop/views/stepping/stepping.h"
#include "workshop/views/physics/physics.h"
#include "workshop/views/aiming/aiming.h"
#include "workshop/views/measure/measure.h"
#include "play/pixeling/pixeling.h"
#include "workshop/views/palette/palette.h"
#include "workshop/views/pouring/pouring.h"
#include "workshop/views/molding/molding.h"
#include "workshop/views/webbing/webbing.h"
#include "workshop/views/weights/weights.h"
#include "workshop/naming/naming.h"
#include "workshop/resting/resting.h"
#include "workshop/wayfinding/wayfinding.h"
#include "workshop/overlaying/overlaying.h"
#include "workshop/figures/figures.h"
#include "workshop/revealing/revealing.h"
#include "play/trailing/trailing.h"
#include "play/paneling/paneling.h"
#include "play/plotting/plotting.h"
#include "play/cording/cording.h"
#include "play/livening/livening.h"
#include "play/heavens/heavens.h"
#include "play/decals/decals.h"
#include "play/splats/splats.h"
#include "play/drawing/drawing.h"
#include "play/charting/charting.h"
#include "play/singling/singling.h"
#include "play/sloshing/sloshing.h"
#include "play/solids/solids.h"
#include "play/bodies/bodies.h"
#include "play/flattening/flatten/flatten.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"

bool workshop::views_space_wanted ( const world::world& in, uint32_t scene ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		bool solid = false;

		if ( one.valid ( ) && world::scene_within ( in, one, scene ) && views_space_counts ( in, one, solid ) )
			return true;

	}

	return false;

}

bool workshop::views_space_counts ( const world::world& in, world::entity one, bool& solid ) {

	solid = ( in.types.mesh_3d >= 0 && world::world_has ( in, one, in.types.mesh_3d ) ) || ( in.types.model_3d >= 0 && world::world_has ( in, one, in.types.model_3d ) ) || ( in.types.voxels_3d >= 0 && world::world_has ( in, one, in.types.voxels_3d ) ) || ( in.types.block_3d >= 0 && world::world_has ( in, one, in.types.block_3d ) ) || views_landscaping_shown ( in, one );

	const int32_t kinds [ 24 ] = { in.types.interface_panel, in.types.snap_3d, in.types.light_grid_3d, in.types.line_3d, in.types.splats_3d, in.types.flat_mirror_3d, in.types.camera_3d, in.types.light_3d, in.types.wind_3d, in.types.fog_3d, in.types.mist_3d, in.types.surround_3d, in.types.cloud_3d, in.types.decal_3d, in.types.zone_3d, in.types.collider_3d, in.types.joint_3d, in.types.rope_3d, in.types.soft_pin_3d, in.types.drops_3d, in.types.liquid_spout_3d, in.types.liquid_meter_3d, in.types.vehicle_wheel, in.types.force_zone_3d };

	for ( int32_t kind : kinds )
		if ( world::world_has ( in, one, kind ) )
			return true;

	bool placed = world::world_has ( in, one, in.types.position ) && ( world::world_has ( in, one, in.types.enclosure ) || world::world_has ( in, one, in.types.walker ) || world::world_has ( in, one, in.types.thrown ) );

	return solid || placed || play::draping_soft ( in, one );

}

const workshop::scan_seen* workshop::views_space_scan ( const shell& made, const world::world& in, world::entity one ) {

	lathe::splats_3d splats;

	if ( !world::cells_read ( in, one, in.types.splats_3d, splats ) )
		return nullptr;

	stock::name file ( world::cells_text ( in, splats.file ) );

	for ( const scan_seen& seen : made.scans )
		if ( seen.file == file )
			return &seen;

	return nullptr;

}

world::placed_transform workshop::views_space_body ( shell& made, const world::world& in, world::entity one ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	const scan_seen* scan = views_space_scan ( made, in, one );

	if ( scan ) {

		double center [ 3 ] = { };

		latching_place ( placed, ( scan->low + scan->high ) * 0.5f, center );
		placed.position = { center [ 0 ], center [ 1 ], center [ 2 ] };
		placed.scale = placed.scale * ( scan->high - scan->low );

		return placed;

	}

	if ( play::paneling_box ( in, one, placed ) || views_hollowing_box ( in, one, placed ) || views_landscaping_box ( in, one, placed ) || figures_box ( in, one, placed ) || !world::world_has ( in, one, in.types.model_3d ) )
		return placed;

	const latch_mesh* mesh = latching_mesh ( made.latches, in, one );

	if ( !mesh )
		return placed;

	double middle [ 3 ] = { };

	latching_place ( placed, ( mesh->low + mesh->high ) * 0.5f, middle );
	placed.position = { middle [ 0 ], middle [ 1 ], middle [ 2 ] };
	placed.scale = placed.scale * ( mesh->high - mesh->low );

	return placed;

}

bool workshop::views_space_hit_faces ( shell& made, const world::world& in, world::entity one, const double* from, const float* toward, float& distance ) {

	const latch_mesh* mesh = latching_mesh ( made.latches, in, one );
	world::placed_transform placed = play::drawing_place ( in, one );

	if ( !mesh || placed.scale.x == 0.0f || placed.scale.y == 0.0f || placed.scale.z == 0.0f )
		return false;

	stock::quaternion back = stock::conjugate ( placed.rotation );
	stock::vector3 start = stock::rotate ( back, { static_cast < float > ( from [ 0 ] - placed.position.x ), static_cast < float > ( from [ 1 ] - placed.position.y ), static_cast < float > ( from [ 2 ] - placed.position.z ) } );
	stock::vector3 way = stock::rotate ( back, { toward [ 0 ], toward [ 1 ], toward [ 2 ] } );
	stock::vector3 normal;

	start = { start.x / placed.scale.x, start.y / placed.scale.y, start.z / placed.scale.z };
	way = { way.x / placed.scale.x, way.y / placed.scale.y, way.z / placed.scale.z };
	distance = LATCHING_FAR;

	return latching_strike ( *mesh, start, way, distance, normal );

}

void workshop::views_space_outline ( stock::list < graphics::mesh_line >& out, const double* eye, const stock::list < stock::vector3d >& outline, const float* color ) {

	for ( int32_t i = 0; i + 1 < outline.count ( ); i += 2 ) {

		const double from [ 3 ] = { outline [ i ].x, outline [ i ].y, outline [ i ].z };
		const double to [ 3 ] = { outline [ i + 1 ].x, outline [ i + 1 ].y, outline [ i + 1 ].z };

		views_space_line ( out, eye, from, to, color );

	}

}

void workshop::views_space_collider ( world::world& in, world::entity one, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float solid [ 4 ] = { 0.36f, 0.86f, 0.46f, 0.95f };
	const float flat [ 4 ] = { 0.98f, 0.72f, 0.26f, 0.95f };
	const float acting [ 4 ] = { 0.36f, 0.74f, 0.98f, 0.95f };
	stock::list < stock::vector3d > outline;

	auto draw = [ & ] ( bool found, const float* color ) {

		if ( found )
			views_space_outline ( out, eye, outline, color );

	};

	draw ( play::bodies_collider_lines ( in, one, outline ), solid );
	draw ( play::flatten_lines ( in, one, outline ), flat );
	draw ( play::joint_lines ( in, one, false, outline ), acting );
	draw ( play::zone_lines ( in, one, false, outline ), acting );
	draw ( play::reach_lines ( in, one, false, outline ), acting );
	draw ( play::region_lines ( in, one, false, outline ), acting );
	draw ( play::overhead_lines ( in, one, outline ), acting );
	draw ( play::push_lines ( in, one, outline ), acting );
	draw ( play::enclosure_lines ( in, one, false, outline ), acting );
	draw ( play::surface_lines ( in, one, false, outline ), acting );
	draw ( play::rope_looks_lines ( in, one, false, outline ), solid );
	draw ( play::cording_lines ( in, one, outline ), acting );
	draw ( play::drape_looks_lines ( in, one, outline ), solid );
	draw ( play::pour_looks_lines ( in, one, outline ), acting );
	draw ( play::break_looks_lines ( in, one, outline ), acting );
	draw ( play::carve_looks_lines ( in, one, outline ), acting );
	draw ( play::vehicle_lines ( in, one, outline ), acting );
	draw ( play::moving_lines ( in, one, outline ), solid );
	draw ( play::take_lines ( in, one, outline ), acting );

}

void workshop::views_space_apart ( const network_play& network, const world::world& in, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float wrong [ 4 ] = { 0.98f, 0.42f, 0.32f, 0.95f };
	stock::list < stock::vector3d > outline;

	for ( const match::joined* guest : network.guests )
		if ( network.running && guest->session.in == &in && net::mending_lines ( guest->session, outline ) )
			views_space_outline ( out, eye, outline, wrong );

}

void workshop::views_space_eye ( const scene_orbit& orbit, double* eye ) {

	double flat = stock::cos ( orbit.pitch );

	eye [ 0 ] = orbit.pivot [ 0 ] + orbit.distance * stock::sin ( orbit.yaw ) * flat;
	eye [ 1 ] = orbit.pivot [ 1 ] + orbit.distance * stock::sin ( orbit.pitch );
	eye [ 2 ] = orbit.pivot [ 2 ] + orbit.distance * stock::cos ( orbit.yaw ) * flat;

}

void workshop::views_space_matrix ( const scene_orbit& orbit, float aspect, float* view_projection ) {

	double eye [ 3 ] = { };

	views_space_eye ( orbit, eye );

	stock::vector3 target = { static_cast < float > ( orbit.pivot [ 0 ] - eye [ 0 ] ), static_cast < float > ( orbit.pivot [ 1 ] - eye [ 1 ] ), static_cast < float > ( orbit.pivot [ 2 ] - eye [ 2 ] ) };
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 0.0f }, target, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( SPACE_FIELD_Y * stock::pi_float / 180.0f, aspect > 0.0f ? aspect : 1.0f, SPACE_NEAR, SPACE_FAR );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( view_projection, &both, 64 );

}

void workshop::views_space_ray ( const scene_orbit& orbit, float x, float y, float width, float height, float px, float py, double* from, float* toward ) {

	views_space_eye ( orbit, from );

	stock::vector3 forward = stock::normalize ( stock::vector3 { static_cast < float > ( orbit.pivot [ 0 ] - from [ 0 ] ), static_cast < float > ( orbit.pivot [ 1 ] - from [ 1 ] ), static_cast < float > ( orbit.pivot [ 2 ] - from [ 2 ] ) } );
	stock::vector3 right = stock::normalize ( stock::cross ( forward, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3 above = stock::cross ( right, forward );
	float half_y = stock::tan ( SPACE_FIELD_Y * stock::pi_float / 360.0f );
	float half_x = half_y * ( height > 0.0f ? width / height : 1.0f );
	float across = width > 0.0f ? ( px - x ) / width * 2.0f - 1.0f : 0.0f;
	float up = height > 0.0f ? 1.0f - ( py - y ) / height * 2.0f : 0.0f;
	stock::vector3 way = stock::normalize ( forward + right * ( across * half_x ) + above * ( up * half_y ) );

	toward [ 0 ] = way.x;
	toward [ 1 ] = way.y;
	toward [ 2 ] = way.z;

}

bool workshop::views_space_hit_box ( const world::placed_transform& placed, float size, const double* from, const float* toward, float& distance ) {

	stock::quaternion back = stock::conjugate ( placed.rotation );
	stock::vector3 offset = { static_cast < float > ( from [ 0 ] - placed.position.x ), static_cast < float > ( from [ 1 ] - placed.position.y ), static_cast < float > ( from [ 2 ] - placed.position.z ) };
	stock::vector3 start = stock::rotate ( back, offset );
	stock::vector3 way = stock::rotate ( back, { toward [ 0 ], toward [ 1 ], toward [ 2 ] } );
	float origin [ 3 ] = { start.x, start.y, start.z };
	float step [ 3 ] = { way.x, way.y, way.z };
	float scale [ 3 ] = { placed.scale.x, placed.scale.y, placed.scale.z };
	float nearest = -SPACE_HIT_FAR;
	float farthest = SPACE_HIT_FAR;

	for ( int32_t a = 0; a < 3; a++ ) {

		float half = size > 0.0f ? size * 0.5f : stock::max ( stock::abs ( scale [ a ] ) * 0.5f, 0.05f );

		if ( stock::abs ( step [ a ] ) < 1.0e-8f ) {

			if ( stock::abs ( origin [ a ] ) > half )
				return false;

			continue;

		}

		float one = ( -half - origin [ a ] ) / step [ a ];
		float two = ( half - origin [ a ] ) / step [ a ];

		nearest = stock::max ( nearest, stock::min ( one, two ) );
		farthest = stock::min ( farthest, stock::max ( one, two ) );

	}

	if ( farthest < stock::max ( nearest, 0.0f ) )
		return false;

	distance = nearest > 0.0f ? nearest : farthest;

	return true;

}

uint64_t workshop::views_space_pick ( shell& made, const world::world& in, const double* from, const float* toward, float& distance ) {

	uint64_t best = 0;
	uint64_t scan_best = 0;
	float scan_distance = SPACE_HIT_FAR;

	distance = SPACE_HIT_FAR;

	if ( !made.doc )
		return 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		bool solid = false;
		float hit = 0.0f;

		if ( !one.valid ( ) || !journal_holds ( *made.doc, world::scene_of ( in, one ) ) || views_blocking_made ( in, one ) || !views_space_counts ( in, one, solid ) || !hiding_pickable ( made.hiding, in, one ) )
			continue;

		if ( !views_space_hit_box ( views_space_body ( made, in, one ), solid ? 0.0f : SPACE_GIZMO * 2.0f, from, toward, hit ) || !views_hollowing_met ( in, one, from, toward, hit ) || !views_landscaping_met ( in, one, from, toward, hit ) )
			continue;

		const int32_t moving [ 4 ] = { in.types.animation_3d, in.types.skeleton_3d, in.types.animator_3d, in.types.morph_3d };
		bool still = world::world_has ( in, one, in.types.model_3d );

		for ( int32_t type : moving )
			still = still && !( type >= 0 && world::world_has ( in, one, type ) );

		if ( still && latching_mesh ( made.latches, in, one ) && !views_space_hit_faces ( made, in, one, from, toward, hit ) )
			continue;

		if ( views_space_scan ( made, in, one ) ) {

			if ( hit < scan_distance ) {

				scan_distance = hit;
				scan_best = world::scene_key ( in, one );

			}

			continue;

		}

		if ( hit < distance ) {

			distance = hit;
			best = world::scene_key ( in, one );

		}

	}

	if ( best == 0 && scan_best != 0 ) {

		distance = scan_distance;

		return scan_best;

	}

	return best;

}

void workshop::views_space_line ( stock::list < graphics::mesh_line >& out, const double* eye, const double* from, const double* to, const float* color ) {

	graphics::mesh_line made;

	for ( int32_t i = 0; i < 3; i++ ) {

		made.from [ i ] = static_cast < float > ( from [ i ] - eye [ i ] );
		made.to [ i ] = static_cast < float > ( to [ i ] - eye [ i ] );

	}

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	out.push ( made );

}

double workshop::views_space_grid_along ( const view_grid& grid, const double* point, stock::vector3 axis ) {

	return ( point [ 0 ] - grid.at [ 0 ] ) * static_cast < double > ( axis.x ) + ( point [ 1 ] - grid.at [ 1 ] ) * static_cast < double > ( axis.y ) + ( point [ 2 ] - grid.at [ 2 ] ) * static_cast < double > ( axis.z );

}

void workshop::views_space_grid ( const double* eye, bool dark, bool axes, const view_grid& grid, stock::list < graphics::mesh_line >& out ) {

	const float minor [ 4 ] = { dark ? 0.6f : 0.2f, dark ? 0.62f : 0.22f, dark ? 0.66f : 0.26f, dark ? 0.07f : 0.27f };
	const float major [ 4 ] = { dark ? 0.6f : 0.2f, dark ? 0.62f : 0.22f, dark ? 0.66f : 0.26f, dark ? 0.19f : 0.52f };
	const float x_axis [ 4 ] = { 0.86f, 0.32f, 0.3f, 0.8f };
	const float z_axis [ 4 ] = { 0.3f, 0.52f, 0.92f, 0.8f };
	double reach = static_cast < double > ( SPACE_GRID_HALF );
	double lift = stock::max ( 0.002, stock::abs ( views_space_grid_along ( grid, eye, stock::rotate ( grid.turn, { 0.0f, 1.0f, 0.0f } ) ) ) * SPACE_GRID_LIFT );

	for ( int32_t i = -SPACE_GRID_HALF; i <= SPACE_GRID_HALF; i++ ) {

		double at = static_cast < double > ( i );
		double along_z [ 2 ] [ 3 ] = { { at, lift, -reach }, { at, lift, reach } };
		double along_x [ 2 ] [ 3 ] = { { -reach, lift, at }, { reach, lift, at } };
		const float* tone = i == 0 && axes ? nullptr : i % SPACE_GRID_MAJOR == 0 ? major : minor;

		for ( int32_t end = 0; end < 2; end++ ) {

			handling_offset ( grid.at, stock::rotate ( grid.turn, { static_cast < float > ( along_z [ end ] [ 0 ] ), static_cast < float > ( along_z [ end ] [ 1 ] ), static_cast < float > ( along_z [ end ] [ 2 ] ) } ), 1.0f, along_z [ end ] );
			handling_offset ( grid.at, stock::rotate ( grid.turn, { static_cast < float > ( along_x [ end ] [ 0 ] ), static_cast < float > ( along_x [ end ] [ 1 ] ), static_cast < float > ( along_x [ end ] [ 2 ] ) } ), 1.0f, along_x [ end ] );

		}

		views_space_line ( out, eye, along_z [ 0 ], along_z [ 1 ], tone ? tone : z_axis );
		views_space_line ( out, eye, along_x [ 0 ], along_x [ 1 ], tone ? tone : x_axis );

	}

}

void workshop::views_space_rings ( const stock::vector3d& center, float radius, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	for ( int32_t ring = 0; ring < 3; ring++ ) {

		for ( int32_t s = 0; s < SPACE_RING_STEPS; s++ ) {

			float a = static_cast < float > ( s ) / static_cast < float > ( SPACE_RING_STEPS ) * 2.0f * stock::pi_float;
			float b = static_cast < float > ( s + 1 ) / static_cast < float > ( SPACE_RING_STEPS ) * 2.0f * stock::pi_float;
			float ca = stock::cos ( a ) * radius;
			float sa = stock::sin ( a ) * radius;
			float cb = stock::cos ( b ) * radius;
			float sb = stock::sin ( b ) * radius;
			double from [ 3 ] = { center.x, center.y, center.z };
			double to [ 3 ] = { center.x, center.y, center.z };
			int32_t first = ring == 2 ? 1 : 0;
			int32_t second = ring == 0 ? 1 : 2;

			from [ first ] += ca;
			from [ second ] += sa;
			to [ first ] += cb;
			to [ second ] += sb;
			views_space_line ( out, eye, from, to, color );

		}

	}

}

void workshop::views_space_cone ( const world::placed_transform& placed, float range, float cone, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	float half = cone * 0.5f * stock::pi_float / 180.0f;
	float depth = range * stock::cos ( half );
	float wide = range * stock::sin ( half );
	double tip [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	double rim [ SPACE_RING_STEPS ] [ 3 ] = { };

	for ( int32_t s = 0; s < SPACE_RING_STEPS; s++ ) {

		float a = static_cast < float > ( s ) / static_cast < float > ( SPACE_RING_STEPS ) * 2.0f * stock::pi_float;
		stock::vector3 local = stock::rotate ( placed.rotation, { stock::cos ( a ) * wide, stock::sin ( a ) * wide, -depth } );

		rim [ s ] [ 0 ] = tip [ 0 ] + local.x;
		rim [ s ] [ 1 ] = tip [ 1 ] + local.y;
		rim [ s ] [ 2 ] = tip [ 2 ] + local.z;

	}

	for ( int32_t s = 0; s < SPACE_RING_STEPS; s++ ) {

		views_space_line ( out, eye, rim [ s ], rim [ ( s + 1 ) % SPACE_RING_STEPS ], color );

		if ( s % ( SPACE_RING_STEPS / 4 ) == 0 )
			views_space_line ( out, eye, tip, rim [ s ], color );

	}

}

void workshop::views_space_disc ( const world::placed_transform& placed, const lathe::vector2& size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	double last [ 3 ] = { };

	for ( int32_t i = 0; i <= SPACE_RING_STEPS; i++ ) {

		float turn = static_cast < float > ( i ) / static_cast < float > ( SPACE_RING_STEPS ) * 2.0f * stock::pi_float;
		stock::vector3 turned = stock::rotate ( placed.rotation, { size.x * placed.scale.x * 0.5f * stock::cos ( turn ), size.y * placed.scale.y * 0.5f * stock::sin ( turn ), 0.0f } );
		double next [ 3 ] = { placed.position.x + turned.x, placed.position.y + turned.y, placed.position.z + turned.z };

		if ( i > 0 )
			views_space_line ( out, eye, last, next, color );

		stock::bytes_copy ( last, next, sizeof ( last ) );

	}

}

void workshop::views_space_panel ( const world::placed_transform& placed, const lathe::vector2& size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	double corners [ 4 ] [ 3 ] = { };

	for ( int32_t i = 0; i < 4; i++ ) {

		stock::vector3 local = { size.x * placed.scale.x * ( i == 1 || i == 2 ? 0.5f : -0.5f ), size.y * placed.scale.y * ( i < 2 ? -0.5f : 0.5f ), 0.0f };
		stock::vector3 turned = stock::rotate ( placed.rotation, local );

		corners [ i ] [ 0 ] = placed.position.x + turned.x;
		corners [ i ] [ 1 ] = placed.position.y + turned.y;
		corners [ i ] [ 2 ] = placed.position.z + turned.z;

	}

	for ( int32_t i = 0; i < 4; i++ )
		views_space_line ( out, eye, corners [ i ], corners [ ( i + 1 ) % 4 ], color );

}

void workshop::views_space_dots ( const world::placed_transform& placed, const lathe::light_grid_3d& grid, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	const double none [ 3 ] = { };
	world::placed_transform box = placed;
	graphics::baked_grid made;

	made.place = placed.position;
	made.turned = placed.rotation;
	made.size = { stock::abs ( placed.scale.x * grid.size.x ), stock::abs ( placed.scale.y * grid.size.y ), stock::abs ( placed.scale.z * grid.size.z ) };
	box.scale = made.size;
	views_space_box ( box, 0.0f, eye, color, out );
	graphics::dotting_count ( made.size, grid.apart, made.count );

	int64_t points = graphics::dotting_points ( made );

	for ( int64_t i = 0; points <= SPACE_DOTS_MOST && i < points; i++ ) {

		made.place = stock::vector3d ( );

		stock::vector3 off = graphics::dotting_place ( made, none, i );

		for ( int32_t k = 0; k < 3; k++ ) {

			stock::vector3 way = graphics::dotting_way ( made, k ) * ( graphics::dotting_apart ( made, k ) * SPACE_DOT );
			const double from [ 3 ] = { placed.position.x + off.x - way.x, placed.position.y + off.y - way.y, placed.position.z + off.z - way.z };
			const double to [ 3 ] = { placed.position.x + off.x + way.x, placed.position.y + off.y + way.y, placed.position.z + off.z + way.z };

			views_space_line ( out, eye, from, to, color );

		}

	}

}

void workshop::views_space_box ( const world::placed_transform& placed, float size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	double corners [ 8 ] [ 3 ] = { };
	const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 }, { 4, 5 }, { 5, 7 }, { 7, 6 }, { 6, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };

	for ( int32_t c = 0; c < 8; c++ ) {

		float sign [ 3 ] = { ( c & 1 ) ? 0.5f : -0.5f, ( c & 2 ) ? 0.5f : -0.5f, ( c & 4 ) ? 0.5f : -0.5f };
		stock::vector3 local = { sign [ 0 ] * ( size > 0.0f ? size : placed.scale.x ), sign [ 1 ] * ( size > 0.0f ? size : placed.scale.y ), sign [ 2 ] * ( size > 0.0f ? size : placed.scale.z ) };
		stock::vector3 turned = stock::rotate ( placed.rotation, local );

		corners [ c ] [ 0 ] = placed.position.x + turned.x;
		corners [ c ] [ 1 ] = placed.position.y + turned.y;
		corners [ c ] [ 2 ] = placed.position.z + turned.z;

	}

	for ( int32_t e = 0; e < 12; e++ )
		views_space_line ( out, eye, corners [ edges [ e ] [ 0 ] ], corners [ edges [ e ] [ 1 ] ], color );

}

void workshop::views_space_camera ( const world::placed_transform& placed, const lathe::camera_3d& lens, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	const float signs [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
	bool flat = lens.height > 0.0f;
	float half = flat ? lens.height * 0.5f : SPACE_FRUSTUM * stock::tan ( stock::clamp ( lens.field_y, 1.0f, 170.0f ) * stock::pi_float / 360.0f );
	float wide = lens.view.z > 0.0f && lens.view.w > 0.0f ? SPACE_FRUSTUM_WIDE * lens.view.z / lens.view.w : SPACE_FRUSTUM_WIDE;
	double starts [ 4 ] [ 3 ];
	double ends [ 4 ] [ 3 ];

	for ( int32_t c = 0; c < 4; c++ ) {

		float across = ( signs [ c ] [ 0 ] + lens.shift.x * 2.0f ) * half * wide;
		float up = ( signs [ c ] [ 1 ] + lens.shift.y * 2.0f ) * half;
		stock::vector3 near = stock::rotate ( placed.rotation, { flat ? across : 0.0f, flat ? up : 0.0f, 0.0f } );
		stock::vector3 far = stock::rotate ( placed.rotation, { across, up, -SPACE_FRUSTUM } );

		starts [ c ] [ 0 ] = placed.position.x + near.x;
		starts [ c ] [ 1 ] = placed.position.y + near.y;
		starts [ c ] [ 2 ] = placed.position.z + near.z;
		ends [ c ] [ 0 ] = placed.position.x + far.x;
		ends [ c ] [ 1 ] = placed.position.y + far.y;
		ends [ c ] [ 2 ] = placed.position.z + far.z;

	}

	for ( int32_t c = 0; c < 4; c++ ) {

		views_space_line ( out, eye, starts [ c ], ends [ c ], color );
		views_space_line ( out, eye, ends [ c ], ends [ ( c + 1 ) % 4 ], color );

		if ( flat )
			views_space_line ( out, eye, starts [ c ], starts [ ( c + 1 ) % 4 ], color );

	}

}
void workshop::views_space_tube ( const world::placed_transform& placed, const lathe::vector2& size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	world::placed_transform turned = placed;

	views_space_panel ( turned, size, eye, color, out );
	turned.rotation = placed.rotation * stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } );
	views_space_panel ( turned, size, eye, color, out );

	for ( int32_t i = 0; i < 2; i++ ) {

		world::placed_transform end = placed;
		stock::vector3 away = stock::rotate ( placed.rotation, { size.x * placed.scale.x * ( i == 0 ? -0.5f : 0.5f ), 0.0f, 0.0f } );

		end.position = placed.position + stock::vector3d { away.x, away.y, away.z };
		end.rotation = placed.rotation * stock::rotation_between ( { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } );
		end.scale.x = placed.scale.y;
		views_space_disc ( end, { size.y, size.y }, eye, color, out );

	}

}

void workshop::views_space_gizmos ( const world::world& in, uint32_t scene, world::entity chosen, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !world::scene_within ( in, one, scene ) )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );
		lathe::camera_3d lens;

		if ( world::cells_read ( in, one, in.types.camera_3d, lens ) )
			views_space_camera ( placed, lens, eye, color, out );

		lathe::light_3d lamp;

		if ( world::cells_read ( in, one, in.types.light_3d, lamp ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			bool picked = chosen.valid ( ) && chosen == one;
			lathe::day_3d day;

			if ( lamp.kind == lathe::LIGHT_3D_SUN && world::cells_read ( in, one, in.types.day_3d, day ) )
				placed.rotation = stock::rotation_between ( { 0.0f, 0.0f, 1.0f }, play::heavens_seen ( day, play::drawing_seconds ( in, 0.0 ) ).sun );

			if ( lamp.kind == lathe::LIGHT_3D_POINT ) {

				views_space_rings ( placed.position, picked ? stock::max ( lamp.range, 0.0f ) : SPACE_LAMP_MARK, eye, color, out );

			} else if ( lamp.kind == lathe::LIGHT_3D_SPOT ) {

				views_space_cone ( placed, picked ? stock::max ( lamp.range, 0.0f ) : SPACE_SUN_ARROW, stock::clamp ( lamp.cone, 1.0f, 179.0f ), eye, color, out );

			} else if ( lamp.kind == lathe::LIGHT_3D_AREA && lamp.shape == lathe::LIGHT_3D_BALL ) {

				views_space_rings ( placed.position, stock::abs ( lamp.size.x * placed.scale.x ) * 0.5f, eye, color, out );

			} else if ( lamp.kind == lathe::LIGHT_3D_AREA && lamp.shape == lathe::LIGHT_3D_TUBE ) {

				views_space_tube ( placed, lamp.size, eye, color, out );

			} else {

				if ( lamp.kind == lathe::LIGHT_3D_AREA && lamp.shape == lathe::LIGHT_3D_DISC )
					views_space_disc ( placed, lamp.size, eye, color, out );
				else if ( lamp.kind == lathe::LIGHT_3D_AREA )
					views_space_panel ( placed, lamp.size, eye, color, out );

				views_space_way ( placed, eye, color, out );

			}

		}

		lathe::wind_3d wind;

		if ( world::cells_read ( in, one, in.types.wind_3d, wind ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			if ( wind.reach <= 0.0f || wind.outward < 1.0f )
				views_space_way ( placed, eye, color, out );

			if ( chosen.valid ( ) && chosen == one && wind.reach > 0.0f )
				views_space_rings ( placed.position, wind.reach, eye, color, out );

		}

		if ( ( in.types.fog_3d >= 0 && world::world_has ( in, one, in.types.fog_3d ) ) || ( in.types.cloud_3d >= 0 && world::world_has ( in, one, in.types.cloud_3d ) ) )
			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

		lathe::mist_3d mist;

		if ( world::cells_read ( in, one, in.types.mist_3d, mist ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			if ( chosen.valid ( ) && chosen == one ) {

				world::placed_transform box = placed;

				box.scale = { placed.scale.x * mist.size.x, placed.scale.y * mist.size.y, placed.scale.z * mist.size.z };
				views_space_box ( box, 0.0f, eye, color, out );

			}

		}

		lathe::surround_3d around;

		if ( world::cells_read ( in, one, in.types.surround_3d, around ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			if ( chosen.valid ( ) && chosen == one ) {

				world::placed_transform box = placed;

				box.scale = { placed.scale.x * around.size.x, placed.scale.y * around.size.y, placed.scale.z * around.size.z };
				views_space_box ( box, 0.0f, eye, color, out );

			}

		}

		lathe::light_grid_3d grid;

		if ( world::cells_read ( in, one, in.types.light_grid_3d, grid ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			if ( chosen.valid ( ) && chosen == one )
				views_space_dots ( placed, grid, eye, color, out );

		}

		lathe::flat_mirror_3d mirror;

		if ( world::cells_read ( in, one, in.types.flat_mirror_3d, mirror ) ) {

			views_space_panel ( placed, mirror.size, eye, color, out );
			views_space_way ( placed, eye, color, out );

		}

		lathe::zone_3d zone;

		if ( world::cells_read ( in, one, in.types.zone_3d, zone ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			if ( chosen.valid ( ) && chosen == one && zone.shape == lathe::ZONE_3D_BALL ) {

				views_space_rings ( placed.position, stock::abs ( zone.size.x * placed.scale.x ) * 0.5f, eye, color, out );

			} else if ( chosen.valid ( ) && chosen == one && zone.shape == lathe::ZONE_3D_BOX ) {

				world::placed_transform box = placed;

				box.scale = { placed.scale.x * zone.size.x, placed.scale.y * zone.size.y, placed.scale.z * zone.size.z };
				views_space_box ( box, 0.0f, eye, color, out );

			}

		}

		lathe::decal_3d decal;

		if ( world::cells_read ( in, one, in.types.decal_3d, decal ) ) {

			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

			if ( chosen.valid ( ) && chosen == one ) {

				placed.scale = { placed.scale.x * decal.size.x, placed.scale.y * decal.size.y, placed.scale.z * decal.size.z };
				views_space_box ( placed, 0.0f, eye, color, out );

			}

		}

	}

}

void workshop::views_space_way ( const world::placed_transform& placed, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	stock::vector3 way = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -SPACE_SUN_ARROW } );
	double at [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	double end [ 3 ] = { at [ 0 ] + way.x, at [ 1 ] + way.y, at [ 2 ] + way.z };

	views_space_line ( out, eye, at, end, color );

}

void workshop::views_space_frame ( shell& made ) {

	const world::world* in = shell_world ( made );

	made.scene.orbit = scene_orbit ( );
	made.scene.orbit.framed = true;

	if ( !in || !made.doc )
		return;

	double least [ 3 ] = { };
	double most [ 3 ] = { };

	if ( !views_space_spread ( made, *in, world::entity ( ), least, most ) )
		return;

	double size = 0.0;

	for ( int32_t a = 0; a < 3; a++ ) {

		made.scene.orbit.pivot [ a ] = ( least [ a ] + most [ a ] ) * 0.5;
		size = stock::max ( size, most [ a ] - least [ a ] );

	}

	made.scene.orbit.distance = stock::clamp ( static_cast < float > ( size * 1.6 ), SPACE_NEAREST * 4.0f, SPACE_FARTHEST );

}

bool workshop::views_space_spread ( shell& made, const world::world& in, world::entity under, double least [ 3 ], double most [ 3 ] ) {

	bool any = false;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		bool solid = false;

		if ( !one.valid ( ) || !journal_holds ( *made.doc, world::scene_of ( in, one ) ) || !views_space_counts ( in, one, solid ) || !( solid || views_space_scan ( made, in, one ) ) )
			continue;

		if ( under.valid ( ) && !world::hierarchy_descends ( in, one, under ) )
			continue;

		uint32_t shape = 0;
		bool shaped = world::world_has ( in, one, in.types.mesh_3d ) && !( in.types.model_3d >= 0 && world::world_has ( in, one, in.types.model_3d ) );

		if ( shaped )
			stock::bytes_copy ( &shape, world::world_read ( in, one, in.types.mesh_3d ), 4 );

		if ( shaped && shape == lathe::MESH_3D_PLANE )
			continue;

		world::placed_transform placed = views_space_body ( made, in, one );
		double reach = 0.5 * stock::max ( stock::max ( stock::abs ( placed.scale.x ), stock::abs ( placed.scale.y ) ), stock::abs ( placed.scale.z ) );
		double at [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };

		if ( reach > 25.0 )
			reach = 1.0;

		for ( int32_t a = 0; a < 3; a++ ) {

			least [ a ] = any ? stock::min ( least [ a ], at [ a ] - reach ) : at [ a ] - reach;
			most [ a ] = any ? stock::max ( most [ a ], at [ a ] + reach ) : at [ a ] + reach;

		}

		any = true;

	}

	return any;

}

void workshop::views_space_panels ( shell& made, graphics::canvas& paint, const double* eye ) {

	const code::module_host* host = made.play.playing ? &made.play.host : made.authoring_host;
	const world::world* in = shell_world ( made );
	code::live_screen screen;

	if ( !in || !made.doc || !host || in->types.interface_panel < 0 )
		return;

	screen.paint = &paint;
	screen.font = made.game_font ? made.game_font : made.font;
	screen.face = made.game_font && made.game_font != made.font ? GAME_FACE : SCREEN_FACE;
	playing_dress ( made.play.stage, made.at ? made.at->game : nullptr );
	play::paneling_show ( host->output, const_cast < world::world& > ( *in ), screen, made.play.stage, play::panel_ray ( ), { eye [ 0 ], eye [ 1 ], eye [ 2 ] }, false );

}

void workshop::views_space_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	world::world* in = shell_world ( made );
	graphics::scene_view& view = made.space_kept.view;
	double eye [ 3 ] = { };
	stock::list < stock::vector3d > outline;
	const float dark_sky [ 4 ] = { 0.15f, 0.155f, 0.165f, 1.0f };
	const float light_sky [ 4 ] = { 0.8f, 0.81f, 0.83f, 1.0f };
	const float doll [ 4 ] = { 0.36f, 0.86f, 0.46f, 0.45f };
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float gizmo [ 4 ] = { made.dark ? 0.78f : 0.25f, made.dark ? 0.8f : 0.27f, made.dark ? 0.84f : 0.3f, 0.9f };

	if ( width <= 0.0f || height <= 0.0f )
		return;

	graphics::canvas_scene_clear ( view );
	views_space_eye ( made.scene.orbit, eye );
	views_space_matrix ( made.scene.orbit, width / height, view.view_projection );
	view.post.smoothing = 1.0f;

	gpu::format_srgb_light ( made.dark ? dark_sky : light_sky, view.clear );

	if ( in && made.doc ) {

		world::world& open = const_cast < world::world& > ( *in );
		stock::vector3d origin = { eye [ 0 ], eye [ 1 ], eye [ 2 ] };
		world::entity chosen = made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );
		bool solid = false;
		bool fitting = false;
	bool outlined = false;
		chopping_edit parts;
		bool chopping = views_chopping_scene ( made, *in, parts );
		hiding_state hiding = made.hiding;

		if ( chopping )
			hiding.hidden.push ( parts.id );

		stock::vector3 ahead = { static_cast < float > ( made.scene.orbit.pivot [ 0 ] - eye [ 0 ] ), static_cast < float > ( made.scene.orbit.pivot [ 1 ] - eye [ 1 ] ), static_cast < float > ( made.scene.orbit.pivot [ 2 ] - eye [ 2 ] ) };

		open.shown = hiding.hidden.empty ( ) && hiding.hidden_layers.empty ( ) ? nullptr : hiding_shown;
		open.shown_given = &hiding;
		play::drawing_eye seat;

		play::drawing_find_eye ( open, seat );
		play::drawing_light ( open, origin, seat.photo, view.light );
		play::drawing_shared_gather ( open, view.shared );
		play::drawing_wind_read ( open, origin, view.wind );
		play::charting_view ( open, view );
		view.light.time = static_cast < float > ( play::drawing_seconds ( open, 0.0 ) );
		play::solids_gather ( open, made.space_kept.standing );
		view.standing = &made.space_kept.standing;
		play::drawing_into_pictures ( open, static_cast < double > ( view.light.time ), made.space_kept );

		for ( const graphics::scene_view& one : made.space_kept.pictures )
			graphics::canvas_scene ( paint, one, 0.0f, 0.0f, 0.0f, 0.0f );

		play::drawing_files_gather ( open, origin, LATHE_LAYERS_ALL, made.space_kept.models, view.items );
		play::sloshing_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::trailing_gather ( open, origin, LATHE_LAYERS_ALL, view.ribbons, view.items );
		play::plotting_gather ( open, origin, LATHE_LAYERS_ALL, play::drawing_game ( made.space_kept ), view.shaped, view.items );
		play::cording_gather ( open, origin, LATHE_LAYERS_ALL, play::drawing_game ( made.space_kept ), view.cords, view.items );
		play::drawing_apart ( play::drawing_game ( made.space_kept ), view );
		play::singling_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::rope_looks_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::drape_looks_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::pour_looks_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::break_looks_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::carve_looks_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::ground_looks_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::rowing_gather ( open, origin, LATHE_LAYERS_ALL, view.items );
		play::decals_gather ( open, origin, LATHE_LAYERS_ALL, view.decals );
		play::splats_gather ( open, origin, LATHE_LAYERS_ALL, view.splats );
		play::livening_gather ( open, view.living );
		play::livening_herds ( open, view.herds );
		play::drawing_sprites_gather ( open, origin, ahead, LATHE_LAYERS_ALL, view.items );
		play::drawing_particles_gather ( open, origin, ahead, static_cast < double > ( os::clock_now ( ) ) * 1e-9, LATHE_LAYERS_ALL, view.items );
		play::pixeling_gather ( open, origin, LATHE_LAYERS_ALL, view );
		open.shown = nullptr;
		open.shown_given = nullptr;
		views_space_gizmos ( *in, journal_span ( *made.doc ), chosen, eye, gizmo, view.lines );
		views_space_apart ( made.network, *in, eye, view.over_lines );

		if ( chopping ) {

			views_chopping_items ( made, *in, parts, origin, view.items );
			views_chopping_draw ( made, parts, eye, view.over_lines );

		} else if ( chosen.valid ( ) ) {

			stepping_edit stepped;
			int32_t before = view.over_lines.count ( );

			if ( !views_hollowing_scene ( made, *in ) && !views_landscaping_scene ( made, *in ) )
				views_space_collider ( *in, chosen, eye, view.over_lines );

			outlined = view.over_lines.count ( ) > before;

			if ( views_stepping_scene ( made, *in, stepped ) )
				views_stepping_draw ( made, *in, stepped, eye, view.over_lines );

			fitting = views_doll_draw ( made, *in, views_space_view ( made.scene.orbit, x, y, width, height ), view.over_lines );

			if ( !fitting && play::doll_lines ( *in, chosen, outline ) )
				views_space_outline ( view.over_lines, eye, outline, doll );

			figures_skeleton_lines ( *in, chosen, eye, accent, view.over_lines );
			wayfinding_overlay ( *in, chosen, eye, made.scene.orbit.distance, view.lines, view.over_lines );

		}

		views_physics_draw_solid ( made, open, eye, view.over_lines );

		if ( chosen.valid ( ) && !made.play.playing )
			views_plugging_lines ( *in, eye, view.over_lines );

		if ( made.play.playing )
			play::sketch_looks_solid ( made.play.sketches, play::sketch_part::EVERY, origin, view );

		if ( !chopping && chosen.valid ( ) && views_space_counts ( *in, chosen, solid ) ) {

			world::placed_transform placed = play::drawing_place ( *in, chosen );

			if ( solid || !outlined )
				views_space_box ( views_space_body ( made, *in, chosen ), solid || views_space_scan ( made, *in, chosen ) ? 0.0f : SPACE_GIZMO * 2.0f, eye, accent, view.lines );

			views_hollowing_draw ( made, *in, eye, accent, view.over_lines );
			views_landscaping_draw ( made, *in, eye, accent, view.over_lines );
			views_paving_lines ( made, *in, eye, accent, view.over_lines );
			views_blocking_lines ( made, *in, chosen, eye, view.over_lines );

			if ( !made.play.playing && !fitting && !views_hollowing_scene ( made, *in ) && !views_landscaping_scene ( made, *in ) ) {

				const float sun [ 3 ] = { -0.3f, -1.0f, -0.45f };

				for ( int32_t i = 0; i < 3; i++ ) {

					view.over_light.sun [ i ] = sun [ i ];
					view.over_light.sun_color [ i ] = 0.22f;
					view.over_light.ambient [ i ] = 1.0f;

				}

				views_paving_grips ( made, *in, views_space_view ( made.scene.orbit, x, y, width, height ), view.over_items );

				if ( made.scene.cornering || ( made.scene.handling.id && made.scene.handling.latched ) ) {

					handle_view seen = views_space_view ( made.scene.orbit, x, y, width, height );
					const double* corner = made.scene.cornering ? made.scene.corner : made.scene.handling.latch;
					float mark [ 4 ] = { };

					handling_color ( handle_part::ALL, handle_part::ALL, 1.0f, mark );
					handling_block ( eye, corner, stock::quaternion ( ), handling_arm ( seen, corner ) * SPACE_CORNER, mark, graphics::solid::CUBE, view.over_items );

				}

				if ( made.handles.tool == handle_tool::SIDES )
					handling_sides_draw ( views_space_view ( made.scene.orbit, x, y, width, height ), placed, views_space_sides ( made, *in, chosen ), made.scene.handling.id ? made.scene.handling.part : made.scene.hot, view.over_items );
				else
					handling_draw ( views_space_view ( made.scene.orbit, x, y, width, height ), made.handles.tool, made.handles.own, made.hiding.grid.turn, placed, made.scene.handling.id ? made.scene.handling.part : made.scene.hot, view.over_items, view.over_lines );

			}

		}

	}

	revealing_view ( made.scene_part, view );
	views_space_grid ( eye, made.dark, true, made.hiding.grid, view.lines );
	graphics::pictures_owner_begin ( paint.pictures, &made.play.films, false );
	graphics::canvas_scene ( paint, view, x, y, width, height );
	views_scene_preparing ( made, paint, x, y, width, height );
	views_space_panels ( made, paint, eye );
	graphics::pictures_owner_end ( paint.pictures );

	if ( in )
		views_grips_draw ( made, *in, views_space_view ( made.scene.orbit, x, y, width, height ), paint );

	if ( made.scene.handling.id && made.scene.handling.moved )
		views_scene_tag ( made, paint, views_space_amount ( made.scene.handling ).get ( ), made.ui.pointer.x + SPACE_TAG_GAP, made.ui.pointer.y - SPACE_TAG_GAP, x + width );

	if ( made.play.playing )
		views_sketches_solid ( made, eye, view.view_projection, paint, x, y, width, height );

	if ( in )
		views_notes_draw ( made, *in, paint, x, y, width, height );

	views_measure_draw ( made, paint, x, y, width, height );
	views_aiming_draw ( made, paint, x, y, width, height );
	views_chopping_blade ( made, paint );

	if ( made.profiling.overlay_scene )
		overlaying_draw ( made, paint, x + width - OVERLAYING_MARGIN, y + ( made.look.control_height + made.look.space * 2.0f ) * ( revealing_keyed ( made ) ? 2.0f : 1.0f ) );

}

void workshop::views_space ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !made.doc )
		return;

	if ( !made.scene.orbit.framed )
		views_space_frame ( made );

	if ( made.handles.frame ) {

		made.handles.frame = false;
		views_space_focus ( made, *in );

	}

	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool orbiting = ui.pointer.down && ui.pointer.alt && ( over || made.scene.orbiting ) && made.scene.handling.id == 0 && made.scene.lifting.id == 0;
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	if ( over && ui.pointer.wheel != 0.0f )
		made.scene.orbit.distance = stock::clamp ( made.scene.orbit.distance * static_cast < float > ( stock::pow ( static_cast < double > ( SPACE_ZOOM ), static_cast < double > ( ui.pointer.wheel ) ) ), SPACE_NEAREST, SPACE_FARTHEST );

	if ( ( ui.pointer.panning && ( over || made.scene.orbiting ) ) || orbiting ) {

		if ( made.scene.orbiting ) {

			float dx = px - made.scene.orbit_x;
			float dy = py - made.scene.orbit_y;

			if ( orbiting ) {

				made.scene.orbit.yaw -= dx * SPACE_TURN;
				made.scene.orbit.pitch = stock::clamp ( made.scene.orbit.pitch + dy * SPACE_TURN, -SPACE_PITCH_MOST, SPACE_PITCH_MOST );

			} else if ( ui.pointer.right ) {

				views_space_look ( made.scene.orbit, dx, dy );

			} else {

				views_space_pan ( made.scene.orbit, dx, dy, height );

			}

		}

		made.scene.orbiting = true;
		made.scene.orbit_x = px;
		made.scene.orbit_y = py;

	} else {

		made.scene.orbiting = false;

	}

	made.scene.flying = made.scene.orbiting && ui.pointer.panning && ui.pointer.right;

	if ( made.scene.flying )
		views_space_fly ( made, ui.pointer );

	made.scene.flew_at = ui.pointer.time;
	made.scene.over = over;
	made.scene.hot = handle_part::NONE;
	views_space_latches ( made );

	world::entity chosen = made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );
	doll_scene fitting;
	chopping_edit parts;
	bool solid = false;

	if ( over && !made.scene.orbiting && made.scene.handling.id == 0 && !made.play.playing && chosen.valid ( ) && views_space_counts ( *in, chosen, solid ) && !views_doll_scene ( made, *in, fitting ) && !views_chopping_scene ( made, *in, parts ) )
		made.scene.hot = made.handles.tool == handle_tool::SIDES ? handling_sides_hit ( views_space_view ( made.scene.orbit, x, y, width, height ), play::drawing_place ( *in, chosen ), views_space_sides ( made, *in, chosen ), px, py ) : handling_hit ( views_space_view ( made.scene.orbit, x, y, width, height ), made.handles.tool, made.handles.own, made.hiding.grid.turn, play::drawing_place ( *in, chosen ), px, py );

	made.scene.cornering = false;

	if ( over && !made.scene.orbiting && made.scene.handling.id == 0 && !made.play.playing && chosen.valid ( ) && made.handles.tool == handle_tool::MOVE && views_space_key ( ui.pointer, 'V' ) && !views_doll_scene ( made, *in, fitting ) && !views_chopping_scene ( made, *in, parts ) ) {

		latch_spot spot;
		float reach = LATCHING_GRAB;

		if ( latching_corner ( made.latches, *in, chosen, views_space_view ( made.scene.orbit, x, y, width, height ), px, py, reach, spot ) ) {

			made.scene.hot = handle_part::ALL;
			made.scene.cornering = true;
			stock::bytes_copy ( made.scene.corner, spot.at, sizeof ( spot.at ) );

		}

	}

	if ( views_aiming_space ( made, *in, views_space_view ( made.scene.orbit, x, y, width, height ), over ) || views_measure_space ( made, *in, views_space_view ( made.scene.orbit, x, y, width, height ), over ) ) {

		made.scene.hot = handle_part::NONE;
		made.scene.cornering = false;

		return;

	}

	bool brushing = views_hollowing_input ( made, views_space_view ( made.scene.orbit, x, y, width, height ), over ) || views_landscaping_input ( made, views_space_view ( made.scene.orbit, x, y, width, height ), over );

	if ( brushing || views_hollowing_scene ( made, *in ) || views_landscaping_scene ( made, *in ) ) {

		made.scene.hot = handle_part::NONE;
		made.scene.cornering = false;

	}

	if ( !brushing && views_paving_input ( made, views_space_view ( made.scene.orbit, x, y, width, height ), over ) ) {

		made.scene.hot = handle_part::NONE;
		made.scene.cornering = false;

		return;

	}

	if ( brushing )
		return;

	if ( !views_grips_move ( made, *in, views_space_view ( made.scene.orbit, x, y, width, height ), over ) )
		views_space_move ( made, *in, x, y, width, height );

}

workshop::handle_view workshop::views_space_view ( const scene_orbit& orbit, float x, float y, float width, float height ) {

	handle_view made;

	views_space_eye ( orbit, made.eye );
	views_space_matrix ( orbit, height > 0.0f ? width / height : 1.0f, made.view_projection );
	made.forward = stock::normalize ( stock::vector3 { static_cast < float > ( orbit.pivot [ 0 ] - made.eye [ 0 ] ), static_cast < float > ( orbit.pivot [ 1 ] - made.eye [ 1 ] ), static_cast < float > ( orbit.pivot [ 2 ] - made.eye [ 2 ] ) } );
	made.right = stock::normalize ( stock::cross ( made.forward, { 0.0f, 1.0f, 0.0f } ) );
	made.above = stock::cross ( made.right, made.forward );
	made.spread = stock::tan ( SPACE_FIELD_Y * stock::pi_float / 360.0f );
	made.x = x;
	made.y = y;
	made.width = width;
	made.height = height;

	return made;

}

void workshop::views_space_look ( scene_orbit& orbit, float dx, float dy ) {

	double eye [ 3 ] = { };

	views_space_eye ( orbit, eye );
	orbit.yaw -= dx * SPACE_TURN;
	orbit.pitch = stock::clamp ( orbit.pitch + dy * SPACE_TURN, -SPACE_PITCH_MOST, SPACE_PITCH_MOST );

	double flat = stock::cos ( orbit.pitch );

	orbit.pivot [ 0 ] = eye [ 0 ] - orbit.distance * stock::sin ( orbit.yaw ) * flat;
	orbit.pivot [ 1 ] = eye [ 1 ] - orbit.distance * stock::sin ( orbit.pitch );
	orbit.pivot [ 2 ] = eye [ 2 ] - orbit.distance * stock::cos ( orbit.yaw ) * flat;

}

void workshop::views_space_pan ( scene_orbit& orbit, float dx, float dy, float height ) {

	double eye [ 3 ] = { };

	views_space_eye ( orbit, eye );

	stock::vector3 forward = stock::normalize ( stock::vector3 { static_cast < float > ( orbit.pivot [ 0 ] - eye [ 0 ] ), static_cast < float > ( orbit.pivot [ 1 ] - eye [ 1 ] ), static_cast < float > ( orbit.pivot [ 2 ] - eye [ 2 ] ) } );
	stock::vector3 right = stock::normalize ( stock::cross ( forward, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3 above = stock::cross ( right, forward );
	float per_pixel = orbit.distance * 2.0f * stock::tan ( SPACE_FIELD_Y * stock::pi_float / 360.0f ) / stock::max ( height, 1.0f );

	orbit.pivot [ 0 ] += static_cast < double > ( -right.x * dx + above.x * dy ) * per_pixel;
	orbit.pivot [ 1 ] += static_cast < double > ( -right.y * dx + above.y * dy ) * per_pixel;
	orbit.pivot [ 2 ] += static_cast < double > ( -right.z * dx + above.z * dy ) * per_pixel;

}

void workshop::views_space_fly ( shell& made, const gui::pointer_state& pointer ) {

	double passed = made.scene.flew_at > 0.0 ? pointer.time - made.scene.flew_at : 0.0;
	float step = static_cast < float > ( stock::clamp ( passed, 0.0, SPACE_FLY_STEP_MOST ) );
	float speed = stock::clamp ( made.scene.orbit.distance, SPACE_FLY_SLOWEST, SPACE_FLY_FASTEST ) * ( pointer.shift ? SPACE_FLY_FAST : 1.0f );
	double eye [ 3 ] = { };

	views_space_eye ( made.scene.orbit, eye );

	stock::vector3 forward = stock::normalize ( stock::vector3 { static_cast < float > ( made.scene.orbit.pivot [ 0 ] - eye [ 0 ] ), static_cast < float > ( made.scene.orbit.pivot [ 1 ] - eye [ 1 ] ), static_cast < float > ( made.scene.orbit.pivot [ 2 ] - eye [ 2 ] ) } );
	stock::vector3 right = stock::normalize ( stock::cross ( forward, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3 up = { 0.0f, 1.0f, 0.0f };
	stock::vector3 way;
	auto held = [ & ] ( char letter ) {

		return views_space_key ( pointer, letter );

	};

	if ( held ( 'W' ) )
		way = way + forward;

	if ( held ( 'S' ) )
		way = way - forward;

	if ( held ( 'D' ) )
		way = way + right;

	if ( held ( 'A' ) )
		way = way - right;

	if ( held ( 'E' ) )
		way = way + up;

	if ( held ( 'Q' ) )
		way = way - up;

	if ( stock::length ( way ) <= 0.0f || step <= 0.0f )
		return;

	way = stock::normalize ( way ) * ( speed * step );
	made.scene.orbit.pivot [ 0 ] += static_cast < double > ( way.x );
	made.scene.orbit.pivot [ 1 ] += static_cast < double > ( way.y );
	made.scene.orbit.pivot [ 2 ] += static_cast < double > ( way.z );

}

void workshop::views_space_focus ( shell& made, const world::world& in ) {

	world::entity chosen = made.selected ? world::scenes_find ( in, made.selected ) : world::entity ( );

	if ( !chosen.valid ( ) ) {

		views_space_frame ( made );

		return;

	}

	world::placed_transform placed = views_space_body ( made, in, chosen );
	float reach = stock::max ( stock::max ( stock::abs ( placed.scale.x ), stock::abs ( placed.scale.y ) ), stock::abs ( placed.scale.z ) );
	physics::bounds box;
	double least [ 3 ] = { };
	double most [ 3 ] = { };
	bool solid = false;

	if ( made.doc && !world::world_has ( in, chosen, in.types.walker ) && !views_space_scan ( made, in, chosen ) && !( views_space_counts ( in, chosen, solid ) && solid ) && views_space_spread ( made, in, chosen, least, most ) ) {

		placed.position = { ( least [ 0 ] + most [ 0 ] ) * 0.5, ( least [ 1 ] + most [ 1 ] ) * 0.5, ( least [ 2 ] + most [ 2 ] ) * 0.5 };
		reach = static_cast < float > ( stock::max ( stock::max ( most [ 0 ] - least [ 0 ], most [ 1 ] - least [ 1 ] ), most [ 2 ] - least [ 2 ] ) );

	}

	if ( world::world_has ( in, chosen, in.types.collider_3d ) && play::bodies_extent ( in, chosen, play::drawing_place ( in, chosen ).scale, false, box ) )
		reach = stock::max ( reach, stock::length ( box.most - box.least ) );

	if ( play::drape_looks_box ( in, chosen, box ) || play::pour_looks_box ( in, chosen, box ) ) {

		reach = stock::length ( box.most - box.least );
		placed.position = stock::precise ( ( box.least + box.most ) * 0.5f );

	}

	lathe::enclosure around;

	if ( world::cells_read ( in, chosen, in.types.enclosure, around ) && around.size.x * around.size.y > 0.0f ) {

		world::placed_transform held = play::drawing_place ( in, chosen );

		reach = stock::length ( stock::vector3 { around.size.x, around.size.y, around.size.z } * held.scale );
		placed.position = stock::offset ( held.position, stock::rotate ( held.rotation, stock::vector3 { around.center.x, around.center.y, around.center.z } * held.scale ) );

	}

	lathe::walker who;

	if ( world::cells_read ( in, chosen, in.types.walker, who ) ) {

		float tall = who.crouched ? who.crouch_height : who.height;

		reach = stock::max ( tall, who.radius * 2.0f );
		placed.position = stock::offset ( placed.position, stock::rotate ( placed.rotation, stock::vector3 { 0.0f, tall * 0.5f, 0.0f } ) );

	}

	stock::list < stock::vector3d > rope;

	if ( ( play::rope_looks_lines ( in, chosen, false, rope ) || play::cording_lines ( in, chosen, rope ) ) && !rope.empty ( ) ) {

		stock::vector3d least = rope [ 0 ];
		stock::vector3d most = rope [ 0 ];

		for ( const stock::vector3d& spot : rope ) {

			least = { stock::min ( least.x, spot.x ), stock::min ( least.y, spot.y ), stock::min ( least.z, spot.z ) };
			most = { stock::max ( most.x, spot.x ), stock::max ( most.y, spot.y ), stock::max ( most.z, spot.z ) };

		}

		reach = static_cast < float > ( stock::max ( stock::max ( most.x - least.x, most.y - least.y ), stock::max ( most.z - least.z, 0.1 ) ) );
		placed.position = { ( least.x + most.x ) * 0.5, ( least.y + most.y ) * 0.5, ( least.z + most.z ) * 0.5 };

	}

	views_doll_focus ( made, in, placed.position, reach );
	made.scene.orbit.pivot [ 0 ] = placed.position.x;
	made.scene.orbit.pivot [ 1 ] = placed.position.y;
	made.scene.orbit.pivot [ 2 ] = placed.position.z;
	made.scene.orbit.distance = stock::clamp ( reach * SPACE_FOCUS_REACH, SPACE_NEAREST * 4.0f, SPACE_FARTHEST );
	made.scene.orbit.framed = true;

}

bool workshop::views_space_grab ( shell& made, const world::world& in, const handle_view& view, float px, float py ) {

	world::entity one = made.selected ? world::scenes_find ( in, made.selected ) : world::entity ( );

	if ( !one.valid ( ) )
		return false;

	world::placed_transform placed = play::drawing_place ( in, one );
	world::entity above = world::hierarchy_parent ( in, one );
	handle_drag drag;

	drag.id = made.selected;
	drag.part = made.scene.hot;
	drag.tool = made.handles.tool;
	drag.center [ 0 ] = placed.position.x;
	drag.center [ 1 ] = placed.position.y;
	drag.center [ 2 ] = placed.position.z;
	drag.local = world::transforms_local ( in, one );
	drag.turned = placed.rotation;
	drag.from_x = px;
	drag.from_y = py;
	drag.hand_x = px;
	drag.hand_y = py;
	drag.seen_x = px;
	drag.seen_y = py;
	drag.frame = handling_frame ( drag.tool, made.handles.own, made.hiding.grid.turn, placed );
	drag.cornered = made.scene.cornering;
	drag.last_angle = handling_angle ( view, drag.center, px, py );

	if ( drag.cornered )
		drag.corner = { static_cast < float > ( made.scene.corner [ 0 ] - drag.center [ 0 ] ), static_cast < float > ( made.scene.corner [ 1 ] - drag.center [ 1 ] ), static_cast < float > ( made.scene.corner [ 2 ] - drag.center [ 2 ] ) };

	if ( above.valid ( ) ) {

		world::placed_transform parent = play::drawing_place ( in, above );

		drag.parent_turn = parent.rotation;
		drag.parent_scale = parent.scale;

	}

	if ( drag.tool == handle_tool::SIDES ) {

		drag.box = views_space_sides ( made, in, one );
		drag.scale = placed.scale;
		handling_face ( placed, drag.box, drag.part, drag.center );

	}

	if ( ( drag.tool == handle_tool::MOVE || drag.tool == handle_tool::SIDES ) && !handling_point ( view, handling_line ( drag.part ), drag.frame, drag.center, px, py, drag.grabbed ) )
		return false;

	made.scene.handling = drag;

	return true;

}

bool workshop::views_space_key ( const gui::pointer_state& pointer, char letter ) {

	return ( ( pointer.letters >> ( letter - 'A' ) ) & 1u ) != 0;

}

stock::text workshop::views_space_amount ( const handle_drag& drag ) {

	const char* names [ 3 ] = { "X ", "Y ", "Z " };
	stock::writer made;
	bool first = true;

	if ( drag.tool == handle_tool::TURN ) {

		int32_t index = stock::max ( handling_index ( drag.part ), 0 );

		return made.add ( names [ index ] ).fixed ( drag.amount [ index ], 1 ).add ( " degrees" ).take ( );

	}

	for ( int32_t a = 0; a < 3; a++ ) {

		if ( !handling_along ( drag.part, a ) )
			continue;

		made.add ( first ? "" : "  " ).add ( names [ a ] ).fixed ( drag.amount [ a ], 3 );
		first = false;

	}

	return made.take ( );

}

void workshop::views_space_latches ( shell& made ) {

	latching_root ( made.latches, made.at && made.at->game ? browsing_root ( *made.at->game ) : stock::text ( ) );

}

bool workshop::views_space_latch ( shell& made, const world::world& in, const handle_view& view, float px, float py, stock::vector3& shift ) {

	handle_drag& drag = made.scene.handling;
	const gui::pointer_state& pointer = made.ui.pointer;
	world::entity one = world::scenes_find ( in, drag.id );
	latch_spot spot;

	if ( views_space_key ( pointer, 'V' ) ) {

		if ( !drag.cornered ) {

			world::placed_transform placed = play::drawing_place ( in, one );
			float reach = LATCHING_FAR;

			if ( !latching_corner ( made.latches, in, one, view, px, py, reach, spot ) )
				return false;

			drag.corner = { static_cast < float > ( spot.at [ 0 ] - placed.position.x ), static_cast < float > ( spot.at [ 1 ] - placed.position.y ), static_cast < float > ( spot.at [ 2 ] - placed.position.z ) };
			drag.cornered = true;

		}

		if ( !latching_corner_near ( made.latches, in, journal_span ( *made.doc ), one, view, px, py, spot ) )
			return false;

		shift = stock::vector3 { static_cast < float > ( spot.at [ 0 ] - drag.center [ 0 ] ), static_cast < float > ( spot.at [ 1 ] - drag.center [ 1 ] ), static_cast < float > ( spot.at [ 2 ] - drag.center [ 2 ] ) } - drag.corner;
		shift = handling_held ( drag.part, drag.frame, shift );

	} else {

		double from [ 3 ] = { };
		stock::vector3 toward;

		handling_ray ( view, px, py, from, toward );

		if ( !pointer.control || !pointer.shift || drag.part != handle_part::ALL || !latching_surface ( made.latches, in, journal_span ( *made.doc ), one, from, toward, spot ) )
			return false;

		handling_offset ( spot.at, spot.normal, latching_foot ( made.latches, in, one, spot.normal ), from );
		shift = { static_cast < float > ( from [ 0 ] - drag.center [ 0 ] ), static_cast < float > ( from [ 1 ] - drag.center [ 1 ] ), static_cast < float > ( from [ 2 ] - drag.center [ 2 ] ) };

	}

	stock::bytes_copy ( drag.latch, spot.at, sizeof ( spot.at ) );

	return true;

}

bool workshop::views_space_nudge ( shell& made, const char* chord ) {

	if ( stock::equal ( chord, "Escape" ) && !made.aims.tool.empty ( ) ) {

		aiming_drop ( made.aims );

		return true;

	}

	if ( stock::equal ( chord, "Escape" ) && made.scene.measure.held ) {

		shell_act ( made, "tool_measure" );

		return true;

	}

	if ( stock::equal ( chord, "Escape" ) && made.doc && made.doc->in && !made.scene.cells.stroking && views_hollowing_scene ( made, *made.doc->in ) ) {

		shell_act ( made, "voxels_brush" );

		return true;

	}

	if ( stock::equal ( chord, "Escape" ) && made.doc && made.doc->in && !made.scene.grounds.stroking && views_landscaping_scene ( made, *made.doc->in ) ) {

		shell_act ( made, "terrain_brush" );

		return true;

	}

	const char* names [ 6 ] = { "Left", "Right", "Down", "Up", "Page Down", "Page Up" };
	bool fine = stock::starts ( chord, "Shift+" );
	int32_t key = -1;

	for ( int32_t i = 0; i < 6; i++ )
		if ( stock::equal ( fine ? chord + 6 : chord, names [ i ] ) )
			key = i;

	if ( key < 0 || !made.scene.over || made.play.playing || !made.doc || !made.selected || ( !made.scene.space && key > 3 ) )
		return false;

	world::entity one = world::scenes_find ( *made.doc->in, made.selected );

	if ( !one.valid ( ) )
		return false;

	stock::vector3 way = { key < 2 ? 1.0f : 0.0f, key >= 2 ? 1.0f : 0.0f, 0.0f };

	if ( made.scene.space ) {

		handle_view seen = views_space_view ( made.scene.orbit, 0.0f, 0.0f, 1.0f, 1.0f );
		stock::quaternion frame = handling_frame ( handle_tool::MOVE, made.handles.own, made.hiding.grid.turn, play::drawing_place ( *made.doc->in, one ) );
		stock::vector3 ahead = { seen.forward.x, 0.0f, seen.forward.z };
		stock::vector3 wanted = key < 2 ? seen.right : key < 4 ? ahead : stock::vector3 { 0.0f, 1.0f, 0.0f };
		float best = 0.0f;

		for ( int32_t a = 0; a < 3; a++ ) {

			stock::vector3 axis = handling_axis ( a, frame );
			float along = stock::dot ( axis, wanted );

			if ( stock::abs ( along ) <= stock::abs ( best ) )
				continue;

			best = along;
			way = along < 0.0f ? -axis : axis;

		}

	}

	way = way * static_cast < float > ( made.handles.move_step * ( key % 2 == 0 ? -1.0 : 1.0 ) * ( fine ? static_cast < double > ( HANDLING_SLOW ) : 1.0 ) );
	const char* fields [ 3 ] = { "x", "y", "z" };
	const float ways [ 3 ] = { way.x, way.y, way.z };
	action_line line ( "selection_nudge" );

	for ( int32_t a = 0; a < 3; a++ )
		line.text ( fields [ a ], stock::writer ( ).fixed ( ways [ a ], 4 ).take ( ) );

	shell_act ( made, line );

	return true;

}

workshop::handle_box workshop::views_space_sides ( shell& made, const world::world& in, world::entity one ) {

	const latch_mesh* mesh = latching_mesh ( made.latches, in, one );
	handle_box box;

	if ( mesh ) {

		box.low = mesh->low;
		box.high = mesh->high;

	}

	return box;

}

void workshop::views_space_shifted ( const handle_drag& drag, stock::vector3 shift, stock::writer& out ) {

	stock::vector3 inner = stock::rotate ( stock::conjugate ( drag.parent_turn ), shift );
	const float sizes [ 3 ] = { drag.parent_scale.x, drag.parent_scale.y, drag.parent_scale.z };
	const float moves [ 3 ] = { inner.x, inner.y, inner.z };
	const double starts [ 3 ] = { drag.local.position.x, drag.local.position.y, drag.local.position.z };

	for ( int32_t a = 0; a < 3; a++ )
		out.add ( a > 0 ? " " : "" ).fixed ( starts [ a ] + static_cast < double > ( sizes [ a ] != 0.0f ? moves [ a ] / sizes [ a ] : moves [ a ] ), 3 );

}

void workshop::views_space_side ( handle_drag& drag, float pulled, double step, stock::vector3& shift, stock::writer& out ) {

	const float lows [ 3 ] = { drag.box.low.x, drag.box.low.y, drag.box.low.z };
	const float highs [ 3 ] = { drag.box.high.x, drag.box.high.y, drag.box.high.z };
	const float scales [ 3 ] = { drag.scale.x, drag.scale.y, drag.scale.z };
	float sizes [ 3 ] = { drag.local.scale.x, drag.local.scale.y, drag.local.scale.z };
	int32_t index = handling_index ( drag.part );
	bool back = handling_line ( drag.part ) != drag.part;
	float sign = scales [ index ] < 0.0f ? -1.0f : 1.0f;
	float span = highs [ index ] - lows [ index ];
	float width = span * stock::abs ( scales [ index ] );

	shift = { 0.0f, 0.0f, 0.0f };

	if ( width > HANDLING_FLAT ) {

		float wanted = width + ( back ? -pulled : pulled ) * sign;

		if ( step > 0.0 )
			wanted = stock::max ( static_cast < float > ( views_scene_snap ( static_cast < double > ( wanted ), step ) ), static_cast < float > ( step ) );

		wanted = stock::max ( wanted, HANDLING_SIZE_LEAST );

		float grown = wanted / span * sign;
		float fixed = back ? highs [ index ] : lows [ index ];

		shift = handling_axis ( index, drag.frame ) * ( fixed * ( scales [ index ] - grown ) );
		sizes [ index ] *= wanted / width;
		width = wanted;

	}

	drag.amount [ index ] = width;

	for ( int32_t a = 0; a < 3; a++ )
		out.add ( a > 0 ? " " : "" ).fixed ( sizes [ a ], 3 );

}

void workshop::views_space_steer ( shell& made, const world::world& in, const handle_view& view, float px, float py, bool snap ) {

	handle_drag& drag = made.scene.handling;
	bool far = stock::abs ( px - drag.from_x ) + stock::abs ( py - drag.from_y ) >= SPACE_DRAG_START;
	bool slow = made.ui.pointer.shift && !made.ui.pointer.control;
	int32_t index = handling_index ( drag.part );
	stock::writer value;
	stock::writer sized;
	const char* field = "position.value";
	const char* title = "Move entity";

	drag.hand_x += ( px - drag.seen_x ) * ( slow ? HANDLING_SLOW : 1.0f );
	drag.hand_y += ( py - drag.seen_y ) * ( slow ? HANDLING_SLOW : 1.0f );
	drag.seen_x = px;
	drag.seen_y = py;

	if ( !far && !drag.moved )
		return;

	if ( drag.tool == handle_tool::MOVE ) {

		double now [ 3 ] = { };
		stock::vector3 shift;

		drag.latched = views_space_latch ( made, in, view, px, py, shift );

		if ( !drag.latched ) {

			if ( !handling_point ( view, drag.part, drag.frame, drag.center, drag.hand_x, drag.hand_y, now ) )
				return;

			shift = { static_cast < float > ( now [ 0 ] - drag.grabbed [ 0 ] ), static_cast < float > ( now [ 1 ] - drag.grabbed [ 1 ] ), static_cast < float > ( now [ 2 ] - drag.grabbed [ 2 ] ) };

			if ( snap ) {

				stock::vector3 stepped;

				for ( int32_t a = 0; a < 3; a++ ) {

					stock::vector3 axis = handling_axis ( a, drag.frame );
					double start = made.handles.own ? 0.0 : views_space_grid_along ( made.hiding.grid, drag.center, axis );

					if ( handling_along ( drag.part, a ) )
						stepped = stepped + axis * static_cast < float > ( views_scene_snap ( start + static_cast < double > ( stock::dot ( shift, axis ) ), made.handles.move_step ) - start );

				}

				shift = stepped;

			}

		}

		for ( int32_t a = 0; a < 3; a++ )
			drag.amount [ a ] = stock::dot ( shift, handling_axis ( a, drag.frame ) );

		views_space_shifted ( drag, shift, value );

	} else if ( drag.tool == handle_tool::SIDES ) {

		double now [ 3 ] = { };

		if ( !handling_point ( view, handling_line ( drag.part ), drag.frame, drag.center, drag.hand_x, drag.hand_y, now ) )
			return;

		stock::vector3 axis = handling_axis ( index, drag.frame );
		stock::vector3 shift = { static_cast < float > ( now [ 0 ] - drag.grabbed [ 0 ] ), static_cast < float > ( now [ 1 ] - drag.grabbed [ 1 ] ), static_cast < float > ( now [ 2 ] - drag.grabbed [ 2 ] ) };

		views_space_side ( drag, stock::dot ( shift, axis ), snap ? made.handles.move_step : 0.0, shift, sized );
		views_space_shifted ( drag, shift, value );
		title = "Size entity";
	} else if ( drag.tool == handle_tool::TURN ) {

		float angle = handling_angle ( view, drag.center, drag.hand_x, drag.hand_y );
		float step = angle - drag.last_angle;

		if ( step > stock::pi_float )
			step -= stock::pi_float * 2.0f;
		else if ( step < -stock::pi_float )
			step += stock::pi_float * 2.0f;

		drag.swept += step;
		drag.last_angle = angle;

		stock::vector3 axis = handling_axis ( index, drag.frame );
		float total = -drag.swept * handling_side ( view, drag.center, axis );

		if ( snap )
			total = static_cast < float > ( views_scene_snap ( static_cast < double > ( total ), made.handles.turn_step * static_cast < double > ( stock::radians_per_degree_float ) ) );

		drag.amount [ index ] = total / stock::radians_per_degree_float;

		stock::quaternion turned = stock::normalize ( stock::axis_angle ( axis, total ) * drag.turned );
		stock::quaternion inner = stock::normalize ( stock::conjugate ( drag.parent_turn ) * turned );

		value.fixed ( inner.x, 5 ).letter ( ' ' ).fixed ( inner.y, 5 ).letter ( ' ' ).fixed ( inner.z, 5 ).letter ( ' ' ).fixed ( inner.w, 5 );
		field = "rotation.value";
		title = "Turn entity";

	} else {

		float factor = 1.0f + ( ( drag.hand_x - drag.from_x ) - ( drag.hand_y - drag.from_y ) ) / HANDLING_ARM;

		if ( drag.part != handle_part::ALL ) {

			double tip [ 3 ] = { };
			float cx = 0.0f;
			float cy = 0.0f;
			float tx = 0.0f;
			float ty = 0.0f;

			handling_offset ( drag.center, handling_axis ( index, drag.turned ), handling_arm ( view, drag.center ), tip );

			if ( !handling_screen ( view, drag.center, cx, cy ) || !handling_screen ( view, tip, tx, ty ) )
				return;

			float span = stock::sqrt ( ( tx - cx ) * ( tx - cx ) + ( ty - cy ) * ( ty - cy ) );

			if ( span < 1.0f )
				return;

			factor = 1.0f + ( ( drag.hand_x - drag.from_x ) * ( tx - cx ) + ( drag.hand_y - drag.from_y ) * ( ty - cy ) ) / ( span * span );

		}

		float sizes [ 3 ] = { drag.local.scale.x, drag.local.scale.y, drag.local.scale.z };

		for ( int32_t a = 0; a < 3; a++ ) {

			if ( drag.part == handle_part::ALL || a == index ) {

				float sign = sizes [ a ] < 0.0f ? -1.0f : 1.0f;
				float size = stock::abs ( sizes [ a ] ) * factor;

				size = snap ? static_cast < float > ( views_scene_snap ( static_cast < double > ( size ), made.handles.size_step ) ) : size;
				sizes [ a ] = sign * stock::max ( size, snap ? static_cast < float > ( made.handles.size_step ) : HANDLING_SIZE_LEAST );

			}

			drag.amount [ a ] = sizes [ a ];
			value.fixed ( sizes [ a ], 3 );

			if ( a < 2 )
				value.letter ( ' ' );

		}

		field = "scale.value";
		title = "Size entity";

	}

	if ( !drag.moved ) {

		if ( made.at )
			resting_settle ( *made.at );

		journal_begin ( *made.doc, title, made.at ? made.at->actor.get ( ) : "" );
		drag.moved = true;

	}

	journal_set ( *made.doc, drag.id, field, value.get ( ) );

	if ( drag.tool == handle_tool::MOVE && !drag.latched ) {

		if ( drag.joined )
			journal_set ( *made.doc, drag.id, "rotation.value", stock::writer ( ).real ( drag.local.rotation.x ).letter ( ' ' ).real ( drag.local.rotation.y ).letter ( ' ' ).real ( drag.local.rotation.z ).letter ( ' ' ).real ( drag.local.rotation.w ).get ( ) );

		drag.joined = !snap && !made.ui.pointer.control && plugging_join ( *made.doc, drag.id );

	}

	if ( drag.tool == handle_tool::SIDES )
		journal_set ( *made.doc, drag.id, "scale.value", sized.get ( ) );

}

void workshop::views_space_finish ( shell& made, const world::world& in, uint64_t id, const char* field, const char* beside, const char* word ) {

	stock::text said;
	bool keyed = made.at && resting_drag ( *made.at, id, field, beside, said );
	bool hidden = made.at && !keyed && said.empty ( ) && resting_played ( *made.at, id, field );
	bool ended = journal_end ( *made.doc );
	world::entity one = world::scenes_find ( in, id );

	if ( made.at )
		resting_resume ( *made.at );

	if ( !ended || !one.valid ( ) )
		return;

	stock::writer line;

	line.add ( keyed ? "keyed " : word ).add ( naming_title ( in, one ) );

	if ( hidden )
		line.add ( ", but " ).add ( RESTING_PLAYED );
	else if ( !said.empty ( ) )
		line.add ( ", but no key was written: " ).add ( said );

	shell_say ( made, line.get ( ) );
	made.status_wrong = !keyed && !said.empty ( );

}

void workshop::views_space_move ( shell& made, const world::world& in, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	float px = ui.pointer.x;
	float py = ui.pointer.y;
	double from [ 3 ] = { };
	float toward [ 3 ] = { };

	views_space_ray ( made.scene.orbit, x, y, width, height, px, py, from, toward );

	handle_view seen = views_space_view ( made.scene.orbit, x, y, width, height );

	bool fresh = started && over && !ui.pointer.alt && made.scene.lifting.id == 0 && made.scene.handling.id == 0;

	if ( views_doll_drag ( made, in, seen, fresh ) || views_chopping_drag ( made, in, seen, fresh ) )
		return;

	if ( started && over && !ui.pointer.alt && made.scene.lifting.id == 0 && made.scene.handling.id == 0 && made.scene.hot != handle_part::NONE && !made.play.playing && views_space_grab ( made, in, seen, px, py ) )
		started = false;

	if ( made.scene.handling.id && ui.pointer.down && !made.play.playing )
		views_space_steer ( made, in, seen, px, py, ui.pointer.control != made.handles.snap );

	if ( made.scene.handling.id && !ui.pointer.down ) {

		const char* words [ 4 ] = { "moved ", "turned ", "sized ", "sized " };
		const char* fields [ 4 ] = { "position.value", "rotation.value", "scale.value", "scale.value" };
		int32_t tool = static_cast < int32_t > ( made.scene.handling.tool );

		if ( made.scene.handling.moved )
			views_space_finish ( made, in, made.scene.handling.id, fields [ tool ], made.scene.handling.tool == handle_tool::SIDES ? fields [ 0 ] : nullptr, words [ tool ] );

		made.scene.handling = handle_drag ( );

	}

	if ( started && over && !ui.pointer.alt && made.scene.lifting.id == 0 && made.scene.handling.id == 0 ) {

		float hit = 0.0f;
		uint64_t noted = views_notes_pick ( made, in, x, y, width, height, px, py );
		uint64_t picked = noted ? noted : views_space_pick ( made, in, from, toward, hit );
		world::entity one = picked ? world::scenes_find ( in, picked ) : world::entity ( );
		double lx = 0.0;
		double ly = 0.0;
		double lz = 0.0;

		if ( ui.pointer.shift )
			choosing_toggle ( made, picked );
		else if ( !choosing_has ( made, picked ) )
			choosing_only ( made, picked );
		else
			made.selected = picked;

		if ( one.valid ( ) )
			made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( naming_title ( in, one ) ).get ( ) );

		if ( one.valid ( ) && !ui.pointer.shift && !made.play.playing && views_scene_local ( in, one, lx, ly, lz ) ) {

			world::placed_transform placed = play::drawing_place ( in, one );

			made.scene.lifting = space_drag ( );
			made.scene.lifting.id = picked;
			made.scene.lifting.height = placed.position.y;
			made.scene.lifting.local [ 0 ] = lx;
			made.scene.lifting.local [ 1 ] = ly;
			made.scene.lifting.local [ 2 ] = lz;
			made.scene.lifting.from_x = px;
			made.scene.lifting.from_y = py;

			for ( int32_t a = 0; a < 3; a++ )
				made.scene.lifting.start [ a ] = from [ a ] + static_cast < double > ( toward [ a ] * hit );

			if ( stock::abs ( toward [ 1 ] ) > 1.0e-4f ) {

				double along = ( made.scene.lifting.height - from [ 1 ] ) / static_cast < double > ( toward [ 1 ] );

				if ( along > 0.0 )
					for ( int32_t a = 0; a < 3; a++ )
						made.scene.lifting.start [ a ] = from [ a ] + static_cast < double > ( toward [ a ] ) * along;

			}

		}

	}

	if ( made.scene.lifting.id && ui.pointer.down && !made.play.playing ) {

		bool far = stock::abs ( px - made.scene.lifting.from_x ) + stock::abs ( py - made.scene.lifting.from_y ) >= SPACE_DRAG_START;
		double along = stock::abs ( toward [ 1 ] ) > 1.0e-4f ? ( made.scene.lifting.height - from [ 1 ] ) / static_cast < double > ( toward [ 1 ] ) : -1.0;

		if ( ( far || made.scene.lifting.moved ) && along > 0.0 && along < static_cast < double > ( SPACE_FAR ) ) {

			double nx = made.scene.lifting.local [ 0 ] + from [ 0 ] + static_cast < double > ( toward [ 0 ] ) * along - made.scene.lifting.start [ 0 ];
			double nz = made.scene.lifting.local [ 2 ] + from [ 2 ] + static_cast < double > ( toward [ 2 ] ) * along - made.scene.lifting.start [ 2 ];

			nx = ui.pointer.control ? views_scene_snap ( nx, 0.5 ) : stock::round ( nx * 1000.0 ) / 1000.0;
			nz = ui.pointer.control ? views_scene_snap ( nz, 0.5 ) : stock::round ( nz * 1000.0 ) / 1000.0;

			if ( !made.scene.lifting.moved ) {

				if ( made.at )
					resting_settle ( *made.at );

				journal_begin ( *made.doc, "Move entity", made.at ? made.at->actor.get ( ) : "" );
				made.scene.lifting.moved = true;

			}

			stock::writer value;

			value.fixed ( nx, 3 ).letter ( ' ' ).fixed ( made.scene.lifting.local [ 1 ], 3 ).letter ( ' ' ).fixed ( nz, 3 );
			journal_set ( *made.doc, made.scene.lifting.id, "position.value", value.get ( ) );

		}

	}

	if ( made.scene.lifting.id && !ui.pointer.down ) {

		if ( made.scene.lifting.moved )
			views_space_finish ( made, in, made.scene.lifting.id, "position.value", nullptr, "moved " );

		made.scene.lifting = space_drag ( );

	}

}

void workshop::views_space_modes ( shell& made, float x, float y ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	bool brushing = in && ( views_hollowing_scene ( made, *in ) || views_landscaping_scene ( made, *in ) );
	int32_t bar = gui::overlay ( ui, "modes", x + made.look.space, y + made.look.space, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ bar ].axis = gui::node_axis::ROW;
	ui.nodes [ bar ].padding = 2.0f;
	ui.nodes [ bar ].gap = 2.0f;
	gui::blocking ( ui, bar );

	if ( views_space_mode_button ( made, "2D", !made.scene.space ) )
		made.scene.space = false;

	if ( views_space_mode_button ( made, "3D", made.scene.space ) )
		made.scene.space = true;

	if ( views_space_tool_button ( made, "Stats", "scene_stats", gui::glyph::CHART, made.profiling.overlay_scene ) )
		shell_act ( made, made.profiling.overlay_scene ? "scene_stats shown=off" : "scene_stats shown=on" );

	if ( made.scene.space ) {

		int32_t room = gui::row ( ui, "tools rule", 0.0f );
		const char* actions [ 4 ] = { "tool_move", "tool_turn", "tool_size", "tool_sides" };
		const char* titles [ 4 ] = { "Move", "Turn", "Size", "Sides" };
		const gui::glyph shapes [ 4 ] = { gui::glyph::MOVE, gui::glyph::TURN, gui::glyph::SIZE, gui::glyph::SIDES };

		ui.nodes [ room ].padding = 3.0f;

		int32_t rule = gui::column ( ui, "line" );

		ui.nodes [ rule ].fill = gui::tone::BORDER;
		ui.nodes [ rule ].want_width = 1.0f;
		ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
		gui::end ( ui );
		gui::end ( ui );

		for ( int32_t i = 0; i < 4; i++ )
			if ( views_space_tool_button ( made, titles [ i ], actions [ i ], shapes [ i ], !made.scene.measure.held && !brushing && made.handles.tool == static_cast < handle_tool > ( i ) ) )
				shell_act ( made, actions [ i ] );

		if ( views_space_tool_button ( made, "Own axes", "tool_axes", gui::glyph::AXES, made.handles.own ) )
			shell_act ( made, "tool_axes" );

		if ( views_space_tool_button ( made, "Snap", "tool_snap", gui::glyph::MAGNET, made.handles.snap ) )
			shell_act ( made, made.handles.snap ? "tool_snap always=false" : "tool_snap always=true" );

		revealing_choice ( made );

	} else {

		if ( views_space_tool_button ( made, "Stencils cut", "scene_cuts", gui::glyph::LAYERS, made.handles.cuts ) )
			shell_act ( made, made.handles.cuts ? "scene_cuts shown=off" : "scene_cuts shown=on" );

		views_palette_tools ( made );
		views_weights_tools ( made );
		views_molding_tools ( made );
		views_webbing_tools ( made );
		views_pouring_tools ( made );

	}

	if ( views_space_tool_button ( made, "Measure", "tool_measure", gui::glyph::RULER, made.scene.measure.held ) )
		shell_act ( made, "tool_measure" );

	gui::end ( ui );

	float below = made.look.space + made.look.control_height + 2.0f;
	float row = y + made.look.space + below;

	if ( views_hollowing_tools ( made, x + made.look.space, row ) )
		row += below;

	if ( views_landscaping_tools ( made, x + made.look.space, row ) )
		row += below;

	if ( made.scene.space )
		revealing_key ( made, x + made.look.space, row );

}

bool workshop::views_space_tool_button ( shell& made, const char* words, const char* action, gui::glyph shape, bool picked ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::selectable ( ui, words, picked );

	gui::with_icon ( ui, at, shape );
	gui::icon_only ( ui, at );
	gui::tip ( ui, at, shell_tip ( made, action ).get ( ) );
	ui.nodes [ at ].flat = true;
	ui.nodes [ at ].want_width = SPACE_TOOL_SIDE;
	ui.nodes [ at ].want_height = made.look.control_height - 2.0f;

	return clicked;

}

bool workshop::views_space_mode_button ( shell& made, const char* words, bool picked ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::selectable ( ui, words, picked );

	ui.nodes [ at ].flat = true;
	ui.nodes [ at ].padding = made.look.space;
	ui.nodes [ at ].want_height = made.look.control_height - 2.0f;

	return clicked;

}