#include "tests/strands_tests/strands_tests.h"
#include "tests/usd_tests/usd_tests.h"
#include "models/alembic/reading/reading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

stock::vector3 tests::strands_middle ( const models::strand_plan& plan, const stock::list < float >& skin, int32_t sample ) {

	stock::vector3 made = { 0.0f, 0.0f, 0.0f };

	for ( int32_t k = 0; k < plan.sides; k++ ) {

		const float* at = skin.data ( ) + ( sample * plan.sides + k ) * 3;

		made = made + stock::vector3 { at [ 0 ], at [ 1 ], at [ 2 ] } * ( 1.0f / static_cast < float > ( plan.sides ) );

	}

	return made;

}

bool tests::strands_whole ( const models::strand_set& set, const stock::list < float >& points, float width, stock::list < float >& skin, models::strand_plan& plan ) {

	stock::list < float > widths;
	stock::text why;

	widths.push ( width );

	if ( !models::strands_plan ( set, plan, why ) )
		return false;

	models::strands_place ( plan, points, widths, skin );

	return skin.count ( ) == plan.samples.count ( ) * plan.sides * 3 && skin.count ( ) > 0;

}

bool tests::strands_shut ( const models::model& shape ) {

	stock::list < stock::vector3 > from;
	stock::list < stock::vector3 > to;
	int32_t open = 0;

	for ( int32_t i = 0; i < shape.indices.count ( ); i++ ) {

		int32_t next = i % 3 == 2 ? i - 2 : i + 1;
		const float* a = shape.vertices [ static_cast < int32_t > ( shape.indices [ i ] ) ].position;
		const float* b = shape.vertices [ static_cast < int32_t > ( shape.indices [ next ] ) ].position;

		from.push ( { a [ 0 ], a [ 1 ], a [ 2 ] } );
		to.push ( { b [ 0 ], b [ 1 ], b [ 2 ] } );

	}

	for ( int32_t i = 0; i < from.count ( ); i++ ) {

		int32_t back = 0;

		for ( int32_t k = 0; k < from.count ( ); k++ )
			back += stock::length ( from [ i ] - to [ k ] ) == 0.0f && stock::length ( to [ i ] - from [ k ] ) == 0.0f ? 1 : 0;

		open += back == 1 ? 0 : 1;

	}

	return open == 0;

}

void tests::strands_file ( abc_out& to, int32_t frames, bool loose, bool growing ) {

	const int32_t counts [ 2 ] = { 4, 3 };
	const uint8_t kinds [ 4 ] = { 1, 0, 0, 0 };
	const float widths [ 7 ] = { 0.1f, 0.1f, 0.1f, 0.1f, 0.2f, 0.2f, 0.2f };
	stock::list < uint64_t > samples;
	int32_t held = 0;

	to.bytes.resize ( ARCHIVE_HEAD );

	for ( int32_t f = 0; f < frames; f++ ) {

		stock::list < float > places;

		for ( int32_t i = 0; i < 7 + ( growing ? f : 0 ); i++ ) {

			places.push ( static_cast < float > ( i < 4 ? i : i - 4 ) );
			places.push ( i < 4 ? 0.0f : 5.0f );
			places.push ( static_cast < float > ( i * f ) );

		}

		samples.push ( abc_data ( to, places.data ( ), places.count ( ) * 4, true ) );
		samples.push ( ARCHIVE_DATA );

	}

	uint64_t kinds_at = abc_data ( to, kinds, 4, true );
	abc_value shape [ 4 ];

	shape [ held++ ] = { "P", "geoScope=vtx", abc_group ( to, samples.data ( ), samples.count ( ) ), 2, 10, 3, frames, 1, frames - 1 };

	if ( !loose ) {

		shape [ held++ ] = { "nVertices", "", abc_array ( to, counts, 8, 1 ), 2, 6, 1, frames, 0, 0 };
		shape [ held++ ] = { "curveBasisAndType", "", abc_group ( to, &kinds_at, 1 ), 1, 1, 4, frames, 0, 0 };

	}

	shape [ held++ ] = { loose ? ".widths" : "width", "geoScope=vtx", abc_array ( to, widths, 28, 1 ), 2, 10, 1, frames, 0, 0 };

	abc_value geometry = { ".geom", loose ? "schema=AbcGeom_Points_v1" : "schema=AbcGeom_Curve_v2", abc_values ( to, shape, held ) };
	abc_child strands = { "Strands", loose ? "AbcGeom_Points_v1" : "AbcGeom_Curve_v2", abc_object ( to, abc_values ( to, &geometry, 1 ), nullptr, 0 ) };

	abc_finish ( to, abc_object ( to, abc_values ( to, nullptr, 0 ), &strands, 1 ), frames );

}

void tests::strands_follow_their_formulas ( check& report ) {

	const float bent [ 18 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 2.0f, 0.0f, 3.0f, 2.0f, 1.0f, 4.0f, 0.0f, 2.0f, 5.0f, -1.0f, 2.0f, 6.0f, 0.0f, 0.0f };
	const float round [ 9 ] = { 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f };
	const double steps [ 6 ] = { 0.0, 0.0, 0.0, 1.0, 1.0, 1.0 };
	stock::list < float > points;
	stock::list < float > skin;
	models::strand_plan plan;
	models::strand_set set;
	float worst = 0.0f;

	points.add ( bent, 18 );
	set.points = 6;
	set.counts.push ( 6 );
	report.expect ( strands_whole ( set, points, 0.02f, skin, plan ) && plan.samples.count ( ) == 6 && stock::length ( strands_middle ( plan, skin, 2 ) - stock::vector3 { 3.0f, 2.0f, 1.0f } ) < 0.00001f, "a straight one goes through each point" );
	set.shape = models::strand_shape::THROUGH;
	report.expect ( strands_whole ( set, points, 0.02f, skin, plan ) && plan.samples.count ( ) == 3 * plan.steps + 1 && stock::length ( strands_middle ( plan, skin, 0 ) - stock::vector3 { 1.0f, 2.0f, 0.0f } ) < 0.00001f && stock::length ( strands_middle ( plan, skin, plan.steps ) - stock::vector3 { 3.0f, 2.0f, 1.0f } ) < 0.00001f, "a Catmull-Rom one goes through all points but the outer two" );
	set.ends = models::strand_ends::PINNED;
	report.expect ( strands_whole ( set, points, 0.02f, skin, plan ) && plan.samples.count ( ) == 5 * plan.steps + 1 && stock::length ( strands_middle ( plan, skin, 0 ) ) < 0.00001f && stock::length ( strands_middle ( plan, skin, 5 * plan.steps ) - stock::vector3 { 6.0f, 0.0f, 0.0f } ) < 0.00001f, "pinned, it reaches the outer two as well" );
	set.shape = models::strand_shape::SPLINE;
	report.expect ( strands_whole ( set, points, 0.02f, skin, plan ) && stock::length ( strands_middle ( plan, skin, 0 ) ) < 0.00001f && stock::length ( strands_middle ( plan, skin, plan.steps ) - stock::vector3 { 7.0f / 6.0f, 10.0f / 6.0f, 1.0f / 6.0f } ) < 0.00001f, "a pinned B-spline starts on its first point and passes its second at a sixth, two thirds and a sixth" );
	set.shape = models::strand_shape::BEZIER;
	set.ends = models::strand_ends::OPEN;
	report.expect ( strands_whole ( set, points, 0.02f, skin, plan ) && plan.samples.count ( ) == plan.steps + 1 && stock::length ( strands_middle ( plan, skin, plan.steps / 2 ) - stock::vector3 { 2.0f, 1.5f, 0.625f } ) < 0.00001f, "a cubic Bezier takes every third point as its ends, and points left over are not drawn" );

	points.clear ( );
	points.add ( round, 9 );
	set = models::strand_set ( );
	set.points = 3;
	set.counts.push ( 3 );
	set.orders.push ( 3 );
	set.knots.add ( steps, 6 );
	set.weights.push ( 1.0 );
	set.weights.push ( 0.7071067811865476 );
	set.weights.push ( 1.0 );
	set.shape = models::strand_shape::KNOTTED;

	if ( !report.expect ( strands_whole ( set, points, 0.02f, skin, plan ), "one with knots and weights is read" ) )
		return;

	for ( int32_t i = 0; i < plan.samples.count ( ); i++ )
		worst = stock::max ( worst, stock::abs ( stock::length ( strands_middle ( plan, skin, i ) ) - 1.0f ) );

	report.expect ( worst < 0.00001f, "its weights make a true quarter of a circle" );

}

void tests::strands_close_without_a_twist ( check& report ) {

	models::strand_plan plan;
	models::strand_set set;
	models::gathering shape;
	models::model made;
	stock::list < float > points;
	stock::list < float > skin;
	stock::text why;
	float least = 1.0f;
	bool out = true;

	for ( int32_t i = 0; i < 6; i++ ) {

		const float ring [ 18 ] = { 2.0f, 0.0f, 0.0f, 1.0f, 1.5f, 1.0f, -1.0f, 1.5f, -0.5f, -2.0f, 0.0f, 0.7f, -1.0f, -1.5f, 0.3f, 1.0f, -1.5f, -1.0f };

		points.add ( ring + i * 3, 3 );

	}

	set.points = 6;
	set.counts.push ( 6 );
	set.shape = models::strand_shape::THROUGH;
	set.ends = models::strand_ends::CLOSED;

	if ( !report.expect ( strands_whole ( set, points, 0.2f, skin, plan ) && plan.lines.count ( ) == 1 && plan.lines [ 0 ].closed && plan.samples.count ( ) == 6 * plan.steps, "a closed one has no ends" ) )
		return;

	for ( int32_t i = 0; i < plan.samples.count ( ); i++ ) {

		int32_t next = ( i + 1 ) % plan.samples.count ( );
		const float* a = skin.data ( ) + i * plan.sides * 3;
		const float* b = skin.data ( ) + next * plan.sides * 3;
		stock::vector3 one = stock::normalize ( stock::vector3 { a [ 0 ], a [ 1 ], a [ 2 ] } - strands_middle ( plan, skin, i ) );
		stock::vector3 two = stock::normalize ( stock::vector3 { b [ 0 ], b [ 1 ], b [ 2 ] } - strands_middle ( plan, skin, next ) );

		least = stock::min ( least, stock::dot ( one, two ) );

	}

	report.expect ( least > 0.85f, stock::writer ( ).add ( "no ring is turned against the next, least " ).fixed ( least, 3 ).take ( ).get ( ) );
	models::gather_look ( shape, stock::text ( ) );
	shape.positions = skin;
	shape.smooth = true;
	models::strands_faces ( plan, stock::list < int32_t > ( ), shape );
	made.nodes.push ( models::model_node ( ) );

	if ( !report.expect ( models::gather_build ( shape, stock::text ( ), 0, -1, made, why ) && strands_shut ( made ), "its skin has no gap" ) )
		return;

	for ( int32_t i = 0; i < made.vertices.count ( ); i++ ) {

		const float* at = made.vertices [ i ].position;
		const float* normal = made.vertices [ i ].normal;
		stock::vector3 place = { at [ 0 ], at [ 1 ], at [ 2 ] };
		stock::vector3 middle = strands_middle ( plan, skin, 0 );

		for ( int32_t s = 1; s < plan.samples.count ( ); s++ )
			if ( stock::length ( strands_middle ( plan, skin, s ) - place ) < stock::length ( middle - place ) )
				middle = strands_middle ( plan, skin, s );

		out = out && stock::dot ( place - middle, { normal [ 0 ], normal [ 1 ], normal [ 2 ] } ) > 0.05f;

	}

	report.expect ( out, "and faces out everywhere" );

}

void tests::strands_take_widths_every_way ( check& report ) {

	const float places [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 3.0f, 0.0f, 0.0f };
	const float given [ 4 ] [ 4 ] = { { 0.5f }, { 0.2f, 0.4f }, { 0.2f, 0.4f, 0.6f, 0.8f }, { 0.1f, 0.2f, 0.3f } };
	const int32_t counts [ 4 ] = { 1, 2, 4, 3 };
	const float wanted [ 4 ] = { 0.5f, 0.4f, 0.8f, -1.0f };
	models::strand_plan plan;
	models::strand_set set;
	stock::list < float > points;
	stock::list < float > skin;
	stock::list < float > thick;
	stock::text why;

	points.add ( places, 12 );
	set.points = 4;
	set.counts.push ( 2 );
	set.counts.push ( 2 );

	if ( !report.expect ( models::strands_plan ( set, plan, why ), "two lines are planned" ) )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		stock::list < float > widths;

		widths.add ( given [ i ], counts [ i ] );

		bool read = models::strands_spread ( plan, widths, 1, thick );

		report.expect ( wanted [ i ] < 0.0f ? !read : read && thick.count ( ) == 4 && stock::abs ( thick [ 3 ] - wanted [ i ] ) < 0.00001f, i == 0 ? "one width for all" : i == 1 ? "one for each line" : i == 2 ? "one for each point" : "a number of widths that fits nothing is not used" );

	}

	models::strands_place ( plan, points, stock::list < float > ( ), skin );
	report.expect ( stock::abs ( plan.wide - 3.0f * STRANDS_THIN ) < 0.00001f && skin.count ( ) == 4 * plan.sides * 3, "without widths they are thin for the size of the whole" );

}

void tests::strands_come_from_usd ( check& report ) {

	models::model shape;

	if ( !usd_opens ( report, stock::text ( "#usda 1.0\n(\n metersPerUnit = 1\n upAxis = \"Y\"\n)\ndef BasisCurves \"Grass\"\n{\n uniform token type = \"linear\"\n int[] curveVertexCounts = [2, 3]\n point3f[] points = [(0, 0, 0), (0, 2, 0), (4, 0, 0), (4, 1, 0), (4, 3, 0)]\n float[] widths = [0.2]\n color3f[] primvars:displayColor = [(1, 0, 0), (0, 1, 0)] (\n  interpolation = \"uniform\"\n )\n}\n" ), false, shape ) )
		return;

	bool colored = true;

	for ( const models::model_vertex& one : shape.vertices )
		colored = colored && one.tint [ 0 ] == ( one.position [ 0 ] < 2.0f ? 65535 : 0 ) && one.tint [ 1 ] == ( one.position [ 0 ] < 2.0f ? 0 : 65535 );

	report.expect ( shape.nodes.count ( ) == 1 && shape.nodes [ 0 ].name == "Grass" && stock::abs ( shape.high [ 0 ] - 4.1f ) < 0.0001f && stock::abs ( shape.high [ 1 ] - 3.0f ) < 0.0001f && stock::abs ( shape.low [ 0 ] + 0.1f ) < 0.0001f, "straight curves are tubes of their width" );
	report.expect ( strands_shut ( shape ), "closed at both ends" );
	report.expect ( colored, "in the color of each" );

	if ( usd_opens ( report, stock::text ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef NurbsCurves \"Arc\"\n{\n int[] curveVertexCounts = [3]\n int[] order = [3]\n double[] knots = [0, 0, 0, 1, 1, 1]\n point3f[] points = [(1, 0, 0), (1, 1, 0), (0, 1, 0)]\n double[] pointWeights = [1, 0.7071067811865476, 1]\n float[] widths = [0.02] (\n  interpolation = \"constant\"\n )\n}\n" ), false, shape ) ) {

		bool near = true;

		for ( const models::model_vertex& one : shape.vertices )
			near = near && stock::abs ( stock::length ( stock::vector3 { one.position [ 0 ], one.position [ 1 ], 0.0f } ) - 1.0f ) < 0.0101f;

		report.expect ( near && strands_shut ( shape ), "a NURBS curve with weights is a quarter of a circle" );

	}

	if ( usd_opens ( report, stock::text ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef Points \"Dust\"\n{\n point3f[] points = [(0, 0, 0), (5, 0, 0)]\n float[] widths = [1, 2]\n}\n" ), false, shape ) )
		report.expect ( shape.indices.count ( ) == 2 * STRANDS_BALL_FACES * 3 && shape.high [ 0 ] > 5.8f && shape.high [ 0 ] <= 6.0f && shape.low [ 0 ] < -0.4f && strands_shut ( shape ), "loose points are balls of their width" );

	stock::text why;

	report.expect ( !usd_open ( stock::text ( "#usda 1.0\ndef NurbsCurves \"Arc\"\n{\n int[] curveVertexCounts = [3]\n int[] order = [3]\n double[] knots = [0, 0, 5, 1, 1, 1]\n point3f[] points = [(1, 0, 0), (1, 1, 0), (0, 1, 0)]\n}\n" ), false, stock::text ( ), shape, why ) && why == "/Arc: curve 1 has knots that do not fit its points", why.get ( ) );
	report.expect ( !usd_open ( stock::text ( "#usda 1.0\ndef BasisCurves \"Hair\"\n{\n int[] curveVertexCounts = [9]\n point3f[] points = [(1, 0, 0), (1, 1, 0), (0, 1, 0)]\n}\n" ), false, stock::text ( ), shape, why ) && why == "/Hair: its curves have more points than it lists", why.get ( ) );

}

void tests::strands_come_from_alembic_and_move ( check& report ) {

	for ( int32_t loose = 0; loose < 2; loose++ ) {

		abc_out file;
		models::model shape;
		stock::text why;
		stock::list < float > weights;
		float worst = 0.0f;

		strands_file ( file, 3, loose == 1, false );

		if ( !report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why ), why.empty ( ) ? loose == 1 ? "points are read" : "curves are read" : why.get ( ) ) )
			continue;

		if ( !report.expect ( shape.nodes.count ( ) == 1 && shape.nodes [ 0 ].name == "Strands" && shape.morphs.count ( ) == 2 && shape.clips.count ( ) == 1, "with a clip and a shape for each later frame" ) )
			continue;

		models::model_weights ( shape.nodes, &shape.clips [ 0 ], 1.0f, weights );

		for ( int32_t v = 0; v < shape.vertices.count ( ); v++ ) {

			const float* still = shape.vertices [ v ].position;
			stock::vector3 at = { still [ 0 ], still [ 1 ], still [ 2 ] };
			float nearest = 1.0e9f;

			for ( const models::model_morph& one : shape.morphs )
				at = at + stock::vector3 { one.positions [ v * 3 ], one.positions [ v * 3 + 1 ], one.positions [ v * 3 + 2 ] } * weights [ one.target ];

			for ( int32_t i = 0; i < 7; i++ ) {

				stock::vector3 wanted = { static_cast < float > ( i < 4 ? i : i - 4 ), i < 4 ? 0.0f : 5.0f, static_cast < float > ( i * 2 ) };

				nearest = stock::min ( nearest, stock::abs ( stock::length ( at - wanted ) - ( i < 4 ? 0.05f : 0.1f ) ) );

			}

			worst = stock::max ( worst, nearest );

		}

		report.expect ( worst < 0.00001f, stock::writer ( ).add ( "in the last frame the skin is around the points of that frame, off by " ).fixed ( worst, 7 ).take ( ).get ( ) );
		report.expect ( strands_shut ( shape ), "and has no gap" );

	}

}

void tests::strands_stand_still_when_points_come_and_go ( check& report ) {

	abc_out file;
	models::model shape;
	stock::text why;

	strands_file ( file, 4, true, true );
	report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), shape, why ) && shape.morphs.empty ( ) && shape.clips.empty ( ) && shape.indices.count ( ) == 7 * STRANDS_BALL_FACES * 3, "points that come and go stand as in the first frame" );

}

void tests::strands_survive_damage ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 0x57A4Dull );
	abc_out files [ 2 ];
	int32_t planned = 0;
	int32_t read = 0;
	bool fine = true;

	strands_file ( files [ 0 ], 3, false, false );
	strands_file ( files [ 1 ], 3, true, true );

	for ( int32_t round = 0; round < STRANDS_ROUNDS; round++ ) {

		models::strand_set set;
		models::strand_plan plan;
		stock::list < float > points;
		stock::list < float > widths;
		stock::list < float > skin;
		stock::text why;

		set.points = static_cast < int32_t > ( stock::random_below ( dice, 24 ) );
		set.shape = static_cast < models::strand_shape > ( stock::random_below ( dice, 6 ) );
		set.ends = static_cast < models::strand_ends > ( stock::random_below ( dice, 3 ) );

		for ( int32_t i = 0; i < set.points * 3; i++ )
			points.push ( stock::random_below ( dice, 40 ) == 0 ? 3.0e38f : static_cast < float > ( stock::random_below ( dice, 5 ) ) );

		for ( uint32_t i = 0, count = stock::random_below ( dice, 5 ); i < count; i++ ) {

			set.counts.push ( static_cast < int32_t > ( stock::random_below ( dice, 14 ) ) - 1 );
			set.orders.push ( static_cast < int32_t > ( stock::random_below ( dice, 8 ) ) - 1 );

		}

		for ( uint32_t i = 0, count = stock::random_below ( dice, 60 ); i < count; i++ )
			set.knots.push ( static_cast < double > ( i / ( 1 + round % 3 ) ) );

		for ( uint32_t i = 0, count = stock::random_below ( dice, 6 ); i < count; i++ )
			widths.push ( static_cast < float > ( stock::random_below ( dice, 4 ) ) - 1.0f );

		if ( !models::strands_plan ( set, plan, why ) ) {

			fine = fine && !why.empty ( );
			continue;

		}

		planned++;
		models::strands_place ( plan, points, widths, skin );

		for ( int32_t from : plan.from )
			fine = fine && from >= 0 && from < set.points;

		for ( float one : skin )
			fine = fine && stock::is_finite ( one );

		fine = fine && skin.count ( ) == plan.samples.count ( ) * ( plan.loose ? STRANDS_BALL : plan.sides ) * 3;

	}

	report.expect ( fine && planned > STRANDS_ROUNDS / 10, stock::writer ( ).add ( "curves of any numbers are woven within bounds or refused with a reason, " ).number ( planned ).add ( " woven" ).take ( ).get ( ) );
	fine = true;

	for ( int32_t round = 0; round < STRANDS_ROUNDS; round++ ) {

		stock::list < uint8_t > bytes = files [ round % 2 ].bytes;
		models::model shape;
		stock::text why;

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 5 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( dice, round % 4 < 2 ? 32 : 256 ) );

		bool opened = models::alembic_read ( bytes.data ( ), bytes.count ( ), shape, why );

		read += opened ? 1 : 0;
		fine = fine && ( opened ? models::model_valid ( shape, why ) : !why.empty ( ) );

	}

	report.expect ( fine && read > 0 && read < STRANDS_ROUNDS, stock::writer ( ).add ( "damaged files are refused with a reason or read whole, " ).number ( read ).add ( " read" ).take ( ).get ( ) );

}

void tests::strands_tests ( suite& into ) {

	into.add ( "strands_follow_their_formulas", strands_follow_their_formulas );
	into.add ( "strands_close_without_a_twist", strands_close_without_a_twist );
	into.add ( "strands_take_widths_every_way", strands_take_widths_every_way );
	into.add ( "strands_come_from_usd", strands_come_from_usd );
	into.add ( "strands_come_from_alembic_and_move", strands_come_from_alembic_and_move );
	into.add ( "strands_stand_still_when_points_come_and_go", strands_stand_still_when_points_come_and_go );
	into.add ( "strands_survive_damage", strands_survive_damage );

}