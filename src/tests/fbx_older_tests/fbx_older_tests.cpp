#include "tests/fbx_older_tests/fbx_older_tests.h"
#include "tests/fbx_tests/fbx_tests.h"
#include "models/fbx/ascii/ascii.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/older/older.h"
#include "models/fbx/reading/reading.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

int32_t tests::fbx_older_thing ( fbx_out& tree, const char* type, const char* name, const char* family, const char* kind ) {

	int32_t made = fbx_out_add ( tree, tree.objects, type );

	fbx_out_named ( tree, made, name, family );
	fbx_out_text ( tree, made, kind );

	return made;

}

void tests::fbx_older_value ( fbx_out& tree, int32_t parent, const char* name, const char* type, const double* values, int32_t count ) {

	int32_t made = fbx_out_add ( tree, parent, "Property" );

	fbx_out_text ( tree, made, name );
	fbx_out_text ( tree, made, type );
	fbx_out_text ( tree, made, "A+" );

	for ( int32_t i = 0; i < count; i++ )
		fbx_out_real ( tree, made, values [ i ] );

}

void tests::fbx_older_reals ( fbx_out& tree, int32_t parent, const char* name, const double* values, int32_t count ) {

	int32_t made = fbx_out_add ( tree, parent, name );

	for ( int32_t i = 0; i < count; i++ )
		fbx_out_real ( tree, made, values [ i ] );

}

void tests::fbx_older_wholes ( fbx_out& tree, int32_t parent, const char* name, const int64_t* values, int32_t count ) {

	int32_t made = fbx_out_add ( tree, parent, name );

	for ( int32_t i = 0; i < count; i++ )
		fbx_out_whole ( tree, made, values [ i ], 'L' );

}

void tests::fbx_older_join ( fbx_out& tree, const char* child, const char* child_family, const char* parent, const char* parent_family ) {

	int32_t made = fbx_out_add ( tree, tree.links, "Connect" );

	fbx_out_text ( tree, made, "OO" );
	fbx_out_named ( tree, made, child, child_family );
	fbx_out_named ( tree, made, parent, parent_family );

}

void tests::fbx_older_line ( fbx_out& tree, int32_t channel, const char* axis, double from, double to ) {

	int32_t held = channel;

	if ( axis ) {

		held = fbx_out_add ( tree, channel, "Channel" );
		fbx_out_text ( tree, held, axis );

	}

	fbx_out_real ( tree, fbx_out_add ( tree, held, "Default" ), from );
	fbx_out_leaf_whole ( tree, held, "KeyVer", 4005 );
	fbx_out_leaf_whole ( tree, held, "KeyCount", 2 );

	int32_t keys = fbx_out_add ( tree, held, "Key" );

	fbx_out_whole ( tree, keys, 0, 'L' );
	fbx_out_real ( tree, keys, from );
	fbx_out_whole ( tree, keys, 'L', 'K' );
	fbx_out_whole ( tree, keys, FBX_OLDER_TESTS_SECOND, 'L' );
	fbx_out_real ( tree, keys, to );
	fbx_out_whole ( tree, keys, 'L', 'K' );

}

int32_t tests::fbx_older_plate ( fbx_out& tree, const char* name ) {

	const double points [ 18 ] = { 0.0, 0.0, 0.0, 20.0, 0.0, 0.0, 0.0, 50.0, 0.0, 20.0, 50.0, 0.0, 0.0, 100.0, 0.0, 20.0, 100.0, 0.0 };
	const int64_t corners [ 8 ] = { 0, 1, 3, -3, 2, 3, 5, -5 };
	const double normals [ 18 ] = { 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0 };
	const double still [ 3 ] = { 0.0, 0.0, 0.0 };
	const int64_t slot [ 1 ] = { 0 };
	int32_t made = fbx_older_thing ( tree, "Model", name, "Model", "Mesh" );

	fbx_older_value ( tree, fbx_out_add ( tree, made, "Properties60" ), "Lcl Translation", "Lcl Translation", still, 3 );
	fbx_older_reals ( tree, made, "Vertices", points, 18 );
	fbx_older_wholes ( tree, made, "PolygonVertexIndex", corners, 8 );

	int32_t layer = fbx_out_leaf_whole ( tree, made, "LayerElementNormal", 0 );

	fbx_out_leaf_text ( tree, layer, "MappingInformationType", "ByVertice" );
	fbx_out_leaf_text ( tree, layer, "ReferenceInformationType", "Direct" );
	fbx_older_reals ( tree, layer, "Normals", normals, 18 );
	layer = fbx_out_leaf_whole ( tree, made, "LayerElementMaterial", 0 );
	fbx_out_leaf_text ( tree, layer, "MappingInformationType", "AllSame" );
	fbx_out_leaf_text ( tree, layer, "ReferenceInformationType", "IndexToDirect" );
	fbx_older_wholes ( tree, layer, "Materials", slot, 1 );
	fbx_older_join ( tree, name, "Model", "Scene", "Model" );
	fbx_older_join ( tree, "cloth", "Material", name, "Model" );

	return made;

}

void tests::fbx_older_leg_tree ( fbx_out& tree ) {

	const double knee_at [ 3 ] = { 0.0, 50.0, 0.0 };
	const double still [ 3 ] = { 0.0, 0.0, 0.0 };
	const double red [ 3 ] = { 0.75, 0.25, 0.5 };
	const double field [ 1 ] = { 40.0 };
	const double sun [ 1 ] = { 1.0 };
	const double half [ 1 ] = { 50.0 };
	const int64_t bulged [ 2 ] = { 1, 3 };
	const double bulge [ 6 ] = { 10.0, 0.0, 0.0, 30.0, 0.0, 0.0 };
	const int64_t upper [ 4 ] = { 0, 1, 2, 3 };
	const int64_t lower [ 4 ] = { 2, 3, 4, 5 };
	const double upper_weights [ 4 ] = { 1.0, 1.0, 0.5, 0.5 };
	const double lower_weights [ 4 ] = { 0.5, 0.5, 1.0, 1.0 };
	const int64_t span [ 2 ] = { 0, FBX_OLDER_TESTS_SECOND };
	const char* const bones [ 2 ] = { "hip", "knee" };
	const char* const clusters [ 2 ] = { "hip part", "knee part" };
	const char* const pictures [ 2 ] = { "stripes", "dots" };
	const char* const plates [ 2 ] = { "leg", "flag" };

	fbx_out_start ( tree, 6100 );
	tree.nodes [ tree.templates ].children.clear ( );
	fbx_older_value ( tree, fbx_out_add ( tree, fbx_out_leaf_text ( tree, tree.objects, "GlobalSettings", "GlobalSettings" ), "Properties60" ), "UpAxis", "int", sun, 1 );
	fbx_out_leaf_text ( tree, fbx_out_add ( tree, fbx_out_add ( tree, 0, "Version5" ), "Settings" ), "FrameRate", "25" );

	int32_t leg = fbx_older_plate ( tree, plates [ 0 ] );
	int32_t shape = fbx_out_leaf_text ( tree, leg, "Shape", "bulge" );

	fbx_older_wholes ( tree, shape, "Indexes", bulged, 2 );
	fbx_older_reals ( tree, shape, "Vertices", bulge, 6 );
	fbx_older_value ( tree, tree.nodes [ leg ].children [ 0 ], "bulge", "Shape", half, 1 );
	fbx_older_plate ( tree, plates [ 1 ] );
	fbx_older_value ( tree, fbx_out_add ( tree, fbx_older_thing ( tree, "Material", "cloth", "Material", "" ), "Properties60" ), "DiffuseColor", "ColorRGB", red, 3 );

	for ( int32_t k = 0; k < 2; k++ ) {

		stock::list < uint8_t > bytes;

		for ( int32_t i = 0; i < 40; i++ )
			bytes.push ( static_cast < uint8_t > ( i * 3 + k ) );

		fbx_older_thing ( tree, "Texture", pictures [ k ], "Texture", "TextureVideoClip" );
		fbx_out_raw ( tree, fbx_out_add ( tree, fbx_older_thing ( tree, "Video", pictures [ k ], "Video", "Clip" ), "Content" ), bytes );
		fbx_older_join ( tree, pictures [ k ], "Video", pictures [ k ], "Texture" );
		fbx_older_join ( tree, pictures [ k ], "Texture", plates [ k ], "Model" );

	}

	for ( int32_t k = 0; k < 2; k++ )
		fbx_older_value ( tree, fbx_out_add ( tree, fbx_older_thing ( tree, "Model", bones [ k ], "Model", "Limb" ), "Properties60" ), "Lcl Translation", "Lcl Translation", k == 0 ? still : knee_at, 3 );

	fbx_older_join ( tree, bones [ 0 ], "Model", "Scene", "Model" );
	fbx_older_join ( tree, bones [ 1 ], "Model", bones [ 0 ], "Model" );
	fbx_older_thing ( tree, "Deformer", "leg skin", "Deformer", "Skin" );
	fbx_older_join ( tree, "leg skin", "Deformer", "leg", "Model" );

	for ( int32_t k = 0; k < 2; k++ ) {

		double placed [ 16 ] = { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, k * -50.0, 0.0, 1.0 };
		int32_t held = fbx_older_thing ( tree, "Deformer", clusters [ k ], "SubDeformer", "Cluster" );

		fbx_older_wholes ( tree, held, "Indexes", k == 0 ? upper : lower, 4 );
		fbx_older_reals ( tree, held, "Weights", k == 0 ? upper_weights : lower_weights, 4 );
		fbx_older_reals ( tree, held, "Transform", placed, 16 );
		placed [ 13 ] = k * 50.0;
		fbx_older_reals ( tree, held, "TransformLink", placed, 16 );
		fbx_older_join ( tree, clusters [ k ], "SubDeformer", "leg skin", "Deformer" );
		fbx_older_join ( tree, bones [ k ], "Model", clusters [ k ], "SubDeformer" );

	}

	fbx_older_value ( tree, fbx_out_add ( tree, fbx_older_thing ( tree, "Model", "eye", "Model", "Camera" ), "Properties60" ), "FieldOfView", "FieldOfView", field, 1 );
	fbx_older_value ( tree, fbx_out_add ( tree, fbx_older_thing ( tree, "Model", "Producer Front", "Model", "Camera" ), "Properties60" ), "FieldOfView", "FieldOfView", field, 1 );
	fbx_older_value ( tree, fbx_out_add ( tree, fbx_older_thing ( tree, "Model", "sun", "Model", "Light" ), "Properties60" ), "LightType", "enum", sun, 1 );
	fbx_older_join ( tree, "eye", "Model", "Scene", "Model" );
	fbx_older_join ( tree, "sun", "Model", "Scene", "Model" );

	int32_t takes = fbx_out_add ( tree, 0, "Takes" );
	int32_t kick = fbx_out_leaf_text ( tree, takes, "Take", "Kick" );

	fbx_out_leaf_text ( tree, takes, "Current", "Kick" );
	fbx_older_wholes ( tree, kick, "LocalTime", span, 2 );

	int32_t moved = fbx_out_add ( tree, kick, "Model" );

	fbx_out_named ( tree, moved, "knee", "Model" );

	int32_t turned = fbx_out_leaf_text ( tree, fbx_out_leaf_text ( tree, moved, "Channel", "Transform" ), "Channel", "R" );

	fbx_older_line ( tree, turned, "Z", 0.0, 90.0 );
	moved = fbx_out_add ( tree, kick, "Model" );
	fbx_out_named ( tree, moved, "leg", "Model" );
	fbx_older_line ( tree, fbx_out_leaf_text ( tree, moved, "Channel", "bulge" ), nullptr, 0.0, 100.0 );
	fbx_older_wholes ( tree, fbx_out_leaf_text ( tree, takes, "Take", "Nothing moves" ), "LocalTime", span, 2 );

}

void tests::fbx_older_text_reads_with_its_take ( check& report ) {

	const char* file =
		"; FBX 6.1.0 project file\n"
		"FBXHeaderExtension:  {\n\tFBXHeaderVersion: 1003\n\tFBXVersion: 6100\n}\n"
		"Objects:  {\n"
		"\tModel: \"Model::tile\", \"Mesh\" {\n"
		"\t\tVersion: 232\n"
		"\t\tProperties60:  {\n\t\t\tProperty: \"Lcl Translation\", \"Lcl Translation\", \"A+\",100,0,0\n\t\t}\n"
		"\t\tShading: Y\n\t\tCulling: \"CullingOff\"\n"
		"\t\tVertices: 0,0,0,100,0,0,100,100,0,\n\t\t0,100,0\n"
		"\t\tPolygonVertexIndex: 0,1,2,-4\n"
		"\t\tLayerElementUV: 0 {\n\t\t\tMappingInformationType: \"ByPolygonVertex\"\n\t\t\tReferenceInformationType: \"IndexToDirect\"\n\t\t\tUV: 0,0,1,0,1,1,0,1\n\t\t\tUVIndex: 0,1,2,3\n\t\t}\n"
		"\t}\n"
		"\tMaterial: \"Material::red\", \"\" {\n\t\tProperties60:  {\n\t\t\tProperty: \"DiffuseColor\", \"ColorRGB\", \"\",0.8,0.1,0.2\n\t\t\tProperty: \"Opacity\", \"double\", \"\",0.5\n\t\t}\n\t}\n"
		"}\n"
		"Connections:  {\n\tConnect: \"OO\", \"Model::tile\", \"Model::Scene\"\n\tConnect: \"OO\", \"Material::red\", \"Model::tile\"\n}\n"
		"Takes:  {\n\tCurrent: \"Slide\"\n\tTake: \"Slide\" {\n\t\tLocalTime: 0,46186158000\n\t\tReferenceTime: 0,46186158000\n"
		"\t\tModel: \"Model::tile\" {\n\t\t\tVersion: 1.1\n\t\t\tChannel: \"Transform\" {\n"
		"\t\t\t\tChannel: \"T\" {\n"
		"\t\t\t\t\tChannel: \"X\" {\n\t\t\t\t\t\tDefault: 100\n\t\t\t\t\t\tKeyVer: 4005\n\t\t\t\t\t\tKeyCount: 2\n\t\t\t\t\t\tKey: \n\t\t\t\t\t\t\t0,100,L,\n\t\t\t\t\t\t\t46186158000,300,L\n\t\t\t\t\t\tColor: 1,0,0\n\t\t\t\t\t}\n"
		"\t\t\t\t\tChannel: \"Y\" {\n\t\t\t\t\t\tDefault: 1\n\t\t\t\t\t\tKeyVer: 4005\n\t\t\t\t\t\tKeyCount: 2\n\t\t\t\t\t\tKey: 0,1,U,s,2,3,n,46186158000,3,U,s,0,0,n\n\t\t\t\t\t}\n"
		"\t\t\t\t\tChannel: \"Z\" {\n\t\t\t\t\t\tDefault: 7\n\t\t\t\t\t}\n\t\t\t\t\tLayerType: 1\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n";
	models::model shape;
	stock::text why;
	float moved [ 4 ] = { };

	bool read = models::fbx_read ( reinterpret_cast < const uint8_t* > ( file ), stock::length ( file ), stock::text ( ), shape, why );

	if ( !report.expect ( read, why.empty ( ) ? "a text file is read" : why.get ( ) ) )
		return;

	report.expect ( shape.nodes.count ( ) == 1 && shape.nodes [ 0 ].name == "tile" && shape.vertices.count ( ) == 4 && shape.indices.count ( ) == 6 && fbx_vertex_at ( shape, 2.0f, 1.0f, 0.0f, 0 ) >= 0, "a mesh kept inside its model is read, with its points in centimeters" );

	int32_t far = fbx_vertex_at ( shape, 2.0f, 1.0f, 0.0f, 0 );

	report.expect ( far >= 0 && stock::abs ( shape.vertices [ far ].uv [ 0 ] - 1.0f ) < 0.0001f, "its texture places follow their indexes" );
	report.expect ( shape.parts.count ( ) == 1 && shape.parts [ 0 ].material == "red" && stock::abs ( shape.parts [ 0 ].color [ 0 ] - 0.8f ) < 0.0001f && stock::abs ( shape.parts [ 0 ].color [ 3 ] - 0.5f ) < 0.0001f, "its material comes with its color and see-through part" );

	if ( !report.expect ( shape.clips.count ( ) == 1 && shape.clips [ 0 ].name == "Slide" && stock::abs ( shape.clips [ 0 ].length - 1.0f ) < 0.0001f && shape.clips [ 0 ].channels.count ( ) == 1, "its take is a clip as long as the take says" ) )
		return;

	models::model_sample ( shape.clips [ 0 ].channels [ 0 ], 0.5f, moved );
	report.expect ( stock::abs ( moved [ 0 ] - 2.0f ) < 0.001f && stock::abs ( moved [ 1 ] - 0.01875f ) < 0.0001f && stock::abs ( moved [ 2 ] - 0.07f ) < 0.0001f, "halfway, a straight line, a curve with its two slopes and a still axis are each where they should be" );

}

void tests::fbx_older_keys_of_every_kind_are_read ( check& report ) {

	const char* file =
		"FBXHeaderExtension: {\nFBXVersion: 6100\n}\n"
		"Key: 0,1,C,n,10,2,C,s,20,3,U,s,4,5,n,30,4,U,b,6,7,a,0.5,0.25,40,5,U,s,8,9,r,0.5,50,6,U,s,1,2,l,0.25,60,7,U,a,n,70,9,U,t,0,0,0,n,80,8,L\n";
	const int64_t flags [ 9 ] = { FBX_KEY_CONSTANT | FBX_KEY_NEXT, FBX_KEY_CONSTANT, FBX_KEY_CUBIC, FBX_KEY_CUBIC, FBX_KEY_CUBIC, FBX_KEY_CUBIC, FBX_KEY_CUBIC, FBX_KEY_CUBIC, FBX_KEY_LINEAR };
	models::fbx_document document;
	models::fbx_older_run run;
	models::fbx_older_keys keys;
	stock::text why;
	bool same = true;

	if ( !report.expect ( models::fbx_ascii_read ( file, stock::length ( file ), document, why ), why.get ( ) ) )
		return;

	run.in = &document;
	models::fbx_older_keys_read ( run, models::fbx_child ( document, 0, "Key" ), keys );

	for ( int32_t i = 0; i < 9 && keys.times.count ( ) == 9; i++ )
		same = same && keys.times [ i ] == i * 10 && keys.flags [ i ] == flags [ i ];

	report.expect ( keys.times.count ( ) == 9 && same, "every key is found whatever its slopes and weights take, held, straight or curved" );
	report.expect ( keys.slopes [ 8 ] == 4.0 && keys.slopes [ 9 ] == 5.0 && keys.slopes [ 12 ] == 6.0 && keys.slopes [ 13 ] == 7.0 && keys.slopes [ 16 ] == 8.0, "a key's own slopes are kept, weighted or not" );

	double seconds = static_cast < double > ( FBX_OLDER_TESTS_SECOND );

	report.expect ( stock::abs ( keys.slopes [ 24 ] / ( 3.0 * seconds / 20.0 ) - 1.0 ) < 1.0e-9 && keys.slopes [ 21 ] == keys.slopes [ 24 ] && stock::abs ( keys.slopes [ 28 ] / ( seconds / 20.0 ) - 1.0 ) < 1.0e-9, "a smooth key slopes along the line between its neighbors, on both sides" );

}

void tests::fbx_older_rig_reads_in_both_forms ( check& report ) {

	fbx_out tree;
	models::model shape;
	models::model text;
	stock::text why;

	fbx_older_leg_tree ( tree );

	if ( !report.expect ( fbx_tree_read ( tree, 6100, false, stock::text ( ), shape, why ), why.get ( ) ) )
		return;

	report.expect ( fbx_tree_read ( tree, 6100, true, stock::text ( ), text, why ) && fbx_same_models ( shape, text ), "binary and text say the same" );
	report.expect ( shape.nodes.count ( ) == 6 && shape.cameras.count ( ) == 1 && shape.lamps.count ( ) == 1 && shape.lamps [ 0 ].kind == models::lamp_kind::SUN && shape.nodes [ shape.cameras [ 0 ].node ].name == "eye", "the camera and light of the file come along, and the program's own views do not" );

	int32_t leg = fbx_part_of ( shape, "leg" );
	int32_t flag = fbx_part_of ( shape, "flag" );

	if ( !report.expect ( leg >= 0 && flag >= 0 && shape.images.count ( ) == 2, "two plates share a material and have a picture each" ) )
		return;

	report.expect ( shape.parts [ leg ].material == "cloth" && shape.parts [ flag ].material == "cloth" && shape.parts [ leg ].image >= 0 && shape.parts [ flag ].image >= 0 && shape.parts [ leg ].image != shape.parts [ flag ].image, "each plate keeps its own picture on the shared material" );

	if ( !report.expect ( shape.clips.count ( ) == 1 && shape.clips [ 0 ].name == "Kick" && shape.skins.count ( ) == 1 && shape.morphs.count ( ) == 1, "the take that moves something is the only clip" ) )
		return;

	int32_t foot = fbx_vertex_at ( shape, 0.0f, 1.0f, 0.0f, 0 );
	stock::list < float > weights;
	float posed [ 3 ] = { };

	while ( foot >= 0 && shape.binds [ foot ].skin < 0 )
		foot = fbx_vertex_at ( shape, 0.0f, 1.0f, 0.0f, foot + 1 );

	if ( !report.expect ( foot >= 0, "the end of the leg is found" ) )
		return;

	fbx_pose_vertex ( shape, 0, 1.0f, foot, posed );
	report.expect ( fbx_near ( posed, -0.5f, 0.5f, 0.0f ), "a quarter turn of the knee swings the end of the leg round it" );
	models::model_weights ( shape.nodes, nullptr, 0.0f, weights );
	report.expect ( weights.count ( ) == 1 && stock::abs ( weights [ 0 ] - 0.5f ) < 0.0001f, "the blend shape rests as its property says" );
	models::model_weights ( shape.nodes, &shape.clips [ 0 ], 0.25f, weights );
	report.expect ( stock::abs ( weights [ 0 ] - 0.25f ) < 0.0001f, "and follows the take" );

}

void tests::fbx_older_surface_tree ( fbx_out& tree, bool ball, bool flipped ) {

	const double half = 0.70710678118654752;
	const double ring [ 9 ] [ 3 ] = { { 1.0, 0.0, 1.0 }, { 1.0, 1.0, half }, { 0.0, 1.0, 1.0 }, { -1.0, 1.0, half }, { -1.0, 0.0, 1.0 }, { -1.0, -1.0, half }, { 0.0, -1.0, 1.0 }, { 1.0, -1.0, half }, { 1.0, 0.0, 1.0 } };
	const double arc [ 5 ] [ 3 ] = { { 0.0, -1.0, 1.0 }, { 1.0, -1.0, half }, { 1.0, 0.0, 1.0 }, { 1.0, 1.0, half }, { 0.0, 1.0, 1.0 } };
	const double wall [ 2 ] [ 3 ] = { { 1.0, 0.0, 1.0 }, { 1.0, 2.0, 1.0 } };
	const double round_knots [ 12 ] = { 0.0, 0.0, 0.0, 1.0, 1.0, 2.0, 2.0, 3.0, 3.0, 4.0, 4.0, 4.0 };
	const double arc_knots [ 8 ] = { 0.0, 0.0, 0.0, 1.0, 1.0, 2.0, 2.0, 2.0 };
	const double wall_knots [ 4 ] = { 0.0, 0.0, 1.0, 1.0 };
	const double ( *side ) [ 3 ] = ball ? arc : wall;
	int32_t rows = ball ? 5 : 2;
	stock::list < double > points;
	const int64_t orders [ 2 ] = { 3, ball ? 3 : 2 };
	const int64_t sizes [ 2 ] = { 9, rows };
	const int64_t steps [ 2 ] = { 6, 5 };

	for ( int32_t y = 0; y < rows; y++ ) {

		for ( const double* one : ring ) {

			points.push ( one [ 0 ] * side [ y ] [ 0 ] * 100.0 );
			points.push ( side [ y ] [ 1 ] * 100.0 );
			points.push ( one [ 1 ] * side [ y ] [ 0 ] * -100.0 );
			points.push ( one [ 2 ] * side [ y ] [ 2 ] );

		}

	}

	fbx_out_start ( tree, 7400 );

	int32_t made = fbx_out_object ( tree, "Geometry", 10, "skin", "Geometry", "NurbsSurface" );

	fbx_older_wholes ( tree, made, "NurbsSurfaceOrder", orders, 2 );
	fbx_older_wholes ( tree, made, "Dimensions", sizes, 2 );
	fbx_older_wholes ( tree, made, "Step", steps, 2 );
	fbx_out_leaf_reals ( tree, made, "Points", points.data ( ), points.count ( ) );
	fbx_out_leaf_reals ( tree, made, "KnotVectorU", round_knots, 12 );
	fbx_out_leaf_reals ( tree, made, "KnotVectorV", ball ? arc_knots : wall_knots, ball ? 8 : 4 );
	fbx_out_leaf_whole ( tree, made, "FlipNormals", flipped ? 1 : 0 );
	fbx_out_object ( tree, "Model", 11, "can", "Model", "NurbsSurface" );
	fbx_out_link ( tree, 10, 11, nullptr );
	fbx_out_link ( tree, 11, 0, nullptr );

}

void tests::fbx_surfaces_are_as_round_as_their_formula ( check& report ) {

	fbx_out tree;
	models::model shape;
	models::model again;
	stock::text why;
	float worst = 0.0f;
	float tilted = 0.0f;

	fbx_older_surface_tree ( tree, false, false );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.get ( ) ) )
		return;

	for ( const models::model_vertex& one : shape.vertices ) {

		float size = stock::sqrt ( one.position [ 0 ] * one.position [ 0 ] + one.position [ 2 ] * one.position [ 2 ] );

		worst = stock::max ( worst, stock::abs ( size - 1.0f ) );
		tilted = stock::max ( tilted, stock::abs ( one.normal [ 0 ] - one.position [ 0 ] ) + stock::abs ( one.normal [ 1 ] ) + stock::abs ( one.normal [ 2 ] - one.position [ 2 ] ) );

	}

	report.expect ( shape.vertices.count ( ) == 25 * 6 && shape.indices.count ( ) == 24 * 5 * 6 && worst < 0.000001f && tilted < 0.00001f, "every point of a round wall is on its circle and looks straight out" );
	report.expect ( fbx_winding_agrees ( shape, 0 ) && stock::abs ( shape.high [ 1 ] - 2.0f ) < 0.00001f, "its faces look the same way as its normals" );
	fbx_older_surface_tree ( tree, false, true );
	report.expect ( fbx_tree_read ( tree, 7400, true, stock::text ( ), again, why ) && fbx_winding_agrees ( again, 0 ) && again.vertices [ 0 ].normal [ 0 ] < -0.99f, "a surface that says so is turned over" );
	fbx_older_surface_tree ( tree, true, false );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.get ( ) ) )
		return;

	worst = 0.0f;
	tilted = 0.0f;

	for ( const models::model_vertex& one : shape.vertices ) {

		worst = stock::max ( worst, stock::abs ( stock::sqrt ( one.position [ 0 ] * one.position [ 0 ] + one.position [ 1 ] * one.position [ 1 ] + one.position [ 2 ] * one.position [ 2 ] ) - 1.0f ) );
		tilted = stock::max ( tilted, stock::abs ( one.normal [ 0 ] - one.position [ 0 ] ) + stock::abs ( one.normal [ 1 ] - one.position [ 1 ] ) + stock::abs ( one.normal [ 2 ] - one.position [ 2 ] ) );

	}

	stock::text ball = stock::writer ( ).add ( "a ball is round to its poles, where its squares close to triangles: " ).number ( shape.indices.count ( ) ).add ( " corners, off by " ).fixed ( worst, 9 ).add ( ", normals by " ).fixed ( tilted, 6 ).take ( );

	report.expect ( shape.indices.count ( ) == ( 24 * 10 * 2 - 24 * 2 ) * 3 && worst < 0.000001f && tilted < 0.01f, ball.get ( ) );
	report.expect ( fbx_winding_agrees ( shape, 0 ), "and its faces look out" );

	int32_t knots = 0;

	for ( int32_t i = 0; i < tree.nodes.count ( ); i++ )
		if ( tree.nodes [ i ].name == "KnotVectorU" )
			knots = i;

	tree.nodes [ knots ].values [ 0 ].reals [ 5 ] = 9.0;
	report.expect ( !fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ) && why == "in the surface skin, its knots do not rise", why.get ( ) );
	tree.nodes [ knots ].values [ 0 ].reals.pop ( );
	tree.nodes [ knots ].values [ 0 ].reals.pop ( );
	report.expect ( !fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ) && why == "in the surface skin, 10 knots do not fit 9 points of order 3", why.get ( ) );

}

void tests::fbx_older_survives_damage ( check& report ) {

	stock::list < uint8_t > bases [ 4 ];
	fbx_out tree;
	stock::random_state dice = stock::random_seeded ( 0x6100F00Dull );
	int32_t refused = 0;
	bool valid = true;

	fbx_older_leg_tree ( tree );
	fbx_out_binary ( tree, 6100, bases [ 0 ] );
	fbx_out_ascii ( tree, 6100, bases [ 1 ] );
	fbx_older_surface_tree ( tree, true, false );
	fbx_out_binary ( tree, 7400, bases [ 2 ] );
	fbx_out_ascii ( tree, 7400, bases [ 3 ] );

	for ( const stock::list < uint8_t >& base : bases ) {

		for ( int32_t round = 0; round < FBX_OLDER_TESTS_ROUNDS; round++ ) {

			stock::list < uint8_t > bytes = base;
			models::model shape;
			stock::text why;
			uint32_t size = static_cast < uint32_t > ( bytes.count ( ) );
			const uint8_t marks [ 10 ] = { '-', '{', '}', ',', '"', '*', '0', '9', 'C', 'U' };

			for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 6 ); k < count; k++ )
				bytes [ static_cast < int32_t > ( stock::random_below ( dice, size ) ) ] = round % 2 == 0 ? marks [ stock::random_below ( dice, 10 ) ] : static_cast < uint8_t > ( stock::random_next ( dice ) );

			if ( round % 10 == 9 )
				bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

			bool read = models::fbx_read ( bytes.data ( ), bytes.count ( ), stock::text ( ), shape, why );

			refused += read ? 0 : 1;
			valid = valid && ( read ? models::model_valid ( shape, why ) : !why.empty ( ) );

		}

	}

	report.expect ( valid && refused > 0, "damaged files are read to a valid model or refused with a reason" );

}

void tests::fbx_older_tests ( suite& into ) {

	into.add ( "fbx_older_text_reads_with_its_take", fbx_older_text_reads_with_its_take );
	into.add ( "fbx_older_keys_of_every_kind_are_read", fbx_older_keys_of_every_kind_are_read );
	into.add ( "fbx_older_rig_reads_in_both_forms", fbx_older_rig_reads_in_both_forms );
	into.add ( "fbx_surfaces_are_as_round_as_their_formula", fbx_surfaces_are_as_round_as_their_formula );
	into.add ( "fbx_older_survives_damage", fbx_older_survives_damage );

}