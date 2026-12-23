#include "tests/readying_tests/readying_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/liquids_tests/liquids_tests.h"
#include "tests/models_tests/models_tests.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/readying/readying.h"
#include "play/solids/solids.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::readying_materials [ READYING_TEST_MATERIALS ] = { "plain.material", "glass.material", "adds.material", "coded.material", "layered.material", "clear.material" };

bool tests::readying_open ( check& report, readying_case& one ) {

	const char* words [ READYING_TEST_MATERIALS ] = { "lathe material 1\nmetal 1\n", "lathe material 1\nglass 1\nbend 1.3\n", "lathe material 1\nblend add\n", "lathe material 1\ncode \"tint.shade\"\n", "lathe material 1\nlayer1 \"plain.material\"\n", "lathe material 1\nblend see_through\nsides both\ncoat 1\n" };
	const uint8_t red [ 4 ] = { 255, 0, 0, 255 };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	stock::list < uint8_t > model;
	stock::list < uint8_t > leaf;
	stock::list < code::module_entry > modules;
	world::world authored;

	if ( !materials_begin ( report, one.worn ) )
		return false;

	models_skin_glb ( false, model );
	models_quad_glb ( "{ \"extensions\": { \"KHR_materials_diffuse_transmission\": { \"diffuseTransmissionFactor\": 1 } } }", nullptr, leaf );

	bool fine = materials_write ( one.worn, "tint.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.z = 1.0;\n\treturn made;\n}\n" ) && materials_picture ( one.worn, "red.tga", "aaaa", red, red ) && os::file_replace ( stock::path_join ( one.worn.root, "body.glb" ), model ) == os::file_error::NONE && os::file_replace ( stock::path_join ( one.worn.root, "leaf.glb" ), leaf ) == os::file_error::NONE;

	for ( int32_t i = 0; i < READYING_TEST_MATERIALS; i++ )
		fine = fine && materials_write ( one.worn, readying_materials [ i ], words [ i ] );

	world::world_start ( authored );
	world::world_start ( one.kept );

	for ( const char* name : readying_materials )
		materials_kept ( one.kept, name, -2.0f, white );

	const int32_t eye [ 3 ] = { authored.types.position, authored.types.camera_3d, authored.types.post_3d };
	const uint32_t kinds [ 2 ] = { lathe::POST_3D_SAMPLES_4, one.creased ? lathe::POST_3D_SAMPLES_4 : lathe::POST_3D_ALIASED };
	const int32_t others [ 3 ] = { authored.types.liquid_3d, authored.types.sprite_3d, authored.types.trail_3d };

	for ( uint32_t kind : kinds ) {

		world::entity made = world::world_create_with ( authored, eye, 3 );
		lathe::post_3d& post = *reinterpret_cast < lathe::post_3d* > ( world::world_write ( authored, made, authored.types.post_3d ) );

		post.anti_aliasing = kind;
		post.see_through = one.mixed ? lathe::POST_3D_MIXED : lathe::POST_3D_SORTED;

	}

	world::world_create_with ( authored, others, 3 );

	if ( one.creased )
		world::world_create_with ( authored, &authored.types.crease_3d, 1 );

	return report.expect ( fine && play::play_start ( one.game, authored, modules ), "a game with two cameras, a liquid, a sprite in depth, a trail and six materials nothing wears yet starts" );

}

bool tests::readying_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	readying_case& one = *static_cast < readying_case* > ( given );
	materials_case& worn = one.worn;
	int32_t worn_at = one.frame / 2 - 1;

	if ( one.frame == 0 && one.readies ) {

		paint.content_root = worn.root;
		play::readying_draw ( one.game, paint );

	}

	worn.items.clear ( );
	worn.ribbons.clear ( );
	worn.ribbons.fill ( RIBBONS_CORNERS, graphics::ribbon_point ( ) );
	worn.anti_aliasing = one.creased || one.frame % 2 == 0 ? POST_SAMPLES_4 : POST_ALIASED;
	worn.crease.strength = one.creased ? 1.0f : 0.0f;
	worn.see_through = one.mixed ? POST_MIXED : POST_SORTED;

	if ( worn_at >= 0 ) {

		const char* name = readying_materials [ worn_at ];
		graphics::mesh_item card = materials_pane ( "", 1.0f, 0.5f );

		card.shape = graphics::solid::CARD;
		card.picture = stock::name ( "red.tga" );
		card.crisp = true;
		worn.items.push ( materials_pane ( name, 1.0f, 0.0f ) );
		worn.items.push ( materials_pane ( name, 1.0f, -1.0f ) );
		worn.items.back ( ).file = stock::name ( "body.glb" );
		worn.items.push ( liquids_box ( name, 0.5f, 0.0f ) );
		worn.items.push ( card );
		worn.items.push ( materials_pane ( "", 1.0f, -1.0f ) );
		worn.items.back ( ).file = stock::name ( "leaf.glb" );

		for ( int32_t adds = 0; adds < 2; adds++ ) {

			graphics::mesh_item bare = materials_pane ( "", 0.5f, 0.25f );

			bare.blend = adds > 0 ? MESH_BLEND_ADD : MESH_BLEND_ALPHA;
			bare.color [ 3 ] = 0.5f;
			worn.items.push ( bare );
			bare.ribbon_count = worn.ribbons.count ( );
			worn.items.push ( bare );

		}

	}

	if ( worn_at == 0 )
		play::solids_gather ( one.kept, worn.kept );

	bool fine = materials_fill ( paint, list, &worn );

	one.made.push ( gpu::pipelines_made ( paint.on ) );
	one.frame++;

	return fine;

}

int32_t tests::readying_run ( check& report, gpu::device on, bool readies, bool creased, bool mixed ) {

	readying_case one;
	stock::list < uint8_t > pixels;
	stock::text why;

	one.creased = creased;
	one.mixed = mixed;

	if ( !readying_open ( report, one ) )
		return 0;

	one.readies = readies;

	bool drawn = graphics::offscreen_draw ( on, MATERIALS_TEST_SIZE, MATERIALS_TEST_SIZE, nullptr, readying_fill, &one, pixels, why, ( READYING_TEST_MATERIALS + 1 ) * 2 );

	report.expect ( drawn && one.made.count ( ) == ( READYING_TEST_MATERIALS + 1 ) * 2, why.empty ( ) ? "every frame is drawn" : why.get ( ) );
	play::play_stop ( one.game );
	os::folder_remove_tree ( one.worn.root );

	return drawn ? one.made.back ( ) - one.made [ 1 ] : 0;

}

void tests::readying_look ( check& report, gpu::device on ) {

	report.expect ( readying_run ( report, on, false, false, false ) > READYING_TEST_MATERIALS, "without readying, materials seen for the first time make pipelines in the middle of play" );
	report.same ( readying_run ( report, on, true, false, false ), 0, "with it, none are made once the first frames are drawn" );
	report.same ( readying_run ( report, on, true, true, false ), 0, "nor in a game whose cameras darken creases" );
	report.same ( readying_run ( report, on, true, false, true ), 0, "nor in one whose cameras mix see-through things" );

}

void tests::readying_leaves_nothing_to_make_in_play ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	readying_look ( report, on );
	gpu::device_close ( on );

}

void tests::readying_leaves_nothing_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "readying_leaves_nothing_on_the_graphics_card", report, session ) )
		return;

	readying_look ( report, session.device );
	gpu_end ( session );

}

void tests::readying_finds_what_a_game_may_draw ( check& report ) {

	materials_case one;
	stock::list < content::billet_source > packed;
	stock::list < stock::text > files;
	content::billet_source source;
	stock::list < uint8_t > leaf;
	content::billet_report wrote;
	graphics::ready_wish wish;
	stock::text why;

	if ( !materials_begin ( report, one ) )
		return;

	stock::text loose = stock::path_join ( one.root, "game" );
	stock::text pack = stock::path_join ( one.root, "game.billet" );

	materials_write ( one, "packed.material", "lathe material 1\n" );
	source.path = stock::text ( "deep/packed.material" );
	source.file = stock::path_join ( one.root, "packed.material" );
	packed.push ( source );

	bool fine = os::folder_ready ( stock::path_join ( loose, ".lathe" ) ) && materials_write ( one, "game/loose.material", "lathe material 1\n" ) && materials_write ( one, "game/.lathe/kept.material", "lathe material 1\n" ) && materials_write ( one, "game/level.scene", "lathe scene 1\n@1 entity\n@1 liquid_3d.level 0.5\n@2 entity\n@2 light_2d.radius 4\n" );

	report.expect ( fine && content::billet_write ( pack, packed, nullptr, wrote, why ) && content::mounting_add ( loose, pack, why ), why.empty ( ) ? "a game has a loose material and a packed one" : why.get ( ) );
	play::readying_files ( loose, files );
	report.expect ( files.count ( ) == 3 && files.find ( stock::text ( "deep/packed.material" ) ) >= 0 && files.find ( stock::text ( "loose.material" ) ) >= 0 && files.find ( stock::text ( "level.scene" ) ) >= 0, "both are found, and what the editor keeps for itself is not" );
	play::readying_scene ( stock::path_join ( loose, "level.scene" ), wish );
	models_quad_glb ( "{ \"extensions\": { \"KHR_materials_diffuse_transmission\": { \"diffuseTransmissionFactor\": 1 } } }", nullptr, leaf );
	fine = os::file_replace ( stock::path_join ( one.root, "leaf.glb" ), leaf ) == os::file_error::NONE;
	report.expect ( fine && play::readying_thin ( stock::path_join ( one.root, "leaf.glb" ) ), "a model that lets light through is found by its description" );
	leaf.cut ( 40 );
	os::file_replace ( stock::path_join ( one.root, "leaf.glb" ), leaf );
	report.expect ( !play::readying_thin ( stock::path_join ( one.root, "leaf.glb" ) ) && !play::readying_thin ( stock::path_join ( one.root, "none.gltf" ) ), "a cut off file and a missing one are passed over" );
	report.expect ( wish.liquids && wish.lights && !wish.reliefs && !wish.skins, "a level that is not open yet asks for its liquid and its 2D light, and for nothing it does not hold" );
	content::mounting_drop ( loose );
	os::folder_remove_tree ( one.root );

}

void tests::readying_tests ( suite& into ) {

	into.add ( "readying_leaves_nothing_to_make_in_play", readying_leaves_nothing_to_make_in_play );
	into.add ( "readying_leaves_nothing_on_the_graphics_card", readying_leaves_nothing_on_the_graphics_card );
	into.add ( "readying_finds_what_a_game_may_draw", readying_finds_what_a_game_may_draw );

}