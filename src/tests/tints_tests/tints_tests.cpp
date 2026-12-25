#include "tests/tints_tests/tints_tests.h"
#include "tests/collada_tests/collada_tests.h"
#include "tests/fbx_writing_tests/fbx_writing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/usd_tests/usd_tests.h"
#include "image/transfer/transfer.h"
#include "models/coarsening/coarsening.h"
#include "models/glb/glb.h"
#include "models/gltf/gltf.h"
#include "models/obj/obj.h"
#include "models/rounding/rounding.h"
#include "models/stored/stored.h"
#include "models/thinning/thinning.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::tints_glb ( const tints_file& of, stock::list < uint8_t >& file ) {

	const float positions [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	figure_gltf made;
	stock::writer rest;
	int32_t placed = figure_accessor ( made, positions, sizeof ( positions ), FIGURE_FLOAT, 4, "VEC3" );
	int32_t drawn = figure_accessor ( made, indices, sizeof ( indices ), FIGURE_UNSIGNED_SHORT, 6, "SCALAR" );

	rest.add ( "\"meshes\": [ { \"primitives\": [ { \"indices\": " ).number ( drawn ).add ( ", \"attributes\": { \"POSITION\": " ).number ( placed );

	if ( of.bytes )
		rest.add ( ", \"COLOR_0\": " ).number ( figure_accessor ( made, of.bytes, of.size, of.component, of.count, of.type ) );

	rest.add ( " } } ] } ], \"nodes\": [ { \"mesh\": 0 } ], \"scenes\": [ { \"nodes\": [ 0 ] } ], \"scene\": 0" );
	figure_finish ( made, rest.get ( ), file );

}

bool tests::tints_read ( const tints_file& of, models::model& out, stock::text& why ) {

	stock::list < uint8_t > file;

	tints_glb ( of, file );
	out = models::model ( );
	why = stock::text ( );

	return models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), out, why );

}

bool tests::tints_are ( const models::model_vertex& one, uint16_t r, uint16_t g, uint16_t b, uint16_t a ) {

	return one.tint [ 0 ] == r && one.tint [ 1 ] == g && one.tint [ 2 ] == b && one.tint [ 3 ] == a;

}

void tests::tints_sheet ( bool striped, models::model& out ) {

	models::model_part part;

	for ( int32_t y = 0; y <= TINTS_SIDE; y++ ) {

		for ( int32_t x = 0; x <= TINTS_SIDE; x++ ) {

			models::model_vertex one;

			one.position [ 0 ] = static_cast < float > ( x );
			one.position [ 2 ] = static_cast < float > ( y );
			one.uv [ 0 ] = static_cast < float > ( x ) / static_cast < float > ( TINTS_SIDE );
			one.uv [ 1 ] = static_cast < float > ( y ) / static_cast < float > ( TINTS_SIDE );

			if ( striped && x == TINTS_SIDE / 2 )
				one.tint [ 1 ] = 0;

			out.vertices.push ( one );

		}

	}

	for ( int32_t y = 0; y < TINTS_SIDE; y++ ) {

		for ( int32_t x = 0; x < TINTS_SIDE; x++ ) {

			uint32_t a = static_cast < uint32_t > ( y * ( TINTS_SIDE + 1 ) + x );
			uint32_t b = a + static_cast < uint32_t > ( TINTS_SIDE + 1 );
			const uint32_t corners [ 6 ] = { a, b, b + 1, a, b + 1, a + 1 };

			out.indices.add ( corners, 6 );
			part.faces.push ( 2 );

		}

	}

	part.index_count = out.indices.count ( );
	out.parts.push ( stock::move ( part ) );
	models::model_bounds ( out );

}

float tests::tints_covered ( const models::model& made ) {

	float total = 0.0f;

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		stock::vector3 at [ 3 ];
		float tint = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			const models::model_vertex& one = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ];

			stock::bytes_copy ( &at [ k ], one.position, 12 );
			tint += models::model_tint_share ( one.tint [ 1 ] ) / 3.0f;

		}

		total += stock::length ( stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] ) ) * 0.5f * tint;

	}

	return total;

}

void tests::tints_come_from_gltf ( check& report ) {

	const uint8_t bytes [ 12 ] = { 255, 0, 0, 0, 51, 0, 0, 0, 255, 255, 255, 255 };
	const uint16_t shorts [ 16 ] = { 1, 2, 3, 4, 65535, 0, 65535, 0, 9, 9, 9, 9, 7, 7, 7, 65535 };
	const float floats [ 16 ] = { 0.5f, 0.0f, 1.0f, 0.25f, 2.0f, -1.0f, 0.0f, 1.0f, stock::float_from_bits ( 0x7FC00000u ), 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	const tints_file files [ 4 ] = { { bytes, sizeof ( bytes ), FIGURE_UNSIGNED_BYTE, 4, "VEC3" }, { shorts, sizeof ( shorts ), FIGURE_UNSIGNED_SHORT, 4, "VEC4" }, { floats, sizeof ( floats ), FIGURE_FLOAT, 4, "VEC4" }, { } };
	models::model made;
	stock::text why;

	report.expect ( tints_read ( files [ 0 ], made, why ) && tints_are ( made.vertices [ 0 ], 65535, 0, 0, 65535 ) && tints_are ( made.vertices [ 1 ], 0, 13107, 0, 65535 ) && tints_are ( made.vertices [ 3 ], 65535, 65535, 65535, 65535 ), why.empty ( ) ? "three bytes a point are read, and count as fully opaque" : why.get ( ) );
	report.expect ( tints_read ( files [ 1 ], made, why ) && tints_are ( made.vertices [ 0 ], 1, 2, 3, 4 ) && tints_are ( made.vertices [ 1 ], 65535, 0, 65535, 0 ) && tints_are ( made.vertices [ 3 ], 7, 7, 7, 65535 ), why.empty ( ) ? "shorts keep every bit" : why.get ( ) );
	report.expect ( tints_read ( files [ 2 ], made, why ) && tints_are ( made.vertices [ 0 ], 32768, 0, 65535, 16384 ) && tints_are ( made.vertices [ 1 ], 65535, 0, 0, 65535 ) && tints_are ( made.vertices [ 2 ], 0, 0, 0, 65535 ), why.empty ( ) ? "floats are held between none and full, and what is no number is none" : why.get ( ) );
	report.expect ( tints_read ( files [ 3 ], made, why ) && !models::model_tinted ( made, 0, made.vertices.count ( ) ), "a file without vertex colors is white" );

}

void tests::tints_refuse_what_does_not_match ( check& report ) {

	const float values [ 16 ] = { };
	const tints_file files [ 4 ] = { { values, 48, FIGURE_FLOAT, 3, "VEC4" }, { values, 32, FIGURE_FLOAT, 4, "VEC2" }, { values, 16, 5120, 4, "VEC4" }, { values, 64, 5125, 4, "VEC4" } };
	models::model made;
	stock::text why;

	for ( const tints_file& one : files )
		report.expect ( !tints_read ( one, made, why ) && !why.empty ( ), "colors of the wrong count, width or kind are refused with a reason" );

}

void tests::tints_go_back_into_gltf ( check& report ) {

	const uint16_t shorts [ 16 ] = { 1, 2, 3, 4, 65535, 0, 65535, 0, 9, 9, 9, 9, 7, 7, 7, 65535 };
	models::model made;
	models::model back;
	stock::list < uint8_t > file;
	stock::list < uint8_t > beside;
	stock::text why;
	bool same = tints_read ( { shorts, sizeof ( shorts ), FIGURE_UNSIGNED_SHORT, 4, "VEC4" }, made, why ) && models::glb_write ( made, nullptr, file, beside, why ) && models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), back, why ) && back.vertices.count ( ) == 4;

	for ( int32_t v = 0; same && v < 4; v++ )
		same = stock::bytes_equal ( back.vertices [ v ].tint, made.vertices [ v ].tint, sizeof ( made.vertices [ v ].tint ) );

	report.expect ( same, why.empty ( ) ? "an exported model has the same vertex colors" : why.get ( ) );

	bool plain = tints_read ( { }, made, why ) && models::glb_write ( made, nullptr, file, beside, why );
	bool named = false;

	for ( int32_t i = 0; plain && i + 7 <= file.count ( ); i++ )
		named = named || stock::bytes_equal ( file.data ( ) + i, "COLOR_0", 7 );

	report.expect ( plain && !named, "and a model without any gets none" );

}

void tests::tints_come_from_obj_and_collada ( check& report ) {

	const char* words = "v 0 0 0\nv 1 0 0 1 0 0\nv 1 1 0 0 0.5 2\nv 0 1 0\nf 1 2 3 4\n";
	const char* dae = "<COLLADA version=\"1.4.1\"><library_geometries><geometry id=\"g\"><mesh><source id=\"p\"><float_array id=\"pa\" count=\"9\">0 0 0 1 0 0 1 1 0</float_array><technique_common><accessor source=\"#pa\" count=\"3\" stride=\"3\"/></technique_common></source><source id=\"c\"><float_array id=\"ca\" count=\"8\">1 0 0 1 0 0.5 0 0.25</float_array><technique_common><accessor source=\"#ca\" count=\"2\" stride=\"4\"/></technique_common></source><vertices id=\"v\"><input semantic=\"POSITION\" source=\"#p\"/></vertices><triangles count=\"1\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><input semantic=\"COLOR\" source=\"#c\" offset=\"1\"/><p>0 0 1 1 2 7</p></triangles></mesh></geometry></library_geometries><library_visual_scenes><visual_scene id=\"s\"><node id=\"n\"><instance_geometry url=\"#g\"/></node></visual_scene></library_visual_scenes><scene><instance_visual_scene url=\"#s\"/></scene></COLLADA>";
	models::model made;
	stock::text why;
	const uint16_t half = models::model_tint ( static_cast < float > ( image::srgb_to_linear ( 0.5 ) ) );
	bool read = models::obj_read ( words, stock::length ( words ), stock::text ( ), made, why ) && made.vertices.count ( ) == 4;

	report.expect ( read && tints_are ( made.vertices [ usd_corner ( made, 0.0f, 0.0f, 0.0f ) ], 65535, 65535, 65535, 65535 ) && tints_are ( made.vertices [ usd_corner ( made, 1.0f, 0.0f, 0.0f ) ], 65535, 0, 0, 65535 ) && tints_are ( made.vertices [ usd_corner ( made, 1.0f, 1.0f, 0.0f ) ], 0, half, 65535, 65535 ) && tints_are ( made.vertices [ usd_corner ( made, 0.0f, 1.0f, 0.0f ) ], 65535, 65535, 65535, 65535 ), why.empty ( ) ? "an OBJ point with three numbers more has that color, held between none and full, and the others are white" : why.get ( ) );
	read = collada_open ( stock::text ( dae ), stock::text ( ), made, why ) && made.vertices.count ( ) == 3;
	report.expect ( read && tints_are ( made.vertices [ 0 ], 65535, 0, 0, 65535 ) && tints_are ( made.vertices [ 1 ], 0, half, 0, 16384 ) && tints_are ( made.vertices [ 2 ], 65535, 65535, 65535, 65535 ), why.empty ( ) ? "a COLLADA corner has the color it names, and a color that is not there is white" : why.get ( ) );

}

void tests::tints_come_from_usd ( check& report ) {

	const char* head = "#usda 1.0\n(\n metersPerUnit = 1\n upAxis = \"Y\"\n)\ndef Mesh \"One\"\n{\n int[] faceVertexCounts = [3, 3, 3]\n int[] faceVertexIndices = [0, 1, 2, 0, 1, 2, 0, 1, 2]\n point3f[] points = [(0, 0, 0), (1, 0, 0), (0, 1, 0)]\n uniform token subdivisionScheme = \"none\"\n normal3f[] normals = [(0, 0, 1), (0, 0, 1), (0, 0, 1)]\n";
	const char* colors [ 3 ] = {
		" color3f[] primvars:displayColor = [(1, 0, 0), (0, 1, 0), (0, 0, 1)] ( interpolation = \"vertex\" )\n float[] primvars:displayOpacity = [0.25] ( interpolation = \"constant\" )\n}\n",
		" color3f[] primvars:displayColor = [(1, 0, 0), (0, 1, 0)] ( interpolation = \"uniform\" )\n int[] primvars:displayColor:indices = [0, 1, 0]\n}\n",
		" color3f[] primvars:displayColor = [(1, 0, 0), (0, 1, 0)] ( interpolation = \"faceVarying\" )\n rel material:binding = </Look>\n}\ndef Material \"Look\"\n{\n token outputs:surface.connect = </Look/S.outputs:surface>\n def Shader \"S\"\n {\n  uniform token info:id = \"UsdPreviewSurface\"\n  token outputs:surface\n }\n}\n",
	};
	models::model made [ 3 ];

	for ( int32_t i = 0; i < 3; i++ )
		if ( !usd_opens ( report, stock::writer ( ).add ( head ).add ( colors [ i ] ).take ( ), i == 1, made [ i ] ) )
			return;

	int32_t red = 0;

	for ( int32_t i = 0; i < 3; i++ )
		red += tints_are ( made [ 1 ].vertices [ static_cast < int32_t > ( made [ 1 ].indices [ 3 + i ] ) ], 0, 65535, 0, 65535 ) && tints_are ( made [ 1 ].vertices [ static_cast < int32_t > ( made [ 1 ].indices [ i ] ) ], 65535, 0, 0, 65535 ) ? 1 : 0;

	report.expect ( made [ 0 ].vertices.count ( ) == 3 && made [ 0 ].parts [ 0 ].color [ 1 ] == 1.0f && tints_are ( made [ 0 ].vertices [ usd_corner ( made [ 0 ], 1.0f, 0.0f, 0.0f ) ], 0, 65535, 0, 16384 ), "a USD point has its color and the opacity of the mesh" );
	report.expect ( made [ 1 ].vertices.count ( ) == 6 && red == 3 && made [ 1 ].indices [ 0 ] == made [ 1 ].indices [ 6 ], "faces with colors of their own part the points they share, and faces of one color keep sharing" );
	report.expect ( !models::model_tinted ( made [ 2 ], 0, made [ 2 ].vertices.count ( ) ), "a mesh with a material has only that, as USD says" );

}

void tests::tints_go_through_fbx ( check& report ) {

	models::model made;
	models::model back;
	stock::list < uint8_t > file;
	stock::text why;

	tints_sheet ( true, made );
	made.vertices [ 0 ].tint [ 3 ] = 16384;

	bool same = fbx_writing_round ( made, back, file, why ) && back.vertices.count ( ) == made.vertices.count ( );

	for ( int32_t v = 0; same && v < made.vertices.count ( ); v++ ) {

		const models::model_vertex& one = made.vertices [ v ];
		int32_t at = usd_corner ( back, one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] );

		same = at >= 0 && tints_are ( back.vertices [ at ], one.tint [ 0 ], one.tint [ 1 ], one.tint [ 2 ], one.tint [ 3 ] );

	}

	report.expect ( same, why.empty ( ) ? "a striped sheet comes back from FBX with every color and opacity" : why.get ( ) );

	models::model plain;

	tints_sheet ( false, plain );

	bool named = !fbx_writing_round ( plain, back, file, why );

	for ( int32_t i = 0; i + 17 <= file.count ( ); i++ )
		named = named || stock::bytes_equal ( file.data ( ) + i, "LayerElementColor", 17 );

	report.expect ( !named, "and a white one is written without any" );

}

void tests::tints_are_stored_and_older_files_still_open ( check& report ) {

	models::model made;
	models::model back;
	stock::list < uint8_t > file;
	stock::list < uint8_t > older;
	stock::text why;
	const uint64_t mark = STORED_MARK_BEFORE_TINTS;

	tints_sheet ( true, made );

	if ( !report.expect ( models::stored_write ( made, file ) && models::stored_read ( file.data ( ), file.count ( ), back, why ), why.empty ( ) ? "a tinted model is stored" : why.get ( ) ) )
		return;

	report.expect ( back.vertices.count ( ) == made.vertices.count ( ) && stock::bytes_equal ( back.vertices.data ( ), made.vertices.data ( ), made.vertices.count ( ) * static_cast < int64_t > ( sizeof ( models::model_vertex ) ) ), "and comes back with every tint" );
	older.add ( reinterpret_cast < const uint8_t* > ( &mark ), 8 );
	older.add ( file.data ( ) + 8, 4 );

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ )
		older.add ( file.data ( ) + 12 + v * static_cast < int32_t > ( sizeof ( models::model_vertex ) ), STORED_BARE_VERTEX );

	int32_t rest = 12 + made.vertices.count ( ) * static_cast < int32_t > ( sizeof ( models::model_vertex ) );

	older.add ( file.data ( ) + rest, file.count ( ) - rest );
	report.expect ( models::stored_read ( older.data ( ), older.count ( ), back, why ) && back.vertices.count ( ) == made.vertices.count ( ) && back.vertices [ 20 ].position [ 0 ] == made.vertices [ 20 ].position [ 0 ] && back.parts [ 0 ].faces.count ( ) == TINTS_SIDE * TINTS_SIDE && !models::model_tinted ( back, 0, back.vertices.count ( ) ), why.empty ( ) ? "a file stored before there were tints opens white" : why.get ( ) );

	bool refused = true;

	for ( int32_t size = 0; size < older.count ( ); size += 13 )
		refused = refused && !models::stored_read ( older.data ( ), size, back, why );

	report.expect ( refused, "and is refused when it is cut short" );

}

void tests::tints_stay_when_a_mesh_is_rounded_or_thinned ( check& report ) {

	models::model made;
	models::model thin;
	int32_t half = 0;
	int32_t none = 0;

	tints_sheet ( true, made );
	thin = made;

	float before = tints_covered ( made );

	report.expect ( models::rounding_apply ( made, 1 ), "a striped sheet is rounded" );

	for ( const models::model_vertex& one : made.vertices ) {

		float away = stock::abs ( one.position [ 0 ] - static_cast < float > ( TINTS_SIDE / 2 ) );

		none += away < 0.1f && one.tint [ 1 ] == 0 ? 1 : 0;
		half += away > 0.4f && away < 0.6f && one.tint [ 1 ] == 32768 ? 1 : 0;

	}

	report.expect ( none == TINTS_SIDE * 2 + 1 && half == ( TINTS_SIDE * 2 + 1 ) * 2, "new points on the stripe have its color, and those beside it half of it" );
	report.close ( static_cast < double > ( tints_covered ( made ) ), static_cast < double > ( before ), 0.5, "so as much of the sheet is colored as before" );

	int32_t triangles = thin.indices.count ( ) / 3;

	report.expect ( models::thinning_apply ( thin, 0.3f ) && thin.indices.count ( ) / 3 <= triangles * 3 / 10 + 2, "a flat striped sheet is thinned to a third" );
	report.close ( static_cast < double > ( tints_covered ( thin ) ), static_cast < double > ( before ), 2.0, "with its stripe where it was" );

}

void tests::tints_count_in_the_detail_levels ( check& report ) {

	models::model plain;
	models::model striped;

	tints_sheet ( false, plain );
	tints_sheet ( true, striped );
	models::coarsening_levels ( plain );
	models::coarsening_levels ( striped );

	const models::model_part& easy = plain.parts [ 0 ];
	const models::model_part& hard = striped.parts [ 0 ];

	report.expect ( easy.level_count > 1 && easy.levels [ easy.level_count - 1 ].error < 0.001f, "a flat white sheet loses nothing when it gets coarser" );
	report.expect ( hard.level_count > 0 && hard.levels [ hard.level_count - 1 ].error > 0.05f, "a level that smears a color says how far, so it is only drawn from afar" );

}

void tests::tints_tests ( suite& into ) {

	into.add ( "tints_come_from_gltf", tints_come_from_gltf );
	into.add ( "tints_refuse_what_does_not_match", tints_refuse_what_does_not_match );
	into.add ( "tints_go_back_into_gltf", tints_go_back_into_gltf );
	into.add ( "tints_come_from_obj_and_collada", tints_come_from_obj_and_collada );
	into.add ( "tints_come_from_usd", tints_come_from_usd );
	into.add ( "tints_go_through_fbx", tints_go_through_fbx );
	into.add ( "tints_are_stored_and_older_files_still_open", tints_are_stored_and_older_files_still_open );
	into.add ( "tints_stay_when_a_mesh_is_rounded_or_thinned", tints_stay_when_a_mesh_is_rounded_or_thinned );
	into.add ( "tints_count_in_the_detail_levels", tints_count_in_the_detail_levels );

}