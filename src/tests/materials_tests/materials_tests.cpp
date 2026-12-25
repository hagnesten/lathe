#include "tests/materials_tests/materials_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/materials/materials.h"
#include "graphics/offscreen/offscreen.h"
#include "gpu/formats/formats.h"
#include "image/tga/tga.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "models/finishing/finishing.h"
#include "models/materials/materials.h"
#include "models/wires/files/files.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/solids/solids.h"
#include "world/cells/cells.h"
#include "stock/math/half/half.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::materials_begin ( check& report, materials_case& one ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun [ c ] = c == 2 ? -1.0f : 0.0f;
		one.light.sun_color [ c ] = 1.0f;
		one.light.ambient [ c ] = 0.0f;

	}

	one.light.output = MESH_OUTPUT_ALBEDO;

	return report.expect ( os::folder_temp_make ( "lathe-materials", one.root ) == os::file_error::NONE, "a folder for the materials is made" );

}

bool tests::materials_write ( const materials_case& one, const char* name, const char* words ) {

	return os::file_replace ( stock::path_join ( one.root, name ), words, stock::length ( words ) ) == os::file_error::NONE;

}

bool tests::materials_picture ( const materials_case& one, const char* name, const char* order, const uint8_t* a, const uint8_t* b ) {

	image::picture made;
	stock::list < uint8_t > file;

	made.create ( 4, 1, image::layout::RGBA8 );

	for ( int32_t x = 0; x < 4; x++ )
		stock::bytes_copy ( made.row ( 0 ) + x * 4, order [ x ] == 'a' ? a : b, 4 );

	return image::tga_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, name ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

graphics::mesh_item tests::materials_pane ( const char* material, float across, float away ) {

	graphics::mesh_item made;
	stock::matrix4 place = stock::translation ( { 0.0f, 0.0f, away } ) * stock::scaling ( { across, across, 0.01f } );

	stock::bytes_copy ( made.model, &place, 64 );
	made.material = stock::name ( material );

	return made;

}

world::entity tests::materials_kept ( world::world& in, const char* material, float away, const float* color ) {

	const int32_t types [ 4 ] = { in.types.position, in.types.scale, in.types.mesh_3d, in.types.material_3d };
	const double place [ 3 ] = { 0.0, 0.0, away };
	const float scale [ 3 ] = { 2.0f, 2.0f, 0.01f };
	world::entity one = world::world_create_with ( in, types, 4 );
	world::store_handle named;

	world::store_text_set ( in.data, named, material );
	stock::bytes_copy ( world::world_write ( in, one, in.types.position ), place, 24 );
	stock::bytes_copy ( world::world_write ( in, one, in.types.scale ), scale, 12 );
	stock::bytes_copy ( world::world_write ( in, one, in.types.mesh_3d ) + 4, color, 16 );
	stock::bytes_copy ( world::world_write ( in, one, in.types.material_3d ), &named, 8 );

	return one;

}

bool tests::materials_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	materials_case& one = *static_cast < materials_case* > ( given );
	graphics::scene_view view;
	stock::matrix4 both = stock::perspective ( 2.0f * stock::atan ( 1.0f / 3.0f ), 1.0f, 0.1f, 100.0f ) * stock::look_at ( one.eye, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );

	paint.content_root = one.root;

	if ( one.frame >= one.later_from && one.later && ( !materials_write ( one, "one.material", one.later ) || graphics::canvas_reload ( paint, stock::path_join ( one.root, "one.material" ) ) != 1 ) )
		return false;

	view.time = one.frame * one.time_step;
	one.frame++;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( view.eye, &one.eye, 12 );
	view.light = one.light;

	if ( one.slide != 0.0f && one.frame > 1 )
		one.items [ 0 ].model [ 12 ] += one.slide;

	if ( one.playing != 0.0f && one.frame > 1 )
		one.items [ one.items.count ( ) - 1 ].clip_time += one.playing;

	if ( !one.waving.empty ( ) )
		one.items [ one.items.count ( ) - 1 ].sheet = one.waving [ stock::min ( one.frame, one.waving.count ( ) ) - 1 ];

	one.sheets_kept = stock::max ( paint.around.sheeting.bodies.count ( ), paint.shading.sheeting.bodies.count ( ) );
	one.lacking = paint.shading.lacking;

	view.light.origin [ 0 ] += one.frame * one.origin_step;
	view.items = one.items;
	view.movers = one.movers;
	view.decals = one.decals;
	view.filters = one.filters;
	view.living = one.living;
	view.flares = one.flares;
	view.flare = one.flare;
	view.haze = one.haze;
	view.clouds = one.clouds;
	view.surrounds = one.surrounds;
	view.running = one.running;
	one.surrounds_drawn = paint.meshes.surrounds.drawn;
	view.ribbons = one.ribbons;

	if ( one.shaped_frames == 0 || one.frame <= one.shaped_frames )
		view.shaped = one.shaped;

	one.files = 0;

	for ( const graphics::mesh_model_slot& file : paint.meshes.files )
		one.files += file.points.value ? 1 : 0;
	view.moved_over = one.moved_over;

	if ( one.moved_over > 0.0 ) {

		graphics::streak_mover mover;

		stock::bytes_copy ( mover.model, one.items [ 0 ].model, 64 );
		stock::bytes_copy ( mover.before, one.items [ 0 ].model, 64 );
		mover.before [ 12 ] -= one.slide * static_cast < float > ( one.moved_over / one.time_step );
		view.movers.push ( mover );

	}

	view.shared = one.shared;
	view.wind = one.wind;
	one.wind.turns += one.blowing;
	one.shadow_draws = paint.meshes.shadow_draws;
	one.triangles = static_cast < int32_t > ( paint.meshes.triangles );
	one.draws = paint.meshes.draws;
	one.kept_draws = paint.meshes.standing.draws;
	paint.meshes.standing.draws = 0;
	paint.meshes.palettes.apart = one.apart;

	if ( one.hued && one.frame == 2 ) {

		for ( graphics::solid_point& point : paint.meshes.solids.points )
			for ( int32_t k = 0; k < 3; k++ )
				point.tint [ k ] = stock::half_from_float ( stock::saturate ( point.position [ k ] + 0.5f ) );

		paint.meshes.filled = false;

	}

	for ( const graphics::mesh_model_slot& file : paint.meshes.files )
		for ( const models::model_part& part : file.parts )
			one.levels = part.level_count;

	view.post.anti_aliasing = one.anti_aliasing;
	view.post.see_through = one.see_through;
	view.post.crease = one.crease;
	view.post.mirror = one.mirror;
	view.post.spill = one.spill;
	view.post.focus = one.focus;
	view.post.motion = one.motion;
	view.detail = one.detail;
	view.scaling = one.scaling;
	view.post.grain = one.grain;
	view.post.grain_size = one.grain_size;
	view.standing = one.kept.used > 0 ? &one.kept : nullptr;

	bool taken = graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( one.size ), static_cast < float > ( one.size ) );

	if ( taken )
		one.drawn_wide = paint.targets [ paint.scenes [ 0 ].target ].width;

	return taken;

}

bool tests::materials_draw ( check& report, gpu::device on, materials_case& one, stock::list < uint8_t >& pixels, int32_t frames, int32_t last ) {

	stock::text why;

	one.frame = 0;

	bool drawn = graphics::offscreen_draw ( on, one.size, one.size, nullptr, materials_fill, &one, pixels, why, frames, last );

	return report.expect ( drawn && pixels.count ( ) == one.size * one.size * 4 * last, why.empty ( ) ? "the materials are drawn" : why.get ( ) );

}

bool tests::materials_near ( const stock::list < uint8_t >& pixels, int32_t x, int32_t red, int32_t green, int32_t blue, int32_t off ) {

	const uint8_t* at = pixels.data ( ) + ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4;

	return stock::abs ( at [ 0 ] - red ) <= off && stock::abs ( at [ 1 ] - green ) <= off && stock::abs ( at [ 2 ] - blue ) <= off;

}

int32_t tests::materials_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b ) {

	int32_t worst = a.count ( ) == b.count ( ) ? 0 : 255;

	for ( int32_t i = 0; worst < 255 && i < a.count ( ); i++ )
		worst = stock::max ( worst, stock::abs ( static_cast < int32_t > ( a [ i ] ) - static_cast < int32_t > ( b [ i ] ) ) );

	return worst;

}

void tests::materials_say_a_pixel ( const stock::list < uint8_t >& pixels, int32_t x, stock::writer& said ) {

	const uint8_t* at = pixels.data ( ) + ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4;

	said.add ( " (" ).number ( at [ 0 ] ).letter ( ' ' ).number ( at [ 1 ] ).letter ( ' ' ).number ( at [ 2 ] ).letter ( ')' );

}

void tests::materials_files_read_and_write_the_same ( check& report ) {

	const char* words = "lathe material 1\nfrom \"stone.material\"\ncolor 0.5 0.25 1.0 0.75\npicture \"wall.png\"\nmetal 0.25\nrough 0.75\nfinish \"wear.png\"\nbumps \"dents.png\"\nbump_scale -2.0\nglow 1.0 0.5 0.0 1.0\nglow_strength 12.0\nglow_picture \"lamps.png\"\nshade \"corners.png\"\nshade_strength 0.5\ntiling 4.0 2.0\noffset 0.25 -0.5\ncutout 0.125\nblend see_through\nsides both\ncoat 0.5\ncoat_rough 0.25\ncloth 0.5 0.5 1.0 1.0\ncloth_rough 0.75\nthrough 0.25 0.5 0.0 1.0\nsoft 1.0 0.5 0.25 1.0\nsoft_depth 0.0625\nsoft_spread 0.03125\nstretch -0.5\nstretch_turn 0.125\nlayer1 \"moss.material\"\nlayer2 \"snow.material\"\nlayer3 \"rust.material\"\nlayers \"where.png\"\nlayer_edge 0.5\nglass 0.75\nbend 1.33\nthick 0.2\nsway 0.25\nflutter 0.0625\nedges clamp\npacking small\ncover \"spots.png\"\nworn \"corners.png\"\nworn_edge 0.25\nvary_size 0.5\nvary_turn 45.0\nvary_place 0.75\nshading \"drawn.shade\"\nflat_picture material\n";
	models::material made;
	stock::text why;

	report.expect ( models::material_parse ( words, stock::length ( words ), made, why ) && models::material_text ( made ) == words, why.empty ( ) ? "a material with every value reads and writes back word for word" : why.get ( ) );
	report.expect ( made.set == ( 1ull << MATERIAL_FIELDS ) - 1 && made.tiling [ 1 ] == 2.0f && made.offset [ 1 ] == -0.5f && made.blend == models::material_blend::SEE_THROUGH && made.pictures [ 3 ] == "lamps.png", "and its values land where they belong" );

	const char* few = "lathe material 1\nrough 7\n";

	report.expect ( models::material_parse ( few, stock::length ( few ), made, why ) && made.rough == 1.0f && made.color [ 0 ] == 1.0f && made.set == 1ull << models::material_field_find ( "rough" ), "a value past its limit is held to it and the rest stay as they come" );

	const char* wrong [ 4 ] = { "lathe material 1\nmetal 1\nshiny 1\n", "lathe material 1\ntiling 4\n", "lathe material 1\nblend glassy\n", "metal 1\n" };
	const char* reasons [ 4 ] = { "line 3: shiny is not part of a material", "line 2: tiling has the wrong values", "line 2: blend has the wrong values", "it does not start with lathe material 1" };

	for ( int32_t i = 0; i < 4; i++ )
		report.expect ( !models::material_parse ( wrong [ i ], stock::length ( wrong [ i ] ), made, why ) && why == reasons [ i ], reasons [ i ] );

}

void tests::materials_take_what_they_leave_out_from_another ( check& report ) {

	materials_case one;
	models::material made;
	stock::list < stock::text > files;
	stock::text why;

	if ( !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "base.material", "lathe material 1\ncolor 1 0 0 1\nmetal 1\nrough 0.2\n" ) && materials_write ( one, "worn.material", "lathe material 1\nfrom \"base.material\"\nrough 0.9\n" ) && materials_write ( one, "blue.material", "lathe material 1\nfrom \"worn.material\"\ncolor 0 0 1 1\n" ) && materials_write ( one, "ring.material", "lathe material 1\nfrom \"other.material\"\n" ) && materials_write ( one, "other.material", "lathe material 1\nfrom \"ring.material\"\n" ) && materials_write ( one, "lost.material", "lathe material 1\nfrom \"nowhere.material\"\n" );

	report.expect ( written && models::material_load ( one.root, "blue.material", made, files, why ) && made.color [ 2 ] == 1.0f && made.color [ 0 ] == 0.0f && made.rough == 0.9f && made.metal == 1.0f && files.count ( ) == 3, "a material two steps down has its own color, the middle one's rough and the first one's metal" );
	files.clear ( );
	report.expect ( !models::material_load ( one.root, "ring.material", made, files, why ) && why == "ring.material is made from itself", "a ring of materials is refused by name" );
	files.clear ( );
	report.expect ( !models::material_load ( one.root, "lost.material", made, files, why ) && why == "cannot read nowhere.material", "and a missing one is named" );
	os::folder_remove_tree ( one.root );

}

void tests::materials_repeat_color_and_glow ( check& report ) {

	materials_case one;
	const uint8_t red [ 4 ] = { 255, 0, 0, 255 };
	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_picture ( one, "halves.tga", "aabb", red, green ) && materials_write ( one, "one.material", "lathe material 1\npicture \"halves.tga\"\ncolor 0.5 1 1 1\nglow 0 0 0.5 1\nglow_strength 2\ntiling 2 1\n" );

	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

	if ( report.expect ( written, "the material and its picture are written" ) && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "a red and green picture tinted to half red shows twice across, with twice half a blue as glow, 175 in blue:" );
		materials_say_a_pixel ( pixels, 8, said );
		materials_say_a_pixel ( pixels, 24, said );
		materials_say_a_pixel ( pixels, 40, said );
		materials_say_a_pixel ( pixels, 56, said );
		report.expect ( materials_near ( pixels, 8, 128, 0, 175, 12 ) && materials_near ( pixels, 24, 0, 255, 175, 12 ) && materials_near ( pixels, 40, 128, 0, 175, 12 ) && materials_near ( pixels, 56, 0, 255, 175, 12 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_look_the_same_on_every_mesh ( check& report ) {

	materials_case one;
	world::world game;
	const float tint [ 4 ] = { 0.5f, 1.0f, 1.0f, 1.0f };
	const char* square = "v -0.5 -0.5 0\nv 0.5 -0.5 0\nv 0.5 0.5 0\nv -0.5 0.5 0\nvn 0 0 1\nf 1//1 2//1 3//1 4//1\n";
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "one.material", "lathe material 1\ncolor 1 0.5 0.25 1\nmetal 0.3\nrough 0.4\n" ) && materials_write ( one, "square.obj", square );

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "", 2.0f, 0.0f ) );
	one.items [ 0 ].metal = 0.3f;
	one.items [ 0 ].rough = 0.4f;
	one.items [ 0 ].color [ 0 ] = 0.2140411f;
	one.items [ 0 ].color [ 1 ] = 0.2140411f;
	one.items [ 0 ].color [ 2 ] = 0.0508761f;

	if ( report.expect ( written, "the material and a square are written" ) && materials_draw ( report, on, one, plain ) ) {

		one.items [ 0 ] = materials_pane ( "one.material", 2.0f, 0.0f );
		one.items [ 0 ].metal = 1.0f;
		one.items [ 0 ].rough = 1.0f;
		one.items [ 0 ].color [ 0 ] = 0.2140411f;

		bool drawn = materials_draw ( report, on, one, pixels );

		report.expect ( drawn && plain [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 32 ) * 4 ] > 60 && materials_apart ( plain, pixels ) <= 1, "a mesh with a material looks as one with the same color, metal and rough of its own" );
		one.items [ 0 ].file = stock::name ( "square.obj" );
		drawn = materials_draw ( report, on, one, pixels );
		report.expect ( drawn && materials_apart ( plain, pixels ) <= 2, "so does a model file wearing it" );
		one.items.clear ( );
		world::world_start ( game );
		materials_kept ( game, "one.material", 0.0f, tint );
		play::solids_gather ( game, one.kept );
		drawn = materials_draw ( report, on, one, pixels );
		report.expect ( drawn && materials_apart ( plain, pixels ) <= 1, "and a mesh of the world, with its own tint over it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_see_through_mix_from_the_back ( check& report ) {

	materials_case one;
	world::world game;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "red.material", "lathe material 1\ncolor 1 0 0 0.5\nblend see_through\n" ) && materials_write ( one, "green.material", "lathe material 1\ncolor 0 1 0 0.5\nblend see_through\n" ) && materials_write ( one, "light.material", "lathe material 1\ncolor 0 0 1 0.25\nblend add\n" ) && materials_write ( one, "both.material", "lathe material 1\ncolor 0 0 0 0.5\nblend see_through\nsides both\n" );

	world::world_start ( game );
	materials_kept ( game, "red.material", 0.2f, white );
	materials_kept ( game, "green.material", -0.2f, white );
	play::solids_gather ( game, one.kept );

	if ( report.expect ( written, "the see-through materials are written" ) && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "a half see-through red pane over a green one gives half the red and a quarter of the green, 188 and 137, though it is first in the world:" );
		materials_say_a_pixel ( pixels, 32, said );
		report.expect ( materials_near ( pixels, 32, 188, 137, 0, 2 ), said.get ( ) );
		one.items.push ( materials_pane ( "both.material", 1.0f, 1.0f ) );

		if ( materials_draw ( report, on, one, pixels ) ) {

			said = stock::writer ( );
			said.add ( "a black pane that shows both its sides halves them twice, once for each, to 100 and 71:" );
			materials_say_a_pixel ( pixels, 32, said );
			report.expect ( materials_near ( pixels, 32, 99, 71, 0, 2 ), said.get ( ) );

		}

		one.items.clear ( );
		materials_kept ( game, "light.material", 0.4f, white );
		play::solids_gather ( game, one.kept );

		if ( materials_draw ( report, on, one, pixels ) ) {

			said = stock::writer ( );
			said.add ( "an added blue one in front takes nothing away and gives a quarter of its blue:" );
			materials_say_a_pixel ( pixels, 32, said );
			report.expect ( materials_near ( pixels, 32, 188, 137, 137, 2 ), said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_cut_holes_in_shadows_too ( check& report ) {

	materials_case one;
	world::world game;
	const uint8_t clear [ 4 ] = { 255, 255, 255, 0 };
	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	const float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_picture ( one, "window.tga", "abba", white, clear ) && materials_write ( one, "one.material", "lathe material 1\npicture \"window.tga\"\ncutout 0.5\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun [ 0 ] = -0.3f;
	one.light.sun_shadows = true;
	one.light.shadow_reach = 10.0f;
	one.light.rings = 1;
	one.items.push ( materials_pane ( "", 4.0f, -1.0f ) );
	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

	for ( int32_t k = 0; k < 2 && report.expect ( written, "the cut material is written" ); k++ ) {

		if ( k == 1 ) {

			one.items.pop ( );
			world::world_start ( game );
			materials_kept ( game, "one.material", 0.0f, tint );
			play::solids_gather ( game, one.kept );

		}

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		stock::writer said;

		said.add ( k == 0 ? "through a window cut in a pane, the wall is lit where the sun comes in and dark behind the pane's right side:" : "the same from a kept mesh:" );
		materials_say_a_pixel ( pixels, 26, said );
		materials_say_a_pixel ( pixels, 42, said );

		const uint8_t* row = pixels.data ( ) + MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE * 4;

		report.expect ( row [ 26 * 4 ] > 200 && row [ 42 * 4 ] < 10 && row [ 58 * 4 ] > 200, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_leave_no_gap_around_a_cut ( check& report ) {

	const uint8_t soft [ 4 ] = { 255, 0, 0, 180 };
	const char* codes [ 2 ] = { "cutout 0.5\n", "cutout 0.5\nblend see_through\n" };
	const int32_t wanted [ 2 ] = { 255, 218 };
	const char* says [ 2 ] = { "a pixel that a cut keeps is whole, though its picture is only seven tenths opaque there:", "and a see-through material still shows seven tenths of its light:" };
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	materials_picture ( one, "soft.tga", "aaaa", soft, soft );
	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

	for ( int32_t k = 0; k < 2; k++ ) {

		stock::writer said;

		materials_write ( one, "one.material", stock::writer ( ).add ( "lathe material 1\npicture \"soft.tga\"\n" ).add ( codes [ k ] ).take ( ).get ( ) );

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		said.add ( says [ k ] );
		materials_say_a_pixel ( pixels, 32, said );
		report.expect ( materials_near ( pixels, 32, wanted [ k ], 0, 0, 1 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::materials_solid_surfaces_take_no_opacity_from_a_picture ( check& report ) {

	const uint8_t whole [ 4 ] = { 128, 60, 20, 255 };
	const uint8_t thin [ 4 ] = { 128, 60, 20, 90 };
	const char* says [ 3 ] = { "a solid material shows its picture's color, however see-through the picture is there:", "and so does a mesh with only a picture:", "and a part of a model:" };
	const char* model = "mtllib pane.mtl\nv -0.5 -0.5 0\nv 0.5 -0.5 0\nv 0.5 0.5 0\nv -0.5 0.5 0\nvt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\nvn 0 0 1\nusemtl pane\nf 1/1/1 2/2/1 3/3/1 4/4/1\n";
	const char* skin = "newmtl pane\nKd 1 1 1\nmap_Kd thin.tga\n";
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	materials_picture ( one, "whole.tga", "aaaa", whole, whole );
	materials_picture ( one, "thin.tga", "aaaa", thin, thin );
	materials_write ( one, "whole.material", "lathe material 1\npicture \"whole.tga\"\n" );
	materials_write ( one, "thin.material", "lathe material 1\npicture \"thin.tga\"\n" );
	materials_write ( one, "pane.obj", model );
	materials_write ( one, "pane.mtl", skin );

	for ( int32_t k = 0; k < 3; k++ ) {

		stock::writer said;
		graphics::mesh_item left = materials_pane ( "whole.material", 1.0f, 0.0f );
		graphics::mesh_item right = materials_pane ( k == 0 ? "thin.material" : "", 1.0f, 0.0f );

		left.model [ 12 ] = -0.5f;
		right.model [ 12 ] = 0.5f;

		if ( k == 1 )
			right.picture = stock::name ( "thin.tga" );

		if ( k == 2 )
			right.file = stock::name ( "pane.obj" );

		one.items.clear ( );
		one.items.push ( left );
		one.items.push ( right );

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		const uint8_t* shown = pixels.data ( ) + ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 16 ) * 4;

		said.add ( says [ k ] );
		materials_say_a_pixel ( pixels, 16, said );
		materials_say_a_pixel ( pixels, 48, said );
		report.expect ( shown [ 0 ] > 60 && materials_near ( pixels, 48, shown [ 0 ], shown [ 1 ], shown [ 2 ], 2 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::materials_hold_their_pictures_at_the_edge ( check& report ) {

	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	const uint8_t black [ 4 ] = { 0, 0, 0, 255 };
	const char* codes [ 2 ] = { "", "coat 0.01\n" };
	const char* ways [ 2 ] = { "edges repeat\n", "edges clamp\n" };
	const int32_t wanted [ 2 ] = { 191, 255 };
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_picture ( one, "band.tga", "abbb", white, black );

	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

	for ( int32_t i = 0; written && i < 4; i++ ) {

		stock::writer said;

		written = materials_write ( one, "one.material", stock::writer ( ).add ( "lathe material 1\npicture \"band.tga\"\n" ).add ( codes [ i / 2 ] ).add ( ways [ i % 2 ] ).get ( ) );

		if ( !written || !materials_draw ( report, on, one, pixels ) )
			break;

		said.add ( i % 2 == 0 ? "a repeated picture mixes its last pixel into its first, 53 parts white to 47 black:" : "a clamped one is all white to its edge:" );
		materials_say_a_pixel ( pixels, 0, said );
		report.expect ( materials_near ( pixels, 0, wanted [ i % 2 ], wanted [ i % 2 ], wanted [ i % 2 ], 2 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::materials_change_when_their_file_does ( check& report ) {

	materials_case one;
	world::world game;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const uint8_t full [ 4 ] = { 255, 255, 255, 255 };
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "one.material", "lathe material 1\ncolor 1 0 0 1\n" ) && materials_write ( one, "child.material", "lathe material 1\nfrom \"one.material\"\nglow 0 0 1 1\n" ) && materials_picture ( one, "white.tga", "aaaa", full, full ) && materials_write ( one, "layered.material", "lathe material 1\nglow 0 0 1 1\nlayer1 \"one.material\"\nlayers \"white.tga\"\n" );

	one.later = "lathe material 1\ncolor 0 1 0 1\nglow 0 0 1 1\n";

	for ( int32_t k = 0; report.expect ( written, "a material and two that use it are written" ) && k < 2; k++ ) {

		written = materials_write ( one, "one.material", "lathe material 1\ncolor 1 0 0 1\n" );
		world::world_start ( game );
		materials_kept ( game, k == 0 ? "child.material" : "layered.material", 0.0f, white );
		one.kept = graphics::solid_batch ( );
		play::solids_gather ( game, one.kept );

		if ( !materials_draw ( report, on, one, pixels, 2 ) )
			break;

		stock::writer said;

		said.add ( k == 0 ? "a mesh wearing a material made from another turns green when that one's file changes:" : "and so does one wearing it as a layer:" );
		materials_say_a_pixel ( pixels, 32, said );
		report.expect ( materials_near ( pixels, 32, 0, 255, 255, 1 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	const uint8_t left [ 4 ] = { 200, 60, 20, 255 };
	const uint8_t right [ 4 ] = { 90, 160, 220, 255 };
	const char* names [ 3 ] = { "one.material", "painted.material", "layered.material" };
	const char* kinds [ 3 ] = { "a tiled, shining and glowing material", "the same material painted by code", "the same material under two layers" };
	stock::list < uint8_t > plain [ 3 ];
	stock::list < uint8_t > pixels;

	if ( !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "layered.material", "lathe material 1\nfrom \"one.material\"\nlayer1 \"painted.material\"\nlayer3 \"gold.material\"\nlayers \"where.tga\"\n" ) && materials_write ( one, "gold.material", "lathe material 1\ncolor 1 0.7 0.3 1\nmetal 1\nrough 0.3\ncoat 0.5\n" ) && materials_picture ( one, "where.tga", "abab", right, left ) && materials_write ( one, "painted.material", "lathe material 1\nfrom \"one.material\"\ncode \"waves.shade\"\nset dips 9 6\n" ) && materials_write ( one, "waves.shade", "[material] uniform waves { float2 dips; }\nsurface paint ( surface made, surface_place at ) {\n\tfloat high = sin ( at.world.x * waves.dips.x ) * cos ( at.world.y * waves.dips.y ) * 0.5 + 0.5;\n\tmade.color.rgb = lerp ( made.color.rgb, float3 ( 0.1, 0.6, 0.2 ), high );\n\tmade.bump = normalize ( float3 ( high - 0.5, 0.0, 1.0 ) );\n\tmade.rough = saturate ( made.rough + high * 0.5 );\n\tmade.glow = made.glow + ( 1.0 - saturate ( dot ( at.normal, at.toward_eye ) ) ) * 0.25;\n\treturn made;\n}\n" ) && materials_picture ( one, "halves.tga", "aabb", left, right ) && materials_write ( one, "one.material", "lathe material 1\npicture \"halves.tga\"\nmetal 0.4\nrough 0.3\nglow 0.2 0.1 0 1\ntiling 3 1\noffset 0.2 0\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "one.material", 1.6f, 0.0f ) );
	one.items [ 0 ].shape = graphics::solid::SPHERE;

	gpu::device on = reference_device_open ( report );
	bool drawn = written && gpu::device_valid ( on );

	for ( int32_t k = 0; drawn && k < 3; k++ ) {

		one.items [ 0 ].material = stock::name ( names [ k ] );
		drawn = materials_draw ( report, on, one, plain [ k ] );

	}

	drawn = drawn && report.expect ( materials_apart ( plain [ 0 ], plain [ 1 ] ) > 40 && materials_apart ( plain [ 0 ], plain [ 2 ] ) > 40, "the code and the layers change the picture" );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "materials_match_on_the_graphics_card", report, session ) ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t apart = 0;
			stock::writer said;

			one.items [ 0 ].material = stock::name ( names [ k ] );
			drawn = materials_draw ( report, session.device, one, pixels );

			for ( int32_t i = 0; drawn && i < plain [ k ].count ( ); i++ )
				apart += stock::abs ( static_cast < int32_t > ( plain [ k ] [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 2 ? 1 : 0;

			said.add ( kinds [ k ] ).add ( " gives the same picture on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain [ k ].count ( ) ).add ( " values more than 2 apart" );
			report.expect ( drawn && apart < plain [ k ].count ( ) / 200, said.get ( ) );

		}

		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::materials_are_painted_by_code ( check& report ) {

	materials_case one;
	const uint8_t dark [ 4 ] = { 0, 0, 0, 255 };
	const uint8_t light [ 4 ] = { 255, 255, 255, 255 };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const char* code = "import \"parts.shade\";\n[material] uniform stripes {\n\tfloat3 stripe_color;\n\tfloat wide;\n}\n[material] texture2d where_data;\nsurface paint ( surface made, surface_place at ) {\n\tfloat on = step ( wide_of ( stripes.wide ), at.world.x ) * sample ( where_data, mesh_picture_filter, at.uv ).r;\n\tmade.color.rgb = lerp ( made.color.rgb, stripes.stripe_color, on );\n\treturn made;\n}\n";
	const char* square = "v -0.5 -0.5 0\nv 0.5 -0.5 0\nv 0.5 0.5 0\nv -0.5 0.5 0\nvt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\nvn 0 0 1\nf 1/1/1 2/2/1 3/3/1 4/4/1\n";
	stock::list < uint8_t > pixels;
	world::world game;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "stripes.shade", code ) && materials_write ( one, "parts.shade", "float wide_of ( float given ) { return given * 0.5; }\n" ) && materials_picture ( one, "where.tga", "bbba", dark, light ) && materials_write ( one, "one.material", "lathe material 1\ncolor 1 0 0 1\ncode \"stripes.shade\"\nset stripe_color 0 0.5 1\nset wide 0.0\nset where_data \"where.tga\"\n" ) && materials_write ( one, "square.obj", square );

	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );
	report.expect ( written, "the code, its picture and the material are written" );

	for ( int32_t kind = 0; written && kind < 3; kind++ ) {

		const char* kinds [ 3 ] = { "a mesh", "a model file", "a mesh of the world" };
		stock::writer said;

		if ( kind == 1 )
			one.items [ 0 ].file = stock::name ( "square.obj" );

		if ( kind == 2 ) {

			one.items.clear ( );
			world::world_start ( game );
			materials_kept ( game, "one.material", 0.0f, white );
			play::solids_gather ( game, one.kept );

		}

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		said.add ( kinds [ kind ] ).add ( " is red on the left, striped where code and picture both say so, and red at the right end, each mixed with 1/32 of the next texel:" );

		for ( int32_t x = 8; x < MATERIALS_TEST_SIZE; x += 16 )
			materials_say_a_pixel ( pixels, x, said );

		report.expect ( materials_near ( pixels, 8, 255, 0, 0, 2 ) && materials_near ( pixels, 24, 255, 0, 0, 2 ) && materials_near ( pixels, 40, 49, 126, 251, 2 ) && materials_near ( pixels, 56, 251, 19, 49, 2 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_read_numbers_of_each_entity ( check& report ) {

	materials_case one;
	lathe::material_3d worn;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float half [ 3 ] = { 1.0f, 2.0f, 0.01f };
	const char* square = "v -0.5 -0.5 0\nv 0.5 -0.5 0\nv 0.5 0.5 0\nv -0.5 0.5 0\nvn 0 0 1\nf 1//1 2//1 3//1 4//1\n";
	const char* kinds [ 4 ] = { "solids kept between frames", "see-through solids kept between frames", "meshes", "model files" };
	const char* looks [ 4 ] = { "one.material", "clear.material", "one.material", "one.material" };
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "own.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color = at.own;\n\treturn made;\n}\n" ) && materials_write ( one, "one.material", "lathe material 1\ncode \"own.shade\"\n" ) && materials_write ( one, "clear.material", "lathe material 1\nfrom \"one.material\"\nblend see_through\n" ) && materials_write ( one, "square.obj", square );

	report.expect ( written, "the materials, their code and a model are written" );

	for ( int32_t kind = 0; written && kind < 4; kind++ ) {

		stock::writer said;
		world::world game;

		one.items.clear ( );
		one.kept = graphics::solid_batch ( );
		world::world_start ( game );

		for ( int32_t side = 0; side < 2; side++ ) {

			const double place [ 3 ] = { side - 0.5, 0.0, 0.0 };
			world::entity made = materials_kept ( game, looks [ kind ], 0.0f, white );

			stock::bytes_copy ( world::world_write ( game, made, game.types.position ), place, 24 );
			stock::bytes_copy ( world::world_write ( game, made, game.types.scale ), half, 12 );
			world::cells_read ( game, made, game.types.material_3d, worn );
			worn.own = side == 0 ? lathe::vector4 { 0.25f, 0.0f, 1.0f, 1.0f } : lathe::vector4 { 0.0f, 1.0f, 0.25f, 1.0f };
			stock::bytes_copy ( world::world_write ( game, made, game.types.material_3d ), &worn, sizeof ( worn ) );

			if ( kind < 2 )
				continue;

			graphics::mesh_item item = materials_pane ( looks [ kind ], 1.0f, 0.0f );

			item.model [ 5 ] = 2.0f;
			item.model [ 12 ] = static_cast < float > ( place [ 0 ] );
			item.file = kind == 3 ? stock::name ( "square.obj" ) : stock::name ( );
			stock::bytes_copy ( item.own, &worn.own, 16 );
			one.items.push ( item );

		}

		if ( kind < 2 )
			play::solids_gather ( game, one.kept );

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		said.add ( "code paints two " ).add ( kinds [ kind ] ).add ( " of one material by the numbers each carries:" );
		materials_say_a_pixel ( pixels, 16, said );
		materials_say_a_pixel ( pixels, 48, said );
		report.expect ( materials_near ( pixels, 16, 137, 0, 255, 1 ) && materials_near ( pixels, 48, 0, 255, 137, 1 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::materials_follow_shared_values ( check& report ) {

	materials_case one;
	world::world game;
	models::material made;
	models::material child;
	stock::list < stock::text > files;
	stock::list < uint8_t > pixels;
	stock::text why;
	const char* words = "lathe material 1\ncolor 1.0 0.0 0.0 1.0 shared team\nrough 0.75 shared wetness\ncode \"level.shade\"\nset level 0.25 shared wetness\n";
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	report.expect ( models::material_parse ( words, stock::length ( words ), made, why ) && models::material_text ( made ) == words && made.rough == 0.75f, "links to shared values read and write back word for word, beside the numbers used without them" );

	bool written = materials_write ( one, "one.material", words ) && materials_write ( one, "level.shade", "[material] uniform a { float level; }\nsurface paint ( surface made, surface_place at ) {\n\tmade.color.b = a.level;\n\treturn made;\n}\n" ) && materials_write ( one, "child.material", "lathe material 1\nfrom \"one.material\"\nrough 0.5\n" );

	report.expect ( written && models::material_load ( one.root, "child.material", child, files, why ) && child.links.count ( ) == 2 && !models::material_link_find ( child, stock::text ( "rough" ) ), "a material made from it keeps the links of all but what it sets itself" );
	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );
	report.expect ( materials_draw ( report, on, one, pixels ) && materials_near ( pixels, 32, 255, 0, 137, 1 ), "without shared values its own numbers show, a quarter of the light being 137" );
	world::world_start ( game );

	world::entity team = world::world_create_with ( game, &game.types.shared_value, 1 );
	world::entity wet = world::world_create_with ( game, &game.types.shared_value, 1 );
	lathe::shared_value set;

	world::store_text_set ( game.data, reinterpret_cast < world::store_handle& > ( set.name ), "team" );
	set.value = { 0.0f, 1.0f, 0.0f, 1.0f };
	stock::bytes_copy ( world::world_write ( game, team, game.types.shared_value ), &set, sizeof ( set ) );
	set = lathe::shared_value ( );
	world::store_text_set ( game.data, reinterpret_cast < world::store_handle& > ( set.name ), "wetness" );
	set.value.x = 1.0f;
	stock::bytes_copy ( world::world_write ( game, wet, game.types.shared_value ), &set, sizeof ( set ) );
	play::drawing_shared_gather ( game, one.shared );
	report.expect ( one.shared.count ( ) == 2 && materials_draw ( report, on, one, pixels ) && materials_near ( pixels, 32, 0, 255, 255, 1 ), "the scene's values take their place, in a field and in what the code reads" );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_lie_in_layers ( check& report ) {

	materials_case one;
	const uint8_t red [ 4 ] = { 255, 0, 0, 255 };
	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };
	const uint8_t quarter [ 4 ] = { 0, 0, 64, 255 };
	stock::list < uint8_t > pixels;
	models::material made;
	stock::list < stock::text > files;
	stock::text why;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_picture ( one, "halves.tga", "aabb", red, green ) && materials_picture ( one, "quarter.tga", "aaaa", quarter, quarter ) && materials_write ( one, "sky.material", "lathe material 1\ncolor 0 1 1 1\n" ) && materials_write ( one, "dark.material", "lathe material 1\ncolor 0 0 0 1\n" ) && materials_write ( one, "stripe.material", "lathe material 1\npicture \"halves.tga\"\ntiling 2 1\n" ) && materials_write ( one, "white.material", "lathe material 1\n" ) && materials_write ( one, "two.material", "lathe material 1\nfrom \"dark.material\"\nlayer1 \"sky.material\"\nlayer2 \"stripe.material\"\nlayers \"halves.tga\"\ntiling 7 7\n" ) && materials_write ( one, "faint.material", "lathe material 1\nfrom \"dark.material\"\nlayer3 \"white.material\"\nlayers \"quarter.tga\"\n" ) && materials_write ( one, "sharp.material", "lathe material 1\nfrom \"faint.material\"\nlayer_edge 0.5\n" );

	report.expect ( written && models::material_load ( one.root, "two.material", made, files, why ) && files.count ( ) == 4 && made.over.count ( ) == 3, "a layered material follows its own file, its parent's and each layer's" );
	one.items.push ( materials_pane ( "two.material", 2.0f, 0.0f ) );

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "the first layer covers the left half, the second the right with its own picture and tiling, and nothing of the base shows:" );

		materials_say_a_pixel ( pixels, 8, said );
		materials_say_a_pixel ( pixels, 42, said );
		materials_say_a_pixel ( pixels, 54, said );
		report.expect ( materials_near ( pixels, 8, 0, 255, 255, 1 ) && materials_near ( pixels, 42, 255, 0, 0, 1 ) && materials_near ( pixels, 54, 0, 255, 0, 1 ), said.get ( ) );

	}

	one.items [ 0 ].material = stock::name ( "faint.material" );

	if ( written && materials_draw ( report, on, one, pixels ) )
		report.expect ( materials_near ( pixels, 32, 137, 137, 137, 1 ), "where the picture is 64 of 255, a quarter of the layer's light mixes in" );

	one.items [ 0 ].material = stock::name ( "sharp.material" );

	if ( written && materials_draw ( report, on, one, pixels ) )
		report.expect ( materials_near ( pixels, 32, 7, 7, 7, 2 ), "a sharper edge leaves ( 0.251 - 0.5 ) * 2 + 0.5 = 0.002 of it" );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_face_right_on_squashed_shapes ( check& report ) {

	materials_case one;
	world::world game;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float across = 16.5f / 96.0f;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "one.material", "lathe material 1\n" );
	float a = across * across + 25.0f;
	float away = ( 75.0f - stock::sqrt ( 75.0f * 75.0f - a * 224.0f ) ) / a;
	stock::vector3 facing = stock::normalize ( stock::vector3 { across * away, 0.0f, ( 3.0f - away ) * 25.0f } );
	int32_t red = static_cast < int32_t > ( gpu::format_srgb_encode ( facing.x * 0.5f + 0.5f ) * 255.0f + 0.5f );
	int32_t blue = static_cast < int32_t > ( gpu::format_srgb_encode ( facing.z * 0.5f + 0.5f ) * 255.0f + 0.5f );

	one.light.output = MESH_OUTPUT_NORMAL;
	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );
	one.items [ 0 ].shape = graphics::solid::SPHERE;
	one.items [ 0 ].model [ 10 ] = 0.4f;

	for ( int32_t kept = 0; written && kept < 2; kept++ ) {

		if ( kept == 1 ) {

			const float scale [ 3 ] = { 2.0f, 2.0f, 0.4f };
			const int32_t sphere = static_cast < int32_t > ( graphics::solid::SPHERE );

			one.items.clear ( );
			world::world_start ( game );

			world::entity made = materials_kept ( game, "one.material", 0.0f, white );

			stock::bytes_copy ( world::world_write ( game, made, game.types.scale ), scale, 12 );
			stock::bytes_copy ( world::world_write ( game, made, game.types.mesh_3d ), &sphere, 4 );
			play::solids_gather ( game, one.kept );

		}

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		stock::writer said;

		said.add ( kept == 1 ? "so does a kept one," : "a ball squashed to a fifth faces the way its flat side does," ).add ( " worked out as " ).number ( red ).add ( " 188 " ).number ( blue ).add ( " and drawn as" );
		materials_say_a_pixel ( pixels, 48, said );
		report.expect ( materials_near ( pixels, 48, red, 188, blue, 3 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::materials_ship_with_what_they_name ( check& report ) {

	materials_case one;
	const uint8_t red [ 4 ] = { 255, 0, 0, 255 };
	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };
	const char* wanted [ 6 ] = { "two.material", "base.material", "moss.material", "moss.tga", "where.tga", "tint.shade" };
	ship::ship_request asked;
	ship::ship_result made;
	stock::list < uint8_t > pixels;
	stock::writer said;
	stock::text why;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_picture ( one, "moss.tga", "aaaa", green, green ) && materials_picture ( one, "where.tga", "aaaa", red, red ) && materials_picture ( one, "unused.tga", "aaaa", red, red ) && materials_write ( one, "tint.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.z = 1.0;\n\treturn made;\n}\n" ) && materials_write ( one, "base.material", "lathe material 1\ncolor 1 0 0 1\n" ) && materials_write ( one, "moss.material", "lathe material 1\npicture \"moss.tga\"\n" ) && materials_write ( one, "two.material", "lathe material 1\nfrom \"base.material\"\nlayer1 \"moss.material\"\nlayers \"where.tga\"\ncode \"tint.shade\"\n" );

	asked.name = stock::text ( "Moss" );
	asked.content = one.root;
	asked.out = stock::path_join ( one.root, "out" );
	written = written && os::folder_ready ( asked.out ) && ship::ship_files ( asked, stock::text ( "lathe scene 1\n@1 entity\n@1 material_3d.file \"two.material\"\n" ), made ) && ship::ship_pack ( asked, made ) && ship::player_mount ( asked.out, asked.name, why );
	report.expect ( written, made.problem.empty ( ) ? why.get ( ) : made.problem.get ( ) );

	for ( const char* file : wanted )
		report.expect ( content::mounting_exists ( stock::path_join ( asked.out, file ) ) && !os::file_exists ( stock::path_join ( asked.out, file ) ), file );

	report.expect ( !content::mounting_exists ( stock::path_join ( asked.out, "unused.tga" ) ), "a picture nothing names stays behind" );
	one.items.push ( materials_pane ( "two.material", 2.0f, 0.0f ) );

	stock::text folder = one.root;

	one.root = asked.out;

	if ( materials_draw ( report, on, one, pixels ) ) {

		said.add ( "the shipped game draws the layer's green and the code's blue from its pack" );
		materials_say_a_pixel ( pixels, MATERIALS_TEST_SIZE / 2, said );
		report.expect ( materials_near ( pixels, MATERIALS_TEST_SIZE / 2, 0, 255, 255, 1 ), said.get ( ) );

	}

	content::mounting_drop ( asked.out );
	gpu::device_close ( on );
	os::folder_remove_tree ( folder );

}

void tests::materials_say_what_is_wrong_with_code ( check& report ) {

	materials_case one;
	graphics::paint_program read;
	const char* codes [ 5 ] [ 2 ] = {
		{ "surface paint ( surface made, surface_place at ) {\n\treturn mad;\n}\n", "code.shade, line 2: " },
		{ "float4 other ( ) { return float4 ( 1 ); }\n", "code.shade: " },
		{ "[material] uniform a { int steps; }\nsurface paint ( surface made, surface_place at ) {\n\tmade.metal = float ( a.steps );\n\treturn made;\n}\n", "code.shade: steps must be a float, float2, float3 or float4" },
		{ "[pass] uniform a { float much; }\nsurface paint ( surface made, surface_place at ) {\n\tmade.metal = a.much;\n\treturn made;\n}\n", "code.shade: a must be a [material] uniform or a [material] texture2d" },
		{ "import \"gone.shade\";\nsurface paint ( surface made, surface_place at ) { return made; }\n", "code.shade, line 1: gone.shade could not be read" }
	};

	if ( !materials_begin ( report, one ) )
		return;

	for ( const auto& code : codes ) {

		bool fine = materials_write ( one, "code.shade", code [ 0 ] ) && graphics::paints_compile ( one.root, graphics::paint_ask { stock::text ( "code.shade" ) }, graphics::paint_use::MESH, read );

		report.expect ( !fine && read.problem.starts ( code [ 1 ] ), read.problem.get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::materials_say_when_a_file_is_too_large ( check& report ) {

	const char* names [ 3 ] = { "large.material", "large.shade", "large.wires" };
	const char* starts [ 3 ] = { "lathe material 1\n", "surface paint ( surface made, surface_place at ) {\n\treturn made;\n}\n", "lathe wires 1\n@1 surface 0 0\n" };
	const char* says [ 3 ] = { "large.material is 128 KB; a material is at most 64 KB", "large.shade: large.shade is 512 KB; shader code is at most 256 KB", "large.wires: large.wires is 512 KB; a graph is at most 256 KB" };
	const int32_t sizes [ 3 ] = { MATERIAL_BYTES_MOST * 2, PAINTS_CODE_BYTES_MOST * 2, WIRES_BYTES_MOST * 2 };
	materials_case one;

	if ( materials_begin ( report, one ) ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			stock::writer words;
			stock::text said;

			words.add ( starts [ i ] );

			while ( words.size ( ) < sizes [ i ] )
				words.letter ( '\n' );

			if ( !report.expect ( materials_write ( one, names [ i ], words.get ( ) ), "a file twice as large as may be is written" ) )
				break;

			if ( i == 0 ) {

				models::material read;
				stock::list < stock::text > files;

				models::material_load ( one.root, names [ i ], read, files, said );

			} else {

				graphics::paint_program made;

				graphics::paints_compile ( one.root, graphics::paint_ask { names [ i ] }, graphics::paint_use::MESH, made );
				said = made.problem;

			}

			report.same ( said, says [ i ], "the reason names its size and the limit" );

		}

	}

	os::folder_remove_tree ( one.root );

}

void tests::materials_problems_are_told_once ( check& report ) {

	graphics::mesh_drawer drawer;
	stock::text said;
	stock::writer long_name;

	drawer.on = reference_device_open ( report );

	if ( gpu::device_valid ( drawer.on ) ) {

		graphics::materials_file ( drawer, "nowhere.material" );
		graphics::materials_file ( drawer, "nowhere.material" );
		report.expect ( graphics::notes_next ( drawer.said, said ) && said == "cannot read nowhere.material", said.get ( ) );
		report.expect ( !graphics::notes_next ( drawer.said, said ), "a file that is missing is told of once, however often it is asked for" );

		models::finishing asked;

		for ( int32_t i = 0; i < FINISHING_LETTERS_MOST; i++ )
			long_name.letter ( 'a' );

		asked.material = "base.material";
		asked.paint = stock::name ( long_name.take ( ) );
		graphics::materials_file ( drawer, models::finishing_name ( asked ) );
		report.expect ( graphics::notes_next ( drawer.said, said ) && said == "the finish of base.material cannot be read: its file names together may have 2048 letters", said.get ( ) );

		for ( int32_t i = 0; i < MESH_PICTURE_FILES_MOST + 2; i++ )
			graphics::meshes_picture_file ( drawer, stock::name ( stock::writer ( ).number ( i ).add ( ".png" ).take ( ) ) );

		report.expect ( graphics::notes_next ( drawer.said, said ) && said == "more than 512 picture files are in use; the rest are not shown", said.get ( ) );
		report.expect ( !graphics::notes_next ( drawer.said, said ), "a limit is told of once" );

	}

	gpu::device_close ( drawer.on );

}

void tests::materials_leave_nothing_open ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	const uint8_t dark [ 4 ] = { 0, 0, 0, 255 };
	const uint8_t light [ 4 ] = { 255, 255, 255, 255 };
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) ) {

		bool written = materials_picture ( one, "where.tga", "abab", dark, light ) && materials_write ( one, "blue.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.b = 1.0;\n\treturn made;\n}\n" ) && materials_write ( one, "blue.material", "lathe material 1\ncode \"blue.shade\"\n" ) && materials_write ( one, "clear.material", "lathe material 1\nfrom \"blue.material\"\nblend see_through\n" ) && materials_write ( one, "layered.material", "lathe material 1\npicture \"where.tga\"\nlayer1 \"blue.material\"\nlayers \"where.tga\"\n" );

		report.expect ( written, "three materials are written" );
		one.items.push ( materials_pane ( "blue.material", -0.6f, 0.0f ) );
		one.items.push ( materials_pane ( "clear.material", 0.0f, 0.0f ) );
		one.items.push ( materials_pane ( "layered.material", 0.6f, 0.0f ) );

		int32_t before = gpu::objects_alive ( on );

		if ( materials_draw ( report, on, one, pixels, 3 ) )
			report.same ( gpu::objects_alive ( on ), before, "after the canvas stops, none of its buffers, textures, shaders and pipelines is left on the device" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::materials_tests ( suite& into ) {

	into.add ( "materials_files_read_and_write_the_same", materials_files_read_and_write_the_same );
	into.add ( "materials_take_what_they_leave_out_from_another", materials_take_what_they_leave_out_from_another );
	into.add ( "materials_repeat_color_and_glow", materials_repeat_color_and_glow );
	into.add ( "materials_look_the_same_on_every_mesh", materials_look_the_same_on_every_mesh );
	into.add ( "materials_see_through_mix_from_the_back", materials_see_through_mix_from_the_back );
	into.add ( "materials_cut_holes_in_shadows_too", materials_cut_holes_in_shadows_too );
	into.add ( "materials_hold_their_pictures_at_the_edge", materials_hold_their_pictures_at_the_edge );
	into.add ( "materials_leave_no_gap_around_a_cut", materials_leave_no_gap_around_a_cut );
	into.add ( "materials_solid_surfaces_take_no_opacity_from_a_picture", materials_solid_surfaces_take_no_opacity_from_a_picture );
	into.add ( "materials_change_when_their_file_does", materials_change_when_their_file_does );
	into.add ( "materials_match_on_the_graphics_card", materials_match_on_the_graphics_card );
	into.add ( "materials_are_painted_by_code", materials_are_painted_by_code );
	into.add ( "materials_read_numbers_of_each_entity", materials_read_numbers_of_each_entity );
	into.add ( "materials_follow_shared_values", materials_follow_shared_values );
	into.add ( "materials_lie_in_layers", materials_lie_in_layers );
	into.add ( "materials_face_right_on_squashed_shapes", materials_face_right_on_squashed_shapes );
	into.add ( "materials_ship_with_what_they_name", materials_ship_with_what_they_name );
	into.add ( "materials_say_what_is_wrong_with_code", materials_say_what_is_wrong_with_code );
	into.add ( "materials_say_when_a_file_is_too_large", materials_say_when_a_file_is_too_large );
	into.add ( "materials_problems_are_told_once", materials_problems_are_told_once );
	into.add ( "materials_leave_nothing_open", materials_leave_nothing_open );

}