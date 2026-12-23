#include "tests/models_tests/models_tests.h"
#include "tests/meshes_tests/meshes_tests.h"
#include "models/glb/glb.h"
#include "models/gltf/gltf.h"
#include "models/stored/stored.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "play/drawing/drawing.h"
#include "play/animating/animating.h"
#include "graphics/meshes/meshes.h"
#include "world/resources/resources.h"
#include "world/schedule/schedule.h"
#include "ship/bundle/bundle.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "image/picture/picture.h"
#include "gpu/frames/frames.h"
#include "stock/math/matrices/matrices.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/base64/base64.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::models_triangle_bytes ( stock::list < uint8_t >& out ) {

	const float positions [ 9 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
	const uint16_t indices [ 4 ] = { 0, 1, 2, 0 };

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( positions ), 36 );
	out.add ( reinterpret_cast < const uint8_t* > ( indices ), 8 );

}

stock::text tests::models_triangle_json ( const char* buffer_uri, int32_t length, const char* extra ) {

	stock::writer out;

	out.add ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { " );

	if ( buffer_uri )
		out.add ( "\"uri\": \"" ).add ( buffer_uri ).add ( "\", " );

	out.add ( "\"byteLength\": " ).number ( length ).add ( " } ], " );
	out.add ( "\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 36 }, { \"buffer\": 0, \"byteOffset\": 36, \"byteLength\": 6 } ], " );
	out.add ( "\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 3, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5123, \"count\": 3, \"type\": \"SCALAR\" } ], " );
	out.add ( extra );
	out.add ( " }" );

	return stock::text ( out.get ( ), out.size ( ) );

}

void tests::models_glb ( const stock::text& json, const stock::list < uint8_t >& binary, stock::list < uint8_t >& out ) {

	int32_t json_length = ( json.size ( ) + 3 ) & ~3;
	int32_t binary_length = ( binary.count ( ) + 3 ) & ~3;
	uint32_t head [ 3 ] = { GLTF_MAGIC, 2u, static_cast < uint32_t > ( 12 + 8 + json_length + 8 + binary_length ) };
	uint32_t json_chunk [ 2 ] = { static_cast < uint32_t > ( json_length ), GLTF_JSON_CHUNK };
	uint32_t binary_chunk [ 2 ] = { static_cast < uint32_t > ( binary_length ), GLTF_BIN_CHUNK };

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( head ), 12 );
	out.add ( reinterpret_cast < const uint8_t* > ( json_chunk ), 8 );
	out.add ( reinterpret_cast < const uint8_t* > ( json.get ( ) ), json.size ( ) );

	for ( int32_t i = json.size ( ); i < json_length; i++ )
		out.push ( ' ' );

	out.add ( reinterpret_cast < const uint8_t* > ( binary_chunk ), 8 );
	out.add ( binary.data ( ), binary.count ( ) );

	for ( int32_t i = binary.count ( ); i < binary_length; i++ )
		out.push ( 0 );

}

void tests::models_read_gltf_with_a_data_buffer ( check& report ) {

	stock::list < uint8_t > bytes;
	models::model made;
	stock::text why;

	models_triangle_bytes ( bytes );

	stock::text uri = stock::text ( stock::writer ( ).add ( "data:application/octet-stream;base64," ).add ( stock::base64_write ( bytes.data ( ), bytes.count ( ) ) ).get ( ) );
	stock::text json = models_triangle_json ( uri.get ( ), 42, "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1 } ] } ]" );
	bool read = models::gltf_read ( reinterpret_cast < const uint8_t* > ( json.get ( ) ), json.size ( ), stock::text ( ), made, why );

	if ( !report.expect ( read, why.empty ( ) ? "a glTF with its buffer in a data URI is read" : why.get ( ) ) )
		return;

	report.expect ( made.vertices.count ( ) == 3 && made.indices.count ( ) == 3 && made.parts.count ( ) == 1 && made.parts [ 0 ].index_count == 3, "into three vertices, one triangle and one part" );
	report.expect ( stock::abs ( made.vertices [ 0 ].normal [ 2 ] - 1.0f ) < 0.001f, "a mesh without normals gets them from its triangles, facing +Z here" );
	report.expect ( made.high [ 0 ] == 1.0f && made.high [ 1 ] == 1.0f && made.low [ 0 ] == 0.0f, "and its bounds are known" );

}

void tests::models_read_glb_with_nodes_and_materials ( check& report ) {

	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;
	models::model made;
	stock::text why;

	models_triangle_bytes ( bytes );

	const char* extra = "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"material\": 0 }, { \"attributes\": { \"POSITION\": 0 }, \"mode\": 5 } ] } ], "
		"\"materials\": [ { \"name\": \"Rust\", \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.8, 0.3, 0.1, 1.0 ] } } ], "
		"\"nodes\": [ { \"children\": [ 1 ], \"translation\": [ 10, 0, 0 ] }, { \"mesh\": 0, \"scale\": [ 2, 2, 2 ] } ], "
		"\"scenes\": [ { \"nodes\": [ 0 ] } ], \"scene\": 0";
	stock::text json = models_triangle_json ( nullptr, 44, extra );

	models_glb ( json, bytes, file );

	bool read = models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why );

	if ( !report.expect ( read, why.empty ( ) ? "a GLB with its JSON and binary chunks is read" : why.get ( ) ) )
		return;

	report.expect ( made.vertices.count ( ) == 6 && made.parts.count ( ) == 2, "each primitive becomes a part, a strip of three points making one triangle" );
	report.expect ( stock::abs ( made.vertices [ 1 ].position [ 0 ] - 12.0f ) < 0.001f && stock::abs ( made.vertices [ 2 ].position [ 1 ] - 2.0f ) < 0.001f, "node transforms are applied down the tree: scaled by two, then moved ten along X" );
	report.expect ( made.parts [ 0 ].material == "Rust" && stock::abs ( made.parts [ 0 ].color [ 1 ] - 0.3f ) < 0.001f && made.parts [ 1 ].color [ 0 ] == 1.0f, "a material's name and base color come along, white without one" );

}

void tests::models_refuse_broken_gltf ( check& report ) {

	stock::list < uint8_t > bytes;
	models::model made;
	stock::text why;

	models_triangle_bytes ( bytes );

	stock::text uri = stock::text ( stock::writer ( ).add ( "data:application/octet-stream;base64," ).add ( stock::base64_write ( bytes.data ( ), bytes.count ( ) ) ).get ( ) );
	stock::text past = models_triangle_json ( uri.get ( ), 42, "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1 } ] } ]" ).get ( );
	stock::text outside = models_triangle_json ( "../../secret.bin", 42, "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 } } ] } ]" );
	stock::text old = stock::text ( "{ \"asset\": { \"version\": \"1.0\" } }" );
	stock::text sparse = models_triangle_json ( uri.get ( ), 42, "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 } } ] } ]" );

	bytes [ 38 ] = 9;
	uri = stock::text ( stock::writer ( ).add ( "data:application/octet-stream;base64," ).add ( stock::base64_write ( bytes.data ( ), bytes.count ( ) ) ).get ( ) );
	past = models_triangle_json ( uri.get ( ), 42, "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1 } ] } ]" );

	int32_t accessors = sparse.find ( "\"type\": \"VEC3\"" );
	stock::text sparsed = stock::text ( stock::writer ( ).add ( sparse.part ( 0, accessors ) ).add ( "\"sparse\": { \"count\": 1 }, " ).add ( sparse.get ( ) + accessors ).get ( ) );

	report.expect ( !models::gltf_read ( reinterpret_cast < const uint8_t* > ( past.get ( ) ), past.size ( ), stock::text ( ), made, why ) && why.find ( "index" ) >= 0, "an index past the positions is refused" );
	report.expect ( !models::gltf_read ( reinterpret_cast < const uint8_t* > ( outside.get ( ) ), outside.size ( ), stock::text ( "C:/games/glean" ), made, why ) && why.find ( "outside" ) >= 0, "a buffer file outside the glTF's folder is not read" );
	report.expect ( !models::gltf_read ( reinterpret_cast < const uint8_t* > ( old.get ( ) ), old.size ( ), stock::text ( ), made, why ) && why.find ( "2.0" ) >= 0, "glTF 1.0 is refused" );
	report.expect ( !models::gltf_read ( reinterpret_cast < const uint8_t* > ( sparsed.get ( ) ), sparsed.size ( ), stock::text ( ), made, why ) && why.find ( "sparse" ) >= 0, "a sparse accessor with nothing to read is refused" );

	const uint8_t short_glb [ 8 ] = { 'g', 'l', 'T', 'F', 2, 0, 0, 0 };

	report.expect ( !models::gltf_read ( short_glb, 8, stock::text ( ), made, why ), "a cut-off GLB is refused" );

}

bool tests::models_draw_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view view;
	graphics::mesh_item quad;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = *static_cast < const stock::text* > ( given );
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.light.sun [ 0 ] = 0.0f;
	view.light.sun [ 1 ] = 0.0f;
	view.light.sun [ 2 ] = -1.0f;
	quad.file = stock::text ( "quad.glb" );
	view.items.push ( quad );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MODELS_DRAW_SIZE ), static_cast < float > ( MODELS_DRAW_SIZE ) );

}

void tests::models_draw_from_files ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-models", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	const float positions [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;

	bytes.add ( reinterpret_cast < const uint8_t* > ( positions ), 48 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( indices ), 12 );

	stock::text json = stock::text ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": 60 } ], "
		"\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 48 }, { \"buffer\": 0, \"byteOffset\": 48, \"byteLength\": 12 } ], "
		"\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5123, \"count\": 6, \"type\": \"SCALAR\" } ], "
		"\"materials\": [ { \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.9, 0.1, 0.1, 1.0 ], \"metallicFactor\": 0.0, \"roughnessFactor\": 0.6 } } ], "
		"\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1, \"material\": 0 } ] } ] }" );

	models_glb ( json, bytes, file );
	os::file_replace ( stock::path_join ( root, "quad.glb" ), file.data ( ), file.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_fill, &root, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( root );

	if ( !report.expect ( drawn && pixels.count ( ) == MODELS_DRAW_SIZE * MODELS_DRAW_SIZE * 4, why.empty ( ) ? "a scene naming a model file is drawn" : why.get ( ) ) )
		return;

	const uint8_t* middle = pixels.data ( ) + ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 ) * 4;
	const uint8_t* corner = pixels.data ( ) + 4;
	stock::writer said;

	said.add ( "the model from the file shows in its material's red: " ).number ( middle [ 0 ] ).letter ( ' ' ).number ( middle [ 1 ] ).letter ( ' ' ).number ( middle [ 2 ] );
	report.expect ( middle [ 0 ] > 100 && meshes_light ( middle [ 0 ] ) > meshes_light ( middle [ 1 ] ) * 3.0f && meshes_light ( middle [ 0 ] ) > meshes_light ( middle [ 2 ] ) * 3.0f, said.get ( ) );
	report.expect ( corner [ 0 ] < 40, "and only where it is" );

}

void tests::models_draw_textures ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-textures", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture split;
	stock::list < uint8_t > png;

	split.create ( 2, 1, image::layout::RGBA8 );
	split.pixels [ 0 ] = 230;
	split.pixels [ 1 ] = 20;
	split.pixels [ 2 ] = 20;
	split.pixels [ 3 ] = 255;
	split.pixels [ 4 ] = 20;
	split.pixels [ 5 ] = 20;
	split.pixels [ 6 ] = 230;
	split.pixels [ 7 ] = 255;
	image::png_write ( split, png );

	const float positions [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const float uvs [ 8 ] = { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;

	bytes.add ( reinterpret_cast < const uint8_t* > ( positions ), 48 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( uvs ), 32 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( indices ), 12 );

	int32_t picture_at = bytes.count ( );

	bytes.add ( png.data ( ), png.count ( ) );

	stock::writer json;

	json.add ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": " ).number ( bytes.count ( ) ).add ( " } ], " );
	json.add ( "\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 48 }, { \"buffer\": 0, \"byteOffset\": 48, \"byteLength\": 32 }, { \"buffer\": 0, \"byteOffset\": 80, \"byteLength\": 12 }, { \"buffer\": 0, \"byteOffset\": " ).number ( picture_at ).add ( ", \"byteLength\": " ).number ( png.count ( ) ).add ( " } ], " );
	json.add ( "\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC2\" }, { \"bufferView\": 2, \"componentType\": 5123, \"count\": 6, \"type\": \"SCALAR\" } ], " );
	json.add ( "\"images\": [ { \"bufferView\": 3, \"mimeType\": \"image/png\" } ], \"textures\": [ { \"source\": 0 } ], " );
	json.add ( "\"materials\": [ { \"pbrMetallicRoughness\": { \"baseColorTexture\": { \"index\": 0 } } } ], " );
	json.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0, \"TEXCOORD_0\": 1 }, \"indices\": 2, \"material\": 0 } ] } ] }" );
	models_glb ( stock::text ( json.get ( ), json.size ( ) ), bytes, file );
	os::file_replace ( stock::path_join ( root, "quad.glb" ), file.data ( ), file.count ( ) );

	models::model read;
	stock::text why;

	report.expect ( models::gltf_load ( stock::path_join ( root, "quad.glb" ), read, why ) && read.images.count ( ) == 1 && read.parts [ 0 ].image == 0 && read.images [ 0 ].bytes.count ( ) == png.count ( ), why.empty ( ) ? "a base color texture embedded in the GLB is read with its part" : why.get ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::list < uint8_t > pixels;
	bool drawn = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_fill, &root, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( root );

	if ( !report.expect ( drawn && pixels.count ( ) == MODELS_DRAW_SIZE * MODELS_DRAW_SIZE * 4, why.empty ( ) ? "the textured model is drawn" : why.get ( ) ) )
		return;

	const uint8_t* left = pixels.data ( ) + ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 - 8 ) * 4;
	const uint8_t* right = pixels.data ( ) + ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 + 8 ) * 4;
	stock::writer said;

	said.add ( "its picture shows across it, red on the left and blue on the right: " ).number ( left [ 0 ] ).letter ( '/' ).number ( left [ 2 ] ).add ( " and " ).number ( right [ 0 ] ).letter ( '/' ).number ( right [ 2 ] );
	report.expect ( left [ 0 ] > left [ 2 ] * 2 && right [ 2 ] > right [ 0 ] * 2, said.get ( ) );

}

void tests::models_draw_bumps ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-bumps", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture split;
	stock::list < uint8_t > png;
	const uint8_t texels [ 8 ] = { 128, 128, 255, 255, 238, 128, 191, 255 };

	split.create ( 2, 1, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 8; i++ )
		split.pixels [ i ] = texels [ i ];

	image::png_write ( split, png );

	const float positions [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const float uvs [ 8 ] = { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;

	bytes.add ( reinterpret_cast < const uint8_t* > ( positions ), 48 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( uvs ), 32 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( indices ), 12 );

	int32_t picture_at = bytes.count ( );

	bytes.add ( png.data ( ), png.count ( ) );

	stock::writer json;

	json.add ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": " ).number ( bytes.count ( ) ).add ( " } ], " );
	json.add ( "\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 48 }, { \"buffer\": 0, \"byteOffset\": 48, \"byteLength\": 32 }, { \"buffer\": 0, \"byteOffset\": 80, \"byteLength\": 12 }, { \"buffer\": 0, \"byteOffset\": " ).number ( picture_at ).add ( ", \"byteLength\": " ).number ( png.count ( ) ).add ( " } ], " );
	json.add ( "\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC2\" }, { \"bufferView\": 2, \"componentType\": 5123, \"count\": 6, \"type\": \"SCALAR\" } ], " );
	json.add ( "\"images\": [ { \"bufferView\": 3, \"mimeType\": \"image/png\" } ], \"textures\": [ { \"source\": 0 } ], " );
	json.add ( "\"materials\": [ { \"normalTexture\": { \"index\": 0 }, \"pbrMetallicRoughness\": { \"metallicFactor\": 0.0, \"roughnessFactor\": 1.0 } } ], " );
	json.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0, \"TEXCOORD_0\": 1 }, \"indices\": 2, \"material\": 0 } ] } ] }" );
	models_glb ( stock::text ( json.get ( ), json.size ( ) ), bytes, file );
	os::file_replace ( stock::path_join ( root, "quad.glb" ), file.data ( ), file.count ( ) );

	models::model read;
	stock::text why;

	report.expect ( models::gltf_load ( stock::path_join ( root, "quad.glb" ), read, why ) && read.parts [ 0 ].bumps == 0 && stock::abs ( read.vertices [ 0 ].tangent [ 0 ] - 1.0f ) < 0.001f, why.empty ( ) ? "a normal map is read with its part, and tangents are made along the texture's U" : why.get ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::list < uint8_t > pixels;
	bool drawn = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_fill, &root, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( root );

	if ( !report.expect ( drawn && pixels.count ( ) == MODELS_DRAW_SIZE * MODELS_DRAW_SIZE * 4, why.empty ( ) ? "the bumped model is drawn" : why.get ( ) ) )
		return;

	const uint8_t* left = pixels.data ( ) + ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 - 8 ) * 4;
	const uint8_t* right = pixels.data ( ) + ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 + 8 ) * 4;
	stock::writer said;

	said.add ( "where the normal map leans the surface away from the sun it is darker: " ).number ( left [ 0 ] ).add ( " flat, " ).number ( right [ 0 ] ).add ( " leaning" );
	report.expect ( meshes_light ( left [ 0 ] ) > meshes_light ( right [ 0 ] ) + 0.118f, said.get ( ) );

}

void tests::models_door_glb ( stock::list < uint8_t >& file ) {

	stock::list < uint8_t > bytes;
	const float times [ 2 ] = { 0.0f, 1.0f };
	const float moves [ 6 ] = { 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f };
	const float turns [ 8 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.7071068f, 0.0f, 0.7071068f };

	models_triangle_bytes ( bytes );
	bytes.add ( reinterpret_cast < const uint8_t* > ( times ), 8 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( moves ), 24 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( turns ), 32 );

	stock::text json = stock::text ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": 108 } ], "
		"\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 36 }, { \"buffer\": 0, \"byteOffset\": 36, \"byteLength\": 6 }, { \"buffer\": 0, \"byteOffset\": 44, \"byteLength\": 8 }, { \"buffer\": 0, \"byteOffset\": 52, \"byteLength\": 24 }, { \"buffer\": 0, \"byteOffset\": 76, \"byteLength\": 32 } ], "
		"\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 3, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5123, \"count\": 3, \"type\": \"SCALAR\" }, { \"bufferView\": 2, \"componentType\": 5126, \"count\": 2, \"type\": \"SCALAR\" }, { \"bufferView\": 3, \"componentType\": 5126, \"count\": 2, \"type\": \"VEC3\" }, { \"bufferView\": 4, \"componentType\": 5126, \"count\": 2, \"type\": \"VEC4\" } ], "
		"\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1 } ] } ], "
		"\"nodes\": [ { \"name\": \"Door\", \"mesh\": 0, \"translation\": [ 1, 0, 0 ] } ], \"scenes\": [ { \"nodes\": [ 0 ] } ], "
		"\"animations\": [ { \"name\": \"Slide\", \"samplers\": [ { \"input\": 2, \"output\": 3 } ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": 0, \"path\": \"translation\" } } ] }, "
		"{ \"name\": \"Swing\", \"samplers\": [ { \"input\": 2, \"output\": 4, \"interpolation\": \"STEP\" } ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": 0, \"path\": \"rotation\" } } ] } ] }" );

	models_glb ( json, bytes, file );

}

void tests::models_read_and_pose_clips ( check& report ) {

	stock::list < uint8_t > file;

	models_door_glb ( file );

	models::model read;
	stock::text why;

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, why ), why.empty ( ) ? "a GLB with animations is read" : why.get ( ) ) )
		return;

	report.expect ( read.nodes.count ( ) == 1 && read.nodes [ 0 ].name == "Door" && read.parts [ 0 ].node == 0 && read.clips.count ( ) == 2 && read.clips [ 0 ].name == "Slide" && read.clips [ 0 ].length == 1.0f, "its nodes, the part's node and its clips are kept by name" );
	report.expect ( models::model_clip_find ( read, stock::text ( "Swing" ) ) == 1 && models::model_clip_find ( read, stock::text ( ) ) == 0 && models::model_clip_find ( read, stock::text ( "Dance" ) ) == -1, "clips are found by name, the first when none is named" );

	stock::list < stock::matrix4 > deltas;

	models::model_pose ( read.nodes, nullptr, 0.0f, deltas );

	stock::vector3 rest = stock::transform_point ( deltas [ 0 ], { 1.0f, 0.0f, 0.0f } );

	report.expect ( deltas.count ( ) == 1 && stock::abs ( rest.x - 1.0f ) < 0.001f, "without a clip every node keeps its rest place" );

	models::model_pose ( read.nodes, &read.clips [ 0 ], 0.5f, deltas );

	stock::vector3 half = stock::transform_point ( deltas [ 0 ], { 1.0f, 0.0f, 0.0f } );

	report.expect ( stock::abs ( half.x - 1.0f ) < 0.001f, "halfway through the slide from 0 to 2 the node is back at its rest place of 1, so nothing moves" );

	models::model_pose ( read.nodes, &read.clips [ 0 ], 5.0f, deltas );

	stock::vector3 after = stock::transform_point ( deltas [ 0 ], { 1.0f, 0.0f, 0.0f } );

	report.expect ( stock::abs ( after.x - 2.0f ) < 0.001f, "past its end a clip holds its last key, one further than the rest" );

	models::model_pose ( read.nodes, &read.clips [ 1 ], 0.99f, deltas );

	stock::vector3 stepped = stock::transform_point ( deltas [ 0 ], { 2.0f, 0.0f, 0.0f } );

	report.expect ( stock::abs ( stepped.x - 2.0f ) < 0.001f && stock::abs ( stepped.z ) < 0.001f, "a stepped clip holds each key until the next" );

}

void tests::models_play_clips ( check& report ) {

	world::world game;
	world::schedule plan;
	world::store_handle path;
	world::store_handle clip;
	const double at [ 3 ] = { 0.0, 0.0, 0.0 };
	const double step [ 2 ] = { 0.5, 0.0 };
	float time = 0.0f;
	const float speed = 2.0f;
	const float start = 0.25f;

	world::world_start ( game );
	play::animating_add ( plan );
	world::schedule_build ( plan );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), step, 16 );

	world::entity door = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, door, game.types.position ), at, 24 );
	world::store_text_set ( game.data, path, "door.glb" );
	stock::bytes_copy ( world::world_add ( game, door, game.types.model_3d ), &path, 8 );
	world::store_text_set ( game.data, clip, "Slide" );

	uint8_t* playing = world::world_add ( game, door, game.types.animation_3d );

	stock::bytes_copy ( playing, &clip, 8 );
	stock::bytes_copy ( playing + 12, &speed, 4 );
	stock::bytes_copy ( playing + 16, &start, 4 );
	playing [ 20 ] = 1;
	playing [ 21 ] = 1;
	world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );
	stock::bytes_copy ( &time, world::world_read ( game, door, game.types.animation_3d ) + 8, 4 );
	report.expect ( stock::abs ( time - 1.0f ) < 0.001f, "each fixed tick moves a playing clip on by the step times its speed" );

	stock::list < graphics::mesh_item > items;
	stock::vector3d origin = { 0.0, 0.0, 0.0 };

	play::drawing_files_gather ( game, origin, LATHE_LAYERS_ALL, items );

	if ( !report.expect ( items.count ( ) == 1 && items [ 0 ].animated && items [ 0 ].clip == "Slide" && stock::abs ( items [ 0 ].clip_time - 1.25f ) < 0.001f && items [ 0 ].loop, "the drawer gathers the model with its clip, at its start plus its time" ) )
		return;

	world::world_write ( game, door, game.types.animation_3d ) [ 21 ] = 0;
	world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );
	stock::bytes_copy ( &time, world::world_read ( game, door, game.types.animation_3d ) + 8, 4 );
	report.expect ( stock::abs ( time - 1.0f ) < 0.001f, "a paused clip keeps its time" );

	stock::list < uint8_t > file;
	models::model read;
	stock::text why;

	models_door_glb ( file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, why ), why.empty ( ) ? "the door is read" : why.get ( ) ) )
		return;

	graphics::mesh_model_slot slot;
	stock::list < stock::matrix4 > deltas;

	slot.nodes = read.nodes;
	slot.clips = read.clips;
	graphics::meshes_file_pose ( slot, items [ 0 ], deltas );

	stock::vector3 looped = deltas.count ( ) == 1 ? stock::transform_point ( deltas [ 0 ], { 1.0f, 0.0f, 0.0f } ) : stock::vector3 { };

	report.expect ( stock::abs ( looped.x - 0.5f ) < 0.001f, "a looping clip wraps at its length: 1.25 seconds into a one second slide from 0 to 2 is 0.5" );

	items [ 0 ].loop = false;
	graphics::meshes_file_pose ( slot, items [ 0 ], deltas );

	stock::vector3 held = deltas.count ( ) == 1 ? stock::transform_point ( deltas [ 0 ], { 1.0f, 0.0f, 0.0f } ) : stock::vector3 { };

	report.expect ( stock::abs ( held.x - 2.0f ) < 0.001f, "a clip that does not loop holds its end" );

	items [ 0 ].clip = stock::text ( "Dance" );
	graphics::meshes_file_pose ( slot, items [ 0 ], deltas );
	report.expect ( deltas.empty ( ), "a clip the file does not have leaves the model in its rest pose" );

}

void tests::models_quad_glb ( const char* material, const stock::list < uint8_t >* png, stock::list < uint8_t >& file ) {

	const float positions [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const float uvs [ 8 ] = { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	stock::list < uint8_t > bytes;
	stock::writer json;

	bytes.add ( reinterpret_cast < const uint8_t* > ( positions ), 48 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( uvs ), 32 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( indices ), 12 );

	int32_t picture_at = bytes.count ( );

	if ( png )
		bytes.add ( png->data ( ), png->count ( ) );

	json.add ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": " ).number ( bytes.count ( ) ).add ( " } ], " );
	json.add ( "\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 48 }, { \"buffer\": 0, \"byteOffset\": 48, \"byteLength\": 32 }, { \"buffer\": 0, \"byteOffset\": 80, \"byteLength\": 12 }" );

	if ( png )
		json.add ( ", { \"buffer\": 0, \"byteOffset\": " ).number ( picture_at ).add ( ", \"byteLength\": " ).number ( png->count ( ) ).add ( " } ], \"images\": [ { \"bufferView\": 3, \"mimeType\": \"image/png\" } ], \"textures\": [ { \"source\": 0 } ], " );
	else
		json.add ( " ], " );

	json.add ( "\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC2\" }, { \"bufferView\": 2, \"componentType\": 5123, \"count\": 6, \"type\": \"SCALAR\" } ], " );
	json.add ( "\"materials\": [ " ).add ( material ).add ( " ], " );
	json.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0, \"TEXCOORD_0\": 1 }, \"indices\": 2, \"material\": 0 } ] } ] }" );
	models_glb ( stock::text ( json.get ( ), json.size ( ) ), bytes, file );

}

bool tests::models_surface_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const models_surface& one = *static_cast < const models_surface* > ( given );
	graphics::scene_view view;
	graphics::mesh_item quad;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = one.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;

	for ( int32_t c = 0; c < 3; c++ )
		view.light.sun_color [ c ] = one.behind ? 1.0f : 0.0f;

	if ( one.behind ) {

		view.light.sun [ 0 ] = 0.0f;
		view.light.sun [ 1 ] = 0.0f;
		view.light.sun [ 2 ] = 1.0f;

	}

	quad.file = one.file;
	view.items.push ( quad );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MODELS_DRAW_SIZE ), static_cast < float > ( MODELS_DRAW_SIZE ) );

}

void tests::models_draw_glow_and_shade ( check& report ) {

	models_surface one;

	if ( !report.expect ( os::folder_temp_make ( "lathe-glow", one.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture black;
	stock::list < uint8_t > png;
	stock::list < uint8_t > file;

	black.create ( 1, 1, image::layout::RGBA8 );
	black.pixels [ 3 ] = 255;
	image::png_write ( black, png );
	models_quad_glb ( "{ \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0, 0, 0, 1 ], \"metallicFactor\": 0 }, \"emissiveFactor\": [ 0, 1, 0 ], \"extensions\": { \"KHR_materials_emissive_strength\": { \"emissiveStrength\": 2 } } }", nullptr, file );
	os::file_replace ( stock::path_join ( one.root, "glow.glb" ), file.data ( ), file.count ( ) );
	models_quad_glb ( "{ \"pbrMetallicRoughness\": { \"metallicFactor\": 0 }, \"occlusionTexture\": { \"index\": 0, \"strength\": 1 } }", &png, file );
	os::file_replace ( stock::path_join ( one.root, "shade.glb" ), file.data ( ), file.count ( ) );
	models_quad_glb ( "{ \"pbrMetallicRoughness\": { \"metallicFactor\": 0 } }", nullptr, file );
	os::file_replace ( stock::path_join ( one.root, "open.glb" ), file.data ( ), file.count ( ) );

	models::model read;
	stock::text why;

	report.expect ( models::gltf_load ( stock::path_join ( one.root, "glow.glb" ), read, why ) && read.parts [ 0 ].glow [ 1 ] == 2.0f && read.parts [ 0 ].glow [ 0 ] == 0.0f, "an emissive factor is read and scaled by KHR_materials_emissive_strength" );
	report.expect ( models::gltf_load ( stock::path_join ( one.root, "shade.glb" ), read, why ) && read.parts [ 0 ].shade_image == 0 && read.parts [ 0 ].shade_strength == 1.0f, "an occlusion texture is read with its strength" );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( one.root );

		return;

	}

	stock::list < uint8_t > glowing;
	stock::list < uint8_t > shaded;
	stock::list < uint8_t > open;

	one.file = stock::text ( "glow.glb" );

	bool drawn = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_surface_fill, &one, glowing, why );

	one.file = stock::text ( "shade.glb" );
	drawn = drawn && graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_surface_fill, &one, shaded, why );
	one.file = stock::text ( "open.glb" );
	drawn = drawn && graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_surface_fill, &one, open, why );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

	if ( !report.expect ( drawn && glowing.count ( ) == MODELS_DRAW_SIZE * MODELS_DRAW_SIZE * 4 && shaded.count ( ) == glowing.count ( ) && open.count ( ) == glowing.count ( ), why.empty ( ) ? "the glowing, shaded and open quads are drawn" : why.get ( ) ) )
		return;

	int32_t middle = ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 ) * 4;
	stock::writer said;

	said.add ( "a black quad with a green emissive factor glows green with no light on it: " ).number ( glowing [ middle ] ).letter ( ' ' ).number ( glowing [ middle + 1 ] ).letter ( ' ' ).number ( glowing [ middle + 2 ] );
	report.expect ( glowing [ middle + 1 ] == 255 && glowing [ middle ] < 10 && glowing [ middle + 2 ] < 10, said.get ( ) );
	said = stock::writer ( );
	said.add ( "a fully occluded quad loses the sky's light that an open one gets: " ).number ( shaded [ middle ] ).add ( " against " ).number ( open [ middle ] );
	report.expect ( open [ middle ] > 30 && shaded [ middle ] < 4, said.get ( ) );

}

void tests::models_thin_parts_let_light_through ( check& report ) {

	models_surface one;
	stock::list < uint8_t > file;
	stock::list < uint8_t > beside;
	stock::list < uint8_t > pixels [ 2 ];
	models::model read;
	models::model back;
	stock::text why;
	const char* files [ 2 ] = { "thick.glb", "thin.glb" };
	const char* looks [ 2 ] = { "{ \"pbrMetallicRoughness\": { \"metallicFactor\": 0 }, \"doubleSided\": true }", "{ \"pbrMetallicRoughness\": { \"metallicFactor\": 0 }, \"doubleSided\": true, \"extensions\": { \"KHR_materials_diffuse_transmission\": { \"diffuseTransmissionFactor\": 0.5 } } }" };

	if ( !report.expect ( os::folder_temp_make ( "lathe-thin", one.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		models_quad_glb ( looks [ i ], nullptr, file );
		os::file_replace ( stock::path_join ( one.root, files [ i ] ), file.data ( ), file.count ( ) );
		report.expect ( models::gltf_load ( stock::path_join ( one.root, files [ i ] ), read, why ) && read.parts [ 0 ].thin == ( i == 1 ), "a glTF part with diffuse transmission is thin, and another is not" );

	}

	report.expect ( models::stored_write ( read, file ) && models::stored_read ( file.data ( ), file.count ( ), back, why ) && back.parts [ 0 ].thin, "the stored form keeps it" );
	report.expect ( models::glb_write ( read, nullptr, file, beside, why ) && models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), back, why ) && back.parts [ 0 ].thin, "and so does a written glTF file" );

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on );

	one.behind = true;

	for ( int32_t i = 0; drawn && i < 2; i++ ) {

		one.file = stock::text ( files [ i ] );
		drawn = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_surface_fill, &one, pixels [ i ], why );

	}

	if ( gpu::device_valid ( on ) )
		gpu::device_close ( on );

	os::folder_remove_tree ( one.root );

	if ( !report.expect ( drawn && pixels [ 0 ].count ( ) == pixels [ 1 ].count ( ) && !pixels [ 0 ].empty ( ), why.empty ( ) ? "both sheets are drawn" : why.get ( ) ) )
		return;

	int32_t middle = ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 ) * 4;

	report.expect ( pixels [ 1 ] [ middle ] > pixels [ 0 ] [ middle ] + 40, stock::writer ( ).add ( "with the sun behind it a thin sheet glows: " ).number ( pixels [ 1 ] [ middle ] ).add ( " against " ).number ( pixels [ 0 ] [ middle ] ).take ( ).get ( ) );

}

void tests::models_skin_glb ( bool broken, stock::list < uint8_t >& file ) {

	const float positions [ 18 ] = { -0.25f, -1.0f, 0.0f, 0.25f, -1.0f, 0.0f, -0.25f, 0.0f, 0.0f, 0.25f, 0.0f, 0.0f, -0.25f, 1.0f, 0.0f, 0.25f, 1.0f, 0.0f };
	const uint8_t joints [ 24 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, static_cast < uint8_t > ( broken ? 5 : 1 ), 0, 0, 0 };
	const float weights [ 24 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
	const uint16_t indices [ 12 ] = { 0, 1, 3, 0, 3, 2, 2, 3, 5, 2, 5, 4 };
	const float binds [ 32 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	const float times [ 2 ] = { 0.0f, 1.0f };
	const float turns [ 8 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.7071068f, 0.7071068f };
	stock::list < uint8_t > bytes;

	bytes.add ( reinterpret_cast < const uint8_t* > ( positions ), 72 );
	bytes.add ( joints, 24 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( weights ), 96 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( indices ), 24 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( binds ), 128 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( times ), 8 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( turns ), 32 );

	stock::text json = stock::text ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": 384 } ], "
		"\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 72 }, { \"buffer\": 0, \"byteOffset\": 72, \"byteLength\": 24 }, { \"buffer\": 0, \"byteOffset\": 96, \"byteLength\": 96 }, { \"buffer\": 0, \"byteOffset\": 192, \"byteLength\": 24 }, "
		"{ \"buffer\": 0, \"byteOffset\": 216, \"byteLength\": 128 }, { \"buffer\": 0, \"byteOffset\": 344, \"byteLength\": 8 }, { \"buffer\": 0, \"byteOffset\": 352, \"byteLength\": 32 } ], "
		"\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 6, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5121, \"count\": 6, \"type\": \"VEC4\" }, { \"bufferView\": 2, \"componentType\": 5126, \"count\": 6, \"type\": \"VEC4\" }, "
		"{ \"bufferView\": 3, \"componentType\": 5123, \"count\": 12, \"type\": \"SCALAR\" }, { \"bufferView\": 4, \"componentType\": 5126, \"count\": 2, \"type\": \"MAT4\" }, { \"bufferView\": 5, \"componentType\": 5126, \"count\": 2, \"type\": \"SCALAR\" }, { \"bufferView\": 6, \"componentType\": 5126, \"count\": 2, \"type\": \"VEC4\" } ], "
		"\"materials\": [ { \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.9, 0.1, 0.1, 1.0 ], \"metallicFactor\": 0.0, \"roughnessFactor\": 0.6 } } ], "
		"\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0, \"JOINTS_0\": 1, \"WEIGHTS_0\": 2 }, \"indices\": 3, \"material\": 0 } ] } ], "
		"\"nodes\": [ { \"name\": \"Strip\", \"mesh\": 0, \"skin\": 0, \"translation\": [ 100, 0, 0 ] }, { \"name\": \"Root\", \"translation\": [ 0, -1, 0 ], \"children\": [ 2 ] }, { \"name\": \"Bone\", \"translation\": [ 0, 1, 0 ] } ], "
		"\"scenes\": [ { \"nodes\": [ 0, 1 ] } ], \"skins\": [ { \"name\": \"Rig\", \"joints\": [ 1, 2 ], \"inverseBindMatrices\": 4 } ], "
		"\"animations\": [ { \"name\": \"Fold\", \"samplers\": [ { \"input\": 5, \"output\": 6 } ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": 2, \"path\": \"rotation\" } } ] } ] }" );

	models_glb ( json, bytes, file );

}

bool tests::models_near ( const float* got, float x, float y ) {

	return stock::abs ( got [ 0 ] - x ) < 0.001f && stock::abs ( got [ 1 ] - y ) < 0.001f;

}

void tests::models_read_and_bend_skins ( check& report ) {

	stock::list < uint8_t > file;
	models::model read;
	stock::text why;

	models_skin_glb ( false, file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, why ), why.empty ( ) ? "a GLB with a skin is read" : why.get ( ) ) )
		return;

	report.expect ( read.skins.count ( ) == 1 && read.skins [ 0 ].name == "Rig" && read.skins [ 0 ].joints.count ( ) == 2 && read.skins [ 0 ].inverse_binds.count ( ) == 2 && read.binds.count ( ) == 6 && read.parts [ 0 ].skin == 0, "the skin keeps its joints and inverse binds, and each vertex its joints and weights" );
	report.expect ( read.binds [ 5 ].joints [ 0 ] == 1 && read.binds [ 5 ].weights [ 0 ] == 1.0f && read.binds [ 0 ].joints [ 0 ] == 0, "the strip's top follows the bone and its foot the root" );
	report.expect ( models_near ( read.vertices [ 5 ].position, 0.25f, 1.0f ) && models_near ( read.vertices [ 0 ].position, -0.25f, -1.0f ), "at rest a skinned mesh sits where its joints put it, the skinned node's own move of 100 set aside" );

	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	models::model_vertex top;
	models::model_vertex foot;

	models::model_pose ( read.nodes, &read.clips [ 0 ], 1.0f, deltas );
	models::model_skin_matrices ( read.skins [ 0 ], read.nodes, deltas, joints );
	models::model_skin_vertex ( read.binds [ 5 ], joints, top );
	models::model_skin_vertex ( read.binds [ 0 ], joints, foot );
	report.expect ( models_near ( top.position, -1.0f, 0.25f ) && models_near ( foot.position, -0.25f, -1.0f ), "folding the bone a quarter turn swings the top over to the left and leaves the foot" );
	report.expect ( stock::abs ( top.normal [ 2 ] - 1.0f ) < 0.001f && stock::abs ( top.tangent [ 1 ] - 1.0f ) < 0.001f, "normals and tangents turn with the bone" );

	models::model_bind shared = read.binds [ 5 ];
	models::model_vertex halfway;

	shared.joints [ 1 ] = 0;
	shared.weights [ 0 ] = 0.5f;
	shared.weights [ 1 ] = 0.5f;
	models::model_skin_vertex ( shared, joints, halfway );
	report.expect ( models_near ( halfway.position, -0.375f, 0.625f ), "a vertex weighted half to each joint lands halfway between where each would put it" );

	int32_t picked [ 8 ] = { 0, 1, 2, 3, 4, 5, 6, 7 };
	float held [ 8 ] = { 0.1f, 0.5f, 0.0f, 0.0f, 0.2f, 0.05f, 0.15f, 0.0f };

	models::model_influences_keep ( picked, held, 8 );
	report.expect ( picked [ 0 ] == 1 && picked [ 1 ] == 4 && picked [ 2 ] == 6 && picked [ 3 ] == 0 && stock::abs ( held [ 0 ] + held [ 1 ] + held [ 2 ] + held [ 3 ] - 1.0f ) < 0.001f, "from eight influences the four strongest are kept and weighted to one" );

	models_skin_glb ( true, file );
	report.expect ( !models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, why ) && why.find ( "joint" ) >= 0, "a vertex naming a joint its skin does not have is refused" );

}

bool tests::models_draw_skin_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const models_posed& posed = *static_cast < const models_posed* > ( given );
	graphics::scene_view view;
	graphics::mesh_item strip;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = posed.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.light.sun [ 0 ] = 0.0f;
	view.light.sun [ 1 ] = 0.0f;
	view.light.sun [ 2 ] = -1.0f;
	strip.file = stock::text ( "strip.glb" );
	strip.animated = posed.time > 0.0f;
	strip.clip = stock::text ( "Fold" );
	strip.clip_time = posed.time;
	strip.loop = false;
	view.items.push ( strip );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MODELS_DRAW_SIZE ), static_cast < float > ( MODELS_DRAW_SIZE ) );

}

void tests::models_draw_skins ( check& report ) {

	models_posed posed;

	if ( !report.expect ( os::folder_temp_make ( "lathe-skins", posed.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > file;

	models_skin_glb ( false, file );
	os::file_replace ( stock::path_join ( posed.root, "strip.glb" ), file.data ( ), file.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( posed.root );

		return;

	}

	stock::list < uint8_t > standing;
	stock::list < uint8_t > folded;
	stock::text why;

	posed.time = 0.0f;

	bool first = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_skin_fill, &posed, standing, why );

	posed.time = 1.0f;

	bool second = first && graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_skin_fill, &posed, folded, why );

	graphics::skin_state state;
	models::model read;
	stock::text unread;
	bool cached = false;

	state.on = on;
	state.rows.uses = GPU_BUFFER_STORAGE;
	state.rows.alignment = SKINNING_ROW_FLOATS * 4;

	if ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, unread ) ) {

		graphics::mesh_model_slot slot;
		graphics::mesh_item item;
		stock::list < stock::matrix4 > deltas;

		slot.nodes = read.nodes;
		slot.clips = read.clips;
		slot.skins = read.skins;
		slot.skinning.joint_count = read.skins [ 0 ].joints.count ( );
		slot.skinning.firsts.push ( 0 );
		item.animated = true;
		item.clip = stock::text ( "Fold" );
		item.clip_time = 0.5f;
		graphics::meshes_file_pose ( slot, item, deltas );

		int32_t first = graphics::skinning_rows ( state, 0, graphics::meshes_pose_key ( item ), slot.skinning, slot.skins, slot.nodes, deltas );
		int32_t again = graphics::skinning_rows ( state, 0, graphics::meshes_pose_key ( item ), slot.skinning, slot.skins, slot.nodes, deltas );

		cached = first >= 0 && first == again && state.posed_count == 1;
		item.clip_time = 0.75f;
		graphics::meshes_file_pose ( slot, item, deltas );
		again = graphics::skinning_rows ( state, 0, graphics::meshes_pose_key ( item ), slot.skinning, slot.skins, slot.nodes, deltas );
		cached = cached && again == first + 2 && state.posed_count == 2;
		graphics::instances_drop ( on, state.rows );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( posed.root );
	report.expect ( cached, "entities showing the same clip at the same time share one set of joint matrices each frame, the next pose taking the joints after them" );

	if ( !report.expect ( second && standing.count ( ) == MODELS_DRAW_SIZE * MODELS_DRAW_SIZE * 4 && folded.count ( ) == standing.count ( ), why.empty ( ) ? "the skinned strip is drawn standing and folded" : why.get ( ) ) )
		return;

	int32_t above = ( 15 * MODELS_DRAW_SIZE + 24 ) * 4;
	int32_t left = ( 24 * MODELS_DRAW_SIZE + 15 ) * 4;
	stock::writer said;

	said.add ( "standing, the strip covers the point above its middle and not the one to its left: " ).number ( standing [ above ] ).letter ( ' ' ).number ( standing [ left ] );
	report.expect ( standing [ above ] > 100 && standing [ left ] < 40, said.get ( ) );
	said.clear ( );
	said.add ( "folded, its top half has swung over to the left: " ).number ( folded [ above ] ).letter ( ' ' ).number ( folded [ left ] );
	report.expect ( folded [ above ] < 40 && folded [ left ] > 100, said.get ( ) );

}

bool tests::models_draw_posed_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const models_posed& posed = *static_cast < const models_posed* > ( given );
	graphics::scene_view view;
	graphics::mesh_item quad;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = posed.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.light.sun [ 0 ] = 0.0f;
	view.light.sun [ 1 ] = 0.0f;
	view.light.sun [ 2 ] = -1.0f;
	quad.file = stock::text ( "lid.glb" );
	quad.animated = true;
	quad.clip = stock::text ( "Away" );
	quad.clip_time = posed.time;
	quad.loop = posed.loop;
	view.items.push ( quad );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MODELS_DRAW_SIZE ), static_cast < float > ( MODELS_DRAW_SIZE ) );

}

void tests::models_draw_posed ( check& report ) {

	models_posed posed;

	if ( !report.expect ( os::folder_temp_make ( "lathe-posed", posed.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	const float positions [ 12 ] = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f };
	const uint16_t indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	const float times [ 2 ] = { 0.0f, 1.0f };
	const float moves [ 6 ] = { 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;

	bytes.add ( reinterpret_cast < const uint8_t* > ( positions ), 48 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( indices ), 12 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( times ), 8 );
	bytes.add ( reinterpret_cast < const uint8_t* > ( moves ), 24 );

	stock::text json = stock::text ( "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"byteLength\": 92 } ], "
		"\"bufferViews\": [ { \"buffer\": 0, \"byteOffset\": 0, \"byteLength\": 48 }, { \"buffer\": 0, \"byteOffset\": 48, \"byteLength\": 12 }, { \"buffer\": 0, \"byteOffset\": 60, \"byteLength\": 8 }, { \"buffer\": 0, \"byteOffset\": 68, \"byteLength\": 24 } ], "
		"\"accessors\": [ { \"bufferView\": 0, \"componentType\": 5126, \"count\": 4, \"type\": \"VEC3\" }, { \"bufferView\": 1, \"componentType\": 5123, \"count\": 6, \"type\": \"SCALAR\" }, { \"bufferView\": 2, \"componentType\": 5126, \"count\": 2, \"type\": \"SCALAR\" }, { \"bufferView\": 3, \"componentType\": 5126, \"count\": 2, \"type\": \"VEC3\" } ], "
		"\"materials\": [ { \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.9, 0.1, 0.1, 1.0 ], \"metallicFactor\": 0.0, \"roughnessFactor\": 0.6 } } ], "
		"\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1, \"material\": 0 } ] } ], "
		"\"nodes\": [ { \"name\": \"Lid\", \"mesh\": 0 } ], \"scenes\": [ { \"nodes\": [ 0 ] } ], "
		"\"animations\": [ { \"name\": \"Away\", \"samplers\": [ { \"input\": 2, \"output\": 3 } ], \"channels\": [ { \"sampler\": 0, \"target\": { \"node\": 0, \"path\": \"translation\" } } ] } ] }" );

	models_glb ( json, bytes, file );
	os::file_replace ( stock::path_join ( posed.root, "lid.glb" ), file.data ( ), file.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( posed.root );

		return;

	}

	stock::list < uint8_t > wrapped;
	stock::list < uint8_t > ended;
	stock::text why;

	posed.time = 3.05f;
	posed.loop = true;

	bool first = graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_posed_fill, &posed, wrapped, why );

	posed.loop = false;

	bool second = first && graphics::offscreen_draw ( on, MODELS_DRAW_SIZE, MODELS_DRAW_SIZE, nullptr, models_draw_posed_fill, &posed, ended, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( posed.root );

	if ( !report.expect ( second && wrapped.count ( ) == MODELS_DRAW_SIZE * MODELS_DRAW_SIZE * 4 && ended.count ( ) == wrapped.count ( ), why.empty ( ) ? "the posed model is drawn twice" : why.get ( ) ) )
		return;

	int32_t middle = ( MODELS_DRAW_SIZE / 2 * MODELS_DRAW_SIZE + MODELS_DRAW_SIZE / 2 ) * 4;
	stock::writer said;

	said.add ( "a looping clip wraps back near its start, so the lid still covers the middle: " ).number ( wrapped [ middle ] );
	report.expect ( wrapped [ middle ] > 100, said.get ( ) );
	said.clear ( );
	said.add ( "and once a clip that does not loop has ended, the lid has slid ten units away: " ).number ( ended [ middle ] );
	report.expect ( ended [ middle ] < 40, said.get ( ) );

}

void tests::models_place_and_ship_from_files ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-placing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > bytes;
	stock::list < uint8_t > file;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	models_triangle_bytes ( bytes );
	models_glb ( models_triangle_json ( nullptr, 44, "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": 0 }, \"indices\": 1 } ] } ]" ), bytes, file );
	os::folder_create ( stock::path_join ( root, stock::text ( "art" ) ) );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/crate.glb" ) ), file.data ( ), file.count ( ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/broken.glb" ) ), "glTF", 4 );
	game.file = stock::path_join ( root, stock::text ( "project/test.lathe" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_model path=\"art/crate.glb\"" );
	world::entity one = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );

	if ( report.expect ( one.valid ( ) && world::world_has ( bench.game, one, bench.game.types.model_3d ), made.message.empty ( ) ? "entity_create_model makes an entity that draws a model file" : made.message.get ( ) ) ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, world::world_read ( bench.game, one, bench.game.types.model_3d ), 8 );
		report.expect ( stock::text ( world::store_text ( bench.game.data, handle ) ) == "art/crate.glb" && made.message.find ( "crate" ) >= 0, "its path is kept relative to the game's folder and it is named after the file" );

		stock::list < graphics::mesh_item > items;
		stock::vector3d origin = { 0.0, 0.0, 0.0 };

		play::drawing_files_gather ( bench.game, origin, LATHE_LAYERS_ALL, items );
		report.expect ( items.count ( ) == 1 && items [ 0 ].file == "art/crate.glb", "the drawer gathers it with its file" );

	}

	report.expect ( !workshop::actions_command ( registry, at, "entity_create_model path=\"art/broken.glb\"" ).fine, "a file that is not a model is refused" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_model path=\"../outside.glb\"" ).fine, "and so is a file outside the game's folder" );

	stock::list < stock::text > named;

	ship::ship_scene_files ( stock::text ( "lathe scene 1\n@1 entity\n@1 model_3d.path \"art/crate.glb\"\n@2 entity\n@2 model_3d.path \"art/crate.glb\"\n@2 name.value \"x\"\n" ), named );
	report.expect ( named.count ( ) == 1 && named [ 0 ] == "art/crate.glb", "shipping lists each model a scene names once" );
	ship::ship_scene_files ( stock::text ( "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"art/hero.png\"\n@1 name.value \"hero.png\"\n@2 entity\n@2 sound_source.clip \"sounds/jump.wav\"\n@2 name.value \"Jumper\"\n@3 tile_map_2d.picture \"art/hero.png\"\n" ), named );
	report.expect ( named.count ( ) == 3 && named [ 0 ] == "art/hero.png" && named [ 1 ] == "hero.png" && named [ 2 ] == "sounds/jump.wav", "and every picture, sound or font any field names, each once, but no plain text" );

	image::picture tall;
	stock::list < uint8_t > png;

	tall.create ( 32, 64, image::layout::RGBA8 );
	image::png_write ( tall, png );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/tree.png" ) ), png.data ( ), png.count ( ) );

	workshop::action_result card = workshop::actions_command ( registry, at, "entity_create_sprite path=\"art/tree.png\"" );
	world::entity sprite = card.fine ? world::scenes_find ( bench.game, workshop::actions_id ( card.value.get ( ) ) ) : world::entity ( );
	float size [ 2 ] = { };
	uint32_t facing = 0;

	if ( sprite.valid ( ) ) {

		stock::bytes_copy ( size, world::world_read ( bench.game, sprite, bench.game.types.sprite_3d ) + 24, 8 );
		stock::bytes_copy ( &facing, world::world_read ( bench.game, sprite, bench.game.types.sprite_3d ) + 40, 4 );

	}

	report.expect ( sprite.valid ( ) && stock::abs ( size [ 0 ] - 0.5f ) < 0.001f && size [ 1 ] == 1.0f && facing == TYPES_SPRITE_UPRIGHT, card.message.empty ( ) ? "entity_create_sprite makes an upright card as wide for its height as the picture" : card.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_sprite path=\"art/broken.glb\"" ).fine, "a file that is not a picture is refused" );
	os::folder_remove_tree ( root );

}

void tests::models_tests ( suite& into ) {

	into.add ( "models_draw_from_files", models_draw_from_files );
	into.add ( "models_draw_textures", models_draw_textures );
	into.add ( "models_draw_bumps", models_draw_bumps );
	into.add ( "models_read_and_pose_clips", models_read_and_pose_clips );
	into.add ( "models_play_clips", models_play_clips );
	into.add ( "models_draw_posed", models_draw_posed );
	into.add ( "models_read_and_bend_skins", models_read_and_bend_skins );
	into.add ( "models_draw_skins", models_draw_skins );
	into.add ( "models_draw_glow_and_shade", models_draw_glow_and_shade );
	into.add ( "models_thin_parts_let_light_through", models_thin_parts_let_light_through );
	into.add ( "models_place_and_ship_from_files", models_place_and_ship_from_files );

	into.add ( "models_read_glb_with_nodes_and_materials", models_read_glb_with_nodes_and_materials );
	into.add ( "models_read_gltf_with_a_data_buffer", models_read_gltf_with_a_data_buffer );
	into.add ( "models_refuse_broken_gltf", models_refuse_broken_gltf );

}