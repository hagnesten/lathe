#include "tests/usd_writing_tests/usd_writing_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/usd_tests/usd_tests.h"
#include "models/loading/loading.h"
#include "models/usd/crating/crating.h"
#include "models/usd/lettering/lettering.h"
#include "models/usd/reading/reading.h"
#include "models/usd/written/written.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::usd_writing_back ( check& report, const models::model& from, models::usd_file kind, models::model& out ) {

	stock::list < uint8_t > bytes;
	stock::list < stock::text > names;
	stock::list < stock::list < uint8_t > > files;
	stock::text why;
	bool fine = models::usd_write ( from, kind, stock::text ( "pictures" ), stock::text ( ), bytes, names, files, why ) && models::usd_read ( bytes, stock::text ( ), stock::text ( "back.usd" ), out, why );

	return report.expect ( fine, fine ? "what is written is read back" : why.get ( ) );

}

int32_t tests::usd_writing_node ( const models::model& made, const char* name ) {

	for ( int32_t i = 0; i < made.nodes.count ( ); i++ )
		if ( made.nodes [ i ].name == name )
			return i;

	return -1;

}

float tests::usd_writing_gap ( const models::model& a, const models::model& b, float time ) {

	stock::list < stock::matrix4 > deltas [ 2 ];
	const models::model* both [ 2 ] = { &a, &b };
	stock::list < stock::vector3 > places [ 2 ];
	float worst = 0.0f;

	for ( int32_t m = 0; m < 2; m++ ) {

		const models::model& one = *both [ m ];
		stock::list < stock::matrix4 > joints;

		models::model_pose ( one.nodes, one.clips.empty ( ) ? nullptr : &one.clips [ 0 ], time, deltas [ m ] );

		if ( !one.skins.empty ( ) )
			models::model_skin_matrices ( one.skins [ 0 ], one.nodes, deltas [ m ], joints );

		for ( const models::model_part& part : one.parts )
			for ( int32_t i = 0; i < part.index_count; i++ ) {

				int32_t v = static_cast < int32_t > ( one.indices [ part.first_index + i ] );
				models::model_vertex bent = one.vertices [ v ];

				if ( part.skin >= 0 )
					models::model_skin_vertex ( one.binds [ v ], joints, bent );

				stock::vector3 place = { bent.position [ 0 ], bent.position [ 1 ], bent.position [ 2 ] };

				places [ m ].push ( part.skin >= 0 || part.node < 0 ? place : stock::transform_point ( deltas [ m ] [ part.node ], place ) );

			}

	}

	if ( places [ 0 ].count ( ) != places [ 1 ].count ( ) )
		return 1000.0f;

	for ( const stock::vector3& one : places [ 0 ] ) {

		float nearest = 1000.0f;

		for ( const stock::vector3& other : places [ 1 ] )
			nearest = stock::min ( nearest, stock::length ( one - other ) );

		worst = stock::max ( worst, nearest );

	}

	return worst;

}

void tests::usd_writes_parts_and_nodes ( check& report ) {

	const models::usd_file kinds [ 3 ] = { models::usd_file::LETTERS, models::usd_file::CRATE, models::usd_file::PACKAGE };
	models::model shape;

	if ( !usd_opens ( report, usd_bench ( "Z", "0.01" ), false, shape ) )
		return;

	for ( models::usd_file kind : kinds ) {

		models::model back;

		if ( !usd_writing_back ( report, shape, kind, back ) )
			continue;

		int32_t rack = usd_writing_node ( back, "Rack" );
		int32_t tile = usd_writing_node ( back, "Tile" );

		if ( !report.expect ( rack >= 0 && tile >= 0 && back.nodes [ tile ].parent == rack && back.parts.count ( ) == 2 && back.indices.count ( ) == shape.indices.count ( ), "the nodes keep their names and parents, and the parts their faces" ) )
			continue;

		const models::model_part& red = back.parts [ 0 ].material == "Red" ? back.parts [ 0 ] : back.parts [ 1 ];

		report.expect ( usd_writing_gap ( shape, back, 0.0f ) < 0.00001f, "every corner is where it was" );
		report.expect ( red.material == "Red" && red.color [ 0 ] == 1.0f && red.color [ 3 ] == 0.5f && red.glow [ 1 ] == 0.25f && red.rough == 0.25f && red.metal == 1.0f, "a material keeps its color, clearness, glow, roughness and metal" );

	}

}

void tests::usd_writes_skins_shapes_and_motion ( check& report ) {

	const models::usd_file kinds [ 2 ] = { models::usd_file::LETTERS, models::usd_file::CRATE };
	models::model shape;

	if ( !usd_opens ( report, usd_arm ( ), false, shape ) )
		return;

	for ( models::usd_file kind : kinds ) {

		models::model back;
		stock::list < float > weights;

		if ( !usd_writing_back ( report, shape, kind, back ) )
			continue;

		if ( !report.expect ( back.skins.count ( ) == 1 && back.clips.count ( ) == 1 && back.morphs.count ( ) == 1 && usd_writing_node ( back, "high" ) >= 0, "the skin, the motion and the blend shape are written" ) )
			continue;

		for ( int32_t i = 0; i <= 4; i++ ) {

			float gap = usd_writing_gap ( shape, back, static_cast < float > ( i ) * 0.25f );

			report.expect ( gap < 0.0001f, stock::writer ( ).add ( "at " ).number ( i ).add ( " quarters of the motion the skin is off by " ).real ( gap ).get ( ) );

		}

		models::model_weights ( back.nodes, &back.clips [ 0 ], 0.5f, weights );
		report.expect ( stock::abs ( back.clips [ 0 ].length - shape.clips [ 0 ].length ) < 0.0001f && weights.count ( ) == 1 && stock::abs ( weights [ 0 ] - 0.5f ) < 0.001f, "the motion lasts as long and bends the shape as far" );

	}

}

void tests::usd_writes_shapes_without_a_skin ( check& report ) {

	models::model shape;
	models::model back;
	stock::list < float > weights;

	if ( !usd_opens ( report, usd_arm ( ), false, shape ) )
		return;

	shape.skins.clear ( );
	shape.binds.clear ( );

	for ( models::model_part& part : shape.parts )
		part.skin = -1;

	for ( models::model_morph& morph : shape.morphs ) {

		morph.bound = false;
		morph.normals.fill ( morph.count * 3, 0.25f );

	}

	if ( !usd_writing_back ( report, shape, models::usd_file::CRATE, back ) )
		return;

	if ( !report.expect ( back.skins.count ( ) == 1 && back.morphs.count ( ) == 1 && back.clips.count ( ) == 1, "a blend shape without a skin is held by a joint made of its node" ) )
		return;

	models::model_weights ( back.nodes, &back.clips [ 0 ], 1.0f, weights );
	report.expect ( weights.count ( ) == 1 && stock::abs ( weights [ 0 ] - 1.0f ) < 0.001f && usd_writing_gap ( shape, back, 0.0f ) < 0.00001f, "and moves by itself" );

	bool same = back.morphs [ 0 ].normals.count ( ) == back.morphs [ 0 ].count * 3;

	for ( float one : back.morphs [ 0 ].normals )
		same = same && stock::abs ( one - 0.25f ) < 0.00001f;

	report.expect ( same, "its normals bend as far" );

}

void tests::usd_writes_joints_without_a_size ( check& report ) {

	models::model shape;
	models::model back;

	if ( !usd_opens ( report, usd_arm ( ), false, shape ) || !report.expect ( shape.skins.count ( ) == 1, "the arm has a skin" ) )
		return;

	for ( int32_t joint : shape.skins [ 0 ].joints )
		shape.nodes [ joint ].rest.scale = { 2.0f, 2.0f, 2.0f };

	if ( !usd_writing_back ( report, shape, models::usd_file::CRATE, back ) )
		return;

	bool even = back.skins.count ( ) == 1;

	for ( int32_t i = 0; even && i < back.skins [ 0 ].joints.count ( ); i++ )
		even = stock::length ( back.nodes [ back.skins [ 0 ].joints [ i ] ].rest.scale - stock::vector3 { 1.0f, 1.0f, 1.0f } ) < 0.0001f;

	report.expect ( even, "programs that drop a joint's size have none to drop" );
	report.expect ( usd_writing_gap ( shape, back, 0.0f ) < 0.0001f && usd_writing_gap ( shape, back, 0.7f ) < 0.0001f, "and the skin moves the same" );

}

void tests::usd_writes_pictures ( check& report ) {

	stock::text root;
	stock::text why;
	models::model shape;
	const char* const names [ 5 ] = { "paint one.png", "lumps.png", "finish.png", "glow.png", "shade.png" };

	if ( !report.expect ( os::folder_temp_make ( "lathe-usd-write", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	if ( usd_opens ( report, stock::text ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef Cube \"Box\"\n{\n color3f[] primvars:displayColor = [(0.5, 0.25, 1)]\n}\n" ), false, shape ) ) {

		models::model_part& part = shape.parts [ 0 ];

		for ( int32_t i = 0; i < 5; i++ ) {

			models::model_image one;
			stock::text path = stock::path_join ( root, names [ i ] );

			assets_png ( path, 2, 2, static_cast < uint8_t > ( 40 + i * 20 ) );
			os::file_load ( path, one.bytes );
			one.source = i;
			one.name = stock::text ( names [ i ] );
			shape.images.push ( stock::move ( one ) );

		}

		part.material = stock::text ( "Old paint" );
		part.image = 0;
		part.bumps = 1;
		part.finish = 2;
		part.glow_image = 3;
		part.shade_image = 4;
		part.bump_scale = 0.5f;
		part.rough = 0.75f;
		part.metal = 0.25f;
		part.glow [ 0 ] = 2.0f;
		part.shade_strength = 0.5f;
		part.cutout = 0.25f;

		const char* const files [ 3 ] = { "box.usda", "box.usdc", "box.usdz" };

		for ( const char* file : files ) {

			models::model back;
			stock::text path = stock::path_join ( root, file );
			bool fine = models::usd_save ( shape, path, stock::text ( ), why ) && models::model_load ( path, back, why );

			if ( !report.expect ( fine, fine ? "a model with pictures is written and read back" : why.get ( ) ) )
				continue;

			const models::model_part& made = back.parts [ 0 ];

			if ( !report.expect ( back.images.count ( ) == 5 && made.image >= 0 && made.bumps >= 0 && made.finish >= 0 && made.glow_image >= 0 && made.shade_image >= 0, "all five pictures are there" ) )
				continue;

			const int32_t places [ 5 ] = { made.image, made.bumps, made.finish, made.glow_image, made.shade_image };
			bool same = true;

			for ( int32_t i = 0; i < 5; i++ )
				same = same && back.images [ places [ i ] ].bytes.count ( ) == shape.images [ i ].bytes.count ( ) && stock::bytes_equal ( back.images [ places [ i ] ].bytes.data ( ), shape.images [ i ].bytes.data ( ), shape.images [ i ].bytes.count ( ) );

			report.expect ( same, "with the same bytes, each in its own place" );
			report.expect ( made.material == "Old paint" && made.color [ 1 ] == 0.25f && made.bump_scale == 0.5f && made.rough == 0.75f && made.metal == 0.25f && made.glow [ 0 ] == 2.0f && made.shade_strength == 0.5f && made.cutout == 0.25f, "and the numbers beside them, under a name with a space in it" );

		}

		report.expect ( os::file_exists ( stock::path_join ( root, "box_textures/paint_one.png" ) ) && os::file_exists ( stock::path_join ( root, "box_textures_2/paint_one.png" ) ), "pictures go to a folder of their own, never into one that is there" );

	}

	os::folder_remove_tree ( root );

}

void tests::usd_writes_cameras_and_lights ( check& report ) {

	models::model shape;
	models::model back;
	const char* const file = "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef Cube \"Box\"\n{\n}\ndef Camera \"Eye\"\n{\n float focalLength = 10\n float verticalAperture = 20\n float2 clippingRange = (0.5, 50)\n float xformOp:rotateY = 90\n uniform token[] xformOpOrder = [\"xformOp:rotateY\"]\n}\ndef DistantLight \"Sun\"\n{\n float inputs:intensity = 6.2831853\n color3f inputs:color = (1, 0.5, 0)\n bool inputs:normalize = 1\n}\ndef SphereLight \"Lamp\"\n{\n float inputs:intensity = 100\n bool inputs:normalize = 1\n float inputs:shaping:cone:angle = 20\n float inputs:shaping:cone:softness = 0.5\n}\n";

	if ( !usd_opens ( report, stock::text ( file ), false, shape ) || !usd_writing_back ( report, shape, models::usd_file::CRATE, back ) )
		return;

	if ( !report.expect ( back.cameras.count ( ) == 1 && back.lamps.count ( ) == 2, "a camera and two lights are written" ) )
		return;

	stock::vector3 before = stock::transform_vector ( shape.nodes [ shape.cameras [ 0 ].node ].rest_world, shape.cameras [ 0 ].ahead );
	stock::vector3 after = stock::transform_vector ( back.nodes [ back.cameras [ 0 ].node ].rest_world, back.cameras [ 0 ].ahead );

	report.expect ( stock::length ( before - after ) < 0.0001f && stock::abs ( back.cameras [ 0 ].field - shape.cameras [ 0 ].field ) < 0.001f && back.cameras [ 0 ].near == 0.5f && back.cameras [ 0 ].far == 50.0f, "the camera looks the same way, as wide and as far" );

	for ( int32_t i = 0; i < 2; i++ )
		report.expect ( back.lamps [ i ].kind == shape.lamps [ i ].kind && stock::abs ( back.lamps [ i ].strength - shape.lamps [ i ].strength ) < 0.001f && stock::abs ( back.lamps [ i ].range - shape.lamps [ i ].range ) < 0.001f && back.lamps [ i ].color [ 1 ] == shape.lamps [ i ].color [ 1 ] && stock::abs ( back.lamps [ i ].cone - shape.lamps [ i ].cone ) < 0.001f && stock::abs ( back.lamps [ i ].inner - shape.lamps [ i ].inner ) < 0.001f, "a light keeps its kind, strength, range, color and cone" );

}

void tests::usd_letters_keep_a_layer ( check& report ) {

	const char* const file = "#usda 1.0\n(\n    defaultPrim = \"A\"\n    metersPerUnit = 0.01\n    subLayers = [\n        @./low.usda@ (offset = 10; scale = 0.5),\n        @other@\n    ]\n)\ndef Xform \"A\" (\n    active = true\n    prepend apiSchemas = [\"MaterialBindingAPI\", \"SkelBindingAPI\"]\n    inherits = </_kind>\n    variants = {\n        string size = \"large\"\n    }\n    prepend variantSets = \"size\"\n    append references = [@a@@b.usda@</X> (offset = 2; scale = 1), </B>]\n    delete payload = @gone.usda@\n)\n{\n    uniform token[] xformOpOrder = [\"a \\\"b\\\"\", \"!c\\n\"]\n    quatf turn = (1, 0.25, 0.5, 0.75)\n    double3 xformOp:translate.timeSamples = {\n        0: (0, 0.1, 1e-9),\n        2.5: None,\n    }\n    int[] none = []\n    int[] some = [1, -2]\n    asset file = @a b.png@\n    matrix2d m = ( (1, 2), (3, 4) )\n    rel material:binding = [</A/L>, </A/M>]\n    color3f inputs:tint.connect = </A/L.outputs:rgb>\n    over \"In\"\n    {\n    }\n    variantSet \"size\" = {\n        \"large\" {\n            float wide = 3.4e38\n        }\n        \"small\" {\n            def Cube \"More\"\n            {\n            }\n        }\n    }\n}\nclass \"_kind\"\n{\n}\n";
	stock::text pages [ 2 ];
	stock::text from = stock::text ( file );
	stock::text why;

	from = stock::writer ( ).add ( from.part ( 0, from.find ( "@a@@b" ) ) ).add ( "@@@a@b" ).add ( from.part ( from.find ( "@a@@b" ) + 5, from.find ( "@</X>" ) - from.find ( "@a@@b" ) - 5 ) ).add ( "@@@" ).add ( from.part ( from.find ( "@</X>" ) + 1, from.size ( ) ) ).take ( );

	for ( stock::text& page : pages ) {

		models::usd_layer layer;
		stock::writer out;

		layer.bytes.add ( reinterpret_cast < const uint8_t* > ( from.get ( ) ), from.size ( ) );

		bool fine = models::written_read ( layer, why );

		if ( !report.expect ( fine, fine ? "the layer is read" : why.get ( ) ) )
			return;

		models::letters_write ( layer, out );
		page = out.take ( );
		from = page;

	}

	report.expect ( pages [ 0 ] == pages [ 1 ], "a layer written twice is written the same" );
	const char* const kept [ ] = { "@./low.usda@ (offset = 10.0; scale = 0.5)", "prepend apiSchemas = [\"MaterialBindingAPI\", \"SkelBindingAPI\"]", "inherits = </_kind>", "string size = \"large\"", "prepend variantSets = [\"size\"]", "@@@a@b.usda@@@</X> (offset = 2.0; scale = 1.0)", "delete payload = @gone.usda@", "\"a \\\"b\\\"\", \"!c\\n\"", "quatf turn = (1.0, 0.25, 0.5, 0.75)", "2.5: None", "( (1.0, 2.0), (3.0, 4.0) )", "[</A/L>, </A/M>]", "tint.connect = </A/L.outputs:rgb>", "over \"In\"", "\"small\" {", "class \"_kind\"", "(0.0, 0.1, ", "none = []", "int[] some = [1, -2]" };

	for ( const char* one : kept )
		report.expect ( pages [ 0 ].find ( one ) >= 0, one );

}

void tests::usd_says_why_it_does_not_write ( check& report ) {

	stock::text root;
	stock::text why;
	models::model shape;

	if ( !report.expect ( os::folder_temp_make ( "lathe-usd-refuse", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	if ( usd_opens ( report, usd_arm ( ), false, shape ) ) {

		report.expect ( !models::usd_save ( shape, stock::path_join ( root, "a.obj" ), stock::text ( ), why ) && why.find ( ".usdz" ) >= 0, "other endings are refused" );
		report.expect ( !models::usd_save ( shape, stock::path_join ( root, "a.usda" ), stock::text ( "Run" ), why ) && why == "the model has no motion named Run", "and a motion it does not have" );
		report.expect ( !models::usd_save ( shape, stock::path_join ( root, "none/a.usdc" ), stock::text ( ), why ) && why.starts ( "cannot write " ), "and a folder that is not there" );
		shape.indices [ 0 ] = 99999;
		report.expect ( !models::usd_save ( shape, stock::path_join ( root, "a.usda" ), stock::text ( ), why ) && why == "the model names a point it does not have" && !os::file_exists ( stock::path_join ( root, "a.usda" ) ), "and a model that is not sound" );

	}

	os::folder_remove_tree ( root );

}

void tests::usd_writing_tests ( suite& into ) {

	into.add ( "usd_writes_parts_and_nodes", usd_writes_parts_and_nodes );
	into.add ( "usd_writes_skins_shapes_and_motion", usd_writes_skins_shapes_and_motion );
	into.add ( "usd_writes_shapes_without_a_skin", usd_writes_shapes_without_a_skin );
	into.add ( "usd_writes_joints_without_a_size", usd_writes_joints_without_a_size );
	into.add ( "usd_writes_pictures", usd_writes_pictures );
	into.add ( "usd_writes_cameras_and_lights", usd_writes_cameras_and_lights );
	into.add ( "usd_letters_keep_a_layer", usd_letters_keep_a_layer );
	into.add ( "usd_says_why_it_does_not_write", usd_says_why_it_does_not_write );

}