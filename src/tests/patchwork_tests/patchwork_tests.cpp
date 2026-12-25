#include "tests/patchwork_tests/patchwork_tests.h"
#include "tests/usd_tests/usd_tests.h"
#include "models/alembic/archive/archive.h"
#include "models/alembic/reading/reading.h"
#include "models/forms/trimming/trimming.h"
#include "models/usd/reading/reading.h"
#include "models/usd/writing/writing.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

stock::text tests::patchwork_arc ( const char* more ) {

	stock::writer out;

	out.add ( "#usda 1.0\n(\n metersPerUnit = 1\n upAxis = \"Y\"\n)\ndef NurbsPatch \"Arc\"\n{\n int uVertexCount = 3\n int vVertexCount = 2\n int uOrder = 3\n int vOrder = 2\n double[] uKnots = [0, 0, 0, 1, 1, 1]\n double[] vKnots = [0, 0, 1, 1]\n double2 uRange = (0, 1)\n double2 vRange = (0, 1)\n" );
	out.add ( " point3f[] points = [(1, 0, 0), (1, 1, 0), (0, 1, 0), (1, 0, 2), (1, 1, 2), (0, 1, 2)]\n double[] pointWeights = [1, 0.7071067811865476, 1, 1, 0.7071067811865476, 1]\n" );
	out.add ( more ).add ( "}\n" );

	return out.take ( );

}

stock::text tests::patchwork_sheet ( const char* loops, const char* orders, const char* counts, const char* knots, const char* spots ) {

	stock::writer out;

	out.add ( "#usda 1.0\n(\n metersPerUnit = 1\n upAxis = \"Y\"\n)\ndef NurbsPatch \"Sheet\"\n{\n int uVertexCount = 2\n int vVertexCount = 2\n int uOrder = 2\n int vOrder = 2\n double[] uKnots = [0, 0, 1, 1]\n double[] vKnots = [0, 0, 1, 1]\n point3f[] points = [(0, 0, 0), (4, 0, 0), (0, 4, 0), (4, 4, 0)]\n" );
	out.add ( " int[] trimCurve:counts = [" ).add ( loops ).add ( "]\n int[] trimCurve:orders = [" ).add ( orders ).add ( "]\n int[] trimCurve:vertexCounts = [" ).add ( counts ).add ( "]\n" );
	out.add ( " double[] trimCurve:knots = [" ).add ( knots ).add ( "]\n double3[] trimCurve:points = [" ).add ( spots ).add ( "]\n}\n" );

	return out.take ( );

}

double tests::patchwork_area ( const models::model& shape ) {

	double sum = 0.0;

	for ( int32_t i = 0; i + 2 < shape.indices.count ( ); i += 3 ) {

		stock::vector3 at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* place = shape.vertices [ static_cast < int32_t > ( shape.indices [ i + k ] ) ].position;

			at [ k ] = { place [ 0 ], place [ 1 ], place [ 2 ] };

		}

		sum += static_cast < double > ( stock::length ( stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] ) ) ) * 0.5;

	}

	return sum;

}

double tests::patchwork_mesh_area ( const models::form_mesh& mesh ) {

	double sum = 0.0;

	for ( int32_t i = 0; i + 2 < mesh.triangles.count ( ); i += 3 ) {

		const models::form_point& a = mesh.corners [ mesh.triangles [ i ] ].point;
		const models::form_point& b = mesh.corners [ mesh.triangles [ i + 1 ] ].point;
		const models::form_point& c = mesh.corners [ mesh.triangles [ i + 2 ] ].point;

		sum += models::form_length ( models::form_cross ( models::form_add ( b, a, -1.0 ), models::form_add ( c, a, -1.0 ) ) ) * 0.5;

	}

	return sum;

}

void tests::patchwork_file ( abc_out& to, int32_t frames, bool trimmed ) {

	const int32_t sizes [ 4 ] = { 3, 2, 3, 2 };
	const char* const names [ 4 ] = { "nu", "nv", "uOrder", "vOrder" };
	const float across [ 6 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f };
	const float along [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float weights [ 6 ] = { 1.0f, 0.70710678f, 1.0f, 1.0f, 0.70710678f, 1.0f };
	const int32_t one [ 1 ] = { 1 };
	const int32_t five [ 1 ] = { 5 };
	const int32_t two [ 1 ] = { 2 };
	const float steps [ 7 ] = { 0.0f, 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 4.0f };
	const float low [ 1 ] = { 0.0f };
	const float high [ 1 ] = { 4.0f };
	const float trim_u [ 5 ] = { 0.0f, 1.0f, 1.0f, 0.0f, 0.0f };
	const float trim_v [ 5 ] = { 0.0f, 0.0f, 0.5f, 0.5f, 0.0f };
	const float trim_w [ 5 ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	stock::list < uint64_t > samples;
	abc_value shape [ 20 ];
	int32_t held = 0;

	to.bytes.resize ( ARCHIVE_HEAD );

	for ( int32_t f = 0; f < frames; f++ ) {

		float wide = static_cast < float > ( 1 + f );
		const float places [ 18 ] = { wide, 0.0f, 0.0f, wide, wide, 0.0f, 0.0f, wide, 0.0f, wide, 0.0f, 2.0f, wide, wide, 2.0f, 0.0f, wide, 2.0f };

		samples.push ( abc_data ( to, places, 72, true ) );
		samples.push ( ARCHIVE_DATA );

	}

	shape [ held++ ] = { "P", "geoScope=vtx", abc_group ( to, samples.data ( ), samples.count ( ) ), 2, 10, 3, frames, 1, frames - 1 };

	for ( int32_t i = 0; i < 4; i++ ) {

		uint64_t at = abc_data ( to, sizes + i, 4, true );

		shape [ held++ ] = { names [ i ], "", abc_group ( to, &at, 1 ), 1, 6, 1, frames, 0, 0 };

	}

	shape [ held++ ] = { "uKnot", "", abc_array ( to, across, 24, 1 ), 2, 10, 1, frames, 0, 0 };
	shape [ held++ ] = { "vKnot", "", abc_array ( to, along, 16, 1 ), 2, 10, 1, frames, 0, 0 };
	shape [ held++ ] = { "w", "", abc_array ( to, weights, 24, 1 ), 2, 10, 1, frames, 0, 0 };

	if ( trimmed ) {

		shape [ held++ ] = { "trim_ncurves", "", abc_array ( to, one, 4, 1 ), 2, 6, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_n", "", abc_array ( to, five, 4, 1 ), 2, 6, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_order", "", abc_array ( to, two, 4, 1 ), 2, 6, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_knot", "", abc_array ( to, steps, 28, 1 ), 2, 10, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_min", "", abc_array ( to, low, 4, 1 ), 2, 10, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_max", "", abc_array ( to, high, 4, 1 ), 2, 10, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_u", "", abc_array ( to, trim_u, 20, 1 ), 2, 10, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_v", "", abc_array ( to, trim_v, 20, 1 ), 2, 10, 1, frames, 0, 0 };
		shape [ held++ ] = { "trim_w", "", abc_array ( to, trim_w, 20, 1 ), 2, 10, 1, frames, 0, 0 };

	}

	abc_value geometry = { ".geom", "schema=AbcGeom_NuPatch_v2", abc_values ( to, shape, held ) };
	abc_child patch = { "Patch", "AbcGeom_NuPatch_v2", abc_object ( to, abc_values ( to, &geometry, 1 ), nullptr, 0 ) };

	abc_finish ( to, abc_object ( to, abc_values ( to, nullptr, 0 ), &patch, 1 ), frames );

}

void tests::patchwork_follows_its_formula ( check& report ) {

	models::model shape;
	float worst = 0.0f;
	float least = 1.0f;

	if ( !usd_opens ( report, patchwork_arc ( "" ), false, shape ) )
		return;

	for ( const models::model_vertex& one : shape.vertices ) {

		stock::vector3 out = { one.position [ 0 ], one.position [ 1 ], 0.0f };

		worst = stock::max ( worst, stock::abs ( stock::length ( out ) - 1.0f ) );
		least = stock::min ( least, stock::dot ( stock::normalize ( out ), stock::vector3 { one.normal [ 0 ], one.normal [ 1 ], one.normal [ 2 ] } ) );

	}

	double area = patchwork_area ( shape );
	int32_t faces = shape.indices.count ( ) / 3;

	report.expect ( worst < 0.00001f, stock::writer ( ).add ( "weights make a true quarter of a cylinder, off by " ).fixed ( worst, 7 ).take ( ).get ( ) );
	report.expect ( least > 0.9999f, stock::writer ( ).add ( "its normals stand on it, least " ).fixed ( least, 5 ).take ( ).get ( ) );
	report.expect ( stock::abs ( area - 3.14159265 ) < 0.01, stock::writer ( ).add ( "it covers pi, and here " ).fixed ( area, 5 ).take ( ).get ( ) );
	report.expect ( faces >= 12 && faces < 400, stock::writer ( ).add ( "with faces where it bends, " ).number ( faces ).take ( ).get ( ) );

	if ( usd_opens ( report, patchwork_arc ( " uniform token orientation = \"leftHanded\"\n" ), false, shape ) ) {

		const models::model_vertex& a = shape.vertices [ static_cast < int32_t > ( shape.indices [ 0 ] ) ];
		const models::model_vertex& b = shape.vertices [ static_cast < int32_t > ( shape.indices [ 1 ] ) ];
		const models::model_vertex& c = shape.vertices [ static_cast < int32_t > ( shape.indices [ 2 ] ) ];
		stock::vector3 from = { a.position [ 0 ], a.position [ 1 ], a.position [ 2 ] };
		stock::vector3 side = stock::cross ( stock::vector3 { b.position [ 0 ], b.position [ 1 ], b.position [ 2 ] } - from, stock::vector3 { c.position [ 0 ], c.position [ 1 ], c.position [ 2 ] } - from );
		stock::vector3 normal = { a.normal [ 0 ], a.normal [ 1 ], a.normal [ 2 ] };

		report.expect ( stock::dot ( side, normal ) > 0.0f && stock::dot ( normal, stock::vector3 { from.x, from.y, 0.0f } ) < -0.9f, "a left handed one faces the other way, faces and normals alike" );

	}

	if ( usd_opens ( report, patchwork_arc ( " double2 uRange.timeSamples = {\n }\n" ), false, shape ) )
		report.expect ( shape.indices.count ( ) > 0, "values over time that hold nothing do no harm" );

}

void tests::patchwork_finds_small_bumps ( check& report ) {

	models::form_quilt patch;
	models::form_mesh mesh;
	stock::list < double > points;
	stock::text why;
	double high = 0.0;
	bool inside = true;

	for ( int32_t side = 0; side < 2; side++ ) {

		patch.surface.counts [ side ] = 24;
		patch.surface.degrees [ side ] = 3;

		for ( int32_t i = 0; i < 28; i++ )
			patch.surface.knots [ side ].push ( stock::clamp ( i - 3, 0, 21 ) );

	}

	for ( int32_t v = 0; v < 24; v++ )
		for ( int32_t u = 0; u < 24; u++ ) {

			points.push ( u );
			points.push ( u == 5 && v == 9 ? 3.0 : 0.0 );
			points.push ( v );

		}

	if ( !report.expect ( models::form_quilt_ready ( patch, points, stock::list < double > ( ), why ) && models::form_quilt_mesh ( patch, mesh, why ), why.empty ( ) ? "a wide sheet is cut" : why.get ( ) ) )
		return;

	for ( const models::form_corner& one : mesh.corners ) {

		high = stock::max ( high, one.point.y );
		inside = inside && one.at.u >= 0.0 && one.at.u <= 21.0 && one.at.v >= 0.0 && one.at.v <= 21.0;

	}

	report.expect ( inside && high > 1.25 && high < 1.3334, stock::writer ( ).add ( "a bump away from the middle is found, 1.333 high and here " ).fixed ( high, 3 ).take ( ).get ( ) );

}

void tests::patchwork_cuts_loops_inside_loops ( check& report ) {

	const char* round_knots = "0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 4";
	const char* square_knots = "0, 0, 1, 2, 3, 4, 4";
	const char* outer = "(0.1, 0.1, 1), (0.9, 0.1, 1), (0.9, 0.9, 1), (0.1, 0.9, 1), (0.1, 0.1, 1)";
	const char* hole = "(0.75, 0.5, 1), (0.5303300858899107, 0.5303300858899107, 0.7071067811865476), (0.5, 0.75, 1), (0.17677669529663687, 0.5303300858899107, 0.7071067811865476), (0.25, 0.5, 1), (0.17677669529663687, 0.17677669529663687, 0.7071067811865476), (0.5, 0.25, 1), (0.5303300858899107, 0.17677669529663687, 0.7071067811865476), (0.75, 0.5, 1)";
	const char* island = "(0.4, 0.4, 1), (0.4, 0.6, 1), (0.6, 0.6, 1), (0.6, 0.4, 1), (0.4, 0.4, 1)";
	const double wanted [ 4 ] = { 16.0 * 3.14159265358979 * 0.0625, 16.0 * ( 0.64 - 3.14159265358979 * 0.0625 ), 16.0 * ( 0.64 - 3.14159265358979 * 0.0625 + 0.04 ), 16.0 * ( 0.64 - 3.14159265358979 * 0.0625 + 0.04 ) };
	const char* const said [ 4 ] = { "one round loop keeps what is in it", "a loop in a loop is a hole", "a loop in the hole is an island", "whatever order they come in" };

	for ( int32_t i = 0; i < 4; i++ ) {

		stock::writer knots;
		stock::writer spots;
		models::model shape;

		if ( i == 0 ) {

			knots.add ( round_knots );
			spots.add ( hole );

		} else if ( i == 3 ) {

			knots.add ( square_knots ).add ( ", " ).add ( round_knots ).add ( ", " ).add ( square_knots );
			spots.add ( island ).add ( ", " ).add ( hole ).add ( ", " ).add ( outer );

		} else {

			knots.add ( square_knots ).add ( ", " ).add ( round_knots );
			spots.add ( outer ).add ( ", " ).add ( hole );

			if ( i == 2 ) {

				knots.add ( ", " ).add ( square_knots );
				spots.add ( ", " ).add ( island );

			}

		}

		if ( !usd_opens ( report, patchwork_sheet ( i == 0 ? "1" : i == 1 ? "1, 1" : "1, 1, 1", i == 0 ? "3" : i == 1 ? "2, 3" : "2, 3, 2", i == 0 ? "9" : i == 1 ? "5, 9" : "5, 9, 5", knots.get ( ), spots.get ( ) ), i % 2 == 1, shape ) )
			continue;

		double area = patchwork_area ( shape );

		report.expect ( stock::abs ( area - wanted [ i ] ) < 0.02, stock::writer ( ).add ( said [ i ] ).add ( ", wanted " ).fixed ( wanted [ i ], 4 ).add ( " and got " ).fixed ( area, 4 ).take ( ).get ( ) );

	}

	models::model shape;

	if ( usd_opens ( report, patchwork_sheet ( "2", "2, 2", "3, 3", "0, 0, 1, 2, 2, 0, 0, 1, 2, 2", "(0, 0, 1), (1, 0, 1), (1, 1, 1), (1, 1, 1), (0, 1, 1), (0, 0, 1)" ), false, shape ) )
		report.expect ( stock::abs ( patchwork_area ( shape ) - 16.0 ) < 0.0001, "a loop of two curves goes round the whole of it" );

}

void tests::patchwork_wears_colors_and_places ( check& report ) {

	models::model shape;
	bool colored = true;
	bool placed = true;
	bool turned = true;

	if ( !usd_opens ( report, patchwork_arc ( " texCoord2f[] primvars:st = [(0, 0), (2, 0), (2, 3), (0, 3)] (\n  interpolation = \"varying\"\n )\n int[] primvars:st:indices = [0, 1, 3, 2]\n color3f[] primvars:displayColor = [(0, 0, 0), (0, 0, 0), (0, 0, 0), (1, 0, 0), (1, 0, 0), (1, 0, 0)] (\n  interpolation = \"vertex\"\n )\n" ), false, shape ) )
		return;

	for ( const models::model_vertex& one : shape.vertices ) {

		float up = one.position [ 2 ] * 0.5f;

		colored = colored && stock::abs ( static_cast < float > ( one.tint [ 0 ] ) / 65535.0f - up ) < 0.0001f && one.tint [ 1 ] == 0;
		placed = placed && stock::abs ( one.uv [ 1 ] - ( 1.0f - up * 3.0f ) ) < 0.0001f && one.uv [ 0 ] > -0.0001f && one.uv [ 0 ] < 2.0001f;

	}

	report.expect ( colored, "colors at its points blend across it" );
	report.expect ( placed, "texture places at its corners do too" );

	if ( !usd_opens ( report, patchwork_arc ( "" ), false, shape ) )
		return;

	for ( const models::model_vertex& one : shape.vertices )
		turned = turned && stock::abs ( one.uv [ 1 ] - ( 1.0f - one.position [ 2 ] * 0.5f ) ) < 0.0001f;

	report.expect ( turned, "without any, it is spread from nothing to one each way" );

}

void tests::patchwork_comes_from_alembic_and_moves ( check& report ) {

	for ( int32_t trimmed = 0; trimmed < 2; trimmed++ ) {

		abc_out file;
		models::model shape;
		stock::text why;
		stock::list < float > weights;
		float worst = 0.0f;
		double area = 0.0;

		patchwork_file ( file, 3, trimmed == 1 );

		if ( !report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why ), why.empty ( ) ? "a smooth patch is read" : why.get ( ) ) )
			continue;

		area = patchwork_area ( shape );
		report.expect ( stock::abs ( area - ( trimmed == 1 ? 1.57079632 : 3.14159265 ) ) < 0.01, stock::writer ( ).add ( trimmed == 1 ? "its trim leaves half, " : "whole without trims, " ).fixed ( area, 4 ).take ( ).get ( ) );

		if ( !report.expect ( shape.morphs.count ( ) == 2 && shape.clips.count ( ) == 1, "with a clip and a shape for each later frame" ) )
			continue;

		models::model_weights ( shape.nodes, &shape.clips [ 0 ], shape.clips [ 0 ].length, weights );

		for ( int32_t v = 0; v < shape.vertices.count ( ); v++ ) {

			const float* still = shape.vertices [ v ].position;
			stock::vector3 at = { still [ 0 ], still [ 1 ], 0.0f };

			for ( const models::model_morph& one : shape.morphs )
				at = at + stock::vector3 { one.positions [ v * 3 ], one.positions [ v * 3 + 1 ], 0.0f } * weights [ one.target ];

			worst = stock::max ( worst, stock::abs ( stock::length ( at ) - 3.0f ) );

		}

		report.expect ( worst < 0.00001f, stock::writer ( ).add ( "in the last frame it is three times as wide, off by " ).fixed ( worst, 7 ).take ( ).get ( ) );

	}

}

void tests::patchwork_says_why_not ( check& report ) {

	models::model shape;
	stock::text why;

	report.expect ( !usd_open ( stock::text ( "#usda 1.0\ndef NurbsPatch \"Bad\"\n{\n int uVertexCount = 2\n int vVertexCount = 2\n int uOrder = 2\n int vOrder = 2\n double[] uKnots = [0, 0, 1]\n double[] vKnots = [0, 0, 1, 1]\n point3f[] points = [(0, 0, 0), (4, 0, 0), (0, 4, 0), (4, 4, 0)]\n}\n" ), false, stock::text ( ), shape, why ) && why == "/Bad: it has knots that do not fit its points", why.get ( ) );
	report.expect ( !usd_open ( stock::text ( "#usda 1.0\ndef NurbsPatch \"Bad\"\n{\n int uVertexCount = 2\n int vVertexCount = 2\n int uOrder = 2\n int vOrder = 2\n double[] uKnots = [0, 0, 1, 1]\n double[] vKnots = [0, 0, 1, 1]\n point3f[] points = [(0, 0, 0), (4, 0, 0), (0, 4, 0)]\n}\n" ), false, stock::text ( ), shape, why ) && why == "/Bad: it has another number of points than its rows need", why.get ( ) );
	bool opened = usd_open ( stock::text ( "#usda 1.0\ndef NurbsPatch \"Thread\"\n{\n int uVertexCount = 2\n int vVertexCount = 2\n int uOrder = 2\n int vOrder = 2\n double[] uKnots = [0, 0, 1, 1]\n double[] vKnots = [0, 0, 1, 1]\n point3f[] points = [(0, 0, 0), (4, 0, 0), (1, 0, 0), (5, 0, 0)]\n}\n" ), false, stock::text ( ), shape, why );

	report.expect ( opened || !why.empty ( ), "one drawn out to a thread, which faces nowhere, does no harm" );
	report.expect ( !usd_open ( patchwork_sheet ( "1", "2", "9", "0, 0, 1, 1", "(0, 0, 1), (1, 1, 1)" ), false, stock::text ( ), shape, why ) && why == "/Sheet: its trims do not fit the numbers they are made of", why.get ( ) );

}

void tests::patchwork_survives_damage ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 0x9A7C4ull );
	stock::text sheet = patchwork_sheet ( "1, 1", "2, 3", "5, 9", "0, 0, 1, 2, 3, 4, 4, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 4", "(0.1, 0.1, 1), (0.9, 0.1, 1), (0.9, 0.9, 1), (0.1, 0.9, 1), (0.1, 0.1, 1), (0.7, 0.5, 1), (0.7, 0.7, 1), (0.5, 0.7, 1), (0.3, 0.7, 1), (0.3, 0.5, 1), (0.3, 0.3, 1), (0.5, 0.3, 1), (0.7, 0.3, 1), (0.7, 0.5, 1)" );
	stock::text files [ 2 ] = { sheet, patchwork_arc ( " int[] trimCurve:counts = [1]\n int[] trimCurve:orders = [2]\n int[] trimCurve:vertexCounts = [4]\n double[] trimCurve:knots = [0, 0, 1, 2, 3, 3]\n double3[] trimCurve:points = [(0, 0, 1), (1, 0, 1), (0.5, 1, 1), (0, 0, 1)]\n" ) };
	abc_out baked;
	int32_t read = 0;
	bool fine = true;

	for ( int32_t round = 0; round < PATCHWORK_ROUNDS; round++ ) {

		stock::list < uint8_t > bytes;
		const stock::text& from = files [ round % 2 ];
		models::model shape;
		stock::text why;

		bytes.add ( reinterpret_cast < const uint8_t* > ( from.get ( ) ), from.size ( ) );

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 6 ); k < count; k++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) );

			if ( bytes [ at ] >= '0' && bytes [ at ] <= '9' )
				bytes [ at ] = static_cast < uint8_t > ( '0' + stock::random_below ( dice, 10 ) );
			else if ( stock::random_below ( dice, 6 ) == 0 )
				bytes [ at ] = static_cast < uint8_t > ( 32 + stock::random_below ( dice, 95 ) );

		}

		bool opened = models::usd_read ( bytes, stock::text ( ), stock::text ( "test.usd" ), shape, why );

		read += opened ? 1 : 0;
		fine = fine && ( opened ? models::model_valid ( shape, why ) : !why.empty ( ) );

	}

	report.expect ( fine && read > PATCHWORK_ROUNDS / 10 && read < PATCHWORK_ROUNDS, stock::writer ( ).add ( "damaged patches in USD are refused with a reason or read whole, " ).number ( read ).add ( " read" ).take ( ).get ( ) );
	patchwork_file ( baked, 3, true );
	read = 0;

	for ( int32_t round = 0; round < PATCHWORK_ROUNDS; round++ ) {

		stock::list < uint8_t > bytes = baked.bytes;
		models::model shape;
		stock::text why;

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 5 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( dice, round % 4 < 2 ? 32 : 256 ) );

		bool opened = models::alembic_read ( bytes.data ( ), bytes.count ( ), shape, why );

		read += opened ? 1 : 0;
		fine = fine && ( opened ? models::model_valid ( shape, why ) : !why.empty ( ) );

	}

	report.expect ( fine && read > 0 && read < PATCHWORK_ROUNDS, stock::writer ( ).add ( "and in Alembic, " ).number ( read ).add ( " read" ).take ( ).get ( ) );

}

stock::text tests::patchwork_waves ( ) {

	stock::text arm = usd_arm ( );
	stock::writer more;

	more.add ( arm.part ( 0, arm.size ( ) - 2 ) );
	more.add ( "    def SkelAnimation \"Wave\"\n    {\n        uniform token[] joints = [\"low\", \"low/high\"]\n        float3[] translations = [(0, 0, 0), (0, 1, 0)]\n        half3[] scales = [(1, 1, 1), (1, 1, 1)]\n        quatf[] rotations.timeSamples = {\n            0: [(1, 0, 0, 0), (1, 0, 0, 0)],\n            30: [(0.70710678, 0, 0.70710678, 0), (1, 0, 0, 0)],\n        }\n        uniform token[] blendShapes = [\"bulge\"]\n        float[] blendShapeWeights.timeSamples = {\n            0: [0.5],\n            30: [0],\n        }\n    }\n" );
	more.add ( "    def SkelAnimation \"Stranger\"\n    {\n        uniform token[] joints = [\"tail\"]\n        float3[] translations = [(0, 0, 0)]\n        quatf[] rotations.timeSamples = {\n            0: [(1, 0, 0, 0)],\n            30: [(0, 0, 1, 0)],\n        }\n    }\n}\n" );

	return more.take ( );

}

void tests::usd_exports_every_clip ( check& report ) {

	stock::text root;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	models::model back;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-clips", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, "art" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	usd_save ( root, "art/arm.usda", patchwork_waves ( ).get ( ) );
	game.file = stock::path_join ( root, "project/test.lathe" );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	workshop::actions_builtin ( registry );
	at.game = &game;

	workshop::action_result all = workshop::actions_command ( registry, at, "model_export path=\"art/arm.usda\" to=\"art/all.usdc\"" );
	workshop::action_result one = workshop::actions_command ( registry, at, "model_export path=\"art/arm.usda\" to=\"art/one.usdc\" motion=Wave" );
	bool both = models::usd_load ( stock::path_join ( root, "art/all.usdc" ), back, why ) && back.clips.count ( ) == 2;
	bool single = models::usd_load ( stock::path_join ( root, "art/one.usdc" ), back, why ) && back.clips.count ( ) == 1;

	report.expect ( all.fine && both && all.message.find ( "all 2 motions" ) > 0, all.message.get ( ) );
	report.expect ( one.fine && single && one.message.find ( "1 of 2 are left out" ) > 0, one.message.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::usd_keeps_every_clip ( check& report ) {

	models::model shape;

	if ( !usd_opens ( report, patchwork_waves ( ), false, shape ) )
		return;

	if ( !report.expect ( shape.clips.count ( ) == 2 && shape.clips [ 0 ].name == "Lift" && shape.clips [ 1 ].name == "Wave", "the bound motion comes first, then the others that fit the bones, by name" ) )
		return;

	report.expect ( stock::abs ( shape.clips [ 0 ].length - 1.0f ) < 0.0001f && stock::abs ( shape.clips [ 1 ].length - 3.0f ) < 0.0001f, "each as long as its own keys" );

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		stock::list < uint8_t > bytes;
		stock::list < stock::text > names;
		stock::list < stock::list < uint8_t > > files;
		models::model back;
		stock::text why;
		bool wrote = models::usd_write ( shape, kind == 0 ? models::usd_file::LETTERS : models::usd_file::CRATE, stock::text ( "pictures" ), stock::text ( ), bytes, names, files, why ) && models::usd_read ( bytes, stock::text ( ), stock::text ( "back.usd" ), back, why );

		if ( !report.expect ( wrote, wrote ? "written and read back" : why.get ( ) ) )
			continue;

		bool same = back.clips.count ( ) == 2 && back.clips [ 0 ].name == "Lift" && back.clips [ 1 ].name == "Wave" && stock::abs ( back.clips [ 1 ].length - 3.0f ) < 0.0001f;

		report.expect ( same, kind == 0 ? "all motions are written, as text" : "and in the binary form" );

		for ( int32_t clip = 0; clip < 2 && same; clip++ ) {

			stock::list < float > weights [ 2 ];

			models::model_weights ( shape.nodes, &shape.clips [ clip ], 0.75f, weights [ 0 ] );
			models::model_weights ( back.nodes, &back.clips [ clip ], 0.75f, weights [ 1 ] );
			report.expect ( weights [ 0 ].count ( ) == 1 && weights [ 1 ].count ( ) == 1 && stock::abs ( weights [ 0 ] [ 0 ] - weights [ 1 ] [ 0 ] ) < 0.0001f && stock::abs ( weights [ 0 ] [ 0 ] - ( clip == 0 ? 0.75f : 0.375f ) ) < 0.0001f, "with the same shape at the same moment" );

		}

		bool alone = models::usd_write ( shape, models::usd_file::CRATE, stock::text ( "pictures" ), stock::text ( "Wave" ), bytes, names, files, why ) && models::usd_read ( bytes, stock::text ( ), stock::text ( "back.usd" ), back, why );

		report.expect ( alone && back.clips.count ( ) == 1 && back.clips [ 0 ].name == "Wave", "one asked for by name is written alone" );

	}

}

void tests::patchwork_tests ( suite& into ) {

	into.add ( "patchwork_follows_its_formula", patchwork_follows_its_formula );
	into.add ( "patchwork_finds_small_bumps", patchwork_finds_small_bumps );
	into.add ( "patchwork_cuts_loops_inside_loops", patchwork_cuts_loops_inside_loops );
	into.add ( "patchwork_wears_colors_and_places", patchwork_wears_colors_and_places );
	into.add ( "patchwork_comes_from_alembic_and_moves", patchwork_comes_from_alembic_and_moves );
	into.add ( "patchwork_says_why_not", patchwork_says_why_not );
	into.add ( "patchwork_survives_damage", patchwork_survives_damage );
	into.add ( "usd_keeps_every_clip", usd_keeps_every_clip );
	into.add ( "usd_exports_every_clip", usd_exports_every_clip );

}