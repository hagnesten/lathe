#include "tests/mtlx_tests/mtlx_tests.h"
#include "tests/build_tests/build_tests.h"
#include "graphics/paints/paints.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"

bool tests::mtlx_given ( void* given, const stock::text& path, stock::list < char >& out ) {

	const stock::text& words = *static_cast < const stock::text* > ( given );

	if ( !( path == "one.mtlx" ) )
		return false;

	out.clear ( );
	out.add ( words.get ( ), words.size ( ) );

	return true;

}

bool tests::mtlx_look_of ( const char* body, models::mtlx_look& out, stock::text& why ) {

	stock::text words = stock::writer ( ).add ( "<?xml version=\"1.0\"?>\n<materialx version=\"1.39\" colorspace=\"lin_rec709\">\n" ).add ( body ).add ( "</materialx>\n" ).take ( );
	models::mtlx_document read;
	stock::list < models::mtlx_look > looks;

	if ( !models::mtlx_read ( stock::text ( "one.mtlx" ), mtlx_given, &words, read, why ) )
		return false;

	models::mtlx_looks ( read, looks );

	if ( looks.empty ( ) ) {

		why = stock::text ( "no materials" );

		return false;

	}

	out = looks [ 0 ];
	why = out.why;

	return why.empty ( );

}

stock::text tests::mtlx_painted ( const char* type, const char* body ) {

	stock::writer made;

	made.add ( body );

	if ( stock::equal ( type, "color3" ) )
		made.add ( "<gltf_pbr name=\"s\" type=\"surfaceshader\"><input name=\"base_color\" type=\"color3\" nodename=\"n\"/></gltf_pbr>\n" );
	else
		made.add ( "<convert name=\"to\" type=\"color3\"><input name=\"in\" type=\"" ).add ( type ).add ( "\" nodename=\"n\"/></convert>\n<gltf_pbr name=\"s\" type=\"surfaceshader\"><input name=\"base_color\" type=\"color3\" nodename=\"to\"/></gltf_pbr>\n" );

	return made.add ( "<surfacematerial name=\"m\" type=\"material\"><input name=\"surfaceshader\" type=\"surfaceshader\" nodename=\"s\"/></surfacematerial>\n" ).take ( );

}

void tests::mtlx_plain_surfaces_need_no_graph ( check& report ) {

	models::mtlx_look look;
	stock::text why;

	report.expect ( mtlx_look_of (
		"<standard_surface name=\"s\" type=\"surfaceshader\">\n"
		"<input name=\"base\" type=\"float\" value=\"0.5\"/>\n"
		"<input name=\"base_color\" type=\"color3\" value=\"0.8, 0.4, 0.2\"/>\n"
		"<input name=\"metalness\" type=\"float\" value=\"1\"/>\n"
		"<input name=\"coat\" type=\"float\" value=\"0.25\"/>\n"
		"<input name=\"emission\" type=\"float\" value=\"4\"/>\n"
		"<input name=\"emission_color\" type=\"color3\" value=\"1, 0.5, 0\"/>\n"
		"<input name=\"subsurface\" type=\"float\" value=\"0\"/>\n"
		"</standard_surface>\n"
		"<surfacematerial name=\"Brass\" type=\"material\"><input name=\"surfaceshader\" type=\"surfaceshader\" nodename=\"s\"/></surfacematerial>\n", look, why ), why.get ( ) );
	report.expect ( look.name == "Brass" && look.graph.nodes.empty ( ) && look.pictures.empty ( ), "constants make a material alone" );
	report.expect ( models::material_text ( look.made ) == "lathe material 1\ncolor 0.4 0.2 0.1 1.0\nmetal 1.0\nrough 0.2\nglow 1.0 0.5 0.0 1.0\nglow_strength 4.0\ncoat 0.25\ncoat_rough 0.1\ncloth_rough 0.3\n", models::material_text ( look.made ).get ( ) );

	report.expect ( mtlx_look_of (
		"<gltf_pbr name=\"s\" type=\"surfaceshader\">\n"
		"<input name=\"base_color\" type=\"color3\" value=\"0.5, 0.5, 0.5\" colorspace=\"srgb_texture\"/>\n"
		"<input name=\"alpha\" type=\"float\" value=\"0.3\"/>\n"
		"<input name=\"alpha_mode\" type=\"integer\" value=\"2\"/>\n"
		"</gltf_pbr>\n", look, why ), why.get ( ) );
	report.expect ( stock::abs ( look.made.color [ 0 ] - 0.21404f ) < 0.0001f && look.made.color [ 3 ] == 0.3f && look.made.blend == models::material_blend::SEE_THROUGH, "a color of a screen is made linear, and a surface without a material counts" );

}

void tests::mtlx_nodes_work_out_what_the_standard_says ( check& report ) {

	const mtlx_sum sums [ ] = {
		{ "adding", "color3", "<add name=\"n\" type=\"color3\"><input name=\"in1\" type=\"color3\" value=\"0.1, 0.2, 0.3\"/><input name=\"in2\" type=\"color3\" value=\"0.5, 0.25, 0.1\"/></add>", { 0.6f, 0.45f, 0.4f } },
		{ "a remainder below zero", "float", "<modulo name=\"n\" type=\"float\"><input name=\"in1\" type=\"float\" value=\"-0.3\"/><input name=\"in2\" type=\"float\" value=\"1\"/></modulo>", { 0.7f, 0.7f, 0.7f } },
		{ "rounding up", "float", "<ceil name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"0.2\"/></ceil>", { 1.0f, 1.0f, 1.0f } },
		{ "a sine in radians", "float", "<sin name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"0.5235988\"/></sin>", { 0.5f, 0.5f, 0.5f } },
		{ "a mix from the back to the front", "color3", "<mix name=\"n\" type=\"color3\"><input name=\"fg\" type=\"color3\" value=\"1, 1, 1\"/><input name=\"bg\" type=\"color3\" value=\"0, 0.5, 1\"/><input name=\"mix\" type=\"float\" value=\"0.25\"/></mix>", { 0.25f, 0.625f, 1.0f } },
		{ "a range with a curve", "float", "<range name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"1.25\"/><input name=\"inlow\" type=\"float\" value=\"1\"/><input name=\"inhigh\" type=\"float\" value=\"2\"/><input name=\"gamma\" type=\"float\" value=\"2\"/></range>", { 0.5f, 0.5f, 0.5f } },
		{ "a range that is held", "float", "<range name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"3\"/><input name=\"outhigh\" type=\"float\" value=\"0.75\"/><input name=\"doclamp\" type=\"boolean\" value=\"true\"/></range>", { 0.75f, 0.75f, 0.75f } },
		{ "contrast", "float", "<contrast name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"0.6\"/><input name=\"amount\" type=\"float\" value=\"3\"/></contrast>", { 0.8f, 0.8f, 0.8f } },
		{ "a soft step", "float", "<smoothstep name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"0.25\"/></smoothstep>", { 0.15625f, 0.15625f, 0.15625f } },
		{ "gray", "color3", "<luminance name=\"n\" type=\"color3\"><input name=\"in\" type=\"color3\" value=\"0, 1, 0\"/></luminance>", { 0.6740818f, 0.6740818f, 0.6740818f } },
		{ "a hue turned by a third", "color3", "<hsvadjust name=\"n\" type=\"color3\"><input name=\"in\" type=\"color3\" value=\"0.8, 0.2, 0.2\"/><input name=\"amount\" type=\"vector3\" value=\"0.3333333, 1, 1\"/></hsvadjust>", { 0.2f, 0.8f, 0.2f } },
		{ "a hue read and written", "color3", "<rgbtohsv name=\"h\" type=\"color3\"><input name=\"in\" type=\"color3\" value=\"0.1, 0.35, 0.6\"/></rgbtohsv><hsvtorgb name=\"n\" type=\"color3\"><input name=\"in\" type=\"color3\" nodename=\"h\"/></hsvtorgb>", { 0.1f, 0.35f, 0.6f } },
		{ "a screen", "float", "<screen name=\"n\" type=\"float\"><input name=\"fg\" type=\"float\" value=\"0.5\"/><input name=\"bg\" type=\"float\" value=\"0.2\"/></screen>", { 0.6f, 0.6f, 0.6f } },
		{ "a burn", "float", "<burn name=\"n\" type=\"float\"><input name=\"fg\" type=\"float\" value=\"0.5\"/><input name=\"bg\" type=\"float\" value=\"0.8\"/></burn>", { 0.6f, 0.6f, 0.6f } },
		{ "an overlay on the dark", "float", "<overlay name=\"n\" type=\"float\"><input name=\"fg\" type=\"float\" value=\"0.5\"/><input name=\"bg\" type=\"float\" value=\"0.2\"/></overlay>", { 0.2f, 0.2f, 0.2f } },
		{ "an equal choice", "float", "<ifequal name=\"n\" type=\"float\"><input name=\"value1\" type=\"integer\" value=\"2\"/><input name=\"value2\" type=\"integer\" value=\"2\"/><input name=\"in1\" type=\"float\" value=\"0.9\"/><input name=\"in2\" type=\"float\" value=\"0.1\"/></ifequal>", { 0.9f, 0.9f, 0.9f } },
		{ "not greater when equal", "float", "<ifgreater name=\"n\" type=\"float\"><input name=\"value1\" type=\"float\" value=\"2\"/><input name=\"value2\" type=\"float\" value=\"2\"/><input name=\"in1\" type=\"float\" value=\"0.9\"/><input name=\"in2\" type=\"float\" value=\"0.1\"/></ifgreater>", { 0.1f, 0.1f, 0.1f } },
		{ "the third of a switch", "float", "<switch name=\"n\" type=\"float\"><input name=\"in3\" type=\"float\" value=\"0.7\"/><input name=\"which\" type=\"integer\" value=\"2\"/></switch>", { 0.7f, 0.7f, 0.7f } },
		{ "three joined and one taken out", "float", "<combine3 name=\"c\" type=\"color3\"><input name=\"in1\" type=\"float\" value=\"0.1\"/><input name=\"in2\" type=\"float\" value=\"0.4\"/></combine3><extract name=\"n\" type=\"float\"><input name=\"in\" type=\"color3\" nodename=\"c\"/><input name=\"index\" type=\"integer\" value=\"1\"/></extract>", { 0.4f, 0.4f, 0.4f } },
		{ "a length", "float", "<magnitude name=\"n\" type=\"float\"><input name=\"in\" type=\"vector3\" value=\"0.3, 0.4, 0\"/></magnitude>", { 0.5f, 0.5f, 0.5f } },
		{ "one color over another", "color3", "<over name=\"o\" type=\"color4\"><input name=\"fg\" type=\"color4\" value=\"0.2, 0, 0, 0.5\"/><input name=\"bg\" type=\"color4\" value=\"0.4, 0.4, 0, 1\"/></over><convert name=\"n\" type=\"color3\"><input name=\"in\" type=\"color4\" nodename=\"o\"/></convert>", { 0.4f, 0.2f, 0.0f } },
		{ "a triangle wave", "float", "<trianglewave name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"0.25\"/></trianglewave>", { 0.5f, 0.5f, 0.5f } }
	};

	for ( const mtlx_sum& one : sums ) {

		models::mtlx_look look;
		stock::text why;
		bool fine = mtlx_look_of ( mtlx_painted ( one.type, one.node ).get ( ), look, why ) && look.graph.nodes.empty ( ) && look.notes.empty ( );

		for ( int32_t i = 0; i < 3; i++ )
			fine = fine && stock::abs ( look.made.color [ i ] - one.wanted [ i ] ) < 0.0002f;

		report.expect ( fine, stock::writer ( ).add ( one.said ).add ( ": " ).fixed ( look.made.color [ 0 ], 4 ).letter ( ' ' ).fixed ( look.made.color [ 1 ], 4 ).letter ( ' ' ).fixed ( look.made.color [ 2 ], 4 ).letter ( ' ' ).add ( why ).take ( ).get ( ) );

	}

}

void tests::mtlx_every_node_compiles ( check& report ) {

	const char* names [ ] = { "in", "in1", "in2", "in3", "in4", "fg", "bg", "mix", "low", "high", "inlow", "inhigh", "outlow", "outhigh", "amount", "pivot", "value1", "value2", "which", "mask", "scale", "strength", "gamma", "iny", "inx" };
	const char* types [ ] = { "float", "vector2", "color3", "color4" };
	stock::text root;
	int32_t tried = 0;

	if ( !report.expect ( os::folder_temp_make ( "mtlx", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	for ( const models::mtlx_step_row& row : models::mtlx_step_rows ) {

		for ( const char* type : types ) {

			stock::writer body;
			models::mtlx_look look;
			graphics::paint_program made;
			stock::text why;

			body.add ( "<image name=\"p\" type=\"" ).add ( type ).add ( "\"><input name=\"file\" type=\"filename\" value=\"p.png\"/></image>\n<" ).add ( row.kind ).add ( " name=\"n\" type=\"" ).add ( type ).add ( "\">\n<input name=\"file\" type=\"filename\" value=\"q.png\"/>\n" );

			for ( const char* name : names )
				body.add ( "<input name=\"" ).add ( name ).add ( "\" type=\"" ).add ( type ).add ( "\" nodename=\"p\"/>\n" );

			body.add ( "</" ).add ( row.kind ).add ( ">\n" );
			tried++;

			if ( !report.expect ( mtlx_look_of ( mtlx_painted ( type, body.get ( ) ).get ( ), look, why ), stock::writer ( ).add ( row.kind ).add ( " as a " ).add ( type ).add ( ": " ).add ( why ).take ( ).get ( ) ) || look.graph.nodes.empty ( ) )
				continue;

			build_write ( root, "one.wires", models::wires_text ( look.graph ).get ( ) );
			report.expect ( graphics::paints_compile ( root, { .code = stock::text ( "one.wires" ) }, graphics::paint_use::MESH, made ), stock::writer ( ).add ( row.kind ).add ( " as a " ).add ( type ).add ( ": " ).add ( made.problem ).take ( ).get ( ) );

		}

	}

	report.expect ( tried == MTLX_STEPS * 4, "every node is tried with one to four numbers" );
	os::folder_remove_tree ( root );

}

void tests::mtlx_pictures_sit_where_they_did ( check& report ) {

	models::mtlx_look look;
	stock::text why;

	report.expect ( mtlx_look_of ( mtlx_painted ( "color3",
		"<image name=\"n\" type=\"color3\" fileprefix=\"pictures/\"><input name=\"file\" type=\"filename\" value=\"wall.png\" colorspace=\"srgb_texture\"/></image>\n" ).get ( ), look, why ), why.get ( ) );
	report.expect ( look.graph.nodes.empty ( ) && look.made.pictures [ 0 ] == "pictures/wall.png" && look.pictures.count ( ) == 1, "a picture that is used as it is needs no graph" );

	report.expect ( mtlx_look_of ( mtlx_painted ( "color3",
		"<tiledimage name=\"n\" type=\"color3\"><input name=\"file\" type=\"filename\" value=\"wall.png\" colorspace=\"srgb_texture\"/><input name=\"uvtiling\" type=\"vector2\" value=\"2, 2.5\"/><input name=\"uvoffset\" type=\"vector2\" value=\"0.25, 0\"/></tiledimage>\n" ).get ( ), look, why ), why.get ( ) );

	const models::wire_node* move = look.graph.nodes.empty ( ) ? nullptr : &look.graph.nodes [ 0 ];
	const models::wire_part* repeat = move ? models::wires_part ( *move, "repeat" ) : nullptr;
	const models::wire_part* shift = move ? models::wires_part ( *move, "shift" ) : nullptr;

	report.expect ( repeat && shift && repeat->numbers [ 0 ] == 2.0f && repeat->numbers [ 1 ] == 2.5f && shift->numbers [ 0 ] == -0.25f && shift->numbers [ 1 ] == -1.5f, "tiles are counted from the lower left corner, and Lathe's from the upper left" );

	report.expect ( mtlx_look_of (
		"<image name=\"n\" type=\"vector3\"><input name=\"file\" type=\"filename\" value=\"wall_n.png\"/></image>\n"
		"<normalmap name=\"b\" type=\"vector3\"><input name=\"in\" type=\"vector3\" nodename=\"n\"/><input name=\"scale\" type=\"float\" value=\"0.5\"/></normalmap>\n"
		"<UsdPreviewSurface name=\"s\" type=\"surfaceshader\"><input name=\"normal\" type=\"vector3\" nodename=\"b\"/><input name=\"roughness\" type=\"float\" nodename=\"r\"/></UsdPreviewSurface>\n"
		"<image name=\"r\" type=\"float\"><input name=\"file\" type=\"filename\" value=\"wall_r.png\"/></image>\n", look, why ), why.get ( ) );
	report.expect ( look.made.pictures [ 1 ] == "wall_n.png" && look.made.bump_scale == 0.5f && look.graph.nodes.count ( ) == 2 && look.graph.nodes [ 0 ].kind == "data" && look.pictures.count ( ) == 2, "a normal map is the material's own, and only the roughness is in the graph" );

}

void tests::mtlx_graphs_of_their_own_are_followed ( check& report ) {

	models::mtlx_look look;
	stock::text why;
	stock::text deep;

	report.expect ( mtlx_look_of (
		"<nodedef name=\"ND_tint\" node=\"tint\"><input name=\"of\" type=\"color3\" value=\"1, 1, 1\"/><input name=\"by\" type=\"float\" value=\"0.5\"/><output name=\"out\" type=\"color3\"/></nodedef>\n"
		"<nodegraph name=\"NG_tint\" nodedef=\"ND_tint\"><multiply name=\"m\" type=\"color3\"><input name=\"in1\" type=\"color3\" interfacename=\"of\"/><input name=\"in2\" type=\"float\" interfacename=\"by\"/></multiply><output name=\"out\" type=\"color3\" nodename=\"m\"/></nodegraph>\n"
		"<nodegraph name=\"looks\"><input name=\"paint\" type=\"color3\" value=\"0.4, 0.8, 0.2\"/><tint name=\"t\" type=\"color3\"><input name=\"of\" type=\"color3\" interfacename=\"paint\"/></tint><tint name=\"u\" type=\"color3\"><input name=\"of\" type=\"color3\" nodename=\"t\"/><input name=\"by\" type=\"float\" value=\"0.25\"/></tint>"
		"<output name=\"first\" type=\"color3\" nodename=\"t\"/><output name=\"second\" type=\"color3\" nodename=\"u\"/></nodegraph>\n"
		"<open_pbr_surface name=\"s\" type=\"surfaceshader\"><input name=\"base_color\" type=\"color3\" nodegraph=\"looks\" output=\"second\"/><input name=\"fuzz_color\" type=\"color3\" nodegraph=\"looks\" output=\"first\"/><input name=\"fuzz_weight\" type=\"float\" value=\"1\"/></open_pbr_surface>\n", look, why ), why.get ( ) );
	report.expect ( stock::abs ( look.made.color [ 1 ] - 0.1f ) < 0.0001f && stock::abs ( look.made.cloth [ 1 ] - 0.4f ) < 0.0001f, "a node made of others is followed, once for each use, with its own numbers" );

	report.expect ( !mtlx_look_of ( mtlx_painted ( "color3", "<add name=\"n\" type=\"color3\"><input name=\"in1\" type=\"color3\" nodename=\"m2\"/></add><invert name=\"m2\" type=\"color3\"><input name=\"in\" type=\"color3\" nodename=\"n\"/></invert>\n" ).get ( ), look, why ) && why.find ( "leads back to itself" ) >= 0, why.get ( ) );

	stock::writer chain;

	chain.add ( "<constant name=\"n0\" type=\"color3\"><input name=\"value\" type=\"color3\" value=\"0, 0, 0\"/></constant>\n" );

	for ( int32_t i = 1; i <= 400; i++ )
		chain.add ( "<add name=\"n" ).number ( i ).add ( "\" type=\"color3\"><input name=\"in1\" type=\"color3\" nodename=\"n" ).number ( i - 1 ).add ( "\"/></add>\n" );

	chain.add ( "<dot name=\"n\" type=\"color3\"><input name=\"in\" type=\"color3\" nodename=\"n400\"/></dot>\n" );
	report.expect ( !mtlx_look_of ( mtlx_painted ( "color3", chain.get ( ) ).get ( ), look, why ) && why.find ( "too deep" ) >= 0, why.get ( ) );

}

void tests::mtlx_other_surfaces_are_read ( check& report ) {

	models::mtlx_look look;
	stock::text why;

	report.expect ( mtlx_look_of ( "<standard_surface name=\"s\" type=\"surfaceshader\"><input name=\"transmission\" type=\"float\" value=\"1\"/><input name=\"transmission_color\" type=\"color3\" value=\"0.5, 0.9, 0.7\"/><input name=\"specular_IOR\" type=\"float\" value=\"1.33\"/></standard_surface>\n", look, why ) && look.made.glass == 1.0f && look.made.bend == 1.33f && look.made.color [ 1 ] == 0.9f, "glass takes the color of what passes through it" );
	report.expect ( mtlx_look_of ( "<open_pbr_surface name=\"s\" type=\"surfaceshader\"><input name=\"emission_luminance\" type=\"float\" value=\"5000\"/></open_pbr_surface>\n", look, why ) && look.made.glow_strength == 5.0f, "a thousand nits are a glow of one" );
	report.expect ( mtlx_look_of ( "<open_pbr_surface name=\"s\" type=\"surfaceshader\"><input name=\"subsurface_weight\" type=\"float\" value=\"1\"/><input name=\"subsurface_radius\" type=\"float\" value=\"0.02\"/></open_pbr_surface>\n", look, why ) && look.made.soft [ 0 ] == 1.0f && look.made.soft [ 1 ] == 0.5f && look.made.soft_depth == 0.02f, "light under the skin reaches as far as it says" );
	report.expect ( mtlx_look_of ( "<surface_unlit name=\"s\" type=\"surfaceshader\"><input name=\"emission_color\" type=\"color3\" value=\"0.2, 0.4, 0.6\"/></surface_unlit>\n", look, why ) && look.made.color [ 0 ] == 0.0f && look.made.glow [ 2 ] == 0.6f, "an unlit surface only glows" );
	report.expect ( mtlx_look_of ( "<UsdPreviewSurface name=\"s\" type=\"surfaceshader\"><input name=\"opacity\" type=\"float\" nodename=\"r\"/><input name=\"opacityThreshold\" type=\"float\" value=\"0.3\"/></UsdPreviewSurface>\n<image name=\"r\" type=\"float\"><input name=\"file\" type=\"filename\" value=\"leaf.png\"/></image>\n", look, why ) && look.made.cutout == 0.3f && look.made.blend == models::material_blend::SOLID && look.graph.nodes.count ( ) == 2, "a leaf is cut out by its picture" );

}

void tests::mtlx_says_what_it_leaves_out ( check& report ) {

	models::mtlx_look look;
	stock::text why;

	report.expect ( mtlx_look_of ( mtlx_painted ( "float", "<ln name=\"n\" type=\"float\"><input name=\"in\" type=\"float\" value=\"0.5\"/></ln>\n" ).get ( ), look, why ) && look.notes.count ( ) == 1 && look.notes [ 0 ].find ( "no node like ln" ) >= 0 && look.made.color [ 0 ] == 0.5f, look.notes.empty ( ) ? "nothing said" : look.notes [ 0 ].get ( ) );
	report.expect ( !mtlx_look_of ( "<surface name=\"s\" type=\"surfaceshader\"/>\n", look, why ) && why.starts ( "its surface is a surface" ), why.get ( ) );
	report.expect ( !mtlx_look_of ( "<surfacematerial name=\"m\" type=\"material\"/>\n", look, why ) && why == "it has no surface", why.get ( ) );
	report.expect ( !mtlx_look_of ( "<add name=\"n\" type=\"float\"/>\n", look, why ) && why == "no materials", why.get ( ) );
	report.expect ( !mtlx_look_of ( "<add name=\"n\"\n", look, why ) && why.starts ( "one.mtlx, line " ), why.get ( ) );

}

void tests::mtlx_survives_damage ( check& report ) {

	const char* whole =
		"<nodedef name=\"D\" node=\"own\"><input name=\"a\" type=\"color3\" value=\"1,1,1\"/><output name=\"out\" type=\"color3\"/></nodedef>\n"
		"<nodegraph name=\"G\" nodedef=\"D\"><hsvadjust name=\"h\" type=\"color3\"><input name=\"in\" type=\"color3\" interfacename=\"a\"/></hsvadjust><output name=\"out\" type=\"color3\" nodename=\"h\"/></nodegraph>\n"
		"<tiledimage name=\"t\" type=\"color3\"><input name=\"file\" type=\"filename\" value=\"a.png\" colorspace=\"acescg\"/><input name=\"uvtiling\" type=\"vector2\" value=\"3, 4\"/></tiledimage>\n"
		"<own name=\"o\" type=\"color3\"><input name=\"a\" type=\"color3\" nodename=\"t\"/></own>\n"
		"<mix name=\"n\" type=\"color3\"><input name=\"fg\" type=\"color3\" nodename=\"o\"/><input name=\"bg\" type=\"color3\" nodename=\"t\"/><input name=\"mix\" type=\"float\" nodename=\"w\"/></mix>\n"
		"<worleynoise2d name=\"w\" type=\"float\"/>\n";
	stock::random_state random = stock::random_seeded ( 316, 1 );
	stock::text first = mtlx_painted ( "color3", whole );
	int32_t made = 0;

	for ( int32_t round = 0; round < 4000; round++ ) {

		stock::list < char > letters;
		models::mtlx_look look;
		stock::text why;

		letters.add ( first.get ( ), first.size ( ) );

		for ( int32_t hit = 0; hit < 1 + round % 5; hit++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( letters.count ( ) ) );

			if ( ( round & 3 ) == 0 )
				letters.remove ( at );
			else if ( ( round & 3 ) == 1 )
				letters [ at ] = "tnowahmsGD<>\"=/ 0-9e,."[ stock::random_next ( random ) % 22 ];
			else if ( ( round & 3 ) == 2 )
				letters [ at ] = static_cast < char > ( 1 + stock::random_next ( random ) % 255 );
			else
				stock::swap ( letters [ at ], letters [ static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( letters.count ( ) ) ) ] );

		}

		letters.push ( 0 );

		if ( !mtlx_look_of ( letters.data ( ), look, why ) )
			continue;

		models::wire_graph again;
		models::material material;

		made++;
		report.expect ( models::material_parse ( models::material_text ( look.made ).get ( ), models::material_text ( look.made ).size ( ), material, why ), why.get ( ) );
		report.expect ( look.graph.nodes.empty ( ) || models::wires_parse ( models::wires_text ( look.graph ).get ( ), models::wires_text ( look.graph ).size ( ), again, why ), why.get ( ) );

	}

	report.expect ( made > 400, stock::writer ( ).number ( made ).add ( " of 4000 damaged documents still give a material, and it can be read" ).take ( ).get ( ) );

}

void tests::mtlx_comes_in_with_its_pictures ( check& report ) {

	stock::text root;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	content::import_site site;
	models::material look;
	stock::list < stock::text > used;
	stock::text why;
	graphics::paint_program painted;

	if ( !report.expect ( os::folder_temp_make ( "sheens", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	const char* words =
		"<?xml version=\"1.0\"?>\n<materialx version=\"1.39\" colorspace=\"lin_rec709\" xmlns:xi=\"http://www.w3.org/2001/XInclude\">\n<xi:include href=\"shared.mtlx\"/>\n"
		"<image name=\"color\" type=\"color3\"><input name=\"file\" type=\"filename\" value=\"../images/wall.png\" colorspace=\"srgb_texture\"/></image>\n"
		"<image name=\"gone\" type=\"float\"><input name=\"file\" type=\"filename\" value=\"../images/gone.png\"/></image>\n"
		"<image name=\"code\" type=\"float\"><input name=\"file\" type=\"filename\" value=\"../images/secret.txt\"/></image>\n"
		"<standard_surface name=\"s\" type=\"surfaceshader\"><input name=\"base_color\" type=\"color3\" nodename=\"color\"/><input name=\"specular_roughness\" type=\"float\" nodegraph=\"worn\"/><input name=\"metalness\" type=\"float\" nodename=\"gone\"/><input name=\"coat\" type=\"float\" nodename=\"code\"/></standard_surface>\n"
		"<surfacematerial name=\"Old Wall\" type=\"material\"><input name=\"surfaceshader\" type=\"surfaceshader\" nodename=\"s\"/></surfacematerial>\n</materialx>\n";

	build_write ( root, "work/looks/walls.mtlx", words );
	build_write ( root, "work/looks/shared.mtlx", "<materialx version=\"1.39\"><nodegraph name=\"worn\"><noise2d name=\"n\" type=\"float\"><input name=\"pivot\" type=\"float\" value=\"0.5\"/></noise2d><output name=\"out\" type=\"float\" nodename=\"n\"/></nodegraph></materialx>\n" );
	build_write ( root, "work/images/wall.png", "picture" );
	build_write ( root, "work/images/secret.txt", "secret" );
	os::folder_create ( stock::path_join ( root, "game" ) );
	site.root = stock::path_join ( root, "game" );
	files.push ( stock::path_join ( root, "work/looks/walls.mtlx" ) );
	content::importing_files ( files, site.root, done, nullptr, &site );

	for ( const content::import_result& one : done )
		report.expect ( one.fine, one.why.empty ( ) ? one.to.get ( ) : one.why.get ( ) );

	report.expect ( done.count ( ) == 4 && os::file_exists ( stock::path_join ( site.root, "walls/pictures/wall.png" ) ) && !os::file_exists ( stock::path_join ( site.root, "walls/pictures/secret.txt" ) ), "only pictures are taken along" );
	report.expect ( models::material_load ( site.root, stock::text ( "walls/Old Wall.material" ), look, used, why ) && look.pictures [ 0 ] == "walls/pictures/wall.png" && look.code == "walls/Old Wall.wires", why.get ( ) );
	report.expect ( graphics::paints_compile ( site.root, { .code = look.code }, graphics::paint_use::MESH, painted ), painted.problem.get ( ) );

	stock::list < uint8_t > notes;

	os::file_load ( stock::path_join ( site.root, "walls/notes.txt" ), notes );

	stock::text said ( reinterpret_cast < const char* > ( notes.data ( ) ), notes.count ( ) );

	report.expect ( said.find ( "gone.png: there is no such picture" ) >= 0 && said.find ( "secret.txt: is not a picture" ) >= 0 && said.find ( "own noise" ) >= 0, said.get ( ) );

	content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( done.count ( ) == 4 && done [ 0 ].left == content::import_left::SAME && done [ 3 ].left == content::import_left::SAME, "a second time finds all of it there" );

	build_write ( site.root, "walls/Old Wall.material", "lathe material 1\nrough 0.1\n" );
	content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( os::file_exists ( stock::path_join ( site.root, "walls/Old Wall.material" ) ) && done [ 2 ].left == content::import_left::CLASH, "what was changed in the game is not written over" );
	site.clash = content::import_clash::TAKE;
	content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( done [ 2 ].fine && os::file_exists ( stock::path_join ( site.root, ".lathe/replaced/walls/Old Wall.material" ) ), "unless it is asked for, and then a copy stays" );

	files [ 0 ] = stock::path_join ( root, "work" );
	os::folder_remove_tree ( stock::path_join ( site.root, "walls" ) );
	content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( models::material_load ( site.root, stock::text ( "work/looks/walls/Old Wall.material" ), look, used, why ) && look.pictures [ 0 ] == "work/images/wall.png", look.pictures [ 0 ].get ( ) );
	os::folder_remove_tree ( root );

}

void tests::mtlx_tests ( suite& into ) {

	into.add ( "mtlx_plain_surfaces_need_no_graph", mtlx_plain_surfaces_need_no_graph );
	into.add ( "mtlx_nodes_work_out_what_the_standard_says", mtlx_nodes_work_out_what_the_standard_says );
	into.add ( "mtlx_every_node_compiles", mtlx_every_node_compiles );
	into.add ( "mtlx_pictures_sit_where_they_did", mtlx_pictures_sit_where_they_did );
	into.add ( "mtlx_graphs_of_their_own_are_followed", mtlx_graphs_of_their_own_are_followed );
	into.add ( "mtlx_other_surfaces_are_read", mtlx_other_surfaces_are_read );
	into.add ( "mtlx_says_what_it_leaves_out", mtlx_says_what_it_leaves_out );
	into.add ( "mtlx_survives_damage", mtlx_survives_damage );
	into.add ( "mtlx_comes_in_with_its_pictures", mtlx_comes_in_with_its_pictures );

}