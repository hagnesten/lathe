#include "tests/bumps_tests/bumps_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/solids/solids.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::bumps_dome ( const materials_case& one ) {

	image::picture made;
	stock::list < uint8_t > file;

	if ( !made.create ( BUMPS_SIDE, BUMPS_SIDE, image::layout::RGB8 ) )
		return false;

	for ( int32_t y = 0; y < BUMPS_SIDE; y++ )
		for ( int32_t x = 0; x < BUMPS_SIDE; x++ ) {

			stock::vector3 facing = { ( static_cast < float > ( x ) + 0.5f ) / BUMPS_SIDE * 2.0f - 1.0f, 1.0f - ( static_cast < float > ( y ) + 0.5f ) / BUMPS_SIDE * 2.0f, 0.0f };
			float away = stock::length ( facing );

			facing = away < 0.9f ? stock::vector3 { facing.x, facing.y, stock::sqrt ( 1.0f - away * away ) } : stock::vector3 { 0.0f, 0.0f, 1.0f };

			const float parts [ 3 ] = { facing.x, facing.y, facing.z };

			for ( int32_t c = 0; c < 3; c++ )
				made.row ( y ) [ x * 3 + c ] = static_cast < uint8_t > ( ( parts [ c ] * 0.5f + 0.5f ) * 255.0f + 0.5f );

		}

	return image::png_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, "dome.png" ), file ) == os::file_error::NONE;

}

stock::text tests::bumps_obj ( const bumps_file& file ) {

	return stock::text ( stock::writer ( ).add ( "v -1 -1 0\nv 1 -1 0\nv 1 1 0\nv -1 1 0\nvn 0 0 1\n" ).add ( file.mirrored ? "vt 1 0\nvt 0 0\nvt 0 1\nvt 1 1\n" : "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n" ).add ( "f 1/1/1 2/2/1 3/3/1 4/4/1\n" ).get ( ) );

}

stock::text tests::bumps_dae ( const bumps_file& file ) {

	stock::writer out;

	out.add ( "<COLLADA version=\"1.4.1\"><asset><up_axis>Y_UP</up_axis></asset><library_geometries><geometry id=\"g\"><mesh>" );
	out.add ( "<source id=\"p\"><float_array id=\"pa\" count=\"12\">-1 -1 0 1 -1 0 1 1 0 -1 1 0</float_array><technique_common><accessor source=\"#pa\" count=\"4\" stride=\"3\"/></technique_common></source>" );
	out.add ( "<source id=\"t\"><float_array id=\"ta\" count=\"8\">" ).add ( file.mirrored ? "1 0 0 0 0 1 1 1" : "0 0 1 0 1 1 0 1" ).add ( "</float_array><technique_common><accessor source=\"#ta\" count=\"4\" stride=\"2\"/></technique_common></source>" );
	out.add ( "<vertices id=\"v\"><input semantic=\"POSITION\" source=\"#p\"/></vertices><triangles count=\"2\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><input semantic=\"TEXCOORD\" source=\"#t\" offset=\"1\"/><p>0 0 1 1 2 2 0 0 2 2 3 3</p></triangles></mesh></geometry></library_geometries>" );
	out.add ( "<library_visual_scenes><visual_scene id=\"s\"><node id=\"n\"><instance_geometry url=\"#g\"/></node></visual_scene></library_visual_scenes><scene><instance_visual_scene url=\"#s\"/></scene></COLLADA>" );

	return out.take ( );

}

stock::text tests::bumps_usd ( const bumps_file& file ) {

	stock::writer out;

	out.add ( "#usda 1.0\n(\n    metersPerUnit = 1\n    upAxis = \"Y\"\n)\ndef Mesh \"One\"\n{\n    int[] faceVertexCounts = [4]\n    int[] faceVertexIndices = [0, 1, 2, 3]\n    point3f[] points = [(-1, -1, 0), (1, -1, 0), (1, 1, 0), (-1, 1, 0)]\n    normal3f[] normals = [(0, 0, 1), (0, 0, 1), (0, 0, 1), (0, 0, 1)]\n" );
	out.add ( "    texCoord2f[] primvars:st = " ).add ( file.mirrored ? "[(1, 0), (0, 0), (0, 1), (1, 1)]" : "[(0, 0), (1, 0), (1, 1), (0, 1)]" ).add ( " (\n        interpolation = \"vertex\"\n    )\n    uniform token subdivisionScheme = \"none\"\n}\n" );

	return out.take ( );

}

stock::text tests::bumps_fbx ( const bumps_file& file ) {

	stock::writer out;

	out.add ( "; FBX 7.4.0 project file\nFBXHeaderExtension:  {\n\tFBXVersion: 7400\n}\nGlobalSettings:  {\n\tVersion: 1000\n\tProperties70:  {\n\t\tP: \"UpAxis\", \"int\", \"Integer\", \"\",1\n\t\tP: \"UpAxisSign\", \"int\", \"Integer\", \"\",1\n\t\tP: \"FrontAxis\", \"int\", \"Integer\", \"\",2\n\t\tP: \"FrontAxisSign\", \"int\", \"Integer\", \"\",1\n\t\tP: \"CoordAxis\", \"int\", \"Integer\", \"\",0\n\t\tP: \"CoordAxisSign\", \"int\", \"Integer\", \"\",1\n\t\tP: \"UnitScaleFactor\", \"double\", \"Number\", \"\",100\n\t}\n}\n" );
	out.add ( "Objects:  {\n\tGeometry: 1, \"Geometry::A\", \"Mesh\" {\n\t\tVertices: *12 {\n\t\t\ta: -1,-1,0,1,-1,0,1,1,0,-1,1,0\n\t\t}\n\t\tPolygonVertexIndex: *4 {\n\t\t\ta: 0,1,2,-4\n\t\t}\n" );
	out.add ( "\t\tLayerElementNormal: 0 {\n\t\t\tMappingInformationType: \"ByPolygonVertex\"\n\t\t\tReferenceInformationType: \"Direct\"\n\t\t\tNormals: *12 {\n\t\t\t\ta: 0,0,1,0,0,1,0,0,1,0,0,1\n\t\t\t}\n\t\t}\n" );

	if ( file.own )
		out.add ( "\t\tLayerElementTangent: 0 {\n\t\t\tMappingInformationType: \"ByPolygonVertex\"\n\t\t\tReferenceInformationType: \"Direct\"\n\t\t\tTangents: *12 {\n\t\t\t\ta: " ).add ( file.mirrored ? "-1,0,0,-1,0,0,-1,0,0,-1,0,0" : "1,0,0,1,0,0,1,0,0,1,0,0" ).add ( "\n\t\t\t}\n\t\t}\n" );

	if ( file.own && !file.lacks )
		out.add ( "\t\tLayerElementBinormal: 0 {\n\t\t\tMappingInformationType: \"ByPolygonVertex\"\n\t\t\tReferenceInformationType: \"Direct\"\n\t\t\tBinormals: *12 {\n\t\t\t\ta: 0,1,0,0,1,0,0,1,0,0,1,0\n\t\t\t}\n\t\t}\n" );

	out.add ( "\t\tLayerElementUV: 0 {\n\t\t\tMappingInformationType: \"ByPolygonVertex\"\n\t\t\tReferenceInformationType: \"Direct\"\n\t\t\tUV: *8 {\n\t\t\t\ta: " ).add ( file.mirrored ? "1,0,0,0,0,1,1,1" : "0,0,1,0,1,1,0,1" ).add ( "\n\t\t\t}\n\t\t}\n\t}\n\tModel: 2, \"Model::A\", \"Mesh\" {\n\t\tVersion: 232\n\t}\n}\nConnections:  {\n\tC: \"OO\",2,0\n\tC: \"OO\",1,2\n}\n" );

	return out.take ( );

}

stock::text tests::bumps_gltf ( const materials_case& one, const bumps_file& file ) {

	const float places [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const float across = file.mirrored ? -1.0f : 1.0f;
	const float low = file.mirrored ? 1.0f : 0.0f;
	const uint16_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	stock::list < uint8_t > bytes;
	stock::writer out;
	stock::writer name;

	bytes.add ( reinterpret_cast < const uint8_t* > ( places ), 48 );

	for ( int32_t v = 0; v < 4; v++ ) {

		const float facing [ 3 ] = { 0.0f, 0.0f, 1.0f };

		bytes.add ( reinterpret_cast < const uint8_t* > ( facing ), 12 );

	}

	for ( int32_t v = 0; v < 4; v++ ) {

		const float along [ 4 ] = { across, 0.0f, 0.0f, across };

		bytes.add ( reinterpret_cast < const uint8_t* > ( along ), 16 );

	}

	for ( int32_t v = 0; v < 4; v++ ) {

		const float uv [ 2 ] = { v == 0 || v == 3 ? low : 1.0f - low, v < 2 ? 1.0f : 0.0f };

		bytes.add ( reinterpret_cast < const uint8_t* > ( uv ), 8 );

	}

	for ( int32_t v = 0; v < 4; v++ ) {

		const float weights [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };

		bytes.add ( reinterpret_cast < const uint8_t* > ( weights ), 16 );

	}

	for ( int32_t v = 0; v < 16; v++ )
		bytes.push ( 0 );

	bytes.add ( reinterpret_cast < const uint8_t* > ( corners ), 12 );
	name.add ( file.name ).add ( ".bin" );

	if ( os::file_replace ( stock::path_join ( one.root, name.get ( ) ), bytes ) != os::file_error::NONE )
		return stock::text ( );

	out.add ( "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0" ).add ( file.skinned ? ",1" : "" ).add ( "]}],\"nodes\":[{\"mesh\":0" ).add ( file.skinned ? ",\"skin\":0},{\"name\":\"Bone\"" : "" ).add ( "}]," ).add ( file.skinned ? "\"skins\":[{\"joints\":[1]}]," : "" );
	out.add ( "\"meshes\":[{\"primitives\":[{\"indices\":6,\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":3" ).add ( file.own ? ",\"TANGENT\":2" : "" ).add ( file.skinned ? ",\"WEIGHTS_0\":4,\"JOINTS_0\":5" : "" ).add ( "}}]}],\"buffers\":[{\"uri\":\"" ).add ( name.get ( ) ).add ( "\",\"byteLength\":284}]," );
	out.add ( "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":48},{\"buffer\":0,\"byteOffset\":48,\"byteLength\":48},{\"buffer\":0,\"byteOffset\":96,\"byteLength\":64},{\"buffer\":0,\"byteOffset\":160,\"byteLength\":32},{\"buffer\":0,\"byteOffset\":192,\"byteLength\":64},{\"buffer\":0,\"byteOffset\":256,\"byteLength\":16},{\"buffer\":0,\"byteOffset\":272,\"byteLength\":12}]," );
	out.add ( "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\",\"min\":[-1,-1,0],\"max\":[1,1,0]},{\"bufferView\":1,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},{\"bufferView\":2,\"componentType\":5126,\"count\":4,\"type\":\"VEC4\"},{\"bufferView\":3,\"componentType\":5126,\"count\":4,\"type\":\"VEC2\"},{\"bufferView\":4,\"componentType\":5126,\"count\":4,\"type\":\"VEC4\"},{\"bufferView\":5,\"componentType\":5121,\"count\":4,\"type\":\"VEC4\"},{\"bufferView\":6,\"componentType\":5123,\"count\":6,\"type\":\"SCALAR\"}]}" );

	return out.take ( );

}

stock::text tests::bumps_words ( const materials_case& one, const bumps_file& file ) {

	const stock::text name ( file.name );

	return name.ends ( ".obj" ) ? bumps_obj ( file ) : name.ends ( ".dae" ) ? bumps_dae ( file ) : name.ends ( ".usda" ) ? bumps_usd ( file ) : name.ends ( ".fbx" ) ? bumps_fbx ( file ) : bumps_gltf ( one, file );

}

graphics::mesh_item tests::bumps_item ( const char* file, float across ) {

	graphics::mesh_item made;

	made.model [ 0 ] = across;
	made.file = stock::name ( file );
	made.material = stock::name ( "dome.material" );

	return made;

}

stock::shared < graphics::mesh_sheet > tests::bumps_sheet ( bool mirrored ) {

	graphics::mesh_sheet made;
	const float places [ 4 ] [ 3 ] = { { -1.0f, -1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f }, { -1.0f, 1.0f, 0.0f } };
	const float facing [ 3 ] = { 0.0f, 0.0f, 1.0f };
	const uint32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	for ( const auto& place : places ) {

		const float uv [ 2 ] = { ( place [ 0 ] > 0.0f ) != mirrored ? 1.0f : 0.0f, place [ 1 ] > 0.0f ? 0.0f : 1.0f };

		graphics::sheets_point ( made, place, facing, uv );

	}

	made.corners.add ( corners, 6 );
	graphics::sheets_seal ( made );

	return stock::shared < graphics::mesh_sheet > ( stock::move ( made ), stock::memory_tag::RENDER );

}

void tests::bumps_judge ( check& report, gpu::device on, materials_case& one, const graphics::mesh_item& item, const char* says ) {

	stock::list < uint8_t > pixels;
	int32_t top = 0;
	int32_t bottom = 0;

	one.items.clear ( );
	one.items.push ( item );

	if ( !materials_draw ( report, on, one, pixels, 3 ) )
		return;

	for ( int32_t y = MATERIALS_TEST_SIZE / 4; y < MATERIALS_TEST_SIZE / 4 * 3; y++ )
		for ( int32_t x = MATERIALS_TEST_SIZE / 2 - 4; x < MATERIALS_TEST_SIZE / 2 + 4; x++ )
			( y < MATERIALS_TEST_SIZE / 2 ? top : bottom ) += pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + 1 ];

	int32_t count = MATERIALS_TEST_SIZE / 4 * 8;

	report.expect ( top > bottom + count * 40, stock::writer ( ).add ( says ).add ( ": a dome lit from above is bright on top, " ).number ( top / count ).add ( " against " ).number ( bottom / count ).add ( " below" ).get ( ) );

}

void tests::bumps_look ( check& report, gpu::device on ) {

	const bumps_file files [ ] = {
		{ .name = "plain.obj", .says = "OBJ" },
		{ .name = "turned.obj", .says = "OBJ, picture mirrored", .mirrored = true },
		{ .name = "plain.dae", .says = "COLLADA" },
		{ .name = "turned.dae", .says = "COLLADA, picture mirrored", .mirrored = true },
		{ .name = "plain.usda", .says = "USD" },
		{ .name = "turned.usda", .says = "USD, picture mirrored", .mirrored = true },
		{ .name = "plain.fbx", .says = "FBX" },
		{ .name = "turned.fbx", .says = "FBX, picture mirrored", .mirrored = true },
		{ .name = "own.fbx", .says = "FBX with its own tangents", .own = true },
		{ .name = "own-turned.fbx", .says = "FBX with its own tangents, picture mirrored", .mirrored = true, .own = true },
		{ .name = "half-turned.fbx", .says = "FBX with tangents but no binormals, picture mirrored", .mirrored = true, .own = true, .lacks = true },
		{ .name = "plain.gltf", .says = "glTF" },
		{ .name = "turned.gltf", .says = "glTF, picture mirrored", .mirrored = true },
		{ .name = "own.gltf", .says = "glTF with its own tangents", .own = true },
		{ .name = "own-turned.gltf", .says = "glTF with its own tangents, picture mirrored", .mirrored = true, .own = true },
		{ .name = "skinned.gltf", .says = "glTF with a skin", .skinned = true },
		{ .name = "skinned-turned.gltf", .says = "glTF with a skin, picture mirrored", .mirrored = true, .skinned = true }
	};

	materials_case one;

	if ( !materials_begin ( report, one ) )
		return;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun [ 1 ] = -0.7071f;
	one.light.sun [ 2 ] = -0.7071f;

	if ( !report.expect ( bumps_dome ( one ) && materials_write ( one, "dome.material", "lathe material 1\nrough 1\nbumps \"dome.png\"\n" ), "a dome with green up is drawn as bumps" ) )
		return;

	for ( const bumps_file& file : files ) {

		stock::text words = bumps_words ( one, file );

		if ( report.expect ( !words.empty ( ) && materials_write ( one, file.name, words.get ( ) ), "a square is written" ) )
			bumps_judge ( report, on, one, bumps_item ( file.name, 1.0f ), file.says );

	}

	bumps_judge ( report, on, one, bumps_item ( "plain.obj", -1.0f ), "a mirrored OBJ" );
	bumps_judge ( report, on, one, bumps_item ( "own-turned.gltf", -1.0f ), "a mirrored glTF with its own tangents and a mirrored picture" );
	bumps_judge ( report, on, one, materials_pane ( "dome.material", 2.0f, 0.0f ), "the box Lathe makes" );
	bumps_judge ( report, on, one, materials_pane ( "dome.material", -2.0f, 0.0f ), "the box Lathe makes, turned about" );

	bumps_judge ( report, on, one, bumps_item ( "skinned.gltf", -1.0f ), "a mirrored glTF with a skin" );

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float turned [ 3 ] = { -2.0f, 2.0f, 0.01f };
	world::world game;

	world::world_start ( game );

	world::entity kept = materials_kept ( game, "dome.material", 0.0f, white );

	stock::bytes_copy ( world::world_write ( game, kept, game.types.scale ), turned, 12 );
	play::solids_gather ( game, one.kept );
	bumps_judge ( report, on, one, bumps_item ( "", 0.0f ), "a mirrored box of the world" );
	one.kept = graphics::solid_batch ( );

	for ( int32_t i = 0; i < 2; i++ ) {

		graphics::mesh_item cloth = bumps_item ( "", 1.0f );

		cloth.sheet = bumps_sheet ( i == 1 );
		bumps_judge ( report, on, one, cloth, i == 0 ? "cloth" : "cloth, picture mirrored" );

	}

	one.eye.z = -one.eye.z;
	one.light.sun [ 2 ] = -one.light.sun [ 2 ];

	if ( report.expect ( materials_write ( one, "both.material", "lathe material 1\nfrom \"dome.material\"\nsides both\n" ), "a material seen from both sides is written" ) ) {

		graphics::mesh_item back = bumps_item ( "plain.obj", 1.0f );

		back.material = stock::name ( "both.material" );
		bumps_judge ( report, on, one, back, "the back of a surface seen from both sides" );

	}

	os::folder_remove_tree ( one.root );

}

void tests::bumps_rise_toward_green_on_every_mesh ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	bumps_look ( report, on );
	gpu::device_close ( on );

}

void tests::bumps_rise_toward_green_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "bumps_rise_toward_green_on_the_graphics_card", report, session ) )
		return;

	bumps_look ( report, session.device );
	gpu_end ( session );

}

void tests::bumps_tests ( suite& into ) {

	into.add ( "bumps_rise_toward_green_on_every_mesh", bumps_rise_toward_green_on_every_mesh );
	into.add ( "bumps_rise_toward_green_on_the_graphics_card", bumps_rise_toward_green_on_the_graphics_card );

}