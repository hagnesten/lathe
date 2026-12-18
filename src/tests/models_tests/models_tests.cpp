#include "tests/models_tests/models_tests.h"
#include "models/gltf/gltf.h"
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
	report.expect ( !models::gltf_read ( reinterpret_cast < const uint8_t* > ( sparsed.get ( ) ), sparsed.size ( ), stock::text ( ), made, why ) && why.find ( "sparse" ) >= 0, "sparse accessors say they are not read yet" );

	const uint8_t short_glb [ 8 ] = { 'g', 'l', 'T', 'F', 2, 0, 0, 0 };

	report.expect ( !models::gltf_read ( short_glb, 8, stock::text ( ), made, why ), "a cut-off GLB is refused" );

}

void tests::models_tests ( suite& into ) {

	into.add ( "models_read_glb_with_nodes_and_materials", models_read_glb_with_nodes_and_materials );
	into.add ( "models_read_gltf_with_a_data_buffer", models_read_gltf_with_a_data_buffer );
	into.add ( "models_refuse_broken_gltf", models_refuse_broken_gltf );

}