#include "tests/valuing_tests/valuing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "play/singling/singling.h"
#include "play/solids/solids.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

bool tests::valuing_begin ( check& report, materials_case& one ) {

	return materials_begin ( report, one ) && report.expect ( materials_write ( one, "blue.shade", "[material] uniform extra { float amount; }\nsurface paint ( surface made, surface_place at ) {\n\tmade.color.b = extra.amount;\n\treturn made;\n}\n" ) && materials_write ( one, "one.material", "lathe material 1\ncolor 1 0 0 1\ncode \"blue.shade\"\nset amount 0.0\n" ), "a red material whose code adds blue is written" );

}

void tests::valuing_give ( world::world& in, world::entity one, const char* first, const lathe::vector4& a, const char* second, const lathe::vector4& b ) {

	lathe::values_3d given;
	world::store_handle names [ 2 ];

	world::store_text_set ( in.data, names [ 0 ], first );
	world::store_text_set ( in.data, names [ 1 ], second );
	world::cells_hold ( given.name_1, names [ 0 ] );
	world::cells_hold ( given.name_3, names [ 1 ] );
	given.value_1 = a;
	given.value_3 = b;
	world::cells_put ( in, one, in.types.values_3d, given );

}

void tests::valuing_changes_one_entity_alone ( check& report ) {

	materials_case one;
	world::world game;
	stock::list < uint8_t > pixels;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float narrow [ 3 ] = { 0.6f, 2.0f, 0.01f };
	models::material_shared shared;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && valuing_begin ( report, one ) ) {

		world::world_start ( game );

		for ( int32_t i = 0; i < 3; i++ ) {

			const double place [ 3 ] = { ( i - 1 ) * 0.66, 0.0, 0.0 };
			world::entity made = materials_kept ( game, "one.material", 0.0f, white );

			stock::bytes_copy ( world::world_write ( game, made, game.types.position ), place, 24 );
			stock::bytes_copy ( world::world_write ( game, made, game.types.scale ), narrow, 12 );

			if ( i == 0 )
				valuing_give ( game, made, "color", { 0.0f, 1.0f, 0.0f, 1.0f }, "amount", { 0.25f, 0.0f, 0.0f, 0.0f } );

			if ( i == 2 )
				valuing_give ( game, made, "color", { 0.5f, 0.0f, 0.0f, 1.0f }, "", { } );

		}

		shared.name = stock::name ( "color" );
		one.shared.push ( shared );
		play::solids_gather ( game, one.kept );
		play::singling_gather ( game, { }, LATHE_LAYERS_ALL, one.items );
		report.expect ( one.items.count ( ) == 2 && graphics::batches_count ( one.kept ) == 1, "the two with values are drawn by themselves" );

		if ( materials_draw ( report, on, one, pixels ) ) {

			stock::writer said;

			said.add ( "three meshes of one red material are green with some blue, red, and half as red:" );

			for ( int32_t x = 11; x < MATERIALS_TEST_SIZE; x += 21 )
				materials_say_a_pixel ( pixels, x, said );

			report.expect ( materials_near ( pixels, 11, 0, 255, 137, 1 ) && materials_near ( pixels, 32, 255, 0, 0, 1 ) && materials_near ( pixels, 53, 128, 0, 0, 1 ), said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

bool tests::valuing_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	valuing_case& from = *static_cast < valuing_case* > ( given );

	for ( int32_t i = 0; i < from.one.items.count ( ); i++ )
		from.one.items [ i ].values [ 0 ].values [ 0 ] = i == 2 ? 1.0f : from.moving * static_cast < float > ( from.one.frame );

	from.looks = paint.meshes.looks.count ( );

	return materials_fill ( paint, list, &from.one );

}

void tests::valuing_keeps_few_looks ( check& report ) {

	valuing_case from;
	stock::list < uint8_t > pixels;
	stock::text why;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && valuing_begin ( report, from.one ) ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			graphics::mesh_item item = materials_pane ( "one.material", 0.6f, 0.0f );

			item.model [ 12 ] = ( i - 1 ) * 0.66f;
			item.values [ 0 ].name = stock::name ( "amount" );
			item.value_count = 1;
			from.one.items.push ( item );

		}

		bool drawn = graphics::offscreen_draw ( on, from.one.size, from.one.size, nullptr, valuing_fill, &from, pixels, why, 12 );

		report.expect ( drawn && from.looks == 3, stock::writer ( ).add ( "two values among three meshes need two looks beside the file's own: " ).number ( from.looks ).get ( ) );
		from.one.frame = 0;
		from.moving = 1.0f / 44.0f;
		drawn = graphics::offscreen_draw ( on, from.one.size, from.one.size, nullptr, valuing_fill, &from, pixels, why, 12 );
		report.expect ( drawn && from.looks <= 5, stock::writer ( ).add ( "a value that changes every frame uses them again: " ).number ( from.looks ).get ( ) );
		report.expect ( drawn && materials_near ( pixels, 11, 255, 0, 137, 1 ) && materials_near ( pixels, 32, 255, 0, 137, 1 ) && materials_near ( pixels, 53, 255, 0, 255, 1 ), "and the last frame shows the last value, 11 of 44" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( from.one.root );

}

void tests::valuing_says_what_is_wrong ( check& report ) {

	materials_case one;
	graphics::mesh_drawer drawer;
	stock::text said;
	const char* names [ 2 ] = { "glowz", "coat" };
	const char* words [ 2 ] = { "one.material has no number or color named glowz", "one.material needs coat above 0 for an entity to change it" };

	drawer.on = reference_device_open ( report );

	if ( gpu::device_valid ( drawer.on ) && materials_begin ( report, one ) && report.expect ( materials_write ( one, "one.material", "lathe material 1\nrough 0.5\n" ), "a material is written" ) ) {

		drawer.content_root = one.root;
		graphics::givens_begin ( drawer );

		for ( int32_t i = 0; i < 2; i++ ) {

			graphics::mesh_item item = materials_pane ( "one.material", 1.0f, 0.0f );

			item.values [ 0 ].name = stock::name ( names [ i ] );
			item.values [ 1 ].name = stock::name ( "rough" );
			item.value_count = 2;
			graphics::givens_take ( drawer, item );
			report.expect ( graphics::notes_next ( drawer.said, said ) && said == words [ i ], said.get ( ) );

			const graphics::material_slot& made = drawer.looks [ graphics::materials_slot ( drawer, item.material ) ];

			report.expect ( made.look.links.count ( ) == 1 && made.look.links [ 0 ].part == "rough", "the other value is still used" );

		}

	}

	gpu::device_close ( drawer.on );
	os::folder_remove_tree ( one.root );

}

void tests::valuing_matches_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && valuing_begin ( report, one );

	if ( drawn ) {

		for ( int32_t i = 0; i < 2; i++ ) {

			graphics::mesh_item item = materials_pane ( "one.material", 0.9f, 0.0f );

			item.model [ 12 ] = i - 0.5f;
			item.values [ 0 ].name = stock::name ( "amount" );
			item.values [ 0 ].values [ 0 ] = 0.25f + 0.5f * static_cast < float > ( i );
			item.value_count = 1;
			one.items.push ( item );

		}

		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "valuing_matches_on_the_graphics_card", report, session ) ) {

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );
		report.expect ( drawn && materials_apart ( pixels [ 0 ], pixels [ 1 ] ) <= 2, stock::writer ( ).add ( "the card is within 2 of 255 of the processor, at most " ).number ( drawn ? materials_apart ( pixels [ 0 ], pixels [ 1 ] ) : 255 ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::valuing_tests ( suite& into ) {

	into.add ( "valuing_changes_one_entity_alone", valuing_changes_one_entity_alone );
	into.add ( "valuing_keeps_few_looks", valuing_keeps_few_looks );
	into.add ( "valuing_says_what_is_wrong", valuing_says_what_is_wrong );
	into.add ( "valuing_matches_on_the_graphics_card", valuing_matches_on_the_graphics_card );

}