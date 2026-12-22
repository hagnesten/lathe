#include "tests/stored_tests/stored_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/models_tests/models_tests.h"
#include "content/packs/mounting/mounting.h"
#include "content/cooking/serving/serving.h"
#include "models/gltf/gltf.h"
#include "models/loading/loading.h"
#include "models/stored/stored.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"

void tests::stored_models_come_back_whole ( check& report ) {

	for ( int32_t skinned = 0; skinned < 2; skinned++ ) {

		stock::list < uint8_t > file;
		stock::list < uint8_t > once;
		stock::list < uint8_t > twice;
		models::model made;
		models::model back;
		stock::text why;

		if ( skinned == 1 )
			models_skin_glb ( false, file );
		else
			models_door_glb ( file );

		bool fine = models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why );

		models::model_image picture;
		models::model_morph morph;

		picture.name = stock::text ( "hat" );
		picture.bytes = file;
		made.images.push ( picture );
		made.parts [ 0 ].image = 0;
		morph.node = 0;
		morph.first_vertex = 1;
		morph.count = 2;
		morph.positions.fill ( 6, 0.5f );
		made.morphs.push ( morph );
		fine = fine && models::stored_write ( made, once ) && models::stored_is ( once.data ( ), once.count ( ) ) && models::stored_read ( once.data ( ), once.count ( ), back, why );
		report.expect ( fine && models::stored_write ( back, twice ) && once.count ( ) == twice.count ( ) && stock::bytes_equal ( once.data ( ), twice.data ( ), once.count ( ) ), why.empty ( ) ? "a stored model reads back and writes the same bytes again" : why.get ( ) );
		report.expect ( back.vertices.count ( ) == made.vertices.count ( ) && back.clips.count ( ) == made.clips.count ( ) && back.clips [ 0 ].name == made.clips [ 0 ].name && back.nodes [ 0 ].name == made.nodes [ 0 ].name && back.images [ 0 ].bytes.count ( ) == file.count ( ) && back.skins.count ( ) == skinned && back.high [ 1 ] == made.high [ 1 ], "with its names, clips, skins, pictures and bounds" );

	}

}

void tests::stored_models_refuse_damage ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > whole;
	models::model made;
	stock::text why;
	stock::random_state random = stock::random_seeded ( 11 );
	int32_t taken = 0;
	bool sane = true;

	models_skin_glb ( false, file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ) && models::stored_write ( made, whole ), "a skinned model is stored" ) )
		return;

	for ( int32_t size = 0; sane && size < whole.count ( ); size++ )
		sane = !models::stored_read ( whole.data ( ), size, made, why ) && made.vertices.empty ( );

	report.expect ( sane, "a model cut anywhere is refused" );

	for ( int32_t round = 0; sane && round < STORED_TESTS_ROUNDS; round++ ) {

		stock::list < uint8_t > hurt = whole;
		int32_t hits = 1 + static_cast < int32_t > ( stock::random_below ( random, 4 ) );

		for ( int32_t i = 0; i < hits; i++ )
			hurt [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( hurt.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		if ( !models::stored_read ( hurt.data ( ), hurt.count ( ), made, why ) )
			continue;

		stock::list < stock::matrix4 > deltas;
		stock::list < float > weights;

		taken++;
		models::model_pose ( made.nodes, made.clips.empty ( ) ? nullptr : &made.clips [ 0 ], 0.4f, deltas );
		models::model_weights ( made.nodes, made.clips.empty ( ) ? nullptr : &made.clips [ 0 ], 0.4f, weights );
		models::model_skin_rest ( made );
		sane = deltas.count ( ) == made.nodes.count ( );

	}

	report.expect ( sane && taken > 0 && taken < STORED_TESTS_ROUNDS, "changed bytes are refused, or give a model that is safe to pose" );

}

void tests::stored_models_ship_with_their_settings ( check& report ) {

	stock::text root;
	stock::text why;
	ship::ship_request asked;
	ship::ship_result made;
	models::model shape;
	content::serving_hold served;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stored", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );
	stock::text out = stock::path_join ( root, "out" );

	os::folder_create ( game );
	os::folder_create ( out );
	os::folder_create ( stock::path_join ( game, "models" ) );
	build_write ( game, "models/box.obj", "mtllib box.mtl\nv 0 0 0\nv 100 0 0\nv 0 0 50\nusemtl red\nf 1 2 3\n" );
	build_write ( game, "models/box.mtl", "newmtl red\nKd 1 0 0\n" );
	build_write ( game, "models/import.defaults", "lathe defaults 1\nmodel scale \"0.01\"\nmodel up \"z\"\n" );
	served.open ( game );
	asked.name = stock::text ( "Box" );
	asked.content = game;
	asked.build = stock::path_join ( root, "build" );
	asked.out = out;

	bool fine = ship::ship_files ( asked, stock::text ( "lathe scene 1\n@1 entity\n@1 model_3d.path \"models/box.obj\"\n" ), made ) && ship::ship_code_files ( asked, made ) && ship::ship_pack ( asked, made );

	served.close ( );
	report.expect ( fine && made.packed.count ( ) == 1 && made.packed [ 0 ].path == "models/box.obj", made.problem.empty ( ) ? "a model ships as one file, its materials inside" : made.problem.get ( ) );
	report.expect ( content::mounting_add ( out, ship::player_pack ( out, asked.name, 0 ), why ) && models::model_load ( stock::path_join ( out, "models/box.obj" ), shape, why ), why.empty ( ) ? "the player loads it from the pack" : why.get ( ) );
	report.expect ( shape.high [ 0 ] > 0.999f && shape.high [ 0 ] < 1.001f && shape.high [ 1 ] > 0.499f && shape.high [ 1 ] < 0.501f && shape.parts.count ( ) == 1 && shape.parts [ 0 ].color [ 1 ] < 0.01f, "as its import settings made it: a hundredth of the size, with Z turned up, and red" );
	content::mounting_drop ( out );
	os::folder_remove_tree ( root );

}

void tests::stored_tests ( suite& into ) {

	into.add ( "stored_models_come_back_whole", stored_models_come_back_whole );
	into.add ( "stored_models_refuse_damage", stored_models_refuse_damage );
	into.add ( "stored_models_ship_with_their_settings", stored_models_ship_with_their_settings );

}