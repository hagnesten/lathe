#include "tests/probing_tests/probing_tests.h"
#include "tests/enclosing_tests/enclosing_tests.h"
#include "world/cells/cells.h"
#include "play/probing/probing.h"
#include "play/tiling/tiling.h"
#include "code/loader/host/host.h"
#include "jobs/pool/pool.h"
#include "world/store/store.h"
#include "stock/containers/list/list.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit tests::probing_answers tests::probing_answered;

void tests::probing_bench_start ( probing_bench& bench ) {

	world::world& game = bench.bodies.game;
	const float eighth [ 4 ] = { 0.0f, 0.38268343f, 0.0f, 0.92387953f };

	bodies_bench_start ( bench.bodies );
	bench.wall = bodies_solid ( game, 2.0, 0.0, 0.0, lathe::COLLIDER_BOX, false );
	bench.slab = bodies_solid ( game, 5.0, 0.0, 0.0, lathe::COLLIDER_BOX, false );
	bench.ball = bodies_solid ( game, 8.0, 0.0, 0.0, lathe::COLLIDER_SPHERE, false );
	stock::bytes_copy ( world::world_add ( game, bench.slab, game.types.rotation ), eighth, 16 );
	probing_name_surface ( game, bench.wall, false, "plaster" );
	probing_name_surface ( game, bench.slab, false, "steel" );

}

void tests::probing_name_surface ( world::world& game, world::entity one, bool flat, const char* name ) {

	world::store_handle handle;
	uint8_t* cell = world::world_write ( game, one, flat ? game.types.collider_2d : game.types.collider_3d );

	world::store_text_set ( game.data, handle, name );
	stock::bytes_copy ( cell + ( flat ? __builtin_offsetof ( lathe::collider_2d, surface ) : __builtin_offsetof ( lathe::collider_3d, surface ) ), &handle, 8 );

}

bool tests::probing_is ( lathe::entity found, world::entity wanted ) {

	return stock::bytes_equal ( &found, &wanted, 8 );

}

bool tests::probing_near ( float value, float wanted ) {

	return stock::abs ( value - wanted ) < 2.0e-3f;

}

void tests::probing_lines_list_every_entry_and_exit ( check& report ) {

	probing_bench bench;
	lathe::probe line;
	lathe::passage met [ 3 ];
	lathe::passage first [ 1 ];

	probing_bench_start ( bench );
	line.kind = lathe::PROBE_THROUGH;
	line.direction = { 3.0f, 0.0f, 0.0f };
	line.distance = 20.0f;

	if ( !report.same ( play::probing_run ( bench.bodies.game, line, nullptr, met, 3 ), 3, "a line through a wall, a slab and a ball meets all three" ) )
		return;

	report.expect ( probing_is ( met [ 0 ].what, bench.wall ) && probing_is ( met [ 1 ].what, bench.slab ) && probing_is ( met [ 2 ].what, bench.ball ), "in the order it enters them" );
	report.expect ( probing_near ( met [ 0 ].from, 1.5f ) && probing_near ( met [ 0 ].to, 2.5f ) && probing_near ( met [ 0 ].enter_normal.x, -1.0f ) && probing_near ( met [ 0 ].leave_normal.x, 1.0f ), "the wall from 1.5 to 2.5 m, with each face's outward normal" );
	report.expect ( probing_near ( met [ 1 ].thickness ( ), 1.41421f ) && probing_near ( met [ 1 ].enter.x, 4.29289f ) && probing_near ( met [ 1 ].leave.x, 5.70711f ), "the slab turned an eighth of a circle along its diagonal, 1.414 m" );
	report.expect ( probing_near ( met [ 2 ].thickness ( ), 1.0f ) && probing_near ( met [ 2 ].from, 7.5f ), "and the ball across its middle" );
	report.expect ( met [ 0 ].surface == lathe::event_key ( "plaster" ) && met [ 1 ].surface == lathe::event_key ( "steel" ) && met [ 2 ].surface == 0u, "each with its surface kind, zero where none is named" );
	report.same ( play::probing_run ( bench.bodies.game, line, nullptr, first, 1 ), 3, "with room for one it still counts three" );
	report.expect ( probing_is ( first [ 0 ].what, bench.wall ), "and gives the nearest" );

	line.from = { 0.0f, 0.4f, 0.0f };
	report.expect ( play::probing_run ( bench.bodies.game, line, nullptr, met, 3 ) == 3 && probing_near ( met [ 2 ].thickness ( ), 0.6f ), "0.4 m off the ball's middle the path through it is 0.6 m" );

}

void tests::probing_lines_tell_which_end_is_inside ( check& report ) {

	probing_bench bench;
	lathe::probe line;
	lathe::passage met [ 3 ];

	probing_bench_start ( bench );
	line.kind = lathe::PROBE_THROUGH;
	line.from = { 2.0f, 0.0f, 0.0f };
	line.direction = { 1.0f, 0.0f, 0.0f };
	line.distance = 6.0f;

	if ( !report.same ( play::probing_run ( bench.bodies.game, line, nullptr, met, 3 ), 3, "a line from inside the wall to inside the ball meets all three" ) )
		return;

	report.expect ( met [ 0 ].starts_inside && !met [ 0 ].ends_inside && met [ 0 ].from == 0.0f && probing_near ( met [ 0 ].to, 0.5f ), "it starts inside the wall and leaves after half a meter" );
	report.expect ( !met [ 1 ].starts_inside && !met [ 1 ].ends_inside, "passes the slab whole" );
	report.expect ( !met [ 2 ].starts_inside && met [ 2 ].ends_inside && probing_near ( met [ 2 ].from, 5.5f ) && met [ 2 ].to == 6.0f, "and ends inside the ball, half a meter in" );

	line.distance = 0.25f;
	report.expect ( play::probing_run ( bench.bodies.game, line, nullptr, met, 3 ) == 1 && met [ 0 ].starts_inside && met [ 0 ].ends_inside && met [ 0 ].thickness ( ) == 0.25f, "a line that never leaves the wall is inside at both ends" );
	stock::bytes_copy ( &line.ignore, &bench.wall, 8 );
	report.same ( play::probing_run ( bench.bodies.game, line, nullptr, met, 3 ), 0, "and meets nothing when it ignores the wall" );

}

void tests::probing_sweeps_stop_at_first_touch ( check& report ) {

	probing_bench bench;
	lathe::probe sweep;
	lathe::hit met;

	probing_bench_start ( bench );
	sweep.kind = lathe::PROBE_SWEEP;
	sweep.shape.shape = lathe::COLLIDER_SPHERE;
	sweep.shape.radius = 0.25f;
	sweep.direction = { 2.0f, 0.0f, 0.0f };
	sweep.distance = 10.0f;
	report.expect ( play::probing_run ( bench.bodies.game, sweep, &met, nullptr, 1 ) == 1 && probing_is ( met.what, bench.wall ) && probing_near ( met.distance, 1.25f ) && probing_near ( met.point.x, 1.5f ) && probing_near ( met.normal.x, -1.0f ) && met.surface == lathe::event_key ( "plaster" ), "a ball of 0.25 m stops 1.25 m on, touching the wall's face" );

	sweep.shape = lathe::collider_3d ( );
	sweep.turn = { 0.0f, 0.38268343f, 0.0f, 0.92387953f };
	report.expect ( play::probing_run ( bench.bodies.game, sweep, &met, nullptr, 1 ) == 1 && probing_near ( met.distance, 0.79289f ), "a box turned an eighth of a circle leads with its edge and stops at 0.793 m" );

	sweep.distance = 0.5f;
	report.same ( play::probing_run ( bench.bodies.game, sweep, &met, nullptr, 1 ), 0, "a sweep that ends before the wall meets nothing" );
	sweep.distance = 10.0f;
	sweep.layers = 0xFFFFFFFEu;
	report.same ( play::probing_run ( bench.bodies.game, sweep, &met, nullptr, 1 ), 0, "nor does one that leaves out their layer" );

}

void tests::probing_touching_lists_each_entity_once ( check& report ) {

	probing_bench bench;
	lathe::probe area;
	lathe::hit met [ 3 ];

	probing_bench_start ( bench );
	area.kind = lathe::PROBE_TOUCHING;
	area.shape.size = { 3.0f, 1.0f, 1.0f };
	area.from = { 3.5f, 0.0f, 0.0f };

	if ( report.same ( play::probing_run ( bench.bodies.game, area, met, nullptr, 3 ), 2, "a box from 2 to 5 m touches the wall and the slab" ) )
		report.expect ( probing_is ( met [ 0 ].what, bench.wall ) && probing_is ( met [ 1 ].what, bench.slab ) && met [ 1 ].surface == lathe::event_key ( "steel" ), "and names both with their surfaces" );

	area.from = { 3.5f, 1.2f, 0.0f };
	report.same ( play::probing_run ( bench.bodies.game, area, met, nullptr, 3 ), 0, "0.2 m above them it touches nothing" );

	uint8_t sensor = 1;

	area.from = { 3.5f, 0.0f, 0.0f };
	stock::bytes_copy ( world::world_write ( bench.bodies.game, bench.slab, bench.bodies.game.types.collider_3d ) + __builtin_offsetof ( lathe::collider_3d, sensor ), &sensor, 1 );
	report.same ( play::probing_run ( bench.bodies.game, area, met, nullptr, 3 ), 1, "a sensor is passed over" );
	area.sensors = true;
	report.same ( play::probing_run ( bench.bodies.game, area, met, nullptr, 3 ), 2, "unless the probe asks for sensors" );

	world::world& game = bench.bodies.game;
	world::entity ground = world::world_create ( game );
	const double at [ 3 ] = { 0.0, 0.0, 0.0 };
	lathe::tile_map_2d map;

	map.width = 4;
	map.height = 4;
	map.solid = true;
	stock::bytes_copy ( world::world_add ( game, ground, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, ground, game.types.tile_map_2d ), &map, sizeof ( map ) );
	play::tiling_set ( game, ground, 0, 0, 1 );
	play::tiling_set ( game, ground, 2, 2, 1 );
	area.flat = true;
	area.from = { 2.0f, 2.0f, 0.0f };
	area.shape.size = { 8.0f, 8.0f, 1.0f };
	report.expect ( play::probing_run ( game, area, met, nullptr, 3 ) == 1 && probing_is ( met [ 0 ].what, ground ), "a tile map touched at two separate tiles is listed once" );

}

void tests::probing_nearest_measures_to_the_surface ( check& report ) {

	probing_bench bench;
	lathe::probe near;
	lathe::hit met;

	probing_bench_start ( bench );
	near.kind = lathe::PROBE_NEAREST;
	near.from = { 3.2f, 0.0f, 0.0f };
	near.distance = 5.0f;
	report.expect ( play::probing_run ( bench.bodies.game, near, &met, nullptr, 1 ) == 1 && probing_is ( met.what, bench.wall ) && probing_near ( met.distance, 0.7f ) && probing_near ( met.point.x, 2.5f ) && probing_near ( met.normal.x, 1.0f ), "0.7 m from the wall's face and 1.09 m from the slab's edge, the wall is nearest" );

	near.distance = 0.5f;
	report.same ( play::probing_run ( bench.bodies.game, near, &met, nullptr, 1 ), 0, "within half a meter there is nothing" );

	near.from = { 8.0f, 0.1f, 0.0f };
	report.expect ( play::probing_run ( bench.bodies.game, near, &met, nullptr, 1 ) == 1 && probing_is ( met.what, bench.ball ) && met.distance == 0.0f, "from inside the ball the distance is zero" );

}

void tests::probing_flat_probes_ask_the_2d_world ( check& report ) {

	probing_bench bench;
	world::world& game = bench.bodies.game;
	lathe::probe line;
	lathe::passage met [ 2 ];
	lathe::hit hit;

	probing_bench_start ( bench );

	world::entity crate = bodies_flat ( game, 3.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	world::entity disc = bodies_flat ( game, 6.0, 0.0, lathe::COLLIDER_2D_CIRCLE, false );

	probing_name_surface ( game, crate, true, "wood" );
	line.kind = lathe::PROBE_THROUGH;
	line.flat = true;
	line.direction = { 1.0f, 0.0f, 0.0f };
	line.distance = 20.0f;
	report.expect ( play::probing_run ( game, line, nullptr, met, 2 ) == 2 && probing_is ( met [ 0 ].what, crate ) && probing_is ( met [ 1 ].what, disc ) && probing_near ( met [ 0 ].from, 2.5f ) && probing_near ( met [ 0 ].thickness ( ), 1.0f ) && probing_near ( met [ 1 ].from, 5.5f ), "a flat line meets the 2D crate and disc and none of the 3D bodies" );
	report.expect ( met [ 0 ].surface == lathe::event_key ( "wood" ), "with the 2D collider's surface" );

	line.kind = lathe::PROBE_SWEEP;
	line.shape.shape = lathe::COLLIDER_CAPSULE;
	line.shape.radius = 0.3f;
	line.shape.height = 1.6f;
	report.expect ( play::probing_run ( game, line, &hit, nullptr, 1 ) == 1 && probing_near ( hit.distance, 2.2f ) && hit.normal.z == 0.0f, "a capsule of 0.3 m sweeps 2.2 m to the crate" );

	line.kind = lathe::PROBE_NEAREST;
	line.from = { 6.0f, 1.5f, 0.0f };
	report.expect ( play::probing_run ( game, line, &hit, nullptr, 1 ) == 1 && probing_is ( hit.what, disc ) && probing_near ( hit.distance, 1.0f ) && probing_near ( hit.normal.y, 1.0f ), "and the disc's top is the nearest point, 1 m below" );

}

void tests::probing_batches_match_probes_asked_alone ( check& report ) {

	probing_bench bench;
	world::world& game = bench.bodies.game;
	stock::list < lathe::probe > list;
	stock::list < lathe::hit > alone;
	stock::list < lathe::hit > batch;
	jobs::pool workers;
	int32_t met = 0;
	int32_t different = 0;

	probing_bench_start ( bench );
	bodies_flat ( game, 3.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	bodies_size ( game, probing_pool ( game, bodies_solid ( game, 4.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false ) ), 4.0f, 3.0f, 2.0f );
	alone.resize ( PROBING_PROBES );
	batch.resize ( PROBING_PROBES );
	workers.start ( 4 );

	for ( int32_t i = 0; i < PROBING_PROBES; i++ ) {

		lathe::probe& one = list.emplace ( );

		one.kind = i % 5 == 4 ? lathe::PROBE_WATER : static_cast < uint32_t > ( i % 5 );
		one.flat = i % 3 == 0;
		one.from = { static_cast < float > ( i % 10 ), static_cast < float > ( i % 7 ) * 0.2f, 0.0f };
		one.direction = { 1.0f, static_cast < float > ( i % 5 ) * 0.1f - 0.2f, 0.0f };
		one.distance = 4.0f;
		met += play::probing_run ( game, one, &alone [ i ], nullptr, 1 ) > 0 ? 1 : 0;

	}

	for ( int32_t round = 0; round < 2; round++ ) {

		play::probing_many ( game, list.data ( ), PROBING_PROBES, batch.data ( ), round == 0 ? nullptr : &workers );

		for ( int32_t i = 0; i < PROBING_PROBES; i++ )
			different += stock::bytes_equal ( &alone [ i ], &batch [ i ], sizeof ( lathe::hit ) ) ? 0 : 1;

	}

	workers.stop ( );
	report.expect ( met > PROBING_PROBES / 4 && met < PROBING_PROBES, "some of the thousand probes, of five kinds in 2D and 3D, meet a body and some meet nothing" );
	report.same ( different, 0, "in one batch each answer has the same bits as the probe asked alone, on one thread or five" );

}

world::entity tests::probing_pool ( world::world& game, world::entity one ) {

	lathe::force_zone_3d water;

	water.kind = lathe::ZONE_WATER;
	world::cells_edit < lathe::collider_3d > ( game, one, game.types.collider_3d )->sensor = true;
	stock::bytes_copy ( world::world_add ( game, one, game.types.force_zone_3d ), &water, sizeof ( water ) );

	return one;

}

void tests::probing_water_tells_surface_and_depth ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	lathe::enclosure hull;
	lathe::force_zone_2d brook;
	lathe::force_zone_3d wind;
	lathe::probe what;
	lathe::hit met;

	bodies_bench_start ( bench );

	world::entity sea = probing_pool ( game, bodies_solid ( game, 0.0, -5.0, 0.0, TYPES_COLLIDER_BOX, false ) );
	world::entity tub = probing_pool ( game, bodies_solid ( game, 4.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false ) );
	world::entity lake = probing_pool ( game, bodies_solid ( game, 5000.0, 60.0, 0.0, TYPES_COLLIDER_BOX, false ) );
	world::entity ship = enclosing_make ( bench, hull, 0.0, 100.0, 0.0 );
	world::entity bath = probing_pool ( game, enclosing_solid ( bench, ship, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false ) );
	world::entity pond = bodies_flat ( game, 0.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	world::entity draft = bodies_solid ( game, -10.0, 1.0, 0.0, TYPES_COLLIDER_BOX, false );

	bodies_size ( game, sea, 40.0f, 10.0f, 40.0f );
	bodies_size ( game, tub, 2.0f, 2.0f, 2.0f );
	bodies_size ( game, lake, 10.0f, 4.0f, 10.0f );
	bodies_size ( game, bath, 4.0f, 2.0f, 4.0f );
	enclosing_put ( bench, ship, { 0.0, 100.0, 0.0 }, stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::pi_float / 6.0f ) );
	brook.kind = lathe::ZONE_WATER;
	world::cells_edit < lathe::collider_2d > ( game, pond, game.types.collider_2d )->sensor = true;
	stock::bytes_copy ( world::world_add ( game, pond, game.types.force_zone_2d ), &brook, sizeof ( brook ) );
	world::cells_edit < lathe::collider_3d > ( game, draft, game.types.collider_3d )->sensor = true;
	stock::bytes_copy ( world::world_add ( game, draft, game.types.force_zone_3d ), &wind, sizeof ( wind ) );

	auto ask = [ & ] ( float x, float y, float above ) {

		what.kind = lathe::PROBE_WATER;
		what.from = { x, y, 0.0f };
		what.distance = above;
		met = lathe::hit ( );

		return play::probing_run ( game, what, &met, nullptr, 1 ) > 0;

	};

	report.expect ( ask ( -6.0f, -3.0f, 0.0f ) && probing_is ( met.what, sea ) && probing_near ( met.distance, 3.0f ) && probing_near ( met.point.y, 0.0f ) && probing_near ( met.point.x, -6.0f ), "three meters down in the sea its surface is three meters up" );
	report.expect ( probing_near ( met.normal.y, 1.0f ), "and level" );
	report.expect ( !ask ( -6.0f, 0.5f, 0.0f ) && !ask ( -6.0f, 0.5f, 0.4f ), "half a meter over it is no water, nor within 0.4 m" );
	report.expect ( ask ( -6.0f, 0.5f, 0.6f ) && probing_near ( met.distance, -0.5f ) && probing_near ( met.point.y, 0.0f ), "but within 0.6 m, half a meter down" );
	report.expect ( !ask ( -30.0f, -3.0f, 0.0f ) && !ask ( -6.0f, -11.0f, 0.0f ), "beside the sea and under its floor there is none" );
	report.expect ( !ask ( -10.0f, 1.0f, 0.5f ), "and wind is not water" );
	report.expect ( ask ( 4.0f, -0.5f, 0.0f ) && probing_is ( met.what, tub ) && probing_near ( met.distance, 1.5f ), "where a tub stands in the sea, its higher surface counts" );
	report.expect ( ask ( 5001.0f, 61.0f, 0.0f ) && probing_is ( met.what, lake ) && probing_near ( met.distance, 1.0f ) && met.point.x == 5001.0f, "a lake five kilometers out is as exact" );
	report.expect ( ask ( 0.0f, 100.0f, 0.0f ) && probing_is ( met.what, bath ) && probing_near ( met.distance, 1.0f ), "in a ship that leans, a bath is as deep as aboard" );
	report.expect ( probing_near ( met.normal.x, -0.5f ) && probing_near ( met.point.x, -0.5f ) && stock::abs ( met.point.y - 100.866f ) < 0.001f, "and its surface leans with the ship" );
	what.flat = true;
	report.expect ( ask ( 0.25f, 0.0f, 0.0f ) && probing_is ( met.what, pond ) && probing_near ( met.distance, 0.5f ) && met.point.z == 0.0f, "in 2D it asks the 2D water" );

}

void tests::probing_ask ( lathe::context& at ) {

	probing_answers& said = probing_answered;
	lathe::rays sight;
	lathe::collider_3d box;
	lathe::collider_2d plank;
	lathe::hit met [ 3 ];
	lathe::probe list [ 2 ];
	lathe::entity seer;

	sight.at = &at;
	stock::bytes_copy ( &seer, &said.seer, 8 );
	plank.size = { 2.0f, 0.2f };
	sight.sweep_3d ( box, { 0.0f, 0.0f, 0.0f }, lathe::quaternion ( ), { 1.0f, 0.0f, 0.0f }, 9.0f, said.swept );
	sight.sweep_2d ( plank, { 0.0f, 0.0f }, 1.57079633f, { 1.0f, 0.0f }, 9.0f, said.swept_flat );
	sight.nearest_3d ( { 0.0f, 0.0f, 0.0f }, 9.0f, said.near );
	sight.nearest_2d ( { 0.0f, 0.0f }, 9.0f, said.near_flat );
	said.touched = sight.touching_3d ( box, { 2.4f, 0.0f, 0.0f }, lathe::quaternion ( ), met, 3 );
	said.touched_flat = sight.touching_2d ( plank, { 3.0f, 1.2f }, 1.57079633f, met, 3 );
	said.crossed = sight.through_3d ( { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 20.0f, said.across, 3 );
	said.crossed_flat = sight.through_2d ( { 0.0f, 0.0f }, { 1.0f, 0.0f }, 20.0f, &said.across_flat, 1 );
	said.crossed_seen = sight.through_3d ( { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 20.0f, said.seen, 1, 0xFFFFFFFFu, lathe::entity ( ), seer, 0.25f );
	list [ 0 ].direction = { 1.0f, 0.0f, 0.0f };
	list [ 0 ].distance = 9.0f;
	list [ 1 ] = list [ 0 ];
	list [ 1 ].seer = seer;
	sight.many ( list, 2, said.batch );
	said.wet = sight.water_3d ( { 1.0f, 20.0f, 0.0f }, 0.0f, said.water );
	said.wet_flat = sight.water_2d ( { 1.0f, 20.0f }, 0.0f, said.water_flat );

}

int32_t tests::probing_entry ( lathe::registry* into ) {

	lathe::system_info ask;

	lathe::engine_calls = into->calls;
	ask.name = "probing_ask";
	ask.run = probing_ask;

	return into->calls->system_add ( into, &ask ) >= 0 ? 0 : 1;

}

int32_t tests::probing_rewound ( void* rewinder, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	const world::entity target = *static_cast < const world::entity* > ( rewinder );
	uint8_t* cell = world::world_write ( in, target, in.types.position );
	double at [ 3 ] = { };
	const double before [ 3 ] = { 3.0 + static_cast < double > ( what.moment ), 0.0, 0.0 };

	stock::bytes_copy ( at, cell, 24 );
	stock::bytes_copy ( cell, before, 24 );

	int32_t found = play::probing_run ( in, what, hits, passages, most );

	stock::bytes_copy ( world::world_write ( in, target, in.types.position ), at, 24 );

	return found;

}

void tests::probing_game_code_asks_every_kind ( check& report ) {

	probing_bench bench;
	world::world& game = bench.bodies.game;
	world::schedule plan;
	code::module_host host;
	stock::text why;

	probing_bench_start ( bench );
	bodies_flat ( game, 3.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	probing_pool ( game, bodies_solid ( game, 1.0, 20.0, 0.0, TYPES_COLLIDER_BOX, false ) );
	probing_answered = probing_answers ( );
	probing_answered.seer = world::world_create ( game );
	code::module_host_start ( host, game, plan );
	host.output.probe = play::probing_run;
	host.output.probe_many = play::probing_many;
	host.output.rewinder = &bench.wall;
	host.output.probe_seen = probing_rewound;

	if ( !report.expect ( code::module_register ( host, probing_entry, why ) && world::schedule_build ( plan ), why.get ( ) ) )
		return;

	world::schedule_tick ( plan, game, nullptr );

	const probing_answers& said = probing_answered;

	report.expect ( probing_near ( said.swept.distance, 1.0f ) && probing_near ( said.near.distance, 1.5f ), "a box swept from the origin stops 1 m on and the nearest surface is 1.5 m away" );
	report.expect ( probing_near ( said.swept_flat.distance, 2.4f ) && probing_near ( said.near_flat.distance, 2.5f ), "a plank turned upright, 0.2 m thick, sweeps 2.4 m to a 2D crate 2.5 m away" );
	report.expect ( said.touched == 1 && said.touched_flat == 1, "a box over the wall touches it alone, and the upright plank above the crate reaches down to it" );
	report.expect ( said.crossed == 3 && probing_near ( said.across [ 1 ].thickness ( ), 1.41421f ) && said.crossed_flat == 1 && probing_near ( said.across_flat.thickness ( ), 1.0f ), "lines through both worlds give every thickness" );
	report.expect ( said.crossed_seen == 3 && probing_near ( said.seen [ 0 ].from, 2.75f ) && probing_is ( said.seen [ 0 ].what, bench.wall ), "a line with a seer goes to the rewound world, at the moment asked for" );
	report.expect ( probing_near ( said.batch [ 0 ].distance, 1.5f ) && probing_near ( said.batch [ 1 ].distance, 2.5f ), "and in a batch only the probe with a seer does" );
	report.expect ( said.wet && !said.wet_flat && probing_near ( said.water.distance, 0.5f ) && probing_near ( said.water.point.y, 20.5f ), "the middle of a pool is half its height deep, and the 2D world has no water there" );
	lathe::engine_calls = nullptr;
	code::module_host_stop ( host );

}

void tests::probing_tests ( suite& into ) {

	into.add ( "probing_lines_list_every_entry_and_exit", probing_lines_list_every_entry_and_exit );
	into.add ( "probing_lines_tell_which_end_is_inside", probing_lines_tell_which_end_is_inside );
	into.add ( "probing_sweeps_stop_at_first_touch", probing_sweeps_stop_at_first_touch );
	into.add ( "probing_touching_lists_each_entity_once", probing_touching_lists_each_entity_once );
	into.add ( "probing_nearest_measures_to_the_surface", probing_nearest_measures_to_the_surface );
	into.add ( "probing_flat_probes_ask_the_2d_world", probing_flat_probes_ask_the_2d_world );
	into.add ( "probing_water_tells_surface_and_depth", probing_water_tells_surface_and_depth );
	into.add ( "probing_batches_match_probes_asked_alone", probing_batches_match_probes_asked_alone );
	into.add ( "probing_game_code_asks_every_kind", probing_game_code_asks_every_kind );

}