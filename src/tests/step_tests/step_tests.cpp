#include "tests/step_tests/step_tests.h"
#include "models/records/records.h"
#include "models/step/step.h"
#include "stock/strings/paths/paths.h"
#include "os/files/folders/folders.h"
#include "models/loading/loading.h"
#include "content/cooking/serving/serving.h"
#include "tests/build_tests/build_tests.h"
#include "stock/containers/table/table.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"

int32_t tests::step_line ( step_maker& into, const char* words ) {

	into.last++;
	into.out.letter ( '#' ).number ( into.last ).add ( "=" ).add ( words ).add ( ";\n" );

	return into.last;

}

int32_t tests::step_spot ( step_maker& into, const char* kind, double x, double y, double z ) {

	return step_line ( into, stock::writer ( ).add ( kind ).add ( "('',(" ).fixed ( x, 9 ).add ( "," ).fixed ( y, 9 ).add ( "," ).fixed ( z, 9 ).add ( "))" ).get ( ) );

}

int32_t tests::step_axes ( step_maker& into, const models::form_point& at, const models::form_point& up, const models::form_point& ahead ) {

	int32_t origin = step_spot ( into, "CARTESIAN_POINT", at.x, at.y, at.z );
	int32_t axis = step_spot ( into, "DIRECTION", up.x, up.y, up.z );
	int32_t side = step_spot ( into, "DIRECTION", ahead.x, ahead.y, ahead.z );

	return step_line ( into, stock::writer ( ).add ( "AXIS2_PLACEMENT_3D('',#" ).number ( origin ).add ( ",#" ).number ( axis ).add ( ",#" ).number ( side ).add ( ")" ).get ( ) );

}

int32_t tests::step_vertex ( step_maker& into, const models::form_point& at ) {

	int32_t point = step_spot ( into, "CARTESIAN_POINT", at.x, at.y, at.z );

	return step_line ( into, stock::writer ( ).add ( "VERTEX_POINT('',#" ).number ( point ).add ( ")" ).get ( ) );

}

int32_t tests::step_straight ( step_maker& into, int32_t first, int32_t last, const models::form_point& a, const models::form_point& b ) {

	models::form_point way = models::form_add ( b, a, -1.0 );
	int32_t point = step_spot ( into, "CARTESIAN_POINT", a.x, a.y, a.z );
	int32_t direction = step_spot ( into, "DIRECTION", way.x, way.y, way.z );
	int32_t vector = step_line ( into, stock::writer ( ).add ( "VECTOR('',#" ).number ( direction ).add ( ",1.)" ).get ( ) );
	int32_t line = step_line ( into, stock::writer ( ).add ( "LINE('',#" ).number ( point ).add ( ",#" ).number ( vector ).add ( ")" ).get ( ) );

	return step_line ( into, stock::writer ( ).add ( "EDGE_CURVE('',#" ).number ( first ).add ( ",#" ).number ( last ).add ( ",#" ).number ( line ).add ( ",.T.)" ).get ( ) );

}

int32_t tests::step_arc ( step_maker& into, int32_t first, int32_t last, const models::form_point& middle, const models::form_point& up, double wide ) {

	int32_t axes = step_axes ( into, middle, up, { 1.0, 0.0, 0.0 } );
	int32_t circle = step_line ( into, stock::writer ( ).add ( "CIRCLE('',#" ).number ( axes ).add ( "," ).fixed ( wide, 9 ).add ( ")" ).get ( ) );

	return step_line ( into, stock::writer ( ).add ( "EDGE_CURVE('',#" ).number ( first ).add ( ",#" ).number ( last ).add ( ",#" ).number ( circle ).add ( ",.T.)" ).get ( ) );

}

int32_t tests::step_circle ( step_maker& into, int32_t vertex, const models::form_point& middle, const models::form_point& up, double wide ) {

	return step_arc ( into, vertex, vertex, middle, up, wide );

}

int32_t tests::step_loop ( step_maker& into, const int32_t* edges, int32_t count ) {

	stock::writer all;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t turned = step_line ( into, stock::writer ( ).add ( "ORIENTED_EDGE('',*,*,#" ).number ( stock::abs ( edges [ i ] ) ).add ( edges [ i ] > 0 ? ",.T.)" : ",.F.)" ).get ( ) );

		all.add ( i ? ",#" : "#" ).number ( turned );

	}

	int32_t loop = step_line ( into, stock::writer ( ).add ( "EDGE_LOOP('',(" ).add ( all.get ( ) ).add ( "))" ).get ( ) );

	return step_line ( into, stock::writer ( ).add ( "FACE_BOUND('',#" ).number ( loop ).add ( ",.T.)" ).get ( ) );

}

int32_t tests::step_facing ( step_maker& into, const int32_t* loops, int32_t count, int32_t surface, bool same ) {

	stock::writer all;

	for ( int32_t i = 0; i < count; i++ )
		all.add ( i ? ",#" : "#" ).number ( loops [ i ] );

	return step_line ( into, stock::writer ( ).add ( "ADVANCED_FACE('',(" ).add ( all.get ( ) ).add ( "),#" ).number ( surface ).add ( same ? ",.T.)" : ",.F.)" ).get ( ) );

}

int32_t tests::step_solid_of ( step_maker& into, const int32_t* faces, int32_t count ) {

	stock::writer all;

	for ( int32_t i = 0; i < count; i++ )
		all.add ( i ? ",#" : "#" ).number ( faces [ i ] );

	int32_t shell = step_line ( into, stock::writer ( ).add ( "CLOSED_SHELL('',(" ).add ( all.get ( ) ).add ( "))" ).get ( ) );

	return step_line ( into, stock::writer ( ).add ( "MANIFOLD_SOLID_BREP('Body',#" ).number ( shell ).add ( ")" ).get ( ) );

}

int32_t tests::step_plate ( step_maker& into, const stock::list < models::form_spot >& outline, double z, const step_drill* drills, int32_t count ) {

	int32_t sides = outline.count ( );
	stock::list < models::form_point > spots;
	stock::list < int32_t > corners;
	stock::list < int32_t > rims;
	stock::list < int32_t > posts;
	stock::list < int32_t > rounds;
	stock::list < int32_t > backs;
	stock::list < int32_t > seams;
	stock::list < int32_t > faces;

	for ( int32_t i = 0; i < sides * 2; i++ ) {

		spots.push ( { outline [ i % sides ].u, outline [ i % sides ].v, i < sides ? 0.0 : z } );
		corners.push ( step_vertex ( into, spots [ i ] ) );

	}

	for ( int32_t i = 0; i < sides * 2; i++ ) {

		int32_t next = i / sides * sides + ( i + 1 ) % sides;

		rims.push ( step_straight ( into, corners [ i ], corners [ next ], spots [ i ], spots [ next ] ) );

	}

	for ( int32_t i = 0; i < sides; i++ )
		posts.push ( step_straight ( into, corners [ i ], corners [ i + sides ], spots [ i ], spots [ i + sides ] ) );

	for ( int32_t i = 0; i < count; i++ ) {

		models::form_point ends [ 2 ] = { { drills [ i ].x + drills [ i ].wide, drills [ i ].y, 0.0 }, { drills [ i ].x + drills [ i ].wide, drills [ i ].y, z } };
		models::form_point fars [ 2 ] = { { drills [ i ].x - drills [ i ].wide, drills [ i ].y, 0.0 }, { drills [ i ].x - drills [ i ].wide, drills [ i ].y, z } };
		int32_t marks [ 2 ] = { step_vertex ( into, ends [ 0 ] ), step_vertex ( into, ends [ 1 ] ) };
		int32_t others [ 2 ] = { step_vertex ( into, fars [ 0 ] ), step_vertex ( into, fars [ 1 ] ) };

		for ( int32_t level = 0; level < 2; level++ )
			rounds.push ( step_arc ( into, marks [ level ], drills [ i ].halves ? others [ level ] : marks [ level ], { drills [ i ].x, drills [ i ].y, level ? z : 0.0 }, { 0.0, 0.0, 1.0 }, drills [ i ].wide ) );

		for ( int32_t level = 0; level < 2; level++ )
			backs.push ( drills [ i ].halves ? step_arc ( into, others [ level ], marks [ level ], { drills [ i ].x, drills [ i ].y, level ? z : 0.0 }, { 0.0, 0.0, 1.0 }, drills [ i ].wide ) : 0 );

		seams.push ( step_straight ( into, marks [ 0 ], marks [ 1 ], ends [ 0 ], ends [ 1 ] ) );
		seams.push ( drills [ i ].halves ? step_straight ( into, others [ 0 ], others [ 1 ], fars [ 0 ], fars [ 1 ] ) : 0 );

	}

	for ( int32_t level = 0; level < 2; level++ ) {

		stock::list < int32_t > outer;
		stock::list < int32_t > loops;

		for ( int32_t i = 0; i < sides; i++ )
			outer.push ( level ? rims [ sides + i ] : -rims [ sides - 1 - i ] );

		loops.push ( step_loop ( into, outer.data ( ), sides ) );

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t inner [ 2 ] = { level ? -rounds [ i * 2 + 1 ] : rounds [ i * 2 ], level ? -backs [ i * 2 + 1 ] : backs [ i * 2 ] };

			if ( level && drills [ i ].halves )
				stock::swap ( inner [ 0 ], inner [ 1 ] );

			loops.push ( step_loop ( into, inner, drills [ i ].halves ? 2 : 1 ) );

		}

		int32_t axes = step_axes ( into, { 0.0, 0.0, level ? z : 0.0 }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );

		faces.push ( step_facing ( into, loops.data ( ), loops.count ( ), step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( axes ).add ( ")" ).get ( ) ), level == 1 ) );

	}

	for ( int32_t k = 0; k < sides; k++ ) {

		int32_t around [ 4 ] = { rims [ k ], posts [ ( k + 1 ) % sides ], -rims [ sides + k ], -posts [ k ] };
		int32_t loop = step_loop ( into, around, 4 );
		models::form_point way = models::form_unit ( models::form_add ( spots [ ( k + 1 ) % sides ], spots [ k ], -1.0 ) );
		int32_t axes = step_axes ( into, spots [ k ], models::form_cross ( way, { 0.0, 0.0, 1.0 } ), way );

		faces.push ( step_facing ( into, &loop, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( axes ).add ( ")" ).get ( ) ), true ) );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t axes = step_axes ( into, { drills [ i ].x, drills [ i ].y, 0.0 }, { 0.0, 0.0, 1.0 }, { 0.0, 1.0, 0.0 } );

		int32_t drum = step_line ( into, stock::writer ( ).add ( "CYLINDRICAL_SURFACE('',#" ).number ( axes ).add ( "," ).fixed ( drills [ i ].wide, 9 ).add ( ")" ).get ( ) );

		for ( int32_t half = 0; half < ( drills [ i ].halves ? 2 : 1 ); half++ ) {

			const stock::list < int32_t >& arcs = half ? backs : rounds;
			int32_t around [ 4 ] = { arcs [ i * 2 ], seams [ i * 2 + ( drills [ i ].halves && half == 0 ? 1 : 0 ) ], -arcs [ i * 2 + 1 ], -seams [ i * 2 + half ] };
			int32_t loop = step_loop ( into, around, 4 );

			faces.push ( step_facing ( into, &loop, 1, drum, false ) );

		}

	}

	return step_solid_of ( into, faces.data ( ), faces.count ( ) );

}

int32_t tests::step_box ( step_maker& into, double x, double y, double z, double hole ) {

	step_drill drill = { x * 0.5, y * 0.5, hole };
	stock::list < models::form_spot > outline;

	outline.push ( { 0.0, 0.0 } );
	outline.push ( { x, 0.0 } );
	outline.push ( { x, y } );
	outline.push ( { 0.0, y } );

	return step_plate ( into, outline, z, &drill, hole > 0.0 ? 1 : 0 );

}

int32_t tests::step_wedge ( step_maker& into, double wide, double from, double sweep, int32_t start, bool pointed ) {

	double open = from * 3.14159265358979 / 180.0;
	double turn = ( from + sweep ) * 3.14159265358979 / 180.0;
	models::form_point spots [ 4 ] = { { 0.0, 0.0, 0.0 }, { wide * stock::cos ( open ), wide * stock::sin ( open ), 0.0 }, { wide * stock::cos ( turn ), wide * stock::sin ( turn ), 0.0 }, { 0.0, 0.0, wide } };
	int32_t marks [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		marks [ i ] = step_vertex ( into, spots [ i ] );

	int32_t arc = step_arc ( into, marks [ 1 ], marks [ 2 ], spots [ 0 ], { 0.0, 0.0, 1.0 }, wide );
	int32_t first = step_straight ( into, marks [ 0 ], marks [ 1 ], spots [ 0 ], spots [ 1 ] );
	int32_t last = step_straight ( into, marks [ 0 ], marks [ 2 ], spots [ 0 ], spots [ 2 ] );
	int32_t ahead = step_straight ( into, marks [ 1 ], marks [ 3 ], spots [ 1 ], spots [ 3 ] );
	int32_t behind = step_straight ( into, marks [ 2 ], marks [ 3 ], spots [ 2 ], spots [ 3 ] );
	int32_t post = step_straight ( into, marks [ 0 ], marks [ 3 ], spots [ 0 ], spots [ 3 ] );
	int32_t round [ 3 ] = { arc, behind, -ahead };
	int32_t turned [ 3 ] = { round [ start % 3 ], round [ ( start + 1 ) % 3 ], round [ ( start + 2 ) % 3 ] };
	int32_t under [ 3 ] = { last, -arc, -first };
	int32_t sides [ 2 ] [ 3 ] = { { first, ahead, -post }, { post, -behind, -last } };
	int32_t loops [ 4 ] = { step_loop ( into, turned, 3 ), step_loop ( into, under, 3 ), step_loop ( into, sides [ 0 ], 3 ), step_loop ( into, sides [ 1 ], 3 ) };
	int32_t axes [ 4 ] = { step_axes ( into, spots [ pointed ? 3 : 0 ], { 0.0, 0.0, pointed ? -1.0 : 1.0 }, { 0.8, -0.6, 0.0 } ), step_axes ( into, spots [ 0 ], { 0.0, 0.0, -1.0 }, { 1.0, 0.0, 0.0 } ), step_axes ( into, spots [ 0 ], { stock::sin ( open ), -stock::cos ( open ), 0.0 }, { 0.0, 0.0, 1.0 } ), step_axes ( into, spots [ 0 ], { -stock::sin ( turn ), stock::cos ( turn ), 0.0 }, { 0.0, 0.0, 1.0 } ) };
	int32_t faces [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ ) {

		stock::writer surface;

		surface.add ( i ? "PLANE('',#" : "CONICAL_SURFACE('',#" ).number ( axes [ i ] );

		if ( i == 0 )
			surface.add ( pointed ? ",0.,45." : stock::writer ( ).add ( "," ).fixed ( wide, 9 ).add ( ",-45." ).get ( ) );

		faces [ i ] = step_facing ( into, loops + i, 1, step_line ( into, surface.add ( ")" ).get ( ) ), true );

	}

	return step_solid_of ( into, faces, 4 );

}

int32_t tests::step_drum ( step_maker& into, double wide, double tall, bool pointed ) {

	int32_t marks [ 2 ] = { step_vertex ( into, { wide, 0.0, 0.0 } ), pointed ? 0 : step_vertex ( into, { wide, 0.0, tall } ) };
	int32_t rounds [ 2 ] = { step_circle ( into, marks [ 0 ], { }, { 0.0, 0.0, 1.0 }, wide ), pointed ? 0 : step_circle ( into, marks [ 1 ], { 0.0, 0.0, tall }, { 0.0, 0.0, 1.0 }, wide ) };
	int32_t turned [ 2 ] = { -rounds [ 0 ], -rounds [ 1 ] };
	int32_t loops [ 4 ] = { step_loop ( into, rounds, 1 ), pointed ? 0 : step_loop ( into, turned + 1, 1 ), step_loop ( into, turned, 1 ), pointed ? 0 : step_loop ( into, rounds + 1, 1 ) };
	int32_t axes = step_axes ( into, { }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t top = step_axes ( into, { 0.0, 0.0, tall }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t faces [ 3 ] = { };

	if ( pointed )
		faces [ 0 ] = step_facing ( into, loops, 1, step_line ( into, stock::writer ( ).add ( "CONICAL_SURFACE('',#" ).number ( axes ).add ( "," ).fixed ( wide, 9 ).add ( "," ).fixed ( -45.0, 9 ).add ( ")" ).get ( ) ), true );
	else
		faces [ 0 ] = step_facing ( into, loops, 2, step_line ( into, stock::writer ( ).add ( "CYLINDRICAL_SURFACE('',#" ).number ( axes ).add ( "," ).fixed ( wide, 9 ).add ( ")" ).get ( ) ), true );

	faces [ 1 ] = step_facing ( into, loops + 2, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( axes ).add ( ")" ).get ( ) ), false );

	if ( !pointed )
		faces [ 2 ] = step_facing ( into, loops + 3, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( top ).add ( ")" ).get ( ) ), true );

	return step_solid_of ( into, faces, pointed ? 2 : 3 );

}

stock::text tests::step_file ( const step_maker& from, int32_t solid, const char* more ) {

	stock::writer out;

	out.add ( "ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION(('a part; of a test'),'2;1');\nFILE_NAME('it''s.step','',(''),(''),'','','');\nFILE_SCHEMA(('AUTOMOTIVE_DESIGN'));\nENDSEC;\nDATA;\n" );
	out.add ( "#90001=(LENGTH_UNIT()NAMED_UNIT(*)SI_UNIT(.MILLI.,.METRE.));\n#90002=(NAMED_UNIT(*)PLANE_ANGLE_UNIT()SI_UNIT($,.RADIAN.));\n#90003=PLANE_ANGLE_MEASURE_WITH_UNIT(PLANE_ANGLE_MEASURE(0.0174532925199433),#90002);\n#90004=(CONVERSION_BASED_UNIT('DEGREE',#90003)NAMED_UNIT(#90005)PLANE_ANGLE_UNIT());\n#90005=DIMENSIONAL_EXPONENTS(0.,0.,0.,0.,0.,0.,0.);\n" );
	out.add ( "#90006=(GEOMETRIC_REPRESENTATION_CONTEXT(3)GLOBAL_UNIT_ASSIGNED_CONTEXT((#90001,#90004))REPRESENTATION_CONTEXT('',''));\n" );

	if ( solid )
		out.add ( "#90010=APPLICATION_CONTEXT('');\n#90011=PRODUCT_CONTEXT('',#90010,'mechanical');\n#90012=PRODUCT('Plate','Plate','',(#90011));\n#90013=PRODUCT_DEFINITION_FORMATION('','',#90012);\n#90014=PRODUCT_DEFINITION('','',#90013,$);\n#90015=PRODUCT_DEFINITION_SHAPE('','',#90014);\n#90016=ADVANCED_BREP_SHAPE_REPRESENTATION('',(#" ).number ( solid ).add ( "),#90006);\n#90017=SHAPE_DEFINITION_REPRESENTATION(#90015,#90016);\n" );

	return out.add ( more ).add ( from.out.get ( ) ).add ( "ENDSEC;\nEND-ISO-10303-21;\n" ).take ( );

}

bool tests::step_opens ( check& report, const stock::text& file, models::model& out ) {

	stock::text why;
	bool fine = models::step_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), out, why );

	return report.expect ( fine, why.get ( ) );

}

double tests::step_volume ( const models::model& made ) {

	double sum = 0.0;

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		models::form_point at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position;

			at [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		sum += models::form_dot ( at [ 0 ], models::form_cross ( at [ 1 ], at [ 2 ] ) ) / 6.0;

	}

	return sum;

}

double tests::step_area ( const models::model& made ) {

	double sum = 0.0;

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		models::form_point at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position;

			at [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		sum += models::form_length ( models::form_cross ( models::form_add ( at [ 1 ], at [ 0 ], -1.0 ), models::form_add ( at [ 2 ], at [ 0 ], -1.0 ) ) ) * 0.5;

	}

	return sum;

}

bool tests::step_closed ( const models::model& made ) {

	stock::table < stock::text, int32_t > sides;
	int32_t open = 0;

	for ( int32_t i = 0; i < made.indices.count ( ); i++ ) {

		int32_t base = i / 3 * 3;
		stock::text ends [ 2 ];

		for ( int32_t k = 0; k < 2; k++ ) {

			const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ base + ( i - base + k ) % 3 ] ) ].position;

			ends [ k ] = stock::writer ( ).fixed ( from [ 0 ] + 10.0f, 6 ).letter ( ' ' ).fixed ( from [ 1 ] + 10.0f, 6 ).letter ( ' ' ).fixed ( from [ 2 ] + 10.0f, 6 ).take ( );

		}

		if ( ends [ 0 ] == ends [ 1 ] )
			continue;

		stock::text ahead = stock::writer ( ).add ( ends [ 0 ] ).letter ( '|' ).add ( ends [ 1 ] ).take ( );
		stock::text back = stock::writer ( ).add ( ends [ 1 ] ).letter ( '|' ).add ( ends [ 0 ] ).take ( );
		int32_t* other = sides.find ( back );

		if ( other && *other > 0 ) {

			( *other )--;
			open--;

		} else {

			int32_t* own = sides.find ( ahead );

			sides.set ( ahead, own ? *own + 1 : 1 );
			open++;

		}

	}

	return open == 0;

}

void tests::step_reads_solids ( check& report ) {

	step_maker plain;
	step_maker pierced;
	models::model box;
	models::model plate;

	if ( !step_opens ( report, step_file ( plain, step_box ( plain, 40.0, 30.0, 10.0, 0.0 ), "" ), box ) )
		return;

	report.expect ( box.indices.count ( ) == 36 && step_closed ( box ), stock::writer ( ).number ( box.indices.count ( ) / 3 ).add ( " triangles for a box, with no gap between its faces" ).get ( ) );
	report.close ( step_volume ( box ) * 1.0e9, 12000.0, 0.1, "a box of 40 by 30 by 10 mm, its faces outward" );
	report.expect ( stock::abs ( box.high [ 1 ] - 0.01f ) < 1.0e-6f && stock::abs ( box.low [ 2 ] + 0.03f ) < 1.0e-6f, "Z up in the file is Y up in the engine" );
	report.expect ( box.nodes.count ( ) == 1 && box.nodes [ 0 ].name == "Plate", "the part keeps its product's name" );

	if ( !step_opens ( report, step_file ( pierced, step_box ( pierced, 40.0, 30.0, 10.0, 6.0 ), "" ), plate ) )
		return;

	report.expect ( step_closed ( plate ), "a plate with a hole has no gap between its faces" );
	report.close ( step_volume ( plate ) * 1.0e9, 12000.0 - 3.14159265 * 360.0, 12000.0 * 0.001, "and the hole's volume is gone" );

}

void tests::step_reads_round_faces_of_every_kind ( check& report ) {

	step_maker drum;
	step_maker cone;
	step_maker ball;
	step_maker ring;
	models::model made;
	double turn = 3.14159265358979;

	if ( step_opens ( report, step_file ( drum, step_drum ( drum, 10.0, 25.0, false ), "" ), made ) ) {

		report.expect ( step_closed ( made ), "a cylinder with no seam has no gap" );
		report.close ( step_volume ( made ) * 1.0e9 / ( turn * 2500.0 ), 1.0, 0.004, "a cylinder's volume" );

	}

	if ( step_opens ( report, step_file ( cone, step_drum ( cone, 10.0, 10.0, true ), "" ), made ) ) {

		report.expect ( step_closed ( made ), "a cone bounded only by its base has no gap" );
		report.close ( step_volume ( made ) * 1.0e9 / ( turn * 1000.0 / 3.0 ), 1.0, 0.004, "a cone's volume, its angle in degrees" );

	}

	int32_t axes = step_axes ( ball, { 5.0, 0.0, 0.0 }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t pole = step_line ( ball, stock::writer ( ).add ( "VERTEX_LOOP('',#" ).number ( step_vertex ( ball, { 5.0, 0.0, -8.0 } ) ).add ( ")" ).get ( ) );
	int32_t bound = step_line ( ball, stock::writer ( ).add ( "FACE_BOUND('',#" ).number ( pole ).add ( ",.T.)" ).get ( ) );
	int32_t face = step_facing ( ball, &bound, 1, step_line ( ball, stock::writer ( ).add ( "SPHERICAL_SURFACE('',#" ).number ( axes ).add ( ",8.)" ).get ( ) ), true );

	if ( step_opens ( report, step_file ( ball, step_solid_of ( ball, &face, 1 ), "" ), made ) ) {

		report.expect ( step_closed ( made ), "a whole sphere has no gap" );
		report.close ( step_volume ( made ) * 1.0e9 / ( turn * 4.0 / 3.0 * 512.0 ), 1.0, 0.01, "a sphere's volume" );

	}

	int32_t mark = step_vertex ( ring, { 13.0, 0.0, 0.0 } );
	int32_t wide = step_circle ( ring, mark, { }, { 0.0, 0.0, 1.0 }, 13.0 );
	int32_t thin = step_circle ( ring, mark, { 10.0, 0.0, 0.0 }, { 0.0, -1.0, 0.0 }, 3.0 );
	int32_t around [ 4 ] = { wide, thin, -wide, -thin };
	int32_t loop = step_loop ( ring, around, 4 );

	axes = step_axes ( ring, { }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	face = step_facing ( ring, &loop, 1, step_line ( ring, stock::writer ( ).add ( "TOROIDAL_SURFACE('',#" ).number ( axes ).add ( ",10.,3.)" ).get ( ) ), true );

	if ( step_opens ( report, step_file ( ring, step_solid_of ( ring, &face, 1 ), "" ), made ) ) {

		report.expect ( step_closed ( made ), "a ring has no gap" );
		report.close ( step_volume ( made ) * 1.0e9 / ( 2.0 * turn * turn * 10.0 * 9.0 ), 1.0, 0.01, "a ring's volume" );

	}

}

int32_t tests::step_edged_drum ( step_maker& into, bool cove ) {

	int32_t marks [ 3 ] = { step_vertex ( into, { 10.0, 0.0, 0.0 } ), step_vertex ( into, { 10.0, 0.0, 8.0 } ), step_vertex ( into, { 8.0, 0.0, 10.0 } ) };
	int32_t rounds [ 3 ] = { step_circle ( into, marks [ 0 ], { }, { 0.0, 0.0, 1.0 }, 10.0 ), step_circle ( into, marks [ 1 ], { 0.0, 0.0, 8.0 }, { 0.0, 0.0, 1.0 }, 10.0 ), step_circle ( into, marks [ 2 ], { 0.0, 0.0, 10.0 }, { 0.0, 0.0, 1.0 }, 8.0 ) };
	int32_t turned [ 3 ] = { -rounds [ 0 ], -rounds [ 1 ], -rounds [ 2 ] };
	int32_t loops [ 6 ] = { step_loop ( into, rounds, 1 ), step_loop ( into, turned + 1, 1 ), step_loop ( into, rounds + 1, 1 ), step_loop ( into, turned + 2, 1 ), step_loop ( into, turned, 1 ), step_loop ( into, rounds + 2, 1 ) };
	int32_t low = step_axes ( into, { }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t bend = step_axes ( into, { 0.0, 0.0, cove ? 10.0 : 8.0 }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t top = step_axes ( into, { 0.0, 0.0, 10.0 }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t faces [ 4 ] = { };

	faces [ 0 ] = step_facing ( into, loops, 2, step_line ( into, stock::writer ( ).add ( "CYLINDRICAL_SURFACE('',#" ).number ( low ).add ( ",10.)" ).get ( ) ), true );
	faces [ 1 ] = step_facing ( into, loops + 2, 2, step_line ( into, stock::writer ( ).add ( "TOROIDAL_SURFACE('',#" ).number ( bend ).add ( cove ? ",10.,2.)" : ",8.,2.)" ).get ( ) ), !cove );
	faces [ 2 ] = step_facing ( into, loops + 4, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( low ).add ( ")" ).get ( ) ), false );
	faces [ 3 ] = step_facing ( into, loops + 5, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( top ).add ( ")" ).get ( ) ), true );

	return step_solid_of ( into, faces, 4 );

}

int32_t tests::step_ball_part ( step_maker& into, double at, bool upper ) {

	double wide = stock::sqrt ( 25.0 - at * at );
	int32_t round = step_circle ( into, step_vertex ( into, { wide, at, 0.0 } ), { 0.0, at, 0.0 }, { 0.0, 1.0, 0.0 }, wide );
	int32_t edges [ 2 ] = { upper ? round : -round, upper ? -round : round };
	int32_t loops [ 2 ] = { step_loop ( into, edges, 1 ), step_loop ( into, edges + 1, 1 ) };
	int32_t axes = step_axes ( into, { }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t flat = step_axes ( into, { 0.0, at, 0.0 }, { 0.0, 1.0, 0.0 }, { 1.0, 0.0, 0.0 } );
	int32_t faces [ 2 ] = { };

	faces [ 0 ] = step_facing ( into, loops, 1, step_line ( into, stock::writer ( ).add ( "SPHERICAL_SURFACE('',#" ).number ( axes ).add ( ",5.)" ).get ( ) ), true );
	faces [ 1 ] = step_facing ( into, loops + 1, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( flat ).add ( ")" ).get ( ) ), !upper );

	return step_solid_of ( into, faces, 2 );

}

void tests::step_face_area ( const models::form_surface& surface, stock::list < models::form_ring >& rings, int32_t led, double& ahead, double& behind ) {

	models::form_mesh mesh;

	ahead = 0.0;
	behind = 0.0;

	if ( !models::form_face ( surface, rings, false, led, 0.01, mesh ) )
		return;

	for ( int32_t i = 0; i + 2 < mesh.triangles.count ( ); i += 3 ) {

		const models::form_corner& a = mesh.corners [ mesh.triangles [ i ] ];
		const models::form_corner& b = mesh.corners [ mesh.triangles [ i + 1 ] ];
		const models::form_corner& c = mesh.corners [ mesh.triangles [ i + 2 ] ];
		models::form_point way = models::form_cross ( models::form_add ( b.point, a.point, -1.0 ), models::form_add ( c.point, a.point, -1.0 ) );
		double facing = models::form_dot ( way, models::form_add ( models::form_add ( a.normal, b.normal ), c.normal ) );

		( facing >= 0.0 ? ahead : behind ) += models::form_length ( way ) * 0.5;

	}

}

void tests::step_ring_add ( stock::list < models::form_ring >& rings, const models::form_surface& surface, const models::form_spot* spots, int32_t count ) {

	models::form_ring ring;

	for ( int32_t i = 0; i < count; i++ ) {

		models::form_touch touch;

		models::form_surface_at ( surface, spots [ i ], touch );
		ring.points.push ( touch.point );

	}

	rings.push ( stock::move ( ring ) );

}

void tests::step_builds_the_side_its_edges_run_around ( check& report ) {

	double turn = 3.14159265358979;
	double wanted [ 5 ] = { turn * ( 800.0 + 128.0 + 16.0 * turn + 16.0 / 3.0 ), turn * ( 800.0 + 200.0 - 20.0 * turn + 16.0 / 3.0 ), turn * 250.0 / 3.0, turn * ( 500.0 - 52.0 ) / 3.0, turn * 52.0 / 3.0 };
	const char* names [ 5 ] = { "a drum with a rounded edge", "a drum with a hollow edge", "half a ball, cut through both ends of its axis", "a ball with a slice cut off", "the slice" };

	for ( int32_t i = 0; i < 5; i++ ) {

		step_maker into;
		models::model made;
		int32_t solid = i < 2 ? step_edged_drum ( into, i == 1 ) : step_ball_part ( into, i == 2 ? 0.0 : 3.0, i != 3 );

		if ( !step_opens ( report, step_file ( into, solid, "" ), made ) )
			continue;

		report.expect ( step_closed ( made ), stock::writer ( ).add ( names [ i ] ).add ( " has no gap" ).get ( ) );
		report.close ( step_volume ( made ) * 1.0e9 / wanted [ i ], 1.0, 0.012, names [ i ] );

	}

}

void tests::step_cuts_holes_that_stand_in_a_row ( check& report ) {

	models::form_surface plane;
	stock::random_state dice = stock::random_seeded ( 7311 );
	double turn = 3.14159265358979;
	int32_t wrong = 0;
	int32_t folded = 0;

	for ( int32_t round = 0; round < STEP_PLATES; round++ ) {

		stock::list < models::form_ring > rings;
		models::form_spot outer [ 10 ] = { { 0.0, 0.0 }, { 100.0, 0.0 }, { 100.0, 10.0 }, { 100.0, 30.0 }, { 100.0, 50.0 }, { 100.0, 60.0 }, { 0.0, 60.0 }, { 0.0, 50.0 }, { 0.0, 30.0 }, { 0.0, 10.0 } };
		double left = 6000.0;
		double ahead = 0.0;
		double behind = 0.0;

		step_ring_add ( rings, plane, outer, 10 );

		for ( int32_t i = 0; i < 15; i++ ) {

			models::form_spot hole [ 24 ];
			int32_t count = 4 * ( 1 + stock::random_range ( dice, 0, 5 ) );
			double wide = 2.0 + stock::random_range ( dice, 0, 3 ) * 2.0;

			if ( stock::random_range ( dice, 0, 2 ) == 0 )
				continue;

			for ( int32_t j = 0; j < count; j++ )
				hole [ j ] = { 10.0 + i % 5 * 20.0 + wide * stock::cos ( j * turn * 2.0 / count ), 10.0 + i / 5 * 20.0 + ( j * 2 % count == 0 && round % 2 == 0 ? 0.0 : wide * stock::sin ( j * turn * 2.0 / count ) + stock::random_range ( dice, -3, 3 ) * 1.0e-14 ) };

			left -= count * 0.5 * wide * wide * stock::sin ( turn * 2.0 / count );
			step_ring_add ( rings, plane, hole, count );

		}

		step_face_area ( plane, rings, 1, ahead, behind );
		wrong += stock::abs ( ahead - behind - left ) > 1.0e-6 ? 1 : 0;
		folded += behind > 1.0e-6 ? 1 : 0;

	}

	report.expect ( wrong == 0, stock::writer ( ).number ( wrong ).add ( " plates do not keep the area their holes leave" ).get ( ) );
	report.expect ( folded == 0, stock::writer ( ).number ( folded ).add ( " plates lie over themselves" ).get ( ) );

}
void tests::step_joins_edges_past_steps_and_tips ( check& report ) {

	models::form_surface drum;
	models::form_surface cone;
	stock::list < models::form_ring > rings;
	models::form_spot low [ 24 ];
	models::form_spot high [ 27 ];
	double turn = 3.14159265358979;
	double ahead = 0.0;
	double behind = 0.0;
	stock::random_state dice = stock::random_seeded ( 90217 );
	int32_t wrong = 0;

	drum.kind = models::form_surface_kind::CYLINDER;
	drum.wide = 20.0;
	models::form_surface_ready ( drum );

	for ( int32_t i = 0; i < 24; i++ )
		low [ i ] = { i * turn / 12.0, 0.0 };

	for ( int32_t i = 0; i < 27; i++ )
		high [ i ] = i > 0 && i < 14 ? models::form_spot { 0.12 - ( i - 1 ) * turn / 12.0, 12.0 } : models::form_spot { 0.12 - ( i > 0 ? turn + ( i - 14 ) * turn / 13.0 : 0.0 ), 38.0 };

	step_ring_add ( rings, drum, low, 24 );
	step_ring_add ( rings, drum, high, 27 );
	step_face_area ( drum, rings, 1, ahead, behind );
	report.close ( ahead / ( 20.0 * turn * 50.0 ), 1.0, 0.004, "a drum with a stepped edge keeps its area" );
	report.close ( behind, 0.0, 1.0e-6, "its seam runs past the step" );
	cone.kind = models::form_surface_kind::CONE;
	cone.wide = 0.0;
	cone.tall = turn / 4.0;
	models::form_surface_ready ( cone );

	for ( int32_t round = 0; round < STEP_PLATES; round++ ) {

		models::form_spot part [ 26 ];
		int32_t steps = 1 + stock::random_range ( dice, 0, 22 );
		int32_t start = stock::random_range ( dice, 0, steps + 1 );
		bool back = stock::random_range ( dice, 0, 1 ) == 1;
		double from = stock::random_range ( dice, 0, 47 ) * turn / 24.0;

		for ( int32_t j = 0; j <= steps; j++ )
			part [ ( start + j ) % ( steps + 2 ) ] = { from + ( back ? steps - j : j ) * turn / 12.0, 10.0 };

		part [ ( start + steps + 1 ) % ( steps + 2 ) ] = { 0.0, 0.0 };
		rings.clear ( );
		step_ring_add ( rings, cone, part, steps + 2 );
		step_face_area ( cone, rings, back ? -1 : 1, ahead, behind );
		wrong += stock::abs ( ( ahead + behind ) / ( steps * turn / 24.0 * 141.42135623731 ) - 1.0 ) > 0.012 || behind > ahead * 0.01 ? 1 : 0;

	}

	report.expect ( wrong == 0, stock::writer ( ).number ( wrong ).add ( " parts of a cone up to its tip do not keep their area" ).get ( ) );

}
void tests::step_drills_rows_of_holes ( check& report ) {

	const double turn = 3.14159265358979;
	stock::random_state dice = stock::random_seeded ( 60817 );
	int32_t wrong = 0;
	int32_t folded = 0;
	int32_t open = 0;

	for ( int32_t round = 0; round < STEP_TRAYS; round++ ) {

		step_maker into;
		models::model made;
		stock::list < step_drill > drills;
		stock::list < models::form_spot > outline;
		int32_t across = stock::random_range ( dice, 2, 7 );
		int32_t rows = stock::random_range ( dice, 1, 3 );
		double wall = rows * 10.0;
		double left = across * 10.0 * wall;
		double walls = ( across * 20.0 + rows * 20.0 ) * 5.0;
		bool halves = round % 4 < 2;

		outline.push ( { 0.0, 0.0 } );
		outline.push ( { across * 10.0, 0.0 } );
		outline.push ( { across * 10.0, wall } );

		for ( int32_t i = across - 1; i >= 0; i-- ) {

			outline.push ( { i * 10.0 + 9.0, wall } );
			outline.push ( { i * 10.0 + 8.5, wall + 5.0 } );
			outline.push ( { i * 10.0 + 1.5, wall + 5.0 } );
			outline.push ( { i * 10.0 + 1.0, wall } );
			left += 37.5;
			walls += ( stock::sqrt ( 25.25 ) * 2.0 - 1.0 ) * 5.0;

		}

		outline.push ( { 0.0, wall } );

		for ( int32_t i = 0; i < across * ( rows + 1 ); i++ ) {

			double wide = stock::random_range ( dice, 1, 3 );
			bool top = i >= across * rows;

			if ( i / across + 1 == rows || ( !top && stock::random_range ( dice, 0, 3 ) == 0 ) )
				continue;

			drills.push ( { 5.0 + i % across * 10.0, top ? wall : 5.0 + i / across * 10.0, wide, halves } );
			left -= turn * wide * wide;
			walls += turn * 2.0 * wide * 5.0;

		}

		if ( !step_opens ( report, step_file ( into, step_plate ( into, outline, 5.0, drills.data ( ), drills.count ( ) ), "" ), made ) )
			continue;

		wrong += stock::abs ( step_volume ( made ) / ( left * 5.0e-9 ) - 1.0 ) > 0.01 ? 1 : 0;
		folded += stock::abs ( step_area ( made ) / ( ( left * 2.0 + walls ) * 1.0e-6 ) - 1.0 ) > 0.01 ? 1 : 0;
		open += step_closed ( made ) ? 0 : 1;

	}

	report.expect ( wrong == 0, stock::writer ( ).number ( wrong ).add ( " drilled plates have the wrong volume" ).get ( ) );
	report.expect ( folded == 0, stock::writer ( ).number ( folded ).add ( " drilled plates lie over themselves" ).get ( ) );
	report.expect ( open == 0, stock::writer ( ).number ( open ).add ( " drilled plates have gaps" ).get ( ) );

}

void tests::step_cuts_a_slice_out_of_a_cone ( check& report ) {

	for ( int32_t i = 0; i < 132; i++ ) {

		step_maker into;
		models::model made;
		double sweep = 30.0 + i / 3 % 11 * 30.0;
		double from = i / 66 * 151.38;

		if ( !step_opens ( report, step_file ( into, step_wedge ( into, 20.0, from, sweep, i % 3, i / 33 % 2 == 1 ), "" ), made ) )
			continue;

		stock::text words = stock::writer ( ).number ( static_cast < int32_t > ( sweep ) ).add ( " degrees of a cone, its edges read from number " ).number ( i % 3 + 1 ).take ( );

		report.close ( step_volume ( made ) / ( sweep / 360.0 * 3.14159265358979 * 8.0e-6 / 3.0 ), 1.0, 0.01, words.get ( ) );
		report.close ( step_area ( made ) / ( ( sweep / 360.0 * 3.14159265358979 * ( 1.0 + stock::sqrt ( 2.0 ) ) + 1.0 ) * 4.0e-4 ), 1.0, 0.004, words.get ( ) );
		report.expect ( step_closed ( made ), words.get ( ) );

	}

}

stock::text tests::step_mark ( step_maker& into, int32_t solid ) {

	int32_t corners [ 3 ] = { step_vertex ( into, { 1.0, 1.0, 40.0 } ), step_vertex ( into, { 5.0, 1.0, 40.0 } ), step_vertex ( into, { 1.0, 5.0, 40.0 } ) };
	int32_t edges [ 3 ] = { step_straight ( into, corners [ 0 ], corners [ 1 ], { 1.0, 1.0, 40.0 }, { 5.0, 1.0, 40.0 } ), step_straight ( into, corners [ 1 ], corners [ 2 ], { 5.0, 1.0, 40.0 }, { 1.0, 5.0, 40.0 } ), step_straight ( into, corners [ 2 ], corners [ 0 ], { 1.0, 5.0, 40.0 }, { 1.0, 1.0, 40.0 } ) };
	int32_t loop = step_loop ( into, edges, 3 );
	int32_t face = step_facing ( into, &loop, 1, step_line ( into, stock::writer ( ).add ( "PLANE('',#" ).number ( step_axes ( into, { 0.0, 0.0, 40.0 }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } ) ).add ( ")" ).get ( ) ), true );
	int32_t shell = step_line ( into, stock::writer ( ).add ( "OPEN_SHELL('',(#" ).number ( face ).add ( "))" ).get ( ) );
	int32_t sheet = step_line ( into, stock::writer ( ).add ( "SHELL_BASED_SURFACE_MODEL('Mark',(#" ).number ( shell ).add ( "))" ).get ( ) );

	return stock::writer ( ).add ( "#90020=MANIFOLD_SURFACE_SHAPE_REPRESENTATION('',(#" ).number ( sheet ).add ( "),#90006);\n#90021=SHAPE_REPRESENTATION_RELATIONSHIP('','',#90016,#90020);\n#90022=STYLED_ITEM('',(),#" ).number ( sheet ).add ( ");\n" ).add ( "#90023=PRESENTATION_LAYER_ASSIGNMENT('marks','',(#" ).number ( sheet ).add ( "));\n#90024=STYLED_ITEM('',(),#" ).number ( solid ).add ( ");\n" ).take ( );

}

void tests::step_leaves_out_what_a_file_hides ( check& report ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		step_maker into;
		models::model made;
		stock::writer more;
		int32_t solid = step_box ( into, 10.0, 20.0, 30.0, 0.0 );

		more.add ( step_mark ( into, solid ) );
		more.add ( "#90030=SHAPE_ASPECT('','',#90015,.F.);\n#90031=PROPERTY_DEFINITION('','',#90030);\n#90032=SHAPE_REPRESENTATION('view',(#" ).number ( solid ).add ( "),#90006);\n#90033=SHAPE_DEFINITION_REPRESENTATION(#90031,#90032);\n" );

		if ( i > 0 )
			more.add ( i == 1 ? "#90025=INVISIBILITY((#90022));\n" : i == 2 ? "#90025=INVISIBILITY((#90023));\n" : "#90025=INVISIBILITY((#90022,#90024));\n" );

		if ( !step_opens ( report, step_file ( into, solid, more.get ( ) ), made ) )
			continue;

		bool sheets = i == 0 || i == 3;

		report.expect ( made.indices.count ( ) == ( sheets ? 39 : 36 ), sheets ? "a mark that is not hidden comes in, and so does all of a file that hides everything" : "a hidden mark stays out, and a view of the solid does not bring it in twice" );
		report.expect ( step_closed ( made ) == !sheets, "only the solid has no gap" );
		report.expect ( sheets ? made.remark == "1 open sheet, which has no volume of its own" : made.remark.empty ( ), made.remark.get ( ) );

	}

}

void tests::step_lists_open_sheets_with_the_imports ( check& report ) {

	stock::text root;
	stock::text why;
	step_maker into;
	models::model made;
	content::serving_hold served;
	stock::list < content::noted_file > noted;

	if ( !report.expect ( os::folder_temp_make ( "lathe-step", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	int32_t solid = step_box ( into, 10.0, 20.0, 30.0, 0.0 );
	stock::text more = step_mark ( into, solid );

	build_write ( root, "plain.step", step_file ( into, solid, "" ).get ( ) );
	build_write ( root, "marked.step", step_file ( into, solid, more.get ( ) ).get ( ) );
	served.open ( root );
	content::noting_clear ( );
	report.expect ( models::model_load ( stock::path_join ( root, "plain.step" ), made, why ), why.get ( ) );
	report.expect ( models::model_load ( stock::path_join ( root, "marked.step" ), made, why ), why.get ( ) );
	content::noting_since ( 0, noted );
	report.same ( noted.count ( ), 1, "a solid alone needs no words" );

	if ( noted.count ( ) == 1 )
		report.expect ( content::noting_line ( noted [ 0 ], stock::text ( "marked.step" ) ).ends ( ", 1 open sheet, which has no volume of its own" ), content::noting_line ( noted [ 0 ], stock::text ( "marked.step" ) ).get ( ) );

	served.close ( );
	content::noting_clear ( );
	os::folder_remove_tree ( root );

}

void tests::step_reads_splines ( check& report ) {

	step_maker into;
	models::model made;
	int32_t poles [ 3 ] [ 2 ] = { };
	double places [ 3 ] [ 2 ] = { { 10.0, 0.0 }, { 10.0, 10.0 }, { 0.0, 10.0 } };
	models::form_point spots [ 4 ] = { { 10.0, 0.0, 0.0 }, { 10.0, 0.0, 20.0 }, { 0.0, 10.0, 20.0 }, { 0.0, 10.0, 0.0 } };
	int32_t corners [ 4 ] = { };
	stock::writer grid;

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t j = 0; j < 2; j++ )
			poles [ i ] [ j ] = step_spot ( into, "CARTESIAN_POINT", places [ i ] [ 0 ], places [ i ] [ 1 ], j * 20.0 );

	for ( int32_t i = 0; i < 3; i++ )
		grid.add ( i ? ",(#" : "(#" ).number ( poles [ i ] [ 0 ] ).add ( ",#" ).number ( poles [ i ] [ 1 ] ).add ( ")" );

	for ( int32_t i = 0; i < 4; i++ )
		corners [ i ] = step_vertex ( into, spots [ i ] );

	int32_t surface = step_line ( into, stock::writer ( ).add ( "(BOUNDED_SURFACE()B_SPLINE_SURFACE(2,1,(" ).add ( grid.get ( ) ).add ( "),.UNSPECIFIED.,.F.,.F.,.F.)B_SPLINE_SURFACE_WITH_KNOTS((3,3),(2,2),(0.,1.),(0.,1.),.UNSPECIFIED.)GEOMETRIC_REPRESENTATION_ITEM()RATIONAL_B_SPLINE_SURFACE(((1.,1.),(0.707106781186548,0.707106781186548),(1.,1.)))REPRESENTATION_ITEM('')SURFACE())" ).get ( ) );
	int32_t arcs [ 2 ] = { };

	for ( int32_t j = 0; j < 2; j++ ) {

		int32_t curve = step_line ( into, stock::writer ( ).add ( "(BOUNDED_CURVE()B_SPLINE_CURVE(2,(#" ).number ( poles [ 0 ] [ j ] ).add ( ",#" ).number ( poles [ 1 ] [ j ] ).add ( ",#" ).number ( poles [ 2 ] [ j ] ).add ( "),.UNSPECIFIED.,.F.,.F.)B_SPLINE_CURVE_WITH_KNOTS((3,3),(0.,1.),.UNSPECIFIED.)CURVE()GEOMETRIC_REPRESENTATION_ITEM()RATIONAL_B_SPLINE_CURVE((1.,0.707106781186548,1.))REPRESENTATION_ITEM(''))" ).get ( ) );

		arcs [ j ] = step_line ( into, stock::writer ( ).add ( "EDGE_CURVE('',#" ).number ( corners [ j ] ).add ( ",#" ).number ( corners [ 3 - j ] ).add ( ",#" ).number ( curve ).add ( ",.T.)" ).get ( ) );

	}

	int32_t around [ 4 ] = { arcs [ 0 ], step_straight ( into, corners [ 3 ], corners [ 2 ], spots [ 3 ], spots [ 2 ] ), -arcs [ 1 ], step_straight ( into, corners [ 1 ], corners [ 0 ], spots [ 1 ], spots [ 0 ] ) };
	int32_t loop = step_loop ( into, around, 4 );
	int32_t face = step_facing ( into, &loop, 1, surface, true );
	double area = 0.0;
	double worst = 0.0;

	if ( !step_opens ( report, step_file ( into, step_solid_of ( into, &face, 1 ), "" ), made ) )
		return;

	for ( const models::model_vertex& one : made.vertices ) {

		double x = one.position [ 0 ] * 1000.0;
		double y = -one.position [ 2 ] * 1000.0;

		worst = stock::max ( worst, stock::abs ( stock::sqrt ( x * x + y * y ) - 10.0 ) );
		worst = stock::max ( worst, stock::abs ( one.normal [ 0 ] - x / 10.0 ) + stock::abs ( -one.normal [ 2 ] - y / 10.0 ) );

	}

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		models::form_point at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position;

			at [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		area += models::form_length ( models::form_cross ( models::form_add ( at [ 1 ], at [ 0 ], -1.0 ), models::form_add ( at [ 2 ], at [ 0 ], -1.0 ) ) ) * 0.5;

	}

	report.expect ( worst < 0.0001, stock::writer ( ).add ( "every point and normal of a weighted spline patch lies on its cylinder, worst " ).fixed ( worst, 6 ).get ( ) );
	report.close ( area * 1.0e6 / ( 3.14159265358979 * 100.0 ), 1.0, 0.003, "a quarter of a cylinder's side" );

}

void tests::step_places_assemblies ( check& report ) {

	step_maker into;
	models::model made;
	int32_t solid = step_box ( into, 10.0, 10.0, 10.0, 0.0 );
	int32_t home = step_axes ( into, { }, { 0.0, 0.0, 1.0 }, { 1.0, 0.0, 0.0 } );
	int32_t far = step_axes ( into, { 100.0, 0.0, 0.0 }, { 0.0, 0.0, 1.0 }, { 0.0, 1.0, 0.0 } );
	stock::writer more;

	more.add ( "#90020=PRODUCT('Desk','Desk','',());\n#90021=PRODUCT_DEFINITION_FORMATION('','',#90020);\n#90022=PRODUCT_DEFINITION('','',#90021,$);\n#90023=PRODUCT_DEFINITION_SHAPE('','',#90022);\n#90024=SHAPE_REPRESENTATION('',(#" ).number ( home ).add ( "),#90006);\n#90025=SHAPE_DEFINITION_REPRESENTATION(#90023,#90024);\n" );

	int32_t places [ 2 ] = { home, far };

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t base = 90100 + i * 10;

		more.letter ( '#' ).number ( base ).add ( "=ITEM_DEFINED_TRANSFORMATION('','',#" ).number ( home ).add ( ",#" ).number ( places [ i ] ).add ( ");\n#" ).number ( base + 1 ).add ( "=(REPRESENTATION_RELATIONSHIP('','',#90016,#90024)REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION(#" ).number ( base ).add ( ")SHAPE_REPRESENTATION_RELATIONSHIP());\n#" );
		more.number ( base + 2 ).add ( "=NEXT_ASSEMBLY_USAGE_OCCURRENCE('" ).number ( i ).add ( "','Leg','',#90022,#90014,$);\n#" ).number ( base + 3 ).add ( "=PRODUCT_DEFINITION_SHAPE('','',#" ).number ( base + 2 ).add ( ");\n#" ).number ( base + 4 ).add ( "=CONTEXT_DEPENDENT_SHAPE_REPRESENTATION(#" ).number ( base + 1 ).add ( ",#" ).number ( base + 3 ).add ( ");\n" );

	}

	more.add ( "#90200=COLOUR_RGB('',1.,0.2,0.);\n#90201=FILL_AREA_STYLE_COLOUR('',#90200);\n#90202=FILL_AREA_STYLE('',(#90201));\n#90203=SURFACE_STYLE_FILL_AREA(#90202);\n#90204=SURFACE_SIDE_STYLE('',(#90203));\n#90205=SURFACE_STYLE_USAGE(.BOTH.,#90204);\n#90206=PRESENTATION_STYLE_ASSIGNMENT((#90205));\n#90207=STYLED_ITEM('',(#90206),#" ).number ( solid ).add ( ");\n" );

	if ( !step_opens ( report, step_file ( into, solid, more.get ( ) ), made ) )
		return;

	report.expect ( made.nodes.count ( ) == 3 && made.nodes [ 0 ].name == "Desk" && made.nodes [ 1 ].name == "Plate" && made.nodes [ 2 ].parent == 0, stock::writer ( ).number ( made.nodes.count ( ) ).add ( " nodes: the assembly, with each placed part under it" ).get ( ) );
	report.close ( step_volume ( made ) * 1.0e9, 2000.0, 0.1, "both copies are there" );
	report.expect ( stock::abs ( made.high [ 0 ] - 0.1f ) < 1.0e-6f && stock::abs ( made.low [ 2 ] + 0.01f ) < 1.0e-6f, "the second turned a quarter and moved 100 mm" );
	report.expect ( made.parts.count ( ) == 2 && made.parts [ 0 ].color [ 0 ] == 1.0f && stock::abs ( made.parts [ 0 ].color [ 1 ] - 0.2f ) < 0.003f && made.parts [ 0 ].color [ 2 ] == 0.0f, "in the color the file gives the solid" );

}

void tests::step_reads_tessellated_shapes ( check& report ) {

	step_maker into;
	models::model made;

	step_line ( into, "COORDINATES_LIST('',4,((0.,0.,0.),(10.,0.,0.),(0.,10.,0.),(0.,0.,10.)))" );
	step_line ( into, "TRIANGULATED_FACE('',#1,4,(),$,(1,2,3,4),((1,3,2),(1,2,4)))" );
	step_line ( into, "COMPLEX_TRIANGULATED_FACE('',#1,4,(),$,(),((2,3,4)),((1,4,3)))" );
	step_line ( into, "TESSELLATED_SOLID('Wedge',(#2,#3),$)" );

	if ( !step_opens ( report, step_file ( into, 4, "" ), made ) )
		return;

	report.expect ( made.indices.count ( ) == 12 && step_closed ( made ), "a solid kept as triangles, strips and fans is whole" );
	report.close ( step_volume ( made ) * 1.0e9, 1000.0 / 6.0, 0.01, "with its volume" );

}

void tests::step_reads_records ( check& report ) {

	stock::text words = "ISO-10303-21; HEADER; ENDSEC; DATA; /* a note; #9 */ " "#10 = THING ( 'it''s \\X2\\00E9D83DDE00\\X0\\ \\X\\B0 \\S\\D', $, *, .YES., -1.5E+2, (1,(2,3)), MEASURE(4.25), #11 ); #11=(ONE()TWO(7)); ENDSEC; END-ISO-10303-21;";
	models::record_file file;
	stock::text why;

	if ( !report.expect ( models::records_read ( reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ), file, why ), why.get ( ) ) )
		return;

	int32_t thing = models::records_find ( file, 10 );
	int32_t list = models::records_value ( file, thing, 5 );
	stock::text said = models::records_text ( file, models::records_value ( file, thing, 0 ) );

	report.expect ( models::records_is ( file, thing, "THING" ) && said == "it's \xc3\xa9\xf0\x9f\x98\x80 \xc2\xb0 \xc3\x84", said.get ( ) );
	report.expect ( models::records_chosen ( file, models::records_value ( file, thing, 3 ), "YES" ) && models::records_real_at ( file, thing, 4, 0.0 ) == -150.0 && models::records_real_at ( file, thing, 6, 0.0 ) == 4.25, "choices, numbers and measures with a type" );
	report.expect ( file.values [ list ].count == 2 && models::records_real ( file, file.values [ file.values [ file.values [ list ].inside ].next ].inside, 0.0 ) == 2.0, "lists inside lists" );
	report.expect ( models::records_real_at ( file, models::records_side ( file, models::records_link_at ( file, thing, 7 ), "TWO" ), 0, 0.0 ) == 7.0, "and a record made of several" );

}

void tests::step_refuses_broken_files ( check& report ) {

	const char* files [ 5 ] = { "solid cube", "ISO-10303-21;\nDATA;\n#1=POINT((1,2);\n#2=X();\nENDSEC;", "ISO-10303-21;\nDATA;\n#1=NAME('never closed);\n", "ISO-10303-21;\nDATA;\n\n1=POINT();\nENDSEC;", "ISO-10303-21;\nDATA;\n#1=POINT(1.);\nENDSEC;\nEND-ISO-10303-21;" };
	const char* reasons [ 5 ] = { "it does not start with", "line 3", "a text is never closed", "line 4: a record does not start with its number", "it holds no solids or surfaces" };

	for ( int32_t i = 0; i < 5; i++ ) {

		models::model made;
		stock::text why;
		stock::text file = files [ i ];
		bool opened = models::step_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), made, why );

		report.expect ( !opened && why.find ( reasons [ i ] ) >= 0, why.get ( ) );

	}

	stock::writer deep;

	deep.add ( "ISO-10303-21;\nDATA;\n#1=DEEP(" ).repeat ( '(', 100000 );

	models::model made;
	stock::text why;

	report.expect ( !models::step_read ( reinterpret_cast < const uint8_t* > ( deep.get ( ) ), deep.size ( ), made, why ) && why.find ( "more deeply than Lathe reads" ) >= 0, why.get ( ) );

}

void tests::step_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 91 );
	step_maker into;
	step_maker other;
	stock::text files [ 2 ] = { step_file ( into, step_box ( into, 40.0, 30.0, 10.0, 6.0 ), "" ), step_file ( other, step_drum ( other, 10.0, 10.0, true ), "" ) };
	int32_t opened = 0;
	bool sane = true;

	for ( int32_t round = 0; round < STEP_ROUNDS; round++ ) {

		const stock::text& file = files [ round & 1 ];
		stock::list < uint8_t > broken;
		models::model shape;
		stock::text why;

		broken.add ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) );

		for ( int32_t i = 0; i < 1 + round % 6; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( round % 3 ? stock::random_range ( random, '#', '9' ) : stock::random_range ( random, 0, 255 ) );

		if ( models::step_read ( broken.data ( ), broken.count ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < STEP_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( STEP_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::step_tests ( suite& into ) {

	into.add ( "step_reads_solids", step_reads_solids );
	into.add ( "step_reads_round_faces_of_every_kind", step_reads_round_faces_of_every_kind );
	into.add ( "step_builds_the_side_its_edges_run_around", step_builds_the_side_its_edges_run_around );
	into.add ( "step_cuts_holes_that_stand_in_a_row", step_cuts_holes_that_stand_in_a_row );
	into.add ( "step_joins_edges_past_steps_and_tips", step_joins_edges_past_steps_and_tips );
	into.add ( "step_drills_rows_of_holes", step_drills_rows_of_holes );
	into.add ( "step_cuts_a_slice_out_of_a_cone", step_cuts_a_slice_out_of_a_cone );
	into.add ( "step_leaves_out_what_a_file_hides", step_leaves_out_what_a_file_hides );
	into.add ( "step_lists_open_sheets_with_the_imports", step_lists_open_sheets_with_the_imports );
	into.add ( "step_reads_splines", step_reads_splines );
	into.add ( "step_places_assemblies", step_places_assemblies );
	into.add ( "step_reads_tessellated_shapes", step_reads_tessellated_shapes );
	into.add ( "step_reads_records", step_reads_records );
	into.add ( "step_refuses_broken_files", step_refuses_broken_files );
	into.add ( "step_survives_damage", step_survives_damage );

}