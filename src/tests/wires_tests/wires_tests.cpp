#include "tests/wires_tests/wires_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "graphics/filters/filters.h"
#include "graphics/living/living.h"
#include "graphics/paints/paints.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "image/tga/tga.h"
#include "stock/strings/paths/paths.h"

bool tests::wires_write ( materials_case& one, const char* lines ) {

	return materials_write ( one, "one.wires", stock::writer ( ).add ( "lathe wires 1\n@1 surface 600 0\n" ).add ( lines ).take ( ).get ( ) );

}

bool tests::wires_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) || !report.expect ( materials_write ( one, "one.material", "lathe material 1\ncode \"one.wires\"\n" ), "a material painted by a graph is written" ) )
		return false;

	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

	return true;

}

void tests::wires_files_read_and_write_the_same ( check& report ) {

	const char* whole = "lathe wires 1\n@1 surface 600.0 0.0\n@1 color from @2 mixed\n@1 rough 0.25\n@2 mix 300.0 40.0\n@2 a 0.1 0.2 0.3\n@2 b from @3\n@3 color 0.0 80.0\n@3 name \"moss\"\n@3 value 0.2 0.4 0.1 1.0\n";
	const char* broken [ 6 ] [ 2 ] = {
		{ "lathe material 1\n", "it does not start" },
		{ "lathe wires 2\n@1 surface 0 0\n", "it does not start with lathe wires 1" },
		{ "lathe wires 1\n@1 nothing 0 0\n", "line 2: there is no node called nothing" },
		{ "lathe wires 1\n@1 surface 0 0\n@1 color 1 2 3 4 5\n", "line 3" },
		{ "lathe wires 1\n@1 surface 0 0\n@1 color from 2\n", "line 3" },
		{ "lathe wires 1\n@1 surface 0\n", "line 2" }
	};
	models::wire_graph read;
	stock::text why;

	report.expect ( models::wires_parse ( whole, stock::length ( whole ), read, why ) && read.nodes.count ( ) == 3 && read.nodes [ 1 ].parts.count ( ) == 2, "a graph of three nodes is read" );
	report.expect ( models::wires_text ( read ) == whole, "and written back to the letter" );
	report.expect ( models::wires_reaches ( read, 1, 3 ) && !models::wires_reaches ( read, 3, 1 ), "the surface leads back to the color, and the color nowhere" );
	models::wires_remove ( read, 2 );
	report.expect ( read.nodes.count ( ) == 2 && !models::wires_part ( read.nodes [ 0 ], "color" ) && models::wires_part ( read.nodes [ 0 ], "rough" ), "a node that goes takes its wires with it" );
	report.same ( models::wires_free ( read ), 4, "and a new node gets a number of its own" );

	for ( const auto& one : broken )
		report.expect ( !models::wires_parse ( one [ 0 ], stock::length ( one [ 0 ] ), read, why ) && why.starts ( one [ 1 ] ), why.get ( ) );

	stock::writer many;

	many.add ( "lathe wires 1\n" );

	for ( int32_t i = 1; i <= WIRES_NODES_MOST + 1; i++ )
		many.letter ( '@' ).number ( i ).add ( " color 0 0\n" );

	report.expect ( !models::wires_parse ( many.get ( ), many.size ( ), read, why ) && read.nodes.count ( ) == WIRES_NODES_MOST, "one node more than a graph holds is refused" );
	report.same ( why, "line 514: a graph has at most 512 nodes", "and the reason names the limit" );

}

void tests::wires_every_node_compiles ( check& report ) {

	materials_case one;
	graphics::paint_program made;
	int32_t tried = 0;

	if ( !wires_begin ( report, one ) )
		return;

	const models::wire_use uses [ 3 ] = { models::wire_use::MATERIAL, models::wire_use::FILTER, models::wire_use::LIVE };

	for ( int32_t k = 0; k < WIRE_KINDS * 3; k++ ) {

		const models::wire_kind& kind = models::wire_kinds [ k / 3 ];
		models::wire_use use = uses [ k % 3 ];

		if ( kind.group == models::wire_group::PARTS || ( kind.use != models::wire_use::ANY && kind.use != use ) )
			continue;

		for ( int32_t o = 0; o < models::kinds_outputs ( kind ); o++ ) {

			for ( int32_t wide = 1; wide <= 4; wide++ ) {

				stock::writer lines;
				const char* values = &"1 1 1 1" [ ( 4 - wide ) * 2 ];

				lines.add ( "lathe wires 1\n@1 " ).add ( models::kinds_end ( use ) ).add ( " 600 0\n@1 color from @2 " ).add ( kind.outputs [ o ].name ).add ( "\n@2 " ).add ( kind.name ).add ( " 0 0\n" );

				for ( int32_t i = 0; i < models::kinds_inputs ( kind ); i++ )
					lines.add ( "@2 " ).add ( kind.inputs [ i ].name ).letter ( ' ' ).add ( values ).letter ( '\n' );

				if ( kind.setting == models::wire_setting::NUMBERS )
					lines.add ( "@2 value " ).add ( values ).letter ( '\n' );

				bool fine = materials_write ( one, "one.wires", lines.get ( ) );

				if ( use == models::wire_use::FILTER )
					fine = fine && graphics::filters_compile ( one.root, stock::text ( "one.wires" ), made );
				else if ( use == models::wire_use::LIVE )
					fine = fine && graphics::living_compile ( one.root, stock::text ( "one.wires" ), made );
				else
					fine = fine && graphics::paints_compile ( one.root, graphics::paint_ask { stock::text ( "one.wires" ) }, graphics::paint_use::MESH, made );

				tried++;

				if ( !fine )
					report.expect ( false, stock::writer ( ).add ( kind.name ).letter ( ' ' ).add ( kind.outputs [ o ].name ).add ( " with " ).number ( wide ).add ( " numbers: " ).add ( made.problem ).take ( ).get ( ) );

			}

		}

	}

	report.expect ( tried > 400, stock::writer ( ).add ( "every output of every node compiles with one to four numbers on its inputs, " ).number ( tried ).add ( " graphs" ).take ( ).get ( ) );
	os::folder_remove_tree ( one.root );

}

void tests::wires_work_out_what_they_say ( check& report ) {

	const wires_sum sums [ ] = {
		{ "a number", "@2 number 0 0\n@2 value 0.5\n@1 color from @2\n" },
		{ "0.2 and 0.3", "@2 add 0 0\n@2 a 0.2\n@2 b 0.3\n@1 color from @2\n" },
		{ "0.9 without 0.4", "@2 take 0 0\n@2 a 0.9\n@2 b 0.4\n@1 color from @2\n" },
		{ "0.625 times 0.8", "@2 times 0 0\n@2 a 0.625\n@2 b 0.8 0.8 0.8\n@1 color from @2\n" },
		{ "0.3 by 0.6", "@2 over 0 0\n@2 a 0.3\n@2 b 0.6\n@1 color from @2\n" },
		{ "3 by 0, and 0.5", "@2 over 0 0\n@2 a 3\n@2 b 0\n@3 add 0 0\n@3 a from @2\n@3 b 0.5\n@1 color from @3\n" },
		{ "0.25 to the power of a half", "@2 power 0 0\n@2 a 0.25\n@2 b 0.5\n@1 color from @2\n" },
		{ "the smaller of 0.5 and 2", "@2 least 0 0\n@2 a 0.5\n@2 b 2\n@1 color from @2\n" },
		{ "the larger of 0.5 and -2", "@2 most 0 0\n@2 a 0.5\n@2 b -2\n@1 color from @2\n" },
		{ "what is left of 3.5", "@2 left 0 0\n@2 a 3.5\n@1 color from @2\n" },
		{ "3.7 whole, less 2.5", "@2 whole 0 0\n@2 a 3.7\n@3 take 0 0\n@3 a from @2\n@3 b 2.5\n@1 color from @3\n" },
		{ "-0.5 without its sign", "@2 size 0 0\n@2 a -0.5\n@1 color from @2\n" },
		{ "the root of 0.25", "@2 root 0 0\n@2 a 0.25\n@1 color from @2\n" },
		{ "a wave a twelfth in", "@2 sine 0 0\n@2 a 0.0833333\n@1 color from @2\n" },
		{ "the other wave a sixth in", "@2 cosine 0 0\n@2 a 0.1666667\n@1 color from @2\n" },
		{ "a quarter of the way from 0.4 to 0.8", "@2 mix 0 0\n@2 a 0.4\n@2 b 0.8\n@2 share 0.25\n@1 color from @2\n" },
		{ "1 without 0.5", "@2 invert 0 0\n@2 a 0.5\n@1 color from @2\n" },
		{ "7 held at 0.5", "@2 hold 0 0\n@2 a 7\n@2 most 0.5\n@1 color from @2\n" },
		{ "3 between 2 and 4", "@2 range 0 0\n@2 a 3\n@2 low 2\n@2 high 4\n@1 color from @2\n" },
		{ "3 between 4 and 2", "@2 range 0 0\n@2 a 3\n@2 low 4\n@2 high 2\n@1 color from @2\n" },
		{ "3 eased between 2 and 4", "@2 ease 0 0\n@2 a 3\n@2 low 2\n@2 high 4\n@1 color from @2\n" },
		{ "0.6 above 0.5, halved", "@2 above 0 0\n@2 a 0.6\n@3 times 0 0\n@3 a from @2\n@3 b 0.5\n@1 color from @3\n" },
		{ "the gray of an even color", "@2 gray 0 0\n@2 color 0.5 0.5 0.5\n@1 color from @2\n" },
		{ "red made gray, up to 0.5", "@2 vivid 0 0\n@2 color 1 0 0\n@2 amount 0\n@3 times 0 0\n@3 a from @2\n@3 b 2.3518344\n@1 color from @3\n" },
		{ "the third of four", "@2 split 0 0\n@2 all 0 1 0.5 1\n@1 color from @2 z\n" },
		{ "three joined", "@2 join 0 0\n@2 x 0.5\n@2 y 0.5\n@2 z 0.5\n@1 color from @2 three\n" },
		{ "two directions 60 degrees apart", "@2 dot 0 0\n@2 a 0 1 0\n@2 b 0.8660254 0.5 0\n@1 color from @2\n" },
		{ "x across y, halved", "@2 cross 0 0\n@2 a 1 0 0\n@2 b 0 0.5 0\n@3 split 0 0\n@3 all from @2\n@1 color from @3 z\n" },
		{ "3 4 0 at a length of 1, less 0.1", "@2 unit 0 0\n@2 a 3 4 0\n@3 split 0 0\n@3 all from @2\n@4 take 0 0\n@4 a from @3 x\n@4 b 0.1\n@1 color from @4\n" },
		{ "the length of 0.3 0.4", "@2 length 0 0\n@2 a 0.3 0.4 0\n@1 color from @2\n" },
		{ "how far 1 is from 1.5", "@2 apart 0 0\n@2 a 1 0 0\n@2 b 1.5 0 0\n@1 color from @2\n" },
		{ "a band a quarter in", "@2 band 0 0\n@2 a 0.25\n@2 count 1\n@1 color from @2\n" },
		{ "a place moved", "@2 move 0 0\n@2 uv 0.1 0\n@2 repeat 3 1\n@2 shift 0.2 0\n@3 split 0 0\n@3 all from @2\n@1 color from @3 x\n" },
		{ "a place turned a quarter", "@2 turn 0 0\n@2 uv 0.75 0.5\n@2 degrees 90\n@3 split 0 0\n@3 all from @2\n@4 take 0 0\n@4 a from @3 y\n@4 b 0.25\n@1 color from @4\n" },
		{ "a formula of a wire and a number", "@2 number 0 0\n@2 value 0.25\n@3 formula 0 0\n@3 formula \"a * b + 0.25\"\n@3 a from @2\n@3 b 1\n@1 color from @3\n" },
		{ "a formula that gives three, times one", "@2 formula 0 0\n@2 formula \"color.zyx * Amount_2\"\n@2 color 1 1 1\n@2 Amount_2 0.5\n@1 color from @2\n" },
		{ "a formula of whole numbers and a test", "@2 formula 0 0\n@2 formula \"r > 1.0 ? 1 / 2.0 : 0.0\"\n@2 r 3\n@1 color from @2\n" },
		{ "a formula without names", "@2 formula 0 0\n@2 formula \"sqrt ( 0.25 )\"\n@1 color from @2\n" },
		{ "a square of 0 beside one of 1, halved", "@2 checks 0 0\n@2 uv 0.6 0.1\n@2 count 2\n@3 times 0 0\n@3 a from @2\n@3 b 0.5\n@1 color from @3\n" }
	};
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wires_begin ( report, one ) )
		return;

	for ( const wires_sum& sum : sums ) {

		stock::writer said;

		if ( !wires_write ( one, sum.lines ) || !materials_draw ( report, on, one, pixels ) )
			break;

		said.add ( sum.said ).add ( " makes 0.5, shown as 188:" );
		materials_say_a_pixel ( pixels, 32, said );
		report.expect ( materials_near ( pixels, 32, 188, 188, 188, 1 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_named_values_belong_to_the_material ( check& report ) {

	materials_case one;
	const uint8_t dark [ 4 ] = { 0, 0, 0, 255 };
	const uint8_t light [ 4 ] = { 255, 255, 255, 255 };
	stock::list < uint8_t > pixels;
	graphics::paint_program made;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wires_begin ( report, one ) )
		return;

	bool fine = materials_picture ( one, "dark.tga", "aaaa", dark, light ) && materials_picture ( one, "light.tga", "bbbb", dark, light );

	fine = fine && wires_write ( one, "@1 color from @5\n@2 color 0 0\n@2 name \"moss\"\n@2 value 1 0 0 1\n@3 number 0 0\n@3 name \"share\"\n@3 value 1\n@4 data 0 0\n@4 name \"where\"\n@4 picture \"light.tga\"\n@5 mix 0 0\n@5 a 0 0 1\n@5 b from @2\n@5 share from @6\n@6 times 0 0\n@6 a from @3\n@6 b from @4 red\n" );
	report.expect ( fine && graphics::paints_compile ( one.root, graphics::paint_ask { stock::text ( "one.wires" ) }, graphics::paint_use::MESH, made ) && made.knobs.count ( ) == 2 && made.knobs [ 0 ].name == "moss_color" && made.knobs [ 0 ].color && made.knobs [ 1 ].name == "share" && made.knobs [ 1 ].usual [ 0 ] == 1.0f && made.pictures.count ( ) == 1 && made.pictures [ 0 ].name == "where_data" && !made.pictures [ 0 ].shown && made.pictures [ 0 ].usual == "light.tga", made.problem.empty ( ) ? "a named color, number and picture are the material's to set" : made.problem.get ( ) );
	fine = fine && materials_draw ( report, on, one, pixels );
	report.expect ( fine && materials_near ( pixels, 32, 255, 0, 0, 1 ), "and what it leaves alone is as the graph has it, red" );
	one.later = "lathe material 1\ncode \"one.wires\"\nset moss_color 0 1 0 1\n";
	fine = fine && materials_draw ( report, on, one, pixels, 2 );
	report.expect ( fine && materials_near ( pixels, 32, 0, 255, 0, 1 ), "a material that sets the color is green" );
	one.later = "lathe material 1\ncode \"one.wires\"\nset where_data \"dark.tga\"\n";
	fine = fine && materials_draw ( report, on, one, pixels, 2 );
	report.expect ( fine && materials_near ( pixels, 32, 0, 0, 255, 1 ), "and one with another picture is blue" );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_parts_are_graphs_of_their_own ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wires_begin ( report, one ) )
		return;

	bool fine = materials_write ( one, "twice.wires", "lathe wires 1\n@1 input 0 0\n@1 name \"what\"\n@1 value 0.1\n@2 input 0 0\n@2 name \"times\"\n@2 value 2\n@3 times 0 0\n@3 a from @1\n@3 b from @2\n@4 output 0 0\n@4 name \"more\"\n@4 value from @3\n@5 output 0 0\n@5 name \"same\"\n@5 value from @1\n" );
	stock::list < models::wire_socket > inputs;
	stock::list < models::wire_socket > outputs;
	graphics::paint_program into;
	models::wire_node user;
	models::wire_part file;

	fine = fine && wires_write ( one, "@2 part 0 0\n@2 file \"twice.wires\"\n@2 what 0.15\n@3 part 0 0\n@3 file \"twice.wires\"\n@3 what from @2 more\n@4 part 0 0\n@4 file \"twice.wires\"\n@5 add 0 0\n@5 a from @3 same\n@5 b from @4 more\n@1 color from @5\n" ) && materials_draw ( report, on, one, pixels );

	stock::writer said;

	said.add ( "0.15 doubled in one part and passed through another, and the 0.1 a part starts with doubled, make 0.5:" );
	materials_say_a_pixel ( pixels, 32, said );
	report.expect ( fine && materials_near ( pixels, 32, 188, 188, 188, 1 ), said.get ( ) );
	into.root = one.root;
	user.kind = stock::text ( "part" );
	file.name = stock::text ( "file" );
	file.value = models::wire_value::WORDS;
	file.words = stock::text ( "twice.wires" );
	models::wires_put ( user, file );
	report.expect ( models::weaving_sockets ( user, graphics::paints_part, &into, inputs, outputs ) && inputs.count ( ) == 2 && inputs [ 0 ].name == "what" && outputs.count ( ) == 2 && outputs [ 1 ].name == "same", "a part has the inputs and outputs its graph names" );
	report.expect ( into.files.count ( ) == 1 && into.files [ 0 ].ends ( "twice.wires" ), "and its file is watched for changes" );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_functions_are_nodes ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wires_begin ( report, one ) )
		return;

	bool fine = materials_write ( one, "tools.shade", "float scaled ( float a, float by ) {\n\treturn a * by;\n}\nfloat3 parted ( float3 all, float share, out float left ) {\n\tleft = scaled ( 1.0, 1.0 - share );\n\treturn all * share;\n}\n" );
	stock::list < models::wire_socket > inputs;
	stock::list < models::wire_socket > outputs;
	graphics::paint_program into;
	models::wire_node user;
	models::wire_part file;

	fine = fine && wires_write ( one, "@2 function 0 0\n@2 file \"tools.shade\"\n@2 function \"parted\"\n@2 all 0.5 1 0.5\n@2 share 0.5\n@3 function 0 0\n@3 file \"tools.shade\"\n@3 a from @2 left\n@3 by 0.5\n@4 add 0 0\n@4 a from @2\n@4 b from @3\n@5 numbers 0 0\n@5 value 0 0.25 0\n@6 take 0 0\n@6 a from @4\n@6 b from @5\n@1 color from @6\n" ) && materials_draw ( report, on, one, pixels );

	stock::writer said;

	said.add ( "a quarter, a half and a quarter from one function, a quarter from another and 0.25 less green make 0.5:" );
	materials_say_a_pixel ( pixels, 32, said );
	report.expect ( fine && materials_near ( pixels, 32, 188, 188, 188, 1 ), said.get ( ) );
	into.root = one.root;
	user.kind = stock::text ( "function" );
	file.name = stock::text ( "file" );
	file.value = models::wire_value::WORDS;
	file.words = stock::text ( "tools.shade" );
	models::wires_put ( user, file );
	file.name = stock::text ( "function" );
	file.words = stock::text ( "parted" );
	models::wires_put ( user, file );
	report.expect ( models::weaving_sockets ( user, graphics::paints_part, &into, inputs, outputs ) && inputs.count ( ) == 2 && inputs [ 0 ].name == "all" && inputs [ 0 ].width == 3 && inputs [ 1 ].name == "share" && outputs.count ( ) == 2 && outputs [ 0 ].name == "result" && outputs [ 0 ].width == 3 && outputs [ 1 ].name == "left", "what a function takes are its inputs, and what it gives its outputs" );
	report.expect ( into.files.count ( ) == 1 && into.files [ 0 ].ends ( "tools.shade" ), "and its file is watched for changes" );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_choose_by_quality ( check& report ) {

	const uint8_t wanted [ 3 ] [ 3 ] [ 3 ] = {
		{ { 255, 0, 188 }, { 188, 188, 188 }, { 188, 255, 0 } },
		{ { 0, 255, 188 }, { 188, 188, 188 }, { 188, 0, 0 } },
		{ { 0, 0, 188 }, { 255, 255, 255 }, { 188, 188, 0 } }
	};
	const char* names [ 3 ] = { "each level has a color of its own, level ", "low takes medium's when it has none, level ", "with a node before it each level still has its own, level " };
	const char* graphs [ 3 ] = {
		"@2 number 0 0\n@2 value 0.5\n@3 join 0 0\n@3 x 1\n@3 z from @2\n@4 join 0 0\n@4 y 1\n@4 z from @2\n@5 join 0 0\n@5 z from @2\n@6 quality 0 0\n@6 low from @3 three\n@6 medium from @4 three\n@6 high from @5 three\n@7 split 0 0\n@7 all from @6\n@8 join 0 0\n@8 x from @7 x\n@8 y from @7 y\n@8 z from @2\n@1 color from @8 three\n",
		"@2 add 0 0\n@2 a 0.25\n@2 b 0.25\n@3 quality 0 0\n@3 medium from @2\n@3 high 1 1 1\n@4 most 0 0\n@4 a from @3\n@4 b from @2\n@1 color from @4\n",
		"@2 add 0 0\n@2 a 0.25\n@2 b 0.25\n@3 quality 0 0\n@3 low from @5\n@3 medium 0\n@3 high from @6\n@4 join 0 0\n@4 x from @2\n@4 y from @3\n@5 add 0 0\n@5 a 0.375\n@5 b 0.625\n@6 add 0 0\n@6 a 0.125\n@6 b 0.375\n@1 color from @4 three\n"
	};
	const stock::text whole = stock::writer ( ).add ( "lathe wires 1\n@1 surface 600 0\n" ).add ( graphs [ 2 ] ).take ( );
	models::wire_graph read;
	models::woven code;
	stock::text why;
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wires_begin ( report, one ) )
		return;

	bool written = models::wires_parse ( whole.get ( ), whole.size ( ), read, why ) && models::weaving_run ( read, models::wire_use::MATERIAL, nullptr, nullptr, code );
	int32_t choice = code.source.find ( "at.quality" );
	int32_t low = code.source.find ( "0.625" );

	report.expect ( written && choice >= 0 && low > choice && code.source.find ( "0.625", low + 1 ) < 0, "what one level alone needs is written once, where that level is chosen" );

	for ( int32_t g = 0; g < 3; g++ ) {

		for ( int32_t level = 0; level < 3; level++ ) {

			const uint8_t* now = wanted [ level ] [ g ];
			stock::writer said;

			one.light.quality = static_cast < float > ( level );

			if ( !wires_write ( one, graphs [ g ] ) || !materials_draw ( report, on, one, pixels ) )
				break;

			said.add ( names [ g ] ).number ( level ).letter ( ':' );
			materials_say_a_pixel ( pixels, 32, said );
			report.expect ( materials_near ( pixels, 32, now [ 0 ], now [ 1 ], now [ 2 ], 1 ), said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_say_which_node_is_wrong ( check& report ) {

	const wires_wrong wrongs [ 15 ] = {
		{ "@2 add 0 0\n@2 a from @3\n@3 add 0 0\n@3 a from @2\n@1 color from @2\n", 2, "one.wires: its wires go round in a circle" },
		{ "@1 color from @7\n", 7, "one.wires: a wire comes from a node that is not there" },
		{ "@2 add 0 0\n@1 color from @2 product\n", 2, "one.wires: it gives nothing named product" },
		{ "@2 part 0 0\n@1 color from @2\n", 2, "one.wires: it names no graph" },
		{ "@2 part 0 0\n@2 file \"gone.wires\"\n@1 color from @2\n", 2, "one.wires: there is no graph at gone.wires" },
		{ "@2 part 0 0\n@2 file \"self.wires\"\n@1 color from @2\n", 2, "one.wires: parts are inside each other more than eight deep" },
		{ "@2 number 0 0\n@2 name \"a\"\n@3 numbers 0 0\n@3 name \"a\"\n@3 value 1 2\n@4 add 0 0\n@4 a from @2\n@4 b from @3\n@1 color from @4\n", 3, "one.wires: two nodes are named a" },
		{ "@2 seen 0 0\n@1 color from @2\n", 2, "one.wires: it works in filters only" },
		{ "@2 formula 0 0\n@1 color from @2\n", 2, "one.wires: it has no formula" },
		{ "@2 formula 0 0\n@2 formula \"a +\"\n@1 color from @2\n", 2, "one.wires: expected an expression but the file ended" },
		{ "@2 formula 0 0\n@2 formula \"a = 1.0\"\n@1 color from @2\n", 2, "one.wires: a formula gives a value and cannot set one" },
		{ "@2 formula 0 0\n@2 formula \"a > 0.5\"\n@1 color from @2\n", 2, "one.wires: a formula gives numbers; write a test as a > b ? 1.0 : 0.0" },
		{ "@2 function 0 0\n@2 file \"gone.shade\"\n@1 color from @2\n", 2, "one.wires: there is no code at gone.shade" },
		{ "@2 function 0 0\n@2 file \"tools.shade\"\n@2 function \"bend\"\n@1 color from @2\n", 2, "one.wires: tools.shade, it has no function called bend" },
		{ "@2 function 0 0\n@2 file \"tools.shade\"\n@2 function \"count\"\n@1 color from @2\n", 2, "one.wires: tools.shade, count takes much, and a node only gives and takes float to float4" }
	};
	materials_case one;
	graphics::paint_program made;

	if ( !wires_begin ( report, one ) || !report.expect ( materials_write ( one, "self.wires", "lathe wires 1\n@1 output 0 0\n@1 name \"out\"\n@1 value from @2\n@2 part 0 0\n@2 file \"self.wires\"\n" ), "a graph that uses itself is written" ) || !report.expect ( materials_write ( one, "tools.shade", "float half_of ( float a ) {\n\treturn a * 0.5;\n}\nfloat count ( int much ) {\n\treturn float ( much );\n}\n" ), "a file of two functions is written" ) )
		return;

	for ( const wires_wrong& wrong : wrongs ) {

		bool fine = wires_write ( one, wrong.lines ) && graphics::paints_compile ( one.root, graphics::paint_ask { stock::text ( "one.wires" ) }, graphics::paint_use::MESH, made );

		report.expect ( !fine && made.problem == wrong.said && made.woven_at == wrong.at, stock::writer ( ).add ( made.problem ).add ( ", node " ).natural ( made.woven_at ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

bool tests::wires_band ( const materials_case& one, const char* name, float from, float to ) {

	image::picture made;
	stock::list < uint8_t > file;

	made.create ( 256, 1, image::layout::RGBA8 );

	for ( int32_t x = 0; x < 256; x++ )
		for ( int32_t c = 0; c < 4; c++ )
			made.row ( 0 ) [ x * 4 + c ] = c < 3 && static_cast < float > ( x ) >= from * 256.0f && static_cast < float > ( x ) < to * 256.0f ? 0 : 255;

	return image::tga_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, name ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

void tests::wires_deepen_hides_what_is_behind ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const char* lines = "@1 color from @3\n@2 deepen 0 0\n@2 depth 0.4\n@2 picture \"high.tga\"\n@3 picture 0 0\n@3 picture \"band.tga\"\n@3 uv from @2 uv\n";

	if ( gpu::device_valid ( on ) && wires_begin ( report, one ) && report.expect ( wires_band ( one, "band.tga", 0.415f, 0.465f ) && wires_write ( one, lines ), "a dark band left of the middle is written" ) ) {

		one.eye = { 1.5f, 0.0f, 1.5f };

		const float edges [ 3 ] = { 0.0f, 0.516f, 0.547f };

		for ( int32_t deep = 0; deep < 3; deep++ ) {

			int32_t darkest = 255;

			if ( !report.expect ( wires_band ( one, "high.tga", 0.0f, edges [ deep ] ), "a height picture is written" ) || !materials_draw ( report, on, one, pixels ) )
				break;

			for ( int32_t x = 24; x < 40; x++ )
				darkest = stock::min < int32_t > ( darkest, pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4 ] );

			if ( deep == 0 )
				report.expect ( darkest < 100, stock::writer ( ).add ( "on a flat surface the band is seen: " ).number ( darkest ).get ( ) );
			else
				report.expect ( darkest > 250, stock::writer ( ).add ( "with the left half carved 40 cm deep, the band lies hidden behind the edge: the darkest pixel is " ).number ( darkest ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_deepen_shifts_by_the_slant ( check& report ) {

	materials_case one;
	const uint8_t dark [ 4 ] = { 0, 0, 0, 255 };
	const uint8_t light [ 4 ] = { 255, 255, 255, 255 };
	stock::list < uint8_t > flat;
	stock::list < uint8_t > deep;
	gpu::device on = reference_device_open ( report );
	const char* lines = "@1 color from @3 x\n@2 deepen 0 0\n@2 depth 0.2\n@2 picture \"low.tga\"\n@3 split 0 0\n@3 all from @2 uv\n";

	if ( !gpu::device_valid ( on ) || !wires_begin ( report, one ) )
		return;

	one.eye = { 3.0f, 0.0f, 3.0f };

	bool fine = materials_picture ( one, "low.tga", "bbbb", dark, light ) && wires_write ( one, lines ) && materials_draw ( report, on, one, flat );

	fine = fine && materials_picture ( one, "low.tga", "aaaa", dark, light ) && materials_draw ( report, on, one, deep );

	for ( int32_t x = 26; fine && x <= 44; x += 9 ) {

		int32_t at = ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4;
		float before = gpu::format_srgb_decode ( static_cast < float > ( flat [ at ] ) / 255.0f );
		float after = gpu::format_srgb_decode ( static_cast < float > ( deep [ at ] ) / 255.0f );
		float place = before * 2.0f - 1.0f;
		float worked = before - 0.2f * ( 3.0f - place ) / 3.0f * 0.5f;

		report.expect ( stock::abs ( after - worked ) < 0.006f, stock::writer ( ).add ( "20 cm under the point at " ).fixed ( place, 3 ).add ( " m the eye meets the picture at " ).fixed ( after, 4 ).add ( ", and by the slant at " ).fixed ( worked, 4 ).take ( ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wires_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	const uint8_t dark [ 4 ] = { 20, 20, 20, 255 };
	const uint8_t light [ 4 ] = { 220, 220, 220, 255 };
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;

	if ( !wires_begin ( report, one ) )
		return;

	one.light.output = MESH_OUTPUT_LIT;
	one.eye = { 1.0f, 0.5f, 3.0f };
	one.items [ 0 ] = materials_pane ( "one.material", 1.6f, 0.0f );
	one.items [ 0 ].shape = graphics::solid::SPHERE;

	bool fine = materials_picture ( one, "high.tga", "abba", dark, light ) && wires_write ( one, "@1 color from @9\n@1 rough from @3 middle\n@1 metal from @7\n@1 glow from @8\n@2 noise 0 0\n@2 size 0.3\n@2 detail 3\n@3 cells 0 0\n@3 size 0.4\n@4 deepen 0 0\n@4 depth 0.05\n@4 picture \"high.tga\"\n@5 bricks 0 0\n@5 uv from @4 uv\n@6 rim 0 0\n@7 checks 0 0\n@8 times 0 0\n@8 a from @6\n@8 b 0.2 0.1 0\n@9 mix 0 0\n@9 a from @2\n@9 b 0.7 0.3 0.2\n@9 share from @5\n" );
	gpu::device on = reference_device_open ( report );

	fine = fine && gpu::device_valid ( on ) && materials_draw ( report, on, one, plain );
	gpu::device_close ( on );

	if ( fine && gpu_begin ( "wires_match_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		fine = materials_draw ( report, session.device, one, pixels );

		for ( int32_t i = 0; fine && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 3 ? 1 : 0;

		report.expect ( fine && apart < plain.count ( ) / 100, stock::writer ( ).add ( "noise, cells, bricks, checks, a rim and a carved picture look the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 3 apart" ).take ( ).get ( ) );
		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::wires_tests ( suite& into ) {

	into.add ( "wires_files_read_and_write_the_same", wires_files_read_and_write_the_same );
	into.add ( "wires_every_node_compiles", wires_every_node_compiles );
	into.add ( "wires_work_out_what_they_say", wires_work_out_what_they_say );
	into.add ( "wires_named_values_belong_to_the_material", wires_named_values_belong_to_the_material );
	into.add ( "wires_parts_are_graphs_of_their_own", wires_parts_are_graphs_of_their_own );
	into.add ( "wires_functions_are_nodes", wires_functions_are_nodes );
	into.add ( "wires_choose_by_quality", wires_choose_by_quality );
	into.add ( "wires_say_which_node_is_wrong", wires_say_which_node_is_wrong );
	into.add ( "wires_deepen_shifts_by_the_slant", wires_deepen_shifts_by_the_slant );
	into.add ( "wires_deepen_hides_what_is_behind", wires_deepen_hides_what_is_behind );
	into.add ( "wires_match_on_the_graphics_card", wires_match_on_the_graphics_card );

}