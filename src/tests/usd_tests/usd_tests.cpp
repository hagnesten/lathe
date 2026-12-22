#include "tests/usd_tests/usd_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "models/loading/loading.h"
#include "models/usd/crating/crating.h"
#include "models/usd/package/package.h"
#include "models/usd/reading/reading.h"
#include "models/usd/written/written.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/lz4/lz4.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text tests::usd_bench ( const char* up, const char* unit ) {

	stock::writer out;

	out.add ( "#usda 1.0\n(\n    \"A rack to test with\"\n    defaultPrim = \"Rack\"\n    metersPerUnit = " ).add ( unit ).add ( "\n    upAxis = \"" ).add ( up ).add ( "\"\n)\n\n" );
	out.add ( "def Xform \"Rack\" ( kind = \"component\" )\n{\n    double3 xformOp:translate = (10, 20, 30)\n    uniform token[] xformOpOrder = [\"xformOp:translate\"]\n" );
	out.add ( "    def Mesh \"Tile\" (\n        prepend apiSchemas = [\"MaterialBindingAPI\"]\n    )\n    {\n        float xformOp:rotateZ = 90\n        float3 xformOp:scale = (2, 2, 2)\n        uniform token[] xformOpOrder = [\"xformOp:rotateZ\", \"xformOp:scale\"]\n" );
	out.add ( "        int[] faceVertexCounts = [4, 3, 3]\n        int[] faceVertexIndices = [0, 1, 2, 3, 0, 2, 1, 0, 3, 2]\n        point3f[] points = [(0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)] # four corners\n" );
	out.add ( "        normal3f[] normals = [(0, 0, 1), (0, 0, -1), (0, 0, -1)] (\n            interpolation = \"uniform\"\n        )\n        texCoord2f[] primvars:st = [(0, 0), (1, 0), (1, 1), (0, 1)] (\n            interpolation = \"faceVarying\"\n        )\n        int[] primvars:st:indices = [0, 1, 2, 3, 0, 2, 1, 0, 3, 2]\n        uniform token subdivisionScheme = \"none\"\n        rel material:binding = </Rack/Looks/Red>\n" );
	out.add ( "        def GeomSubset \"Front\"\n        {\n            uniform token elementType = \"face\"\n            uniform token familyName = \"materialBind\"\n            int[] indices = [0]\n            rel material:binding = </Rack/Looks/Wood>\n        }\n    }\n" );
	out.add ( "    def Scope \"Looks\"\n    {\n        def Material \"Red\"\n        {\n            color3f inputs:tint = (1, 0, 0)\n            token outputs:surface.connect = </Rack/Looks/Red/Surface.outputs:surface>\n            def Shader \"Surface\"\n            {\n                uniform token info:id = \"UsdPreviewSurface\"\n                color3f inputs:diffuseColor.connect = </Rack/Looks/Red.inputs:tint>\n                color3f inputs:emissiveColor = (0, 0.25, 0)\n                float inputs:metallic = 1\n                float inputs:opacity = 0.5\n                float inputs:roughness = 0.25\n                token outputs:surface\n            }\n        }\n" );
	out.add ( "        def Material \"Wood\"\n        {\n            token outputs:surface.connect = <Surface.outputs:surface>\n            def Shader \"Surface\"\n            {\n                uniform token info:id = \"UsdPreviewSurface\"\n                color3f inputs:diffuseColor.connect = <../Grain.outputs:rgb>\n                normal3f inputs:normal.connect = <../Lumps.outputs:rgb>\n                token outputs:surface\n            }\n            def Shader \"Grain\"\n            {\n                uniform token info:id = \"UsdUVTexture\"\n                asset inputs:file = @./wood grain.png@\n                float2 inputs:st.connect = <../Places.outputs:result>\n                float3 outputs:rgb\n            }\n            def Shader \"Lumps\"\n            {\n                uniform token info:id = \"UsdUVTexture\"\n                asset inputs:file = @@@lumps.png@@@\n                float3 outputs:rgb\n            }\n            def Shader \"Places\"\n            {\n                uniform token info:id = \"UsdPrimvarReader_float2\"\n                string inputs:varname = \"st\"\n                float2 outputs:result\n            }\n        }\n    }\n}\n" );

	return out.take ( );

}

stock::text tests::usd_arm ( ) {

	stock::writer out;

	out.add ( "#usda 1.0\n(\n    metersPerUnit = 1\n    timeCodesPerSecond = 10\n    upAxis = \"Y\"\n)\ndef SkelRoot \"Arm\"\n{\n    rel skel:skeleton = </Arm/Bones>\n" );
	out.add ( "    def Mesh \"Skin\"\n    {\n        int[] faceVertexCounts = [3, 3]\n        int[] faceVertexIndices = [0, 1, 2, 2, 1, 3]\n        point3f[] points = [(0, 0, 0), (1, 0, 0), (0, 2, 0), (1, 2, 0)]\n        matrix4d primvars:skel:geomBindTransform = ( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1) )\n" );
	out.add ( "        int[] primvars:skel:jointIndices = [0, 0, 0, 0, 1, 0, 1, 0] (\n            elementSize = 2\n            interpolation = \"vertex\"\n        )\n        float[] primvars:skel:jointWeights = [1, 0, 1, 0, 1, 0, 1, 0] (\n            elementSize = 2\n            interpolation = \"vertex\"\n        )\n" );
	out.add ( "        uniform token[] skel:blendShapes = [\"bulge\"]\n        rel skel:blendShapeTargets = </Arm/Skin/bulge>\n        def BlendShape \"bulge\"\n        {\n            uniform vector3f[] offsets = [(0, 0, 1)]\n            uniform int[] pointIndices = [3]\n        }\n    }\n" );
	out.add ( "    def Skeleton \"Bones\"\n    {\n        uniform token[] joints = [\"low\", \"low/high\"]\n        uniform matrix4d[] bindTransforms = [( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1) ), ( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 1, 0, 1) )]\n        uniform matrix4d[] restTransforms = [( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1) ), ( (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 1, 0, 1) )]\n        rel skel:animationSource = </Arm/Lift>\n    }\n" );
	out.add ( "    def SkelAnimation \"Lift\"\n    {\n        uniform token[] joints = [\"low/high\"]\n        float3[] translations = [(0, 1, 0)]\n        half3[] scales = [(1, 1, 1)]\n        quatf[] rotations.timeSamples = {\n            10: [(1, 0, 0, 0)],\n            20: [(0.70710678, 0, 0, 0.70710678)],\n        }\n        uniform token[] blendShapes = [\"bulge\"]\n        float[] blendShapeWeights.timeSamples = {\n            10: [0],\n            20: [1],\n        }\n    }\n}\n" );

	return out.take ( );

}

bool tests::usd_packed ( const stock::text& file, stock::list < uint8_t >& out, stock::text& why ) {

	models::usd_layer layer;

	layer.bytes.add ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) );

	if ( !models::written_read ( layer, why ) )
		return false;

	models::crate_write ( layer, out );

	return true;

}

bool tests::usd_open ( const stock::text& file, bool crate, const stock::text& folder, models::model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( crate && !usd_packed ( file, bytes, why ) )
		return false;

	if ( !crate )
		bytes.add ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) );

	return models::usd_read ( bytes, folder, stock::text ( "test.usd" ), out, why );

}

bool tests::usd_opens ( check& report, const stock::text& file, bool crate, models::model& out ) {

	stock::text why;
	bool opened = usd_open ( file, crate, stock::text ( ), out, why );

	return report.expect ( opened, opened ? "the file opens" : why.get ( ) );

}

int32_t tests::usd_corner ( const models::model& made, float x, float y, float z ) {

	for ( int32_t i = 0; i < made.vertices.count ( ); i++ )
		if ( stock::abs ( made.vertices [ i ].position [ 0 ] - x ) + stock::abs ( made.vertices [ i ].position [ 1 ] - y ) + stock::abs ( made.vertices [ i ].position [ 2 ] - z ) < 0.0001f )
			return i;

	return -1;

}

bool tests::usd_same ( const models::model& a, const models::model& b ) {

	bool same = a.vertices.count ( ) == b.vertices.count ( ) && a.indices.count ( ) == b.indices.count ( ) && a.parts.count ( ) == b.parts.count ( ) && a.nodes.count ( ) == b.nodes.count ( ) && a.clips.count ( ) == b.clips.count ( ) && a.binds.count ( ) == b.binds.count ( ) && a.morphs.count ( ) == b.morphs.count ( );

	same = same && stock::bytes_equal ( a.vertices.data ( ), b.vertices.data ( ), a.vertices.count ( ) * static_cast < int64_t > ( sizeof ( models::model_vertex ) ) ) && stock::bytes_equal ( a.indices.data ( ), b.indices.data ( ), a.indices.count ( ) * 4ll );

	for ( int32_t i = 0; same && i < a.parts.count ( ); i++ )
		same = a.parts [ i ].material == b.parts [ i ].material && stock::bytes_equal ( a.parts [ i ].color, b.parts [ i ].color, 16 ) && a.parts [ i ].rough == b.parts [ i ].rough && a.parts [ i ].metal == b.parts [ i ].metal;

	for ( int32_t i = 0; same && i < a.nodes.count ( ); i++ )
		same = a.nodes [ i ].name == b.nodes [ i ].name && a.nodes [ i ].parent == b.nodes [ i ].parent && stock::near ( a.nodes [ i ].rest_world, b.nodes [ i ].rest_world, 0.000001f );

	for ( int32_t i = 0; same && i < a.clips.count ( ); i++ )
		same = a.clips [ i ].length == b.clips [ i ].length && a.clips [ i ].channels.count ( ) == b.clips [ i ].channels.count ( );

	return same;

}

void tests::usd_save ( const stock::text& folder, const char* name, const char* letters ) {

	os::file_save ( stock::path_join ( folder, name ), letters, stock::length ( letters ) );

}

void tests::usd_reads_nodes_looks_and_parts ( check& report ) {

	stock::text root;
	stock::text why;
	stock::text file = usd_bench ( "Y", "1" );
	models::model shape;
	stock::list < stock::text > beside;

	if ( !report.expect ( os::folder_temp_make ( "lathe-usd", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "rack.usda" );

	assets_png ( stock::path_join ( root, "wood grain.png" ), 2, 2, 120 );
	assets_png ( stock::path_join ( root, "lumps.png" ), 2, 2, 128 );
	os::file_save ( path, file.get ( ), file.size ( ) );
	models::loading_side_files ( path, beside );
	report.expect ( beside.count ( ) == 2 && beside.find ( stock::text ( "wood grain.png" ) ) >= 0 && beside.find ( stock::text ( "lumps.png" ) ) >= 0, "the pictures it names are shipped with it" );

	bool opened = models::model_load ( path, shape, why );

	if ( report.expect ( opened && shape.parts.count ( ) == 2, opened ? "a part for each material" : why.get ( ) ) ) {

		const models::model_part& red = shape.parts [ 0 ].material == "Red" ? shape.parts [ 0 ] : shape.parts [ 1 ];
		const models::model_part& wood = shape.parts [ 0 ].material == "Red" ? shape.parts [ 1 ] : shape.parts [ 0 ];
		int32_t corner = usd_corner ( shape, 10.0f, 22.0f, 30.0f );

		report.expect ( shape.nodes.count ( ) == 2 && shape.nodes [ 0 ].name == "Rack" && shape.nodes [ 1 ].name == "Tile" && shape.nodes [ 1 ].parent == 0 && shape.indices.count ( ) == 12, "the tree of nodes, without the looks" );
		report.expect ( red.material == "Red" && red.color [ 0 ] == 1.0f && red.color [ 1 ] == 0.0f && red.color [ 3 ] == 0.5f && red.glow [ 1 ] == 0.25f && red.rough == 0.25f && red.metal == 1.0f, "a color given by the material, glow, clearness, metal and roughness" );
		report.expect ( wood.image >= 0 && wood.bumps >= 0 && shape.images [ wood.image ].name == "wood grain.png" && !shape.images [ wood.image ].bytes.empty ( ), "a part of a mesh has a look of its own, with its pictures" );
		report.expect ( corner >= 0 && usd_corner ( shape, 8.0f, 20.0f, 30.0f ) >= 0, "nodes move, turn and size what they hold" );
		report.expect ( corner >= 0 && shape.vertices [ corner ].uv [ 0 ] == 1.0f && shape.vertices [ corner ].uv [ 1 ] == 1.0f && stock::abs ( stock::abs ( shape.vertices [ corner ].normal [ 2 ] ) - 1.0f ) < 0.0001f, "with normals, and texture places turned top down" );

	}

	os::folder_remove_tree ( root );

}

void tests::usd_turns_axes_and_units ( check& report ) {

	models::model shape;

	if ( usd_opens ( report, usd_bench ( "Z", "0.01" ), false, shape ) )
		report.expect ( usd_corner ( shape, 0.1f, 0.3f, -0.22f ) >= 0 && usd_corner ( shape, 0.08f, 0.3f, -0.2f ) >= 0, "Z up in centimeters becomes Y up in meters" );

	if ( usd_opens ( report, stock::text ( "#usda 1.0\ndef Cube \"Box\"\n{\n    double size = 100\n}\n" ), false, shape ) )
		report.expect ( usd_corner ( shape, 0.5f, 0.5f, 0.5f ) >= 0 && shape.high [ 0 ] - shape.low [ 0 ] < 1.0001f, "a file that says nothing is in centimeters" );

}

void tests::usd_places_by_every_step ( check& report ) {

	const char* const steps [ 8 ] [ 2 ] = {
		{ "float3 xformOp:rotateXYZ = (90, 0, 90)", "xformOp:rotateXYZ" },
		{ "quatf xformOp:orient = (0.70710678, 0, 0, 0.70710678)", "xformOp:orient" },
		{ "matrix4d xformOp:transform = ( (0, 1, 0, 0), (-1, 0, 0, 0), (0, 0, 1, 0), (0, 0, 5, 1) )", "xformOp:transform" },
		{ "float xformOp:rotateX = 90", "xformOp:rotateX" },
		{ "double3 xformOp:translate:pivot = (1, 0, 0)", "xformOp:translate:pivot\", \"!invert!xformOp:translate:pivot" },
		{ "float3 xformOp:rotateZYX = (90, 0, 90)", "xformOp:rotateZYX" },
		{ "double xformOp:translateY = 4", "xformOp:translateY" },
		{ "half3 xformOp:scale = (3, 1, 1)", "xformOp:scale" }
	};
	const float wanted [ 8 ] [ 3 ] = { { 3.0f, 1.0f, 2.0f }, { -2.0f, 1.0f, 3.0f }, { -2.0f, 1.0f, 8.0f }, { 1.0f, -3.0f, 2.0f }, { 1.0f, 2.0f, 3.0f }, { -2.0f, -3.0f, 1.0f }, { 1.0f, 6.0f, 3.0f }, { 3.0f, 2.0f, 3.0f } };

	for ( int32_t i = 0; i < 8; i++ ) {

		stock::writer file;
		models::model shape;

		file.add ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef Mesh \"One\"\n{\n " ).add ( steps [ i ] [ 0 ] ).add ( "\n uniform token[] xformOpOrder = [\"" ).add ( steps [ i ] [ 1 ] ).add ( "\"]\n int[] faceVertexCounts = [3]\n int[] faceVertexIndices = [0, 1, 2]\n point3f[] points = [(1, 2, 3), (0, 0, 0), (0, 0, 1)]\n}\n" );

		if ( !usd_opens ( report, file.take ( ), false, shape ) )
			continue;

		const float* placed = shape.vertices [ 0 ].position;

		report.expect ( usd_corner ( shape, wanted [ i ] [ 0 ], wanted [ i ] [ 1 ], wanted [ i ] [ 2 ] ) >= 0, stock::writer ( ).add ( steps [ i ] [ 1 ] ).add ( " puts the corner at " ).real ( placed [ 0 ] ).add ( " " ).real ( placed [ 1 ] ).add ( " " ).real ( placed [ 2 ] ).get ( ) );

	}

}

void tests::usd_bends_a_skin_and_shapes_with_its_motion ( check& report ) {

	models::model shape;
	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	stock::list < float > weights;

	if ( !usd_opens ( report, usd_arm ( ), false, shape ) )
		return;

	if ( !report.expect ( shape.skins.count ( ) == 1 && shape.clips.count ( ) == 1 && shape.morphs.count ( ) == 1 && shape.nodes.count ( ) == 5, "a skin, a motion and a blend shape are read" ) )
		return;

	report.expect ( shape.nodes [ 3 ].name == "low" && shape.nodes [ 4 ].name == "high" && shape.nodes [ 4 ].parent == 3, "joints become nodes below their skeleton" );
	report.expect ( stock::abs ( shape.clips [ 0 ].length - 1.0f ) < 0.0001f, "ten steps at ten a second are one second" );
	models::model_pose ( shape.nodes, &shape.clips [ 0 ], 1.0f, deltas );
	models::model_skin_matrices ( shape.skins [ 0 ], shape.nodes, deltas, joints );

	int32_t top = usd_corner ( shape, 0.0f, 2.0f, 0.0f );

	if ( report.expect ( top >= 0, "at rest the skin is as it was drawn" ) ) {

		models::model_vertex bent = shape.vertices [ top ];

		models::model_skin_vertex ( shape.binds [ top ], joints, bent );
		report.expect ( stock::abs ( bent.position [ 0 ] + 1.0f ) + stock::abs ( bent.position [ 1 ] - 1.0f ) < 0.001f, stock::writer ( ).add ( "a quarter turn at the elbow puts the top at " ).real ( bent.position [ 0 ] ).add ( " " ).real ( bent.position [ 1 ] ).get ( ) );

	}

	models::model_weights ( shape.nodes, &shape.clips [ 0 ], 0.5f, weights );
	report.expect ( weights.count ( ) == 1 && stock::abs ( weights [ 0 ] - 0.5f ) < 0.0001f && shape.nodes [ 1 ].morph_names [ 0 ] == "bulge", "the blend shape grows with the motion" );

}

void tests::usd_builds_solids_and_copies ( check& report ) {

	const char* const kinds [ 6 ] = { "Cube", "Sphere", "Cylinder", "Cone", "Capsule", "Plane" };
	const float highs [ 6 ] [ 3 ] = { { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f, 1.0f }, { 1.0f, 1.0f, 0.0f } };
	models::model shape;

	for ( int32_t i = 0; i < 6; i++ ) {

		bool out = true;

		if ( !usd_opens ( report, stock::writer ( ).add ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef " ).add ( kinds [ i ] ).add ( " \"One\"\n{\n color3f[] primvars:displayColor = [(0.5, 0.25, 0)]\n}\n" ).take ( ), false, shape ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out = out && stock::abs ( shape.high [ k ] - highs [ i ] [ k ] ) < 0.0001f && stock::abs ( shape.low [ k ] + highs [ i ] [ k ] ) < 0.0001f;

		report.expect ( out && shape.parts [ 0 ].color [ 1 ] == 0.25f, stock::writer ( ).add ( kinds [ i ] ).add ( " has the size and color it says" ).get ( ) );
		out = true;

		for ( int32_t t = 0; t + 2 < shape.indices.count ( ) && i < 5; t += 3 ) {

			const float* a = shape.vertices [ static_cast < int32_t > ( shape.indices [ t ] ) ].position;
			const float* b = shape.vertices [ static_cast < int32_t > ( shape.indices [ t + 1 ] ) ].position;
			const float* c = shape.vertices [ static_cast < int32_t > ( shape.indices [ t + 2 ] ) ].position;
			const float* normal = shape.vertices [ static_cast < int32_t > ( shape.indices [ t ] ) ].normal;
			stock::vector3 one = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			stock::vector3 two = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
			stock::vector3 facing = stock::cross ( one, two );
			stock::vector3 middle = { a [ 0 ] + b [ 0 ] + c [ 0 ], a [ 1 ] + b [ 1 ] + c [ 1 ], a [ 2 ] + b [ 2 ] + c [ 2 ] };

			out = out && stock::dot ( facing, middle ) > 0.0f && stock::dot ( facing, { normal [ 0 ], normal [ 1 ], normal [ 2 ] } ) > 0.0f;

		}

		report.expect ( out, stock::writer ( ).add ( kinds [ i ] ).add ( " faces out, and its normals with it" ).get ( ) );

	}

	if ( !usd_opens ( report, stock::text ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef PointInstancer \"Many\"\n{\n int[] protoIndices = [0, 0, 1, 0]\n point3f[] positions = [(5, 0, 0), (10, 0, 0), (0, 10, 0), (99, 0, 0)]\n float3[] scales = [(1, 1, 1), (2, 2, 2), (1, 1, 1), (1, 1, 1)]\n int64[] invisibleIds = [3]\n rel prototypes = [<Kinds/Box>, <Kinds/Ball>]\n def \"Kinds\"\n {\n  def Cube \"Box\"\n  {\n  }\n  def Sphere \"Ball\"\n  {\n  }\n }\n}\n" ), false, shape ) )
		return;

	report.expect ( usd_corner ( shape, 6.0f, 1.0f, 1.0f ) >= 0 && usd_corner ( shape, 12.0f, 2.0f, 2.0f ) >= 0 && shape.high [ 1 ] > 10.9f && shape.high [ 0 ] < 12.001f && usd_corner ( shape, 1.0f, 1.0f, 1.0f ) < 0, "copies stand where the list puts them; the hidden one and the shapes to copy are not drawn" );

}

void tests::usd_brings_cameras_and_lights ( check& report ) {

	models::model shape;

	if ( !usd_opens ( report, stock::text ( "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef Cube \"Box\"\n{\n}\ndef Camera \"Eye\"\n{\n float focalLength = 10\n float verticalAperture = 20\n float2 clippingRange = (0.5, 50)\n}\ndef DistantLight \"Sun\"\n{\n float inputs:intensity = 6.2831853\n bool inputs:normalize = 1\n color3f inputs:color = (1, 0.5, 0)\n}\ndef SphereLight \"Lamp\"\n{\n float inputs:intensity = 100\n bool inputs:normalize = 1\n float inputs:shaping:cone:angle = 20\n}\n" ), false, shape ) )
		return;

	if ( !report.expect ( shape.cameras.count ( ) == 1 && shape.lamps.count ( ) == 2, "a camera and two lights are read" ) )
		return;

	report.expect ( stock::abs ( shape.cameras [ 0 ].field - 90.0f ) < 0.01f && shape.cameras [ 0 ].near == 0.5f && shape.cameras [ 0 ].far == 50.0f && shape.nodes [ shape.cameras [ 0 ].node ].name == "Eye", "the camera sees as wide and as far as it says" );
	report.expect ( shape.lamps [ 0 ].kind == models::lamp_kind::SUN && stock::abs ( shape.lamps [ 0 ].strength - 2.0f ) < 0.0001f && shape.lamps [ 0 ].color [ 1 ] == 0.5f && shape.lamps [ 1 ].kind == models::lamp_kind::SPOT && stock::abs ( shape.lamps [ 1 ].cone - 40.0f ) < 0.0001f, "the lights keep their color, strength and cone" );

}

void tests::usd_builds_on_other_files ( check& report ) {

	stock::text root;
	stock::text why;
	models::model shape;
	stock::list < stock::text > beside;

	if ( !report.expect ( os::folder_temp_make ( "lathe-usd-many", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "set.usda" );

	os::folder_create ( stock::path_join ( root, "parts" ) );
	assets_png ( stock::path_join ( root, "parts/paint.png" ), 2, 2, 120 );
	usd_save ( root, "parts/chair.usda", "#usda 1.0\n(\n defaultPrim = \"Chair\"\n metersPerUnit = 1\n)\nclass \"_kind\"\n{\n color3f[] primvars:displayColor = [(0, 0, 1)]\n}\ndef Xform \"Chair\" (\n inherits = </_kind>\n variants = {\n  string size = \"small\"\n }\n prepend variantSets = \"size\"\n)\n{\n variantSet \"size\" = {\n  \"small\" {\n   over \"Seat\"\n   {\n    double size = 2\n   }\n  }\n  \"large\" {\n   over \"Seat\"\n   {\n    double size = 6\n   }\n  }\n }\n def Cube \"Seat\"\n {\n  rel material:binding = </Chair/Paint>\n }\n def Material \"Paint\"\n {\n  token outputs:surface.connect = </Chair/Paint/S.outputs:surface>\n  def Shader \"S\"\n  {\n   uniform token info:id = \"UsdPreviewSurface\"\n   color3f inputs:diffuseColor.connect = </Chair/Paint/T.outputs:rgb>\n   token outputs:surface\n  }\n  def Shader \"T\"\n  {\n   uniform token info:id = \"UsdUVTexture\"\n   asset inputs:file = @paint.png@\n   float3 outputs:rgb\n  }\n }\n}\n" );
	usd_save ( root, "lights.usda", "#usda 1.0\n(\n metersPerUnit = 1\n)\ndef Xform \"Room\"\n{\n double3 xformOp:translate = (0, 100, 0)\n uniform token[] xformOpOrder = [\"xformOp:translate\"]\n def SphereLight \"Lamp\"\n {\n }\n}\n" );
	usd_save ( root, "set.usda", "#usda 1.0\n(\n metersPerUnit = 1\n subLayers = [\n  @./lights.usda@\n ]\n)\nover \"Room\"\n{\n double3 xformOp:translate = (0, 0, 0)\n def \"One\" (\n  prepend references = @./parts/chair.usda@\n )\n {\n  double3 xformOp:translate = (10, 0, 0)\n  uniform token[] xformOpOrder = [\"xformOp:translate\"]\n }\n def \"Two\" (\n  variants = {\n   string size = \"large\"\n  }\n  prepend payload = @parts/chair.usda@</Chair>\n )\n {\n  double3 xformOp:translate = (-10, 0, 0)\n  uniform token[] xformOpOrder = [\"xformOp:translate\"]\n }\n def \"Gone\" (\n  active = false\n  prepend references = @./parts/chair.usda@\n )\n {\n }\n}\n" );

	bool opened = models::model_load ( path, shape, why );

	if ( report.expect ( opened, why.get ( ) ) ) {

		report.expect ( usd_corner ( shape, 11.0f, 1.0f, 1.0f ) >= 0 && usd_corner ( shape, 9.0f, 1.0f, 1.0f ) >= 0, "a chair from another file stands where the set puts it, as large as it chose itself" );
		report.expect ( usd_corner ( shape, -7.0f, 3.0f, 3.0f ) >= 0 && shape.high [ 0 ] < 11.001f, "a second one is as large as the set chose, and one turned off is left out" );
		report.expect ( shape.lamps.count ( ) == 1 && shape.nodes [ 0 ].rest_world.columns [ 3 ].y == 0.0f, "a layer below adds a light, and the layer above has the last word" );
		report.expect ( shape.images.count ( ) == 1 && shape.images [ 0 ].name == "parts/paint.png" && shape.parts [ 0 ].image == 0, "a picture is found beside the file that names it" );

	}

	models::loading_side_files ( path, beside );
	report.expect ( beside.count ( ) == 3 && beside.find ( stock::text ( "parts/chair.usda" ) ) >= 0 && beside.find ( stock::text ( "lights.usda" ) ) >= 0 && beside.find ( stock::text ( "parts/paint.png" ) ) >= 0, "every file it is made of is shipped with it" );
	usd_save ( root, "set.usda", "#usda 1.0\ndef \"One\" (\n references = @gone.usda@\n)\n{\n}\n" );
	report.expect ( !models::model_load ( path, shape, why ) && why.find ( "gone.usda" ) >= 0 && why.find ( "set.usda" ) >= 0, "a file that is not there is named, and the one that asks for it" );
	usd_save ( root, "set.usda", "#usda 1.0\ndef \"One\" (\n references = @set.usda@</One>\n)\n{\n}\n" );
	report.expect ( !models::model_load ( path, shape, why ) && !why.empty ( ), "a prim made of itself ends" );
	usd_save ( root, "set.usda", "#usda 1.0\ndef \"One\"\n{\n def \"In\" (\n  references = @set.usda@</One>\n )\n {\n }\n}\n" );
	report.expect ( !models::model_load ( path, shape, why ) && why.find ( "loop" ) >= 0, "and so does one that holds itself deeper down" );
	os::folder_remove_tree ( root );

}

void tests::usd_reads_packages ( check& report ) {

	stock::list < stock::text > names;
	stock::list < stock::list < uint8_t > > files;
	stock::list < uint8_t > bytes;
	stock::text plain = usd_bench ( "Y", "1" );
	stock::text why;
	models::model shape;
	models::package held;

	names.push ( stock::text ( "rack.usdc" ) );
	names.push ( stock::text ( "wood grain.png" ) );
	files.resize ( 2 );
	files [ 1 ].fill ( 77, 9 );

	if ( !report.expect ( usd_packed ( plain, files [ 0 ], why ), "the text is packed" ) )
		return;

	models::package_write ( names, files, bytes );
	held.bytes = bytes;

	if ( !report.expect ( models::package_open ( held, why ) && held.first == "rack.usdc" && held.entries.count ( ) == 2, "a package lists its files" ) )
		return;

	report.expect ( held.entries.values [ 0 ].from % 64 == 0 && held.entries.values [ 1 ].from % 64 == 0, "each starts at a multiple of 64 bytes, as the format asks" );

	bool opened = models::usd_read ( bytes, stock::text ( ), stock::text ( "rack.usdz" ), shape, why );

	if ( report.expect ( opened, why.get ( ) ) )
		report.expect ( shape.images.count ( ) == 1 && shape.images [ 0 ].bytes.count ( ) == 77 && shape.parts.count ( ) == 2, "the scene is read from inside, with the picture beside it" );

	models::package_write ( names, files, bytes );
	bytes.resize ( bytes.count ( ) - 30 );
	report.expect ( !models::usd_read ( bytes, stock::text ( ), stock::text ( "rack.usdz" ), shape, why ) && why.find ( "damaged" ) >= 0, "one cut short is refused" );

}

void tests::usd_binary_holds_the_same ( check& report ) {

	const stock::text files [ 2 ] = { usd_bench ( "Z", "0.01" ), usd_arm ( ) };

	for ( const stock::text& file : files ) {

		models::model plain;
		models::model packed;

		if ( usd_opens ( report, file, false, plain ) && usd_opens ( report, file, true, packed ) )
			report.expect ( usd_same ( plain, packed ), "the binary form gives the same model as the text" );

	}

}

void tests::usd_refuses_broken_files ( check& report ) {

	const char* const broken [ 9 ] = { "", "<svg/>", "#usda 1.0\ndef Mesh \"A\n{\n}\n", "#usda 1.0\ndef Mesh \"A\"\n{\n int[] a = [1, 2\n}\n", "#usda 1.0\ndef Mesh \"A\"\n{\n point3f[] points = [(1, 2)]\n}\n", "#usda 1.0\n", "#usda 1.0\ndef Mesh \"Bad\"\n{\n int[] faceVertexCounts = [3]\n int[] faceVertexIndices = [0, 1, 9]\n point3f[] points = [(0, 0, 0), (1, 0, 0), (0, 1, 0)]\n}\n", "#usda 1.0\ndef Mesh \"Bad\"\n{\n int[] faceVertexCounts = [4]\n int[] faceVertexIndices = [0, 1, 2]\n point3f[] points = [(0, 0, 0), (1, 0, 0), (0, 1, 0)]\n}\n", "PXR-USDC" };
	const char* const said [ 9 ] = { "no USD", "no USD", "line 2", "line 5", "line 4", "no faces", "/Bad", "/Bad", "damaged" };

	for ( int32_t i = 0; i < 9; i++ ) {

		models::model shape;
		stock::text why;
		bool refused = !usd_open ( stock::text ( broken [ i ] ), false, stock::text ( ), shape, why ) && why.find ( said [ i ] ) >= 0 && shape.vertices.empty ( );

		report.expect ( refused, stock::writer ( ).add ( said [ i ] ).add ( ": " ).add ( why ).get ( ) );

	}

}

void tests::usd_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 35 );
	stock::list < uint8_t > files [ 4 ];
	const char* const spoils [ 6 ] = { "-1", "99999999999", "1e39", "#", "nan", "<" };
	stock::text plain [ 2 ] = { usd_bench ( "Z", "0.01" ), usd_arm ( ) };
	int32_t opened = 0;
	bool sane = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::text why;

		files [ i ].add ( reinterpret_cast < const uint8_t* > ( plain [ i ].get ( ) ), plain [ i ].size ( ) );
		usd_packed ( plain [ i ], files [ i + 2 ], why );

	}

	for ( int32_t round = 0; round < USD_ROUNDS; round++ ) {

		stock::list < uint8_t > broken = files [ round & 3 ];
		models::model shape;
		stock::text why;

		if ( round % 7 == 0 )
			broken.resize ( static_cast < int32_t > ( stock::random_range ( random, 1, broken.count ( ) - 1 ) ) );

		for ( int32_t i = 0; i < 1 + round % 4 && broken.count ( ) > 32; i++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 17 ) );
			const char* spoil = spoils [ stock::random_range ( random, 0, 5 ) ];

			if ( ( round & 3 ) >= 2 || round % 3 == 0 ) {

				broken [ at ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

				continue;

			}

			while ( at < broken.count ( ) - 17 && !( broken [ at ] >= '0' && broken [ at ] <= '9' ) )
				at++;

			for ( int32_t k = 0; spoil [ k ]; k++ )
				broken [ at + k ] = static_cast < uint8_t > ( spoil [ k ] );

		}

		if ( !models::usd_read ( broken, stock::text ( ), stock::text ( "test.usd" ), shape, why ) ) {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

			continue;

		}

		opened++;
		sane = sane && models::model_valid ( shape, why );

	}

	report.expect ( sane && opened > 0 && opened < USD_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( USD_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::lz4_packs_and_opens ( check& report ) {

	stock::random_state random = stock::random_seeded ( 71 );
	bool same = true;
	bool sane = true;
	bool smaller = false;

	for ( int32_t round = 0; round < 300; round++ ) {

		int32_t size = static_cast < int32_t > ( stock::random_range ( random, 0, round < 40 ? round : 90000 ) );
		int32_t letters = round % 5 == 0 ? 255 : round % 5;
		stock::list < uint8_t > plain;
		stock::list < uint8_t > packed;
		stock::list < uint8_t > open;

		for ( int32_t i = 0; i < size; i++ )
			plain.push ( static_cast < uint8_t > ( round % 5 == 1 ? i / 100 : stock::random_range ( random, 0, letters ) ) );

		stock::lz4_pack ( plain.data ( ), plain.count ( ), packed );
		same = same && stock::lz4_open ( packed.data ( ), packed.count ( ), size, open ) && open.count ( ) == size && stock::bytes_equal ( open.data ( ), plain.data ( ), size );
		smaller = smaller || packed.count ( ) * 2 < size;
		open.clear ( );
		sane = sane && ( size == 0 || !stock::lz4_open ( packed.data ( ), packed.count ( ), size - 1, open ) ) && open.count ( ) <= size;

		for ( int32_t i = 0; i < 4; i++ )
			packed [ static_cast < int32_t > ( stock::random_range ( random, 0, packed.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

		open.clear ( );
		stock::lz4_open ( packed.data ( ), packed.count ( ), size, open );
		sane = sane && open.count ( ) <= size;

	}

	report.expect ( same && smaller, "what is packed opens to the same bytes, and repeats take less" );
	report.expect ( sane, "damaged or too long, it stops within the room it was given" );

}

void tests::usd_tests ( suite& into ) {

	into.add ( "usd_reads_nodes_looks_and_parts", usd_reads_nodes_looks_and_parts );
	into.add ( "usd_turns_axes_and_units", usd_turns_axes_and_units );
	into.add ( "usd_places_by_every_step", usd_places_by_every_step );
	into.add ( "usd_bends_a_skin_and_shapes_with_its_motion", usd_bends_a_skin_and_shapes_with_its_motion );
	into.add ( "usd_builds_solids_and_copies", usd_builds_solids_and_copies );
	into.add ( "usd_brings_cameras_and_lights", usd_brings_cameras_and_lights );
	into.add ( "usd_builds_on_other_files", usd_builds_on_other_files );
	into.add ( "usd_reads_packages", usd_reads_packages );
	into.add ( "usd_binary_holds_the_same", usd_binary_holds_the_same );
	into.add ( "usd_refuses_broken_files", usd_refuses_broken_files );
	into.add ( "usd_survives_damage", usd_survives_damage );
	into.add ( "lz4_packs_and_opens", lz4_packs_and_opens );

}