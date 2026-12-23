#include "tests/heights_tests/heights_tests.h"
#include "image/png/png.h"
#include "navigation/building/sources/sources.h"
#include "os/files/files/files.h"
#include "play/forming/forming.h"
#include "play/heights/heights.h"
#include "play/navigating/navigating.h"
#include "play/probing/probing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"

bool tests::heights_write ( const stock::text& root, heights_form form ) {

	const int32_t last = HEIGHTS_TESTS_SIDE - 1;
	image::picture made;
	stock::list < uint8_t > bytes;

	if ( !made.create ( HEIGHTS_TESTS_SIDE, HEIGHTS_TESTS_SIDE, image::layout::GRAY_ALPHA16 ) )
		return false;

	for ( int32_t i = 0; i < HEIGHTS_TESTS_SIDE * HEIGHTS_TESTS_SIDE; i++ ) {

		int32_t x = i % HEIGHTS_TESTS_SIDE;
		int32_t y = i / HEIGHTS_TESTS_SIDE;
		float value = static_cast < float > ( x ) / static_cast < float > ( last );

		if ( form == heights_form::FAR_EDGE )
			value = y == 0 ? 1.0f : 0.0f;
		else if ( form == heights_form::VALLEY )
			value = static_cast < float > ( stock::abs ( x - 2 ) ) * 0.5f;
		else if ( form == heights_form::HOLED )
			value = 0.0f;

		const float dot [ 4 ] = { value, value, value, form == heights_form::HOLED && x == 1 && y == 1 ? 0.0f : 1.0f };

		made.write ( x, y, dot );

	}

	return image::png_write ( made, bytes ) && os::file_save ( stock::path_join ( root, "land.png" ), bytes ) == os::file_error::NONE;

}

world::entity tests::heights_ground ( forming_bench& bench, lathe::vector3 size ) {

	world::world& game = bench.bodies.game;
	world::entity one = bodies_solid ( game, 0.0, 0.0, 0.0, lathe::COLLIDER_HEIGHTS, false );
	lathe::heights_3d wanted;

	wanted.size = size;
	world::cells_put ( game, one, game.types.heights_3d, wanted );
	forming_name_model ( game, one, game.types.heights_3d, 0, "land.png" );

	return one;

}

float tests::heights_drop ( world::world& game, float x, float z, lathe::vector3* normal ) {

	lathe::probe ray;
	lathe::hit met;

	ray.from = { x, 20.0f, z };
	ray.direction = { 0.0f, -1.0f, 0.0f };
	ray.distance = 40.0f;

	if ( play::probing_run ( game, ray, &met, nullptr, 1 ) == 0 )
		return -1.0f;

	if ( normal )
		*normal = met.normal;

	return 20.0f - met.distance;

}

void tests::heights_are_those_of_the_picture ( check& report ) {

	forming_bench bench;
	lathe::vector3 up;

	if ( !report.expect ( forming_bench_start ( bench ) && heights_write ( bench.root, heights_form::SLOPE ), "a folder with a picture is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity land = heights_ground ( bench, { 8.0f, 4.0f, 12.0f } );

	forming_near ( report, heights_drop ( game, -3.9f, 0.3f, nullptr ), 0.05f, 1.0e-3f, "ground 8 meters wide that rises 4 is a twentieth of a meter up 0.1 from its black side" );
	forming_near ( report, heights_drop ( game, 0.7f, -5.8f, &up ), 2.35f, 1.0e-3f, "and 2.35 m up at 0.7 past its middle" );
	forming_near ( report, up.y, 0.894427f, 1.0e-4f, "its normal leans as one up for two along" );
	forming_near ( report, up.x, -0.447214f, 1.0e-4f, "and away from the high side" );
	forming_near ( report, heights_drop ( game, 4.1f, 0.0f, nullptr ), -1.0f, 1.0e-6f, "nothing is there past its side" );
	forming_near ( report, heights_drop ( game, 0.0f, 6.1f, nullptr ), -1.0f, 1.0e-6f, "nor past its end" );
	world::cells_put ( game, land, game.types.scale, stock::vector3 { 2.0f, 0.5f, 1.0f } );
	forming_near ( report, heights_drop ( game, 6.0f, 0.0f, nullptr ), 1.75f, 1.0e-3f, "a stretched entity stretches it" );
	report.expect ( heights_write ( bench.root, heights_form::FAR_EDGE ), "another picture is written over it" );
	play::forming_forget ( "land.png" );
	forming_near ( report, heights_drop ( game, 0.5f, -5.25f, nullptr ), 1.5f, 1.0e-3f, "the top of the picture is toward -z" );
	forming_near ( report, heights_drop ( game, 0.5f, 5.25f, nullptr ), 0.0f, 1.0e-3f, "and its bottom toward z" );

}

void tests::heights_are_solid_all_over_but_in_holes ( check& report ) {

	forming_bench bench;
	play::navigating_inputs inputs;
	navigation::source_set sources;
	stock::list < stock::vector3 > triangles;
	float costs [ SOURCES_AREAS ] = { };

	if ( !report.expect ( forming_bench_start ( bench ) && heights_write ( bench.root, heights_form::HOLED ), "a folder with a picture with a clear dot is made" ) )
		return;

	world::world& game = bench.bodies.game;

	inputs.solids.push ( heights_ground ( bench, { 4.0f, 1.0f, 4.0f } ) );

	for ( int32_t cell = 0; cell < 16; cell++ ) {

		bool open = cell % 4 < 2 && cell / 4 < 2;
		stock::writer line;

		line.add ( open ? "the four squares round the clear dot are open, and so is square " : "every other square is solid, and so is square " ).number ( cell );
		report.expect ( ( heights_drop ( game, static_cast < float > ( cell % 4 ) - 1.6f, static_cast < float > ( cell / 4 ) - 1.3f, nullptr ) < -0.5f ) == open, line.get ( ) );

	}

	play::navigating_sources ( game, inputs, sources, costs );

	if ( report.same ( sources.solids.count ( ), 1, "navigation takes the ground as one solid" ) )
		navigation::sources_triangles ( sources, sources.solids [ 0 ], triangles );

	report.same ( triangles.count ( ), 12 * 2 * 3, "with two triangles for each of its twelve squares" );

}

void tests::heights_hold_what_lies_on_them ( check& report ) {

	forming_bench bench;

	if ( !report.expect ( forming_bench_start ( bench ) && heights_write ( bench.root, heights_form::VALLEY ), "a folder with a picture of a valley is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity land = heights_ground ( bench, { 16.0f, 2.0f, 16.0f } );
	world::entity ball = bodies_solid ( game, 5.0, 3.0, 0.5, lathe::COLLIDER_SPHERE, true );
	float lowest = 10.0f;
	float farthest = 10.0f;

	world::cells_edit < lathe::rigid_body_3d > ( game, ball, game.types.rigid_body_3d )->angular_damping = 0.6f;

	for ( int32_t tick = 0; tick < 1800; tick++ ) {

		bodies_run ( bench.bodies, 1 );

		stock::vector3d at = bodies_where ( game, ball );
		float ground = stock::abs ( static_cast < float > ( at.x ) ) * 0.25f;

		lowest = stock::min ( lowest, static_cast < float > ( at.y ) - ground );
		farthest = stock::min ( farthest, static_cast < float > ( at.x ) );

	}

	report.expect ( farthest < -0.5f, "a ball let go on one side of a valley rolls up the other" );
	report.expect ( lowest > 0.49f, stock::writer ( ).add ( "its middle never comes nearer to the ground than its radius, got " ).fixed ( lowest, 4 ).get ( ) );
	forming_near ( report, static_cast < float > ( bodies_where ( game, ball ).x ), 0.0f, 0.1f, "and it comes to rest at the bottom" );
	forming_near ( report, static_cast < float > ( bodies_where ( game, ball ).y ), 0.5154f, 0.02f, "between both slopes" );
	forming_move_kind ( game, land, lathe::BODY_DYNAMIC, 0.0f );
	forming_near ( report, heights_drop ( game, 5.0f, 5.0f, nullptr ), -1.0f, 1.0e-6f, "ground given a body that falls is not solid" );
	report.expect ( play::heights_wrong ( game, land ) == "Heights need a still or kinematic body", "and says why" );

}

void tests::heights_follow_their_file_and_size ( check& report ) {

	forming_bench bench;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity land = heights_ground ( bench, { 8.0f, 4.0f, 8.0f } );
	lathe::heights_3d wanted;

	forming_near ( report, heights_drop ( game, 2.0f, 0.0f, nullptr ), -1.0f, 1.0e-6f, "with no picture there is no ground" );
	report.expect ( !play::heights_wrong ( game, land ).empty ( ), "which the inspector says" );
	report.expect ( heights_write ( bench.root, heights_form::SLOPE ), "the picture is made" );
	play::forming_forget ( "land.png" );
	forming_near ( report, heights_drop ( game, 2.0f, 0.0f, nullptr ), 3.0f, 1.0e-3f, "and the ground is there once it is reported" );
	report.expect ( play::heights_wrong ( game, land ).empty ( ), "and nothing is wrong with it" );
	world::cells_read ( game, land, game.types.heights_3d, wanted );
	wanted.size.y = 8.0f;
	world::cells_write ( game, land, game.types.heights_3d, wanted );
	forming_near ( report, heights_drop ( game, 2.0f, 0.0f, nullptr ), 6.0f, 1.0e-3f, "a new size changes it" );

}

void tests::heights_editor_adds_ground ( check& report ) {

	forming_bench bench;
	world::scene_set scenes;
	workshop::action_registry registry;
	workshop::document doc;
	workshop::action_context at;
	image::picture wide;
	stock::list < uint8_t > bytes;
	lathe::heights_3d made;
	lathe::collider_3d collider;

	if ( !report.expect ( forming_bench_start ( bench ) && wide.create ( 9, 5, image::layout::GRAY16 ), "a folder is made" ) )
		return;

	stock::bytes_zero ( wide.pixels, wide.bytes ( ) );
	report.expect ( image::png_write ( wide, bytes ) && os::file_save ( stock::path_join ( bench.root, "wide.png" ), bytes ) == os::file_error::NONE, "with a picture twice as wide as high" );

	world::world& game = bench.bodies.game;
	uint32_t scene = world::scenes_open ( scenes, "memory" );

	at.doc = &doc;
	workshop::actions_builtin ( registry );
	workshop::journal_open ( doc, "memory", game, scenes, scene );

	workshop::action_result added = workshop::actions_command ( registry, at, "heights_add picture=wide.png width=60 height=7" );
	world::entity one = workshop::journal_entity ( doc, workshop::actions_id ( added.value.get ( ) ) );

	if ( !report.expect ( added.fine && world::cells_read ( game, one, game.types.heights_3d, made ) && world::cells_read ( game, one, game.types.collider_3d, collider ), added.message.get ( ) ) )
		return;

	report.same ( collider.shape, lathe::COLLIDER_HEIGHTS, "the ground's collider uses its heights" );
	forming_near ( report, made.size.x, 60.0f, 1.0e-4f, "it is as wide as asked" );
	forming_near ( report, made.size.y, 7.0f, 1.0e-4f, "as high" );
	forming_near ( report, made.size.z, 30.0f, 1.0e-4f, "and as deep as the picture's shape makes it" );
	report.expect ( !workshop::actions_command ( registry, at, "heights_add picture=gone.png" ).fine, "a picture that is not there is refused" );

	stock::text crate = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" ).value;

	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add kind=dynamic id=" ).add ( crate ).get ( ) ).fine, "a crate that falls is made" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "heights_add id=" ).add ( crate ).get ( ) ).fine, "and so is giving the crate ground" );
	workshop::journal_undo ( doc );
	workshop::journal_undo ( doc );
	workshop::journal_undo ( doc );
	report.expect ( !world::entities_alive ( game.entities, one ), "adding it is one step to undo" );

}

void tests::heights_tests ( suite& into ) {

	into.add ( "heights_are_those_of_the_picture", heights_are_those_of_the_picture );
	into.add ( "heights_are_solid_all_over_but_in_holes", heights_are_solid_all_over_but_in_holes );
	into.add ( "heights_hold_what_lies_on_them", heights_hold_what_lies_on_them );
	into.add ( "heights_follow_their_file_and_size", heights_follow_their_file_and_size );
	into.add ( "heights_editor_adds_ground", heights_editor_adds_ground );

}