#include "tests/ifc_tests/ifc_tests.h"
#include "tests/step_tests/step_tests.h"
#include "models/ifc/ifc.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

stock::text tests::ifc_file ( const char* unit, const char* lines ) {

	stock::writer out;

	out.add ( "ISO-10303-21;\nHEADER;\nFILE_SCHEMA(('IFC4'));\nENDSEC;\nDATA;\n#1=IFCSIUNIT(*,.LENGTHUNIT.," ).add ( unit ).add ( ",.METRE.);\n#2=IFCSIUNIT(*,.PLANEANGLEUNIT.,$,.RADIAN.);\n#3=IFCMEASUREWITHUNIT(IFCPLANEANGLEMEASURE(0.0174532925199433),#2);\n#4=IFCCONVERSIONBASEDUNIT($,.PLANEANGLEUNIT.,'DEGREE',#3);\n#5=IFCUNITASSIGNMENT((#1,#4));\n" );
	out.add ( "#6=IFCCARTESIANPOINT((0.,0.,0.));\n#7=IFCAXIS2PLACEMENT3D(#6,$,$);\n#8=IFCLOCALPLACEMENT($,#7);\n#9=IFCPROJECT('g',$,'House',$,$,$,$,(),#5);\n#10=IFCDIRECTION((0.,0.,1.));\n#11=IFCCARTESIANPOINT((0.,0.));\n#12=IFCAXIS2PLACEMENT2D(#11,$);\n" );

	return out.add ( lines ).add ( "ENDSEC;\nEND-ISO-10303-21;\n" ).take ( );

}

stock::text tests::ifc_part ( const char* solid, const char* items ) {

	return stock::writer ( ).add ( "#90=IFCSHAPEREPRESENTATION($,'Body','SweptSolid',(" ).add ( solid ).add ( "));\n#91=IFCPRODUCTDEFINITIONSHAPE($,$,(#90));\n#92=IFCBUILDINGELEMENTPROXY('g',$,'Part',$,$,#8,#91,$,$);\n" ).add ( items ).take ( );

}

bool tests::ifc_opens ( check& report, const stock::text& file, models::model& out ) {

	stock::text why;
	bool fine = models::ifc_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), out, why );

	return report.expect ( fine, why.get ( ) );

}

double tests::ifc_volume_of ( check& report, const char* solid, const char* items ) {

	models::model made;

	if ( !ifc_opens ( report, ifc_file ( "$", ifc_part ( solid, items ).get ( ) ), made ) )
		return 0.0;

	report.expect ( step_closed ( made ), stock::writer ( ).add ( solid ).add ( " has no open edges" ).get ( ) );

	return step_volume ( made );

}

void tests::ifc_reads_a_house ( check& report ) {

	stock::writer lines;
	models::model made;

	lines.add ( "#20=IFCSITE('g',$,'Site',$,$,#8,$,$,$,$,$,$,$,$);\n#21=IFCBUILDING('g',$,'Main',$,$,#8,$,$,$,$,$,$);\n#22=IFCCARTESIANPOINT((0.,0.,3000.));\n#23=IFCAXIS2PLACEMENT3D(#22,$,$);\n#24=IFCLOCALPLACEMENT(#8,#23);\n#25=IFCBUILDINGSTOREY('g',$,'First floor',$,$,#24,$,$,$,3000.);\n#26=IFCRELAGGREGATES('g',$,$,$,#9,(#20));\n#27=IFCRELAGGREGATES('g',$,$,$,#20,(#21));\n#28=IFCRELAGGREGATES('g',$,$,$,#21,(#25));\n#29=IFCRELCONTAINEDINSPATIALSTRUCTURE('g',$,$,$,(#40),#25);\n" );
	lines.add ( "#30=IFCRECTANGLEPROFILEDEF(.AREA.,$,#31,4000.,200.);\n#31=IFCAXIS2PLACEMENT2D(#32,$);\n#32=IFCCARTESIANPOINT((2000.,0.));\n#33=IFCEXTRUDEDAREASOLID(#30,#7,#10,2500.);\n#34=IFCSHAPEREPRESENTATION($,'Body','SweptSolid',(#33));\n#35=IFCPOLYLINE((#6,#22));\n#36=IFCSHAPEREPRESENTATION($,'Axis','Curve2D',(#35));\n#37=IFCPRODUCTDEFINITIONSHAPE($,$,(#36,#34));\n#38=IFCLOCALPLACEMENT(#24,#7);\n#40=IFCWALL('g',$,'North wall',$,$,#38,#37,$,$);\n" );
	lines.add ( "#50=IFCCARTESIANPOINT((1000.,-150.,900.));\n#51=IFCAXIS2PLACEMENT3D(#50,$,$);\n#52=IFCLOCALPLACEMENT(#38,#51);\n#53=IFCRECTANGLEPROFILEDEF(.AREA.,$,#54,1000.,300.);\n#54=IFCAXIS2PLACEMENT2D(#55,$);\n#55=IFCCARTESIANPOINT((500.,150.));\n#56=IFCEXTRUDEDAREASOLID(#53,#7,#10,1200.);\n#57=IFCSHAPEREPRESENTATION($,'Body','SweptSolid',(#56));\n#58=IFCPRODUCTDEFINITIONSHAPE($,$,(#57));\n#59=IFCOPENINGELEMENT('g',$,'Window hole',$,$,#52,#58,$,$);\n#60=IFCRELVOIDSELEMENT('g',$,$,$,#40,#59);\n" );
	lines.add ( "#70=IFCCOLOURRGB($,0.8,0.4,0.2);\n#71=IFCSURFACESTYLERENDERING(#70,0.,$,$,$,$,$,$,.NOTDEFINED.);\n#72=IFCSURFACESTYLE('Brick',.BOTH.,(#71));\n#73=IFCSTYLEDITEM($,(#72),$);\n#74=IFCSTYLEDREPRESENTATION($,$,$,(#73));\n#75=IFCMATERIAL('Brick',$,$);\n#76=IFCMATERIALDEFINITIONREPRESENTATION($,$,(#74),#75);\n#77=IFCMATERIALLAYER(#75,200.,$);\n#78=IFCMATERIALLAYERSET((#77),$);\n#79=IFCMATERIALLAYERSETUSAGE(#78,.AXIS2.,.POSITIVE.,0.);\n#80=IFCRELASSOCIATESMATERIAL('g',$,$,$,(#40),#79);\n" );

	if ( !ifc_opens ( report, ifc_file ( ".MILLI.", lines.get ( ) ), made ) )
		return;

	report.close ( step_volume ( made ), 4.0 * 0.2 * 2.5 - 1.0 * 0.2 * 1.2, 1.0e-4, "a wall with a window cut out of it, in cubic meters" );
	report.expect ( stock::abs ( made.low [ 1 ] - 3.0f ) < 1.0e-5f && stock::abs ( made.high [ 1 ] - 5.5f ) < 1.0e-5f && stock::abs ( made.high [ 0 ] - 4.0f ) < 1.0e-5f, "standing on its floor, 3 m up" );
	report.expect ( made.nodes.count ( ) == 5 && made.nodes [ 0 ].name == "House" && made.nodes [ 3 ].name == "First floor" && made.nodes [ 4 ].name == "North wall" && made.nodes [ 4 ].parent == 3, stock::writer ( ).number ( made.nodes.count ( ) ).add ( " nodes: project, site, building, floor and wall" ).get ( ) );
	report.expect ( step_closed ( made ) && made.remark.empty ( ), "with no gaps around the window" );
	report.expect ( made.parts.count ( ) == 1 && stock::abs ( made.parts [ 0 ].color [ 0 ] - 0.8f ) < 0.003f && stock::abs ( made.parts [ 0 ].color [ 2 ] - 0.2f ) < 0.003f, "in the color of the material of its first layer" );

}

void tests::ifc_reads_solids_of_every_kind ( check& report ) {

	double turn = 3.14159265358979;

	report.close ( ifc_volume_of ( report, "#101", "#100=IFCISHAPEPROFILEDEF(.AREA.,$,#12,0.2,0.4,0.02,0.03,$,$,$);\n#101=IFCEXTRUDEDAREASOLID(#100,#7,#10,5.);\n" ), ( 0.2 * 0.03 * 2.0 + 0.34 * 0.02 ) * 5.0, 1.0e-6, "a steel beam" );
	report.close ( ifc_volume_of ( report, "#101", "#100=IFCRECTANGLEHOLLOWPROFILEDEF(.AREA.,$,$,2.,1.,0.1,$,$);\n#101=IFCEXTRUDEDAREASOLID(#100,#7,#10,3.);\n" ), ( 2.0 - 1.8 * 0.8 ) * 3.0, 1.0e-5, "a hollow box" );
	report.close ( ifc_volume_of ( report, "#101", "#100=IFCCIRCLEHOLLOWPROFILEDEF(.AREA.,$,$,1.,0.25);\n#101=IFCEXTRUDEDAREASOLID(#100,#7,#10,2.);\n" ) / ( turn * ( 1.0 - 0.5625 ) * 2.0 ), 1.0, 0.01, "a pipe" );
	report.close ( ifc_volume_of ( report, "#104", "#100=IFCCARTESIANPOINT((3.,0.));\n#101=IFCAXIS2PLACEMENT2D(#100,$);\n#102=IFCRECTANGLEPROFILEDEF(.AREA.,$,#101,1.,2.);\n#103=IFCAXIS1PLACEMENT(#6,#105);\n#105=IFCDIRECTION((0.,1.,0.));\n#104=IFCREVOLVEDAREASOLID(#102,#7,#103,90.);\n" ) / ( turn * 0.5 * 3.0 * 2.0 ), 1.0, 0.004, "a quarter turn of a rectangle, the angle in degrees" );
	report.close ( ifc_volume_of ( report, "#103", "#100=IFCCARTESIANPOINTLIST2D(((0.,0.),(4.,0.),(4.,1.),(2.,3.),(0.,1.)));\n#101=IFCINDEXEDPOLYCURVE(#100,(IFCLINEINDEX((1,2,3)),IFCARCINDEX((3,4,5)),IFCLINEINDEX((5,1))),.F.);\n#102=IFCARBITRARYCLOSEDPROFILEDEF(.AREA.,$,#101);\n#103=IFCEXTRUDEDAREASOLID(#102,#7,#10,1.);\n" ) / ( 4.0 + turn * 2.0 ), 1.0, 0.01, "an arch of lines and an arc" );
	report.close ( ifc_volume_of ( report, "#103", "#100=IFCCARTESIANPOINT((0.,0.,5.));\n#101=IFCPOLYLINE((#6,#100));\n#103=IFCSWEPTDISKSOLID(#101,0.1,$,$,$);\n" ) / ( turn * 0.05 ), 1.0, 0.01, "a rod along a line" );
	report.close ( ifc_volume_of ( report, "#110", "#100=IFCCIRCLE(#12,1.);\n#101=IFCTRIMMEDCURVE(#100,(IFCPARAMETERVALUE(0.)),(IFCPARAMETERVALUE(180.)),.T.,.PARAMETER.);\n#102=IFCCARTESIANPOINT((-1.,0.));\n#103=IFCCARTESIANPOINT((1.,0.));\n#104=IFCPOLYLINE((#102,#103));\n#105=IFCCOMPOSITECURVESEGMENT(.CONTINUOUS.,.T.,#101);\n#106=IFCCOMPOSITECURVESEGMENT(.CONTINUOUS.,.T.,#104);\n#107=IFCCOMPOSITECURVE((#105,#106),.F.);\n#108=IFCARBITRARYCLOSEDPROFILEDEF(.AREA.,$,#107);\n#110=IFCEXTRUDEDAREASOLID(#108,#7,#10,2.);\n" ) / turn, 1.0, 0.01, "half a disk from a trimmed circle and a line" );

}

void tests::ifc_cuts_solids ( check& report ) {

	const char* cube = "#100=IFCCARTESIANPOINT((1.,1.));\n#101=IFCAXIS2PLACEMENT2D(#100,$);\n#102=IFCRECTANGLEPROFILEDEF(.AREA.,$,#101,2.,2.);\n#103=IFCEXTRUDEDAREASOLID(#102,#7,#10,2.);\n#104=IFCCARTESIANPOINT((0.,0.,1.));\n#105=IFCAXIS2PLACEMENT3D(#104,$,$);\n#106=IFCPLANE(#105);\n";
	stock::writer above;
	stock::writer below;
	stock::writer post;
	stock::writer shared;

	above.add ( cube ).add ( "#107=IFCHALFSPACESOLID(#106,.F.);\n#108=IFCBOOLEANCLIPPINGRESULT(.DIFFERENCE.,#103,#107);\n" );
	below.add ( cube ).add ( "#120=IFCCARTESIANPOINT((0.,0.,0.5));\n#121=IFCAXIS2PLACEMENT3D(#120,$,$);\n#122=IFCPLANE(#121);\n#107=IFCHALFSPACESOLID(#122,.T.);\n#108=IFCBOOLEANCLIPPINGRESULT(.DIFFERENCE.,#103,#107);\n" );
	post.add ( cube ).add ( "#120=IFCCARTESIANPOINT((0.,0.));\n#121=IFCCARTESIANPOINT((1.,0.));\n#122=IFCCARTESIANPOINT((1.,1.));\n#123=IFCCARTESIANPOINT((0.,1.));\n#124=IFCPOLYLINE((#120,#121,#122,#123,#120));\n#107=IFCPOLYGONALBOUNDEDHALFSPACE(#106,.F.,#7,#124);\n#108=IFCBOOLEANCLIPPINGRESULT(.DIFFERENCE.,#103,#107);\n" );
	shared.add ( cube ).add ( "#107=IFCBLOCK(#105,1.,3.,3.);\n#108=IFCBOOLEANRESULT(.INTERSECTION.,#103,#107);\n" );
	report.close ( ifc_volume_of ( report, "#108", above.get ( ) ), 4.0, 1.0e-4, "a half space takes the side above its plane" );
	report.close ( ifc_volume_of ( report, "#108", below.get ( ) ), 6.0, 1.0e-4, "or the side below it" );
	report.close ( ifc_volume_of ( report, "#108", post.get ( ) ), 7.0, 1.0e-4, "and only inside its outline when it has one" );
	report.close ( ifc_volume_of ( report, "#108", shared.get ( ) ), 2.0, 1.0e-4, "an intersection keeps what both hold" );

}

void tests::ifc_reads_triangles_and_copies ( check& report ) {

	models::model made;
	stock::writer lines;

	lines.add ( "#100=IFCCARTESIANPOINTLIST3D(((0.,0.,0.),(1.,0.,0.),(0.,1.,0.),(0.,0.,1.)));\n#101=IFCTRIANGULATEDFACESET(#100,$,.T.,((1,3,2),(1,2,4),(2,3,4),(1,4,3)),$);\n#102=IFCSHAPEREPRESENTATION($,'Body','Tessellation',(#101));\n#103=IFCREPRESENTATIONMAP(#7,#102);\n#104=IFCCARTESIANPOINT((5.,0.,0.));\n#105=IFCCARTESIANTRANSFORMATIONOPERATOR3D($,$,#104,2.,$);\n#106=IFCMAPPEDITEM(#103,#105);\n#107=IFCCARTESIANTRANSFORMATIONOPERATOR3D($,$,#6,1.,$);\n#108=IFCMAPPEDITEM(#103,#107);\n" );
	lines.add ( "#110=IFCINDEXEDPOLYGONALFACE((1,3,2));\n#111=IFCINDEXEDPOLYGONALFACE((1,2,4));\n#112=IFCINDEXEDPOLYGONALFACE((2,3,4));\n#113=IFCINDEXEDPOLYGONALFACE((1,4,3));\n#114=IFCPOLYGONALFACESET(#100,.T.,(#110,#111,#112,#113),$);\n" );

	if ( !ifc_opens ( report, ifc_file ( "$", ifc_part ( "#106,#108", lines.get ( ) ).get ( ) ), made ) )
		return;

	report.close ( step_volume ( made ), 9.0 / 6.0, 1.0e-5, "a shape placed twice, once at twice its size" );
	report.expect ( stock::abs ( made.high [ 0 ] - 7.0f ) < 1.0e-5f && step_closed ( made ), "where each copy says" );
	report.close ( ifc_volume_of ( report, "#114", lines.get ( ) ), 1.0 / 6.0, 1.0e-6, "the same shape as polygons" );
	lines.add ( "#130=IFCCARTESIANPOINTLIST3D(((0.,0.,0.),(1.,0.,0.),(0.,1.,0.),(0.,0.,1.),(0.5,0.,0.)));\n#131=IFCTRIANGULATEDFACESET(#130,$,.T.,((1,3,5),(5,3,2),(1,5,2),(1,2,4),(2,3,4),(1,4,3)),$);\n" );
	report.close ( ifc_volume_of ( report, "#131", lines.get ( ) ), 1.0 / 6.0, 1.0e-6, "and with a triangle of no area where two edges meet a longer one" );
	lines.add ( "#140=IFCTRIANGULATEDFACESET(#100,$,.T.,((1,3,2),(1,2,4)),$);\n#141=IFCTRIANGULATEDFACESET(#100,$,.T.,((2,3,4),(1,4,3)),$);\n" );
	lines.add ( "#150=IFCCARTESIANPOINT((1.,0.,0.));\n#151=IFCCARTESIANPOINT((0.,1.,0.));\n#152=IFCCARTESIANPOINT((0.,0.,1.));\n#153=IFCCARTESIANPOINT((0.5,0.,0.));\n#154=IFCPOLYLOOP((#6,#151,#153));\n#155=IFCPOLYLOOP((#153,#151,#150));\n#156=IFCPOLYLOOP((#6,#153,#150));\n#157=IFCPOLYLOOP((#6,#150,#152));\n#158=IFCPOLYLOOP((#150,#151,#152));\n#159=IFCPOLYLOOP((#6,#152,#151));\n" );

	for ( int32_t i = 0; i < 6; i++ )
		lines.add ( "#" ).number ( 160 + i ).add ( "=IFCFACEOUTERBOUND(#" ).number ( 154 + i ).add ( ",.T.);\n#" ).number ( 170 + i ).add ( "=IFCFACE((#" ).number ( 160 + i ).add ( "));\n" );

	lines.add ( "#180=IFCCLOSEDSHELL((#170,#171,#172,#173,#174,#175));\n#181=IFCFACETEDBREP(#180);\n" );
	report.expect ( ifc_opens ( report, ifc_file ( "$", ifc_part ( "#181", lines.get ( ) ).get ( ) ), made ) && step_closed ( made ) && made.remark.empty ( ), "a face with no area is not missed" );
	report.expect ( ifc_opens ( report, ifc_file ( "$", ifc_part ( "#140,#141", lines.get ( ) ).get ( ) ), made ) && made.remark.empty ( ), "two halves that close each other are no open sheets" );
	report.expect ( ifc_opens ( report, ifc_file ( "$", ifc_part ( "#140", lines.get ( ) ).get ( ) ), made ) && made.remark == "1 open sheet, which has no volume of its own", "but one half alone is" );

}

void tests::ifc_colors_single_triangles ( check& report ) {

	const char* names [ 3 ] = { "#101", "#114", "#120" };
	int32_t wanted [ 3 ] = { 3, 3, 1 };
	stock::writer lines;

	lines.add ( "#100=IFCCARTESIANPOINTLIST3D(((0.,0.,0.),(1.,0.,0.),(0.,1.,0.),(0.,0.,1.)));\n#101=IFCTRIANGULATEDFACESET(#100,$,.T.,((1,3,2),(1,2,4),(2,3,4),(1,4,3)),$);\n" );
	lines.add ( "#110=IFCINDEXEDPOLYGONALFACE((1,3,2));\n#111=IFCINDEXEDPOLYGONALFACE((1,2,4));\n#112=IFCINDEXEDPOLYGONALFACE((2,3,4));\n#113=IFCINDEXEDPOLYGONALFACE((1,4,3));\n#114=IFCPOLYGONALFACESET(#100,.T.,(#110,#111,#112,#113),$);\n" );
	lines.add ( "#115=IFCCOLOURRGBLIST(((1.,0.,0.),(0.,1.,0.)));\n#116=IFCINDEXEDCOLOURMAP(#101,0.5,#115,(1,2,1));\n#117=IFCINDEXEDCOLOURMAP(#114,$,#115,(2,1,1,9));\n#120=IFCTRIANGULATEDFACESET(#100,$,.T.,((1,3,2),(1,2,4),(2,3,4),(1,4,3)),$);\n" );

	for ( int32_t i = 0; i < 3; i++ ) {

		models::model made;
		int32_t red = 0;
		int32_t whole = 0;

		if ( !ifc_opens ( report, ifc_file ( "$", ifc_part ( names [ i ], lines.get ( ) ).get ( ) ), made ) )
			continue;

		report.expect ( made.parts.count ( ) == wanted [ i ], "each color of a triangle set is a part of its own" );

		for ( const models::model_part& part : made.parts ) {

			const float* color = part.color;

			whole += part.index_count;

			if ( color [ 0 ] == 1.0f && color [ 1 ] == 0.0f )
				red += color [ 3 ] == ( i == 0 ? stock::round ( 127.5f ) / 255.0f : 1.0f ) ? part.index_count : 0;

		}

		report.expect ( whole == 12 && red == ( i < 2 ? 6 : 0 ), "two of the four triangles are red, and none is lost" );

	}

}

void tests::ifc_refuses_files_with_nothing_to_show ( check& report ) {

	models::model made;
	stock::text why;
	stock::text file = ifc_file ( "$", "" );

	report.expect ( !models::ifc_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), made, why ) && why == "it holds no building parts with a shape", why.get ( ) );
	file = ifc_file ( "$", "#20=IFCRELAGGREGATES('g',$,$,$,#9,(#9,#21));\n#21=IFCSITE('g',$,'Loop',$,$,#22,$,$,$,$,$,$,$,$);\n#22=IFCLOCALPLACEMENT(#22,#7);\n" );
	report.expect ( !models::ifc_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), made, why ), "parts and places that hold themselves end" );

}

void tests::ifc_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 92 );
	stock::text file = ifc_file ( "$", ifc_part ( "#108,#113", "#100=IFCRECTANGLEPROFILEDEF(.AREA.,$,#12,2.,2.);\n#103=IFCEXTRUDEDAREASOLID(#100,#7,#10,2.);\n#104=IFCCARTESIANPOINT((0.,0.,1.));\n#105=IFCAXIS2PLACEMENT3D(#104,$,$);\n#107=IFCBLOCK(#105,1.,3.,3.);\n#108=IFCBOOLEANRESULT(.DIFFERENCE.,#103,#107);\n#110=IFCCIRCLEHOLLOWPROFILEDEF(.AREA.,$,$,1.,0.25);\n#111=IFCAXIS1PLACEMENT(#104,#10);\n#113=IFCREVOLVEDAREASOLID(#110,#7,#111,90.);\n" ).get ( ) );
	int32_t opened = 0;
	bool sane = true;

	for ( int32_t round = 0; round < IFC_ROUNDS; round++ ) {

		stock::list < uint8_t > broken;
		models::model shape;
		stock::text why;

		broken.add ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) );

		for ( int32_t i = 0; i < 1 + round % 6; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( round % 3 ? stock::random_range ( random, '#', '9' ) : stock::random_range ( random, 0, 255 ) );

		if ( models::ifc_read ( broken.data ( ), broken.count ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < IFC_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( IFC_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::ifc_tests ( suite& into ) {

	into.add ( "ifc_reads_a_house", ifc_reads_a_house );
	into.add ( "ifc_reads_solids_of_every_kind", ifc_reads_solids_of_every_kind );
	into.add ( "ifc_cuts_solids", ifc_cuts_solids );
	into.add ( "ifc_reads_triangles_and_copies", ifc_reads_triangles_and_copies );
	into.add ( "ifc_colors_single_triangles", ifc_colors_single_triangles );
	into.add ( "ifc_refuses_files_with_nothing_to_show", ifc_refuses_files_with_nothing_to_show );
	into.add ( "ifc_survives_damage", ifc_survives_damage );

}