#include "tests/fusing_tests/fusing_tests.h"
#include "models/loading/loading.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/latching/latching.h"
#include "workshop/views/space/space.h"
#include "world/world/world.h"

bool tests::fusing_start ( check& report, fusing_bench& bench ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-fusing", bench.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	os::folder_create ( stock::path_join ( bench.root, "project" ) );
	shell_bench_start ( bench );
	bench.opened.file = stock::path_join ( bench.root, "project/test.lathe" );
	bench.opened.folder = stock::path_parent ( bench.opened.file );
	bench.opened.name = stock::text ( "test" );
	bench.at.game = &bench.opened;

	return true;

}

uint64_t tests::fusing_mesh ( fusing_bench& bench, const char* place, const char* color ) {

	uint64_t id = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, id, "position.value", place );
	workshop::journal_set ( bench.doc, id, "mesh_3d.color", color );

	return id;

}

bool tests::fusing_read ( const fusing_bench& bench, const char* path, models::model& out ) {

	stock::text why;

	return models::model_load ( stock::path_join ( bench.root, path ), out, why );

}

bool tests::fusing_near ( float a, float b ) {

	return stock::abs ( a - b ) < 0.001f;

}

bool tests::fusing_faces_outward ( const models::model& made ) {

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		stock::vector3 corners [ 3 ];
		stock::vector3 facing;

		for ( int32_t c = 0; c < 3; c++ ) {

			const models::model_vertex& vertex = made.vertices [ static_cast < int32_t > ( made.indices [ i + c ] ) ];

			corners [ c ] = { vertex.position [ 0 ], vertex.position [ 1 ], vertex.position [ 2 ] };
			facing = facing + stock::vector3 { vertex.normal [ 0 ], vertex.normal [ 1 ], vertex.normal [ 2 ] };

		}

		if ( stock::dot ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ), facing ) < 0.0f )
			return false;

	}

	return !made.indices.empty ( );

}

void tests::fusing_puts_meshes_in_one_model ( check& report ) {

	fusing_bench bench;
	models::model made;

	if ( !fusing_start ( report, bench ) )
		return;

	uint64_t left = fusing_mesh ( bench, "1 0 0", "1 1 1 1" );
	uint64_t right = fusing_mesh ( bench, "3 0 0", "1 0 0 1" );

	bench.at.selection.push ( left );
	bench.at.selection.push ( right );

	int32_t steps = bench.doc.steps.count ( );
	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "selection_merge name=Wall" );

	report.expect ( done.fine && bench.doc.steps.count ( ) == steps + 1 && bench.at.selection.count ( ) == 1, done.message.get ( ) );
	report.expect ( !workshop::journal_entity ( bench.doc, left ).valid ( ) && !workshop::journal_entity ( bench.doc, right ).valid ( ), "the pieces are gone, as one step" );

	if ( report.expect ( fusing_read ( bench, "models/Wall.glb", made ), "the model is written into the game's models folder" ) ) {

		report.expect ( made.parts.count ( ) == 2 && fusing_faces_outward ( made ), "each color is a part, every face still turned outward" );
		report.expect ( fusing_near ( made.low [ 0 ], -1.5f ) && fusing_near ( made.high [ 0 ], 1.5f ), "both cubes keep their places about the middle" );

	}

	if ( done.fine ) {

		world::placed_transform placed = play::drawing_place ( bench.game, workshop::journal_entity ( bench.doc, bench.at.selection [ 0 ] ) );

		report.expect ( fusing_near ( static_cast < float > ( placed.position.x ), 2.0f ), "the model stands in the middle of them" );

	}

	workshop::action_result back = workshop::actions_command ( bench.registry, bench.at, "edit_undo" );

	report.expect ( back.fine && workshop::journal_entity ( bench.doc, left ).valid ( ) && workshop::journal_entity ( bench.doc, right ).valid ( ), "and one undo brings the pieces back" );
	os::folder_remove_tree ( bench.root );

}

void tests::fusing_keeps_materials_apart_and_bodies ( check& report ) {

	fusing_bench bench;

	if ( !fusing_start ( report, bench ) )
		return;

	uint64_t plain = fusing_mesh ( bench, "0 0 0", "1 1 1 1" );
	uint64_t brick = fusing_mesh ( bench, "2 0 0", "1 1 1 1" );
	uint64_t solid = fusing_mesh ( bench, "4 0 0", "1 1 1 1" );

	workshop::journal_set ( bench.doc, brick, "material_3d.file", "\"art/brick.material\"" );
	workshop::journal_set ( bench.doc, solid, "collider_3d.size", "1 1 1" );
	bench.at.selection.push ( plain );
	bench.at.selection.push ( brick );
	bench.at.selection.push ( solid );

	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "selection_merge" );

	report.expect ( done.fine && bench.at.selection.count ( ) == 2, done.message.get ( ) );

	world::entity body = workshop::journal_entity ( bench.doc, solid );

	report.expect ( body.valid ( ) && world::world_has ( bench.game, body, bench.game.types.collider_3d ) && !world::world_has ( bench.game, body, bench.game.types.mesh_3d ), "an entity with a collider stays and only stops drawing" );

	int32_t dressed = 0;

	for ( uint64_t id : bench.at.selection )
		dressed += world::world_has ( bench.game, workshop::journal_entity ( bench.doc, id ), bench.game.types.material_3d ) ? 1 : 0;

	report.expect ( dressed == 1, "the piece with a material file is a model of its own that keeps the material" );
	os::folder_remove_tree ( bench.root );

}

void tests::fusing_joins_models_and_mirrored_pieces ( check& report ) {

	fusing_bench bench;
	models::model once;
	models::model twice;

	if ( !fusing_start ( report, bench ) )
		return;

	uint64_t first = fusing_mesh ( bench, "0 0 0", "1 1 1 1" );
	uint64_t second = fusing_mesh ( bench, "2 0 0", "1 1 1 1" );

	workshop::journal_set ( bench.doc, second, "scale.value", "-1 1 1" );
	bench.at.selection.push ( first );
	bench.at.selection.push ( second );

	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "selection_merge name=Pair" );

	report.expect ( done.fine && fusing_read ( bench, "models/Pair.glb", once ) && fusing_faces_outward ( once ), "a mirrored piece keeps its faces turned outward" );
	bench.at.selection.push ( fusing_mesh ( bench, "1 3 0", "1 1 1 1" ) );
	done = workshop::actions_command ( bench.registry, bench.at, "selection_merge name=Pair" );
	report.expect ( done.fine && fusing_read ( bench, "models/Pair 2.glb", twice ), done.message.get ( ) );
	report.expect ( twice.indices.count ( ) == once.indices.count ( ) / 2 * 3 && twice.parts.count ( ) == 1 && fusing_faces_outward ( twice ), "a merged model merges again with a mesh, like looks in one part, under a name of its own" );
	os::folder_remove_tree ( bench.root );

}

void tests::fusing_refuses_what_it_cannot_keep ( check& report ) {

	fusing_bench bench;

	if ( !fusing_start ( report, bench ) )
		return;

	uint64_t still = fusing_mesh ( bench, "0 0 0", "1 1 1 1" );
	uint64_t moving = fusing_mesh ( bench, "2 0 0", "1 1 1 1" );

	bench.at.selection.push ( still );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "selection_merge" ).fine, "one mesh is nothing to merge" );
	bench.at.selection.push ( moving );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "selection_merge name=\"../out\"" ).fine, "a name cannot lead out of the folder" );
	workshop::journal_set ( bench.doc, moving, "animation_3d.speed", "2" );

	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "selection_merge" );

	report.expect ( !done.fine && workshop::journal_entity ( bench.doc, still ).valid ( ) && workshop::journal_entity ( bench.doc, moving ).valid ( ), done.message.get ( ) );
	workshop::journal_remove ( bench.doc, moving, "animation_3d" );
	done = workshop::actions_command ( bench.registry, bench.at, "selection_merge keep=true" );
	report.expect ( done.fine && workshop::journal_entity ( bench.doc, still ).valid ( ) && workshop::journal_entity ( bench.doc, moving ).valid ( ), "keep leaves the pieces beside the new model" );
	os::folder_remove_tree ( bench.root );

}

void tests::fusing_models_are_picked_by_their_faces ( check& report ) {

	fusing_bench bench;
	const float ahead [ 3 ] = { 0.0f, 0.0f, -1.0f };
	const double gap [ 3 ] = { 2.0, 0.0, 5.0 };
	const double cube [ 3 ] = { 4.0, 0.2, 5.0 };
	float distance = 0.0f;

	if ( !fusing_start ( report, bench ) )
		return;

	bench.at.selection.push ( fusing_mesh ( bench, "0 0 0", "1 1 1 1" ) );
	bench.at.selection.push ( fusing_mesh ( bench, "4 0 0", "1 1 1 1" ) );

	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "selection_merge name=Posts" );

	if ( report.expect ( done.fine && bench.at.selection.count ( ) == 1, done.message.get ( ) ) ) {

		workshop::shell& made = bench.made;
		uint64_t id = bench.at.selection [ 0 ];

		made.doc = &bench.doc;
		made.selected = id;
		workshop::latching_root ( made.latches, bench.root );

		world::placed_transform body = workshop::views_space_body ( made, bench.game, workshop::journal_entity ( bench.doc, id ) );

		report.expect ( fusing_near ( body.scale.x, 5.0f ) && fusing_near ( body.scale.y, 1.0f ) && fusing_near ( static_cast < float > ( body.position.x ), 2.0f ), "its box holds the whole model" );
		report.expect ( workshop::views_space_pick ( made, bench.game, cube, ahead, distance ) == id && fusing_near ( distance, 4.5f ), "a ray at one of its cubes picks it, at the face" );
		report.expect ( workshop::views_space_pick ( made, bench.game, gap, ahead, distance ) == 0, "a ray between them goes through" );
		workshop::views_space_focus ( made, bench.game );
		report.expect ( stock::abs ( made.scene.orbit.pivot [ 0 ] - 2.0 ) < 0.01 && made.scene.orbit.distance > 5.0f, "and Frame shows all of it" );

	}

	os::folder_remove_tree ( bench.root );

}

void tests::fusing_tests ( suite& into ) {

	into.add ( "fusing_puts_meshes_in_one_model", fusing_puts_meshes_in_one_model );
	into.add ( "fusing_keeps_materials_apart_and_bodies", fusing_keeps_materials_apart_and_bodies );
	into.add ( "fusing_joins_models_and_mirrored_pieces", fusing_joins_models_and_mirrored_pieces );
	into.add ( "fusing_refuses_what_it_cannot_keep", fusing_refuses_what_it_cannot_keep );
	into.add ( "fusing_models_are_picked_by_their_faces", fusing_models_are_picked_by_their_faces );

}