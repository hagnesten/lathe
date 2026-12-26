#include "models/gltf/gltf.h"
#include "models/weaving/weaving.h"
#include "models/fixtures/fixtures.h"
#include "models/unpacking/unpacking.h"
#include "content/packs/mounting/mounting.h"
#include "stock/codecs/base64/base64.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

bool models::gltf_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	int64_t size = 0;

	why = stock::text ( );

	if ( content::mounting_size ( path, size ) != os::file_error::NONE || size <= 0 || size > GLTF_FILE_MOST || content::mounting_load ( path, bytes, &why ) != os::file_error::NONE ) {

		if ( why.empty ( ) )
			why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return gltf_read ( bytes.data ( ), bytes.count ( ), stock::path_parent ( path ), out, why );

}

void models::gltf_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	const char* groups [ 2 ] = { "buffers", "images" };
	stock::list < uint8_t > bytes;
	const uint8_t* binary = nullptr;
	int64_t binary_size = 0;
	int64_t size = 0;
	gltf_file file;
	stock::text why;

	out.clear ( );

	if ( content::mounting_size ( path, size ) != os::file_error::NONE || size <= 0 || size > GLTF_FILE_MOST || content::mounting_load ( path, bytes ) != os::file_error::NONE )
		return;

	if ( !gltf_document ( bytes.data ( ), bytes.count ( ), file, binary, binary_size, why ) )
		return;

	for ( const char* group : groups ) {

		int32_t held = stock::json_member ( file.json, 0, group );

		for ( int32_t i = 0; stock::json_item ( file.json, held, i ) >= 0; i++ ) {

			const char* uri = stock::json_text_of ( file.json, stock::json_member ( file.json, stock::json_item ( file.json, held, i ), "uri" ) );
			stock::text named;

			if ( !uri || stock::text ( uri ).starts ( "data:" ) || !gltf_uri_file ( uri, named, why ) )
				continue;

			named = stock::path_normalize ( named );

			if ( !out.has ( named ) )
				out.push ( named );

		}

	}

}

bool models::gltf_document ( const uint8_t* bytes, int64_t size, gltf_file& file, const uint8_t*& binary, int64_t& binary_size, stock::text& why ) {

	const char* json = reinterpret_cast < const char* > ( bytes );
	int32_t json_size = static_cast < int32_t > ( size );

	if ( size >= 4 && bytes [ 0 ] == 'g' && bytes [ 1 ] == 'l' && bytes [ 2 ] == 'T' && bytes [ 3 ] == 'F' && !gltf_split ( bytes, size, json, json_size, binary, binary_size, why ) )
		return false;

	if ( stock::json_read ( json, json_size, file.json ) && stock::json_kind_of ( file.json, 0 ) == stock::json_kind::OBJECT )
		return true;

	why = stock::writer ( ).add ( "the glTF JSON cannot be read: " ).add ( file.json.problem ).take ( );

	return false;

}

bool models::gltf_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	gltf_file file;
	const uint8_t* binary = nullptr;
	int64_t binary_size = 0;

	out = model ( );
	file.folder = folder;

	if ( !gltf_document ( bytes, size, file, binary, binary_size, why ) )
		return false;

	int32_t asset = stock::json_member ( file.json, 0, "asset" );
	const char* version = stock::json_text_of ( file.json, stock::json_member ( file.json, asset, "version" ) );

	if ( !version || version [ 0 ] != '2' ) {

		why = stock::text ( "only glTF 2.0 is read" );

		return false;

	}

	if ( !gltf_needs_met ( file, why ) || !gltf_buffers ( file, binary, binary_size, why ) || !gltf_unpack ( file, why ) || !gltf_woven ( file, why ) || !gltf_fill ( file, why ) )
		return false;

	gltf_nodes ( file, out );

	stock::matrix4 identity;
	int32_t scenes = stock::json_member ( file.json, 0, "scenes" );
	int32_t nodes = stock::json_member ( file.json, 0, "nodes" );
	int32_t meshes = stock::json_member ( file.json, 0, "meshes" );
	int32_t chosen = static_cast < int32_t > ( stock::json_integer_of ( file.json, stock::json_member ( file.json, 0, "scene" ), 0 ) );
	int32_t scene = scenes >= 0 ? stock::json_item ( file.json, scenes, chosen ) : -1;

	if ( scene >= 0 ) {

		int32_t roots = stock::json_member ( file.json, scene, "nodes" );

		for ( int32_t i = 0; roots >= 0 && stock::json_item ( file.json, roots, i ) >= 0; i++ )
			if ( !gltf_node ( file, static_cast < int32_t > ( stock::json_integer_of ( file.json, stock::json_item ( file.json, roots, i ), -1 ) ), identity, 0, out, why ) )
				return false;

	} else if ( nodes >= 0 ) {

		stock::list < bool > child;

		for ( int32_t i = 0; stock::json_item ( file.json, nodes, i ) >= 0; i++ )
			child.push ( false );

		for ( int32_t i = 0; i < child.count ( ); i++ ) {

			int32_t children = stock::json_member ( file.json, stock::json_item ( file.json, nodes, i ), "children" );

			for ( int32_t c = 0; children >= 0 && stock::json_item ( file.json, children, c ) >= 0; c++ ) {

				int64_t at = stock::json_integer_of ( file.json, stock::json_item ( file.json, children, c ), -1 );

				if ( at >= 0 && at < child.count ( ) )
					child [ static_cast < int32_t > ( at ) ] = true;

			}

		}

		for ( int32_t i = 0; i < child.count ( ); i++ )
			if ( !child [ i ] && !gltf_node ( file, i, identity, 0, out, why ) )
				return false;

	} else {

		for ( int32_t i = 0; meshes >= 0 && stock::json_item ( file.json, meshes, i ) >= 0; i++ )
			if ( !gltf_mesh ( file, i, -1, -1, identity, out, why ) )
				return false;

	}

	if ( !model_valid ( out, why ) || !gltf_animations ( file, out, why ) || !gltf_skins ( file, out, why ) )
		return false;

	gltf_lamps_measure ( out );
	weaving_prune ( out );
	model_bounds ( out );

	return true;

}

void models::gltf_fixtures ( const gltf_file& file, int32_t node, model& out ) {

	const stock::json_document& json = file.json;
	int32_t found = stock::json_item ( json, stock::json_member ( json, 0, "nodes" ), node );
	int32_t camera = stock::json_item ( json, stock::json_member ( json, 0, "cameras" ), gltf_child ( json, found, "camera", -1 ) );
	int32_t lens = stock::json_member ( json, camera, "perspective" );
	int32_t named = stock::json_member ( json, stock::json_member ( json, found, "extensions" ), "KHR_lights_punctual" );
	int32_t lights = stock::json_member ( json, stock::json_member ( json, stock::json_member ( json, 0, "extensions" ), "KHR_lights_punctual" ), "lights" );
	int32_t light = stock::json_item ( json, lights, gltf_child ( json, named, "light", -1 ) );

	if ( lens >= 0 && out.cameras.count ( ) + out.lamps.count ( ) < MODEL_FIXTURES_MOST ) {

		model_camera made;

		made.node = node;
		made.field = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, lens, "yfov" ), 1.0 ) / stock::radians_per_degree, made.field );
		made.near = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, lens, "znear" ), made.near ), made.near );
		made.far = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, lens, "zfar" ), made.far ), made.far );
		fixture_camera_settle ( made );
		out.cameras.push ( made );

	}

	if ( light >= 0 && out.cameras.count ( ) + out.lamps.count ( ) < MODEL_FIXTURES_MOST ) {

		model_lamp made;

		made.node = node;
		gltf_lamp ( file, light, made );
		out.lamps.push ( made );

	}

}

void models::gltf_lamp ( const gltf_file& file, int32_t light, model_lamp& made ) {

	const stock::json_document& json = file.json;
	const char* type = stock::json_text_of ( json, stock::json_member ( json, light, "type" ) );
	int32_t color = stock::json_member ( json, light, "color" );
	int32_t spot = stock::json_member ( json, light, "spot" );

	made.kind = type && stock::equal ( type, "point" ) ? lamp_kind::POINT : type && stock::equal ( type, "spot" ) ? lamp_kind::SPOT : lamp_kind::SUN;
	made.strength = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, light, "intensity" ), 1.0 ), 1.0f );
	made.range = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, light, "range" ), 0.0 ), 0.0f );
	made.inner = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, spot, "innerConeAngle" ), 0.0 ) * 2.0 / stock::radians_per_degree, 0.0f );
	made.cone = fixture_real ( stock::json_number_of ( json, stock::json_member ( json, spot, "outerConeAngle" ), 0.25 * stock::pi ) * 2.0 / stock::radians_per_degree, 90.0f );

	for ( int32_t i = 0; i < 3; i++ )
		made.color [ i ] = fixture_real ( stock::json_number_of ( json, stock::json_item ( json, color, i ), 1.0 ), 1.0f );

}

void models::gltf_lamps_measure ( model& out ) {

	float unit = 1.0f / ( FIXTURE_LUMENS_PER_WATT * stock::pi_float );
	bool seen = false;

	for ( const model_lamp& lamp : out.lamps )
		seen = seen || lamp.strength * unit >= ( lamp.kind == lamp_kind::SUN ? GLTF_DIM_SUN : GLTF_DIM_LAMP );

	for ( model_lamp& lamp : out.lamps ) {

		lamp.strength *= seen ? unit : 1.0f / stock::pi_float;

		if ( lamp.kind != lamp_kind::SUN )
			fixture_lamp_reach ( lamp, lamp.strength, lamp.range );

		fixture_lamp_settle ( lamp );

	}

}

bool models::gltf_split ( const uint8_t* bytes, int64_t size, const char*& json, int32_t& json_size, const uint8_t*& binary, int64_t& binary_size, stock::text& why ) {

	uint32_t head [ 3 ] = { };

	if ( size < 20 ) {

		why = stock::text ( "the GLB file is too short" );

		return false;

	}

	stock::bytes_copy ( head, bytes, 12 );

	if ( head [ 0 ] != GLTF_MAGIC || head [ 1 ] != 2u || static_cast < int64_t > ( head [ 2 ] ) > size ) {

		why = stock::text ( "the GLB header is not version 2 or claims more bytes than the file has" );

		return false;

	}

	int64_t at = 12;
	int64_t end = static_cast < int64_t > ( head [ 2 ] );

	json = nullptr;
	binary = nullptr;
	binary_size = 0;

	while ( at + 8 <= end ) {

		uint32_t chunk [ 2 ] = { };

		stock::bytes_copy ( chunk, bytes + at, 8 );

		int64_t length = static_cast < int64_t > ( chunk [ 0 ] );

		if ( at + 8 + length > end ) {

			why = stock::text ( "a GLB chunk runs past the end of the file" );

			return false;

		}

		if ( chunk [ 1 ] == GLTF_JSON_CHUNK && !json ) {

			json = reinterpret_cast < const char* > ( bytes + at + 8 );
			json_size = static_cast < int32_t > ( length );

		} else if ( chunk [ 1 ] == GLTF_BIN_CHUNK && !binary ) {

			binary = bytes + at + 8;
			binary_size = length;

		}

		at += 8 + ( ( length + 3 ) & ~3ll );

	}

	if ( !json ) {

		why = stock::text ( "the GLB file has no JSON chunk" );

		return false;

	}

	return true;

}

bool models::gltf_buffers ( gltf_file& file, const uint8_t* binary, int64_t binary_size, stock::text& why ) {

	int32_t buffers = stock::json_member ( file.json, 0, "buffers" );

	for ( int32_t i = 0; buffers >= 0 && stock::json_item ( file.json, buffers, i ) >= 0; i++ ) {

		int32_t buffer = stock::json_item ( file.json, buffers, i );
		const char* uri = stock::json_text_of ( file.json, stock::json_member ( file.json, buffer, "uri" ) );
		int64_t length = stock::json_integer_of ( file.json, stock::json_member ( file.json, buffer, "byteLength" ), -1 );
		stock::list < uint8_t > bytes;

		if ( !uri && i == 0 && binary ) {

			bytes.add ( binary, static_cast < int32_t > ( binary_size ) );

		} else if ( !uri && gltf_packing ( file, buffer ) >= 0 ) {

			length = 0;

		} else if ( !uri || !gltf_uri_bytes ( file, uri, bytes, why ) ) {

			if ( why.empty ( ) )
				why = stock::writer ( ).add ( "buffer " ).number ( i ).add ( " has nothing to read" ).take ( );

			return false;

		}

		if ( length < 0 || bytes.count ( ) < length ) {

			why = stock::writer ( ).add ( "buffer " ).number ( i ).add ( " is shorter than its byteLength" ).take ( );

			return false;

		}

		file.buffers.push ( stock::move ( bytes ) );

	}

	return true;

}

bool models::gltf_uri_bytes ( const gltf_file& file, const char* uri, stock::list < uint8_t >& out, stock::text& why ) {

	stock::text named ( uri );

	if ( named.starts ( "data:" ) ) {

		int32_t comma = named.find ( "," );

		if ( comma < 0 || named.find ( ";base64" ) < 0 || !stock::base64_read ( named.get ( ) + comma + 1, named.size ( ) - comma - 1, out ) ) {

			why = stock::text ( "a data URI is not base64" );

			return false;

		}

		return true;

	}

	stock::text relative;

	if ( !gltf_uri_file ( uri, relative, why ) )
		return false;

	stock::text path = stock::path_join ( file.folder, relative );

	if ( !content::mounting_fits ( path, GLTF_FILE_MOST, "a buffer file", why ) )
		return false;

	if ( content::mounting_load ( path, out ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read the buffer file " ).add ( path ).take ( );

		return false;

	}

	return true;

}

bool models::gltf_uri_file ( const char* uri, stock::text& relative, stock::text& why ) {

	stock::text named ( uri );
	stock::writer plain;

	for ( int32_t i = 0; i < named.size ( ); i++ ) {

		if ( named [ i ] == '%' && i + 2 < named.size ( ) ) {

			int32_t high = stock::lower ( named [ i + 1 ] );
			int32_t low = stock::lower ( named [ i + 2 ] );
			int32_t value = ( high >= 'a' ? high - 'a' + 10 : high - '0' ) * 16 + ( low >= 'a' ? low - 'a' + 10 : low - '0' );

			plain.letter ( static_cast < char > ( value ) );
			i += 2;

			continue;

		}

		plain.letter ( named [ i ] );

	}

	relative = stock::text ( plain.get ( ), plain.size ( ) );

	if ( relative.find ( ".." ) >= 0 || relative.find ( ":" ) >= 0 || relative.starts ( "/" ) || relative.starts ( "\\" ) ) {

		why = stock::writer ( ).add ( "the buffer file " ).add ( relative ).add ( " is outside the glTF's folder" ).take ( );

		return false;

	}

	return true;

}

int32_t models::gltf_component_size ( int32_t component ) {

	if ( component == GLTF_BYTE || component == GLTF_UNSIGNED_BYTE )
		return 1;

	if ( component == GLTF_SHORT || component == GLTF_UNSIGNED_SHORT )
		return 2;

	if ( component == GLTF_UNSIGNED_INT || component == GLTF_FLOAT )
		return 4;

	return 0;

}

int32_t models::gltf_type_size ( const char* type ) {

	stock::text named ( type ? type : "" );

	if ( named == "SCALAR" )
		return 1;

	if ( named == "VEC2" )
		return 2;

	if ( named == "VEC3" )
		return 3;

	if ( named == "VEC4" || named == "MAT2" )
		return 4;

	if ( named == "MAT3" )
		return 9;

	if ( named == "MAT4" )
		return 16;

	return 0;

}

bool models::gltf_accessor ( const gltf_file& file, int32_t index, gltf_view& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t accessor = stock::json_item ( json, stock::json_member ( json, 0, "accessors" ), index );

	if ( index < 0 || accessor < 0 ) {

		why = stock::writer ( ).add ( "there is no accessor " ).number ( index ).take ( );

		return false;

	}

	out.component = gltf_child ( json, accessor, "componentType", 0 );
	out.components = gltf_type_size ( stock::json_text_of ( json, stock::json_member ( json, accessor, "type" ) ) );
	out.count = gltf_child ( json, accessor, "count", 0 );
	out.normalized = stock::json_truth_of ( json, stock::json_member ( json, accessor, "normalized" ), false );

	int32_t element = gltf_component_size ( out.component ) * out.components;

	if ( element <= 0 || out.count < 0 ) {

		why = stock::writer ( ).add ( "accessor " ).number ( index ).add ( " has no readable type, component or count" ).take ( );

		return false;

	}

	if ( index < file.filled.count ( ) && file.filled [ index ] >= 0 ) {

		out.data = file.buffers [ file.filled [ index ] ].data ( );
		out.stride = element;

		return true;

	}

	if ( gltf_span ( file, gltf_child ( json, accessor, "bufferView", -1 ), gltf_child ( json, accessor, "byteOffset", 0 ), out.count, out ) )
		return true;

	why = stock::writer ( ).add ( "accessor " ).number ( index ).add ( " reaches past its buffer" ).take ( );

	return false;

}

bool models::gltf_span ( const gltf_file& file, int32_t view, int64_t offset, int32_t count, gltf_view& out ) {

	const stock::json_document& json = file.json;
	int32_t found = view < 0 ? -1 : stock::json_item ( json, stock::json_member ( json, 0, "bufferViews" ), view );
	int32_t element = gltf_component_size ( out.component ) * out.components;
	bool unpacked = view >= 0 && view < file.unpacked.count ( ) && file.unpacked [ view ] >= 0;
	int32_t buffer = unpacked ? file.unpacked [ view ] : gltf_child ( json, found, "buffer", -1 );

	if ( found < 0 || buffer < 0 || buffer >= file.buffers.count ( ) || element <= 0 || count < 0 || offset < 0 )
		return false;

	int64_t start = unpacked ? 0 : gltf_child ( json, found, "byteOffset", 0 );
	int64_t length = unpacked ? file.buffers [ buffer ].count ( ) : gltf_child ( json, found, "byteLength", 0 );

	out.stride = gltf_child ( json, unpacked ? gltf_packing ( file, found ) : found, "byteStride", 0 );
	out.stride = out.stride > 0 ? out.stride : element;

	int64_t needed = count > 0 ? static_cast < int64_t > ( out.stride ) * ( count - 1 ) + element : 0;

	if ( out.stride < element || start < 0 || length < 0 || offset + needed > length || start + length > file.buffers [ buffer ].count ( ) )
		return false;

	out.data = file.buffers [ buffer ].data ( ) + start + offset;

	return true;

}

int32_t models::gltf_packing ( const gltf_file& file, int32_t object ) {

	int32_t extensions = stock::json_member ( file.json, object, "extensions" );
	int32_t found = stock::json_member ( file.json, extensions, "EXT_meshopt_compression" );

	return found >= 0 ? found : stock::json_member ( file.json, extensions, "KHR_meshopt_compression" );

}

bool models::gltf_needs_met ( const gltf_file& file, stock::text& why ) {

	const char* const met [ ] = { "KHR_lights_punctual", "KHR_mesh_quantization", "KHR_texture_transform", "EXT_meshopt_compression", "KHR_meshopt_compression", "KHR_draco_mesh_compression", "EXT_texture_webp", "MSFT_texture_dds", "KHR_texture_basisu", "EXT_mesh_gpu_instancing", "KHR_node_visibility" };
	int32_t needs = stock::json_member ( file.json, 0, "extensionsRequired" );

	for ( int32_t one = stock::json_item ( file.json, needs, 0 ); one >= 0; one = file.json.nodes [ one ].next ) {

		const char* name = stock::json_text_of ( file.json, one );
		stock::text need ( name ? name : "" );
		bool fine = need.empty ( ) || need.starts ( "KHR_materials_" );

		for ( const char* known : met )
			fine = fine || need == known;

		if ( !fine ) {

			why = stock::writer ( ).add ( "the file needs " ).add ( need ).add ( ", which Lathe does not read; export it without that extension" ).take ( );

			return false;

		}

	}

	return true;

}

bool models::gltf_unpack ( gltf_file& file, stock::text& why ) {

	const char* const filters [ ] = { "NONE", "OCTAHEDRAL", "QUATERNION", "EXPONENTIAL", "COLOR" };
	const stock::json_document& json = file.json;
	int32_t views = stock::json_member ( json, 0, "bufferViews" );
	int32_t given = file.buffers.count ( );
	int64_t total = 0;

	for ( int32_t view = stock::json_item ( json, views, 0 ), i = 0; view >= 0; view = json.nodes [ view ].next, i++ ) {

		int32_t packed = gltf_packing ( file, view );

		file.unpacked.push ( -1 );

		if ( packed < 0 )
			continue;

		int32_t buffer = gltf_child ( json, packed, "buffer", -1 );
		int64_t start = gltf_child ( json, packed, "byteOffset", 0 );
		int64_t size = gltf_child ( json, packed, "byteLength", 0 );
		int32_t stride = gltf_child ( json, packed, "byteStride", 0 );
		int32_t count = gltf_child ( json, packed, "count", 0 );
		const char* named = stock::json_text_of ( json, stock::json_member ( json, packed, "mode" ) );
		const char* filtered = stock::json_text_of ( json, stock::json_member ( json, packed, "filter" ) );
		stock::text mode ( named ? named : "" );
		stock::text filter ( filtered ? filtered : "NONE" );
		int32_t chosen = -1;

		for ( int32_t f = 0; f < 5; f++ )
			if ( filter == filters [ f ] )
				chosen = f;

		int64_t bytes = static_cast < int64_t > ( stride ) * count;
		bool fine = buffer >= 0 && buffer < given && start >= 0 && size > 0 && start + size <= file.buffers [ buffer ].count ( ) && stride > 0 && stride <= UNPACK_STRIDE_MOST && count >= 0 && bytes <= size * UNPACK_RATIO_MOST && chosen >= 0;

		total += fine ? bytes : 0;

		if ( fine && total <= GLTF_FILLED_MOST ) {

			stock::list < uint8_t > made;
			const uint8_t* from = file.buffers [ buffer ].data ( ) + start;

			made.fill ( static_cast < int32_t > ( bytes ), 0 );

			if ( mode == "ATTRIBUTES" )
				fine = unpack_filter_fits ( static_cast < unpack_filter > ( chosen ), stride ) && unpack_attributes ( from, size, count, stride, made.data ( ) );
			else if ( mode == "TRIANGLES" )
				fine = chosen == 0 && unpack_triangles ( from, size, count, stride, made.data ( ) );
			else
				fine = chosen == 0 && mode == "INDICES" && unpack_sequence ( from, size, count, stride, made.data ( ) );

			if ( fine )
				unpack_filtered ( static_cast < unpack_filter > ( chosen ), count, stride, made.data ( ) );

			file.unpacked.back ( ) = file.buffers.count ( );
			file.buffers.push ( stock::move ( made ) );

		}

		if ( !fine || total > GLTF_FILLED_MOST ) {

			why = stock::writer ( ).add ( "the packed buffer view " ).number ( i ).add ( fine ? " unpacks to more than Lathe takes" : " is damaged" ).take ( );

			return false;

		}

	}

	return true;

}

bool models::gltf_woven ( gltf_file& file, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t accessors = stock::json_member ( json, 0, "accessors" );
	int32_t meshes = stock::json_member ( json, 0, "meshes" );
	int64_t total = 0;

	for ( int32_t accessor = stock::json_item ( json, accessors, 0 ); accessor >= 0; accessor = json.nodes [ accessor ].next )
		file.filled.push ( -1 );

	for ( int32_t mesh = stock::json_item ( json, meshes, 0 ), m = 0; mesh >= 0; mesh = json.nodes [ mesh ].next, m++ ) {

		int32_t primitives = stock::json_member ( json, mesh, "primitives" );

		for ( int32_t primitive = stock::json_item ( json, primitives, 0 ), p = 0; primitive >= 0; primitive = json.nodes [ primitive ].next, p++ ) {

			int32_t packing = stock::json_member ( json, stock::json_member ( json, primitive, "extensions" ), "KHR_draco_mesh_compression" );

			if ( packing < 0 || gltf_woven_one ( file, primitive, packing, total, why ) )
				continue;

			why = stock::writer ( ).add ( "the Draco data of mesh " ).number ( m ).add ( ", part " ).number ( p ).add ( ", cannot be read: " ).add ( why ).take ( );

			return false;

		}

	}

	return true;

}

bool models::gltf_woven_one ( gltf_file& file, int32_t primitive, int32_t packing, int64_t& total, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t accessors = stock::json_member ( json, 0, "accessors" );
	int32_t views = stock::json_member ( json, 0, "bufferViews" );
	int32_t view = gltf_child ( json, packing, "bufferView", -1 );
	int32_t uses = stock::json_member ( json, primitive, "attributes" );
	int32_t named = stock::json_member ( json, packing, "attributes" );
	int32_t indices = gltf_child ( json, primitive, "indices", -1 );
	int32_t corners = gltf_child ( json, indices < 0 ? -1 : stock::json_item ( json, accessors, indices ), "count", 0 );
	int32_t points = gltf_child ( json, stock::json_item ( json, accessors, gltf_child ( json, uses, "POSITION", 0 ) ), "count", 0 );
	int32_t size = gltf_child ( json, view < 0 ? -1 : stock::json_item ( json, views, view ), "byteLength", 0 );
	gltf_view bytes;
	draco_mesh made;

	bytes.component = GLTF_UNSIGNED_BYTE;

	if ( !gltf_span ( file, view, 0, size, bytes ) || bytes.stride != 1 ) {

		why = stock::text ( "it reaches past its buffer" );

		return false;

	}

	if ( corners <= 0 || corners % 3 || corners / 3 > GLTF_WOVEN_FACES_MOST || points <= 0 || points > GLTF_WOVEN_FACES_MOST || gltf_child ( json, primitive, "mode", GLTF_TRIANGLES ) != GLTF_TRIANGLES ) {

		why = stock::text ( "its accessors do not name whole triangles, or name more than Lathe takes" );

		return false;

	}

	if ( !draco_read ( bytes.data, size, corners / 3, points, made, why ) )
		return false;

	for ( int32_t use = stock::json_item ( json, named, 0 ); use >= 0; use = json.nodes [ use ].next ) {

		const char* name = stock::json_key_of ( json, use );
		const draco_attribute* from = nullptr;

		for ( const draco_attribute& one : made.attributes )
			if ( one.id == stock::json_integer_of ( json, use, -1 ) )
				from = &one;

		if ( !from || !gltf_woven_put ( file, gltf_child ( json, uses, name, -1 ), made, from, total ) ) {

			why = stock::writer ( ).add ( "its " ).add ( name ).add ( " do not match their accessor" ).take ( );

			return false;

		}

	}

	if ( gltf_woven_put ( file, indices, made, nullptr, total ) )
		return true;

	why = stock::text ( "its triangles do not match their accessor" );

	return false;

}

bool models::gltf_woven_put ( gltf_file& file, int32_t index, const draco_mesh& made, const draco_attribute* from, int64_t& total ) {

	const stock::json_document& json = file.json;
	int32_t accessor = index < 0 ? -1 : stock::json_item ( json, stock::json_member ( json, 0, "accessors" ), index );
	int32_t component = gltf_child ( json, accessor, "componentType", 0 );
	int32_t parts = gltf_type_size ( stock::json_text_of ( json, stock::json_member ( json, accessor, "type" ) ) );
	int32_t count = from ? made.faces.points : made.faces.faces * 3;
	int32_t step = gltf_component_size ( component );
	stock::list < uint8_t > data;

	total += static_cast < int64_t > ( step ) * parts * count;

	if ( accessor < 0 || step <= 0 || gltf_child ( json, accessor, "count", 0 ) != count || parts != ( from ? from->parts : 1 ) || total > GLTF_FILLED_MOST )
		return false;

	data.fill ( step * parts * count, 0 );

	for ( int32_t e = 0; e < count; e++ ) {

		double row [ DRACO_PARTS_MOST ] = { };

		if ( from )
			draco_number ( made, *from, e, row );
		else
			row [ 0 ] = made.faces.point_of [ e ];

		for ( int32_t k = 0; k < parts; k++ )
			if ( !gltf_put ( component, row [ k ], data.data ( ) + ( static_cast < int64_t > ( e ) * parts + k ) * step ) )
				return false;

	}

	file.filled [ index ] = file.buffers.count ( );
	file.buffers.push ( stock::move ( data ) );

	return true;

}

bool models::gltf_put ( int32_t component, double value, uint8_t* out ) {

	const double least = component == GLTF_BYTE ? -128.0 : component == GLTF_SHORT ? -32768.0 : 0.0;
	const double most = component == GLTF_BYTE ? 127.0 : component == GLTF_UNSIGNED_BYTE ? 255.0 : component == GLTF_SHORT ? 32767.0 : component == GLTF_UNSIGNED_SHORT ? 65535.0 : 4294967295.0;

	if ( component == GLTF_FLOAT ) {

		stock::write_le32 ( out, stock::float_bits ( static_cast < float > ( value ) ) );

		return true;

	}

	if ( !( value >= least && value <= most ) )
		return false;

	uint32_t whole = static_cast < uint32_t > ( static_cast < int64_t > ( value ) );

	for ( int32_t b = 0; b < gltf_component_size ( component ); b++ )
		out [ b ] = static_cast < uint8_t > ( whole >> ( b * 8 ) );

	return true;

}

bool models::gltf_fill ( gltf_file& file, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t accessors = stock::json_member ( json, 0, "accessors" );
	int64_t total = 0;

	for ( int32_t accessor = stock::json_item ( json, accessors, 0 ), i = 0; accessor >= 0; accessor = json.nodes [ accessor ].next, i++ ) {

		int32_t sparse = stock::json_member ( json, accessor, "sparse" );
		int32_t under = gltf_child ( json, accessor, "bufferView", -1 );
		int32_t count = gltf_child ( json, accessor, "count", 0 );
		gltf_view values;

		values.component = gltf_child ( json, accessor, "componentType", 0 );
		values.components = gltf_type_size ( stock::json_text_of ( json, stock::json_member ( json, accessor, "type" ) ) );

		int32_t element = gltf_component_size ( values.component ) * values.components;

		if ( file.filled [ i ] >= 0 || ( sparse < 0 && under >= 0 ) || element <= 0 || count < 0 )
			continue;

		total += static_cast < int64_t > ( element ) * count;

		if ( total > GLTF_FILLED_MOST ) {

			why = stock::text ( "the sparse accessors hold more than Lathe takes" );

			return false;

		}

		stock::list < uint8_t > made;
		gltf_view base = values;
		gltf_view places;
		int32_t indices = stock::json_member ( json, sparse, "indices" );
		int32_t changed = stock::json_member ( json, sparse, "values" );
		int32_t changes = gltf_child ( json, sparse, "count", 0 );
		bool fine = under < 0 || gltf_span ( file, under, gltf_child ( json, accessor, "byteOffset", 0 ), count, base );

		made.fill ( element * count, 0 );

		for ( int32_t e = 0; fine && under >= 0 && e < count; e++ )
			stock::bytes_copy ( made.data ( ) + static_cast < int64_t > ( e ) * element, base.data + static_cast < int64_t > ( e ) * base.stride, element );

		if ( fine && sparse >= 0 ) {

			places.component = gltf_child ( json, indices, "componentType", 0 );
			fine = changes >= 0 && ( places.component == GLTF_UNSIGNED_BYTE || places.component == GLTF_UNSIGNED_SHORT || places.component == GLTF_UNSIGNED_INT );
			fine = fine && gltf_span ( file, gltf_child ( json, indices, "bufferView", -1 ), gltf_child ( json, indices, "byteOffset", 0 ), changes, places );
			fine = fine && gltf_span ( file, gltf_child ( json, changed, "bufferView", -1 ), gltf_child ( json, changed, "byteOffset", 0 ), changes, values );

			for ( int32_t e = 0; fine && e < changes; e++ ) {

				uint32_t place = gltf_index ( places, e );

				fine = place < static_cast < uint32_t > ( count );

				if ( fine )
					stock::bytes_copy ( made.data ( ) + static_cast < int64_t > ( place ) * element, values.data + static_cast < int64_t > ( e ) * values.stride, element );

			}

		}

		if ( !fine ) {

			why = stock::writer ( ).add ( "the sparse accessor " ).number ( i ).add ( " reaches past its buffer or its own count" ).take ( );

			return false;

		}

		file.filled [ i ] = file.buffers.count ( );
		file.buffers.push ( stock::move ( made ) );

	}

	return true;

}

float models::gltf_value ( const gltf_view& view, int32_t element, int32_t part ) {

	const uint8_t* at = view.data + static_cast < int64_t > ( element ) * view.stride + static_cast < int64_t > ( part ) * gltf_component_size ( view.component );

	switch ( view.component ) {

		case GLTF_FLOAT: {

			float value = 0.0f;

			stock::bytes_copy ( &value, at, 4 );

			return value;

		}

		case GLTF_UNSIGNED_BYTE:
			return view.normalized ? static_cast < float > ( at [ 0 ] ) / 255.0f : static_cast < float > ( at [ 0 ] );

		case GLTF_BYTE:
			return view.normalized ? stock::max ( static_cast < float > ( static_cast < int8_t > ( at [ 0 ] ) ) / 127.0f, -1.0f ) : static_cast < float > ( static_cast < int8_t > ( at [ 0 ] ) );

		case GLTF_UNSIGNED_SHORT: {

			uint16_t value = 0;

			stock::bytes_copy ( &value, at, 2 );

			return view.normalized ? static_cast < float > ( value ) / 65535.0f : static_cast < float > ( value );

		}

		case GLTF_SHORT: {

			int16_t value = 0;

			stock::bytes_copy ( &value, at, 2 );

			return view.normalized ? stock::max ( static_cast < float > ( value ) / 32767.0f, -1.0f ) : static_cast < float > ( value );

		}

		case GLTF_UNSIGNED_INT: {

			uint32_t value = 0;

			stock::bytes_copy ( &value, at, 4 );

			return static_cast < float > ( value );

		}

		default:
			return 0.0f;

	}

}

uint32_t models::gltf_index ( const gltf_view& view, int32_t element ) {

	const uint8_t* at = view.data + static_cast < int64_t > ( element ) * view.stride;

	if ( view.component == GLTF_UNSIGNED_BYTE )
		return at [ 0 ];

	if ( view.component == GLTF_UNSIGNED_SHORT ) {

		uint16_t value = 0;

		stock::bytes_copy ( &value, at, 2 );

		return value;

	}

	uint32_t value = 0;

	stock::bytes_copy ( &value, at, 4 );

	return value;

}

int32_t models::gltf_child ( const stock::json_document& json, int32_t object, const char* name, int32_t fallback ) {

	if ( object < 0 )
		return fallback;

	int64_t value = stock::json_integer_of ( json, stock::json_member ( json, object, name ), fallback );

	return value < -2147483647ll || value > 2147483647ll ? fallback : static_cast < int32_t > ( value );

}

stock::matrix4 models::gltf_node_matrix ( const gltf_file& file, int32_t node ) {

	const stock::json_document& json = file.json;
	int32_t matrix = stock::json_member ( json, node, "matrix" );
	stock::matrix4 made;

	if ( matrix >= 0 ) {

		float values [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

		for ( int32_t i = 0; i < 16; i++ )
			values [ i ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, matrix, i ), values [ i ] ) );

		stock::bytes_copy ( &made, values, 64 );

		return made;

	}

	stock::transform placed;
	int32_t moved = stock::json_member ( json, node, "translation" );
	int32_t turned = stock::json_member ( json, node, "rotation" );
	int32_t sized = stock::json_member ( json, node, "scale" );

	if ( moved >= 0 )
		placed.position = { static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, moved, 0 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, moved, 1 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, moved, 2 ), 0.0 ) ) };

	if ( turned >= 0 )
		placed.rotation = stock::normalize ( stock::quaternion { static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, turned, 0 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, turned, 1 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, turned, 2 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, turned, 3 ), 1.0 ) ) } );

	if ( sized >= 0 )
		placed.scale = { static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, sized, 0 ), 1.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, sized, 1 ), 1.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, sized, 2 ), 1.0 ) ) };

	return stock::transform_matrix ( placed );

}

bool models::gltf_hidden ( const gltf_file& file, int32_t node, const model& made ) {

	const stock::json_document& json = file.json;
	int32_t nodes = stock::json_member ( json, 0, "nodes" );

	for ( int32_t depth = 0; node >= 0 && node < made.nodes.count ( ) && depth < GLTF_DEPTH_MOST; depth++ ) {

		int32_t extensions = stock::json_member ( json, stock::json_item ( json, nodes, node ), "extensions" );

		if ( !stock::json_truth_of ( json, stock::json_member ( json, stock::json_member ( json, extensions, "KHR_node_visibility" ), "visible" ), true ) )
			return true;

		node = made.nodes [ node ].parent;

	}

	return false;

}

bool models::gltf_node ( const gltf_file& file, int32_t node, const stock::matrix4& parent, int32_t depth, model& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t found = stock::json_item ( json, stock::json_member ( json, 0, "nodes" ), node );

	if ( node < 0 || found < 0 || depth > GLTF_DEPTH_MOST ) {

		why = stock::text ( depth > GLTF_DEPTH_MOST ? "the glTF nodes nest too deep or loop" : "a node names a node that does not exist" );

		return false;

	}

	stock::matrix4 world = parent * gltf_node_matrix ( file, found );
	int32_t mesh = gltf_child ( json, found, "mesh", -1 );
	int32_t skin = gltf_child ( json, found, "skin", -1 );
	int32_t children = stock::json_member ( json, found, "children" );

	if ( node < out.nodes.count ( ) ) {

		out.nodes [ node ].rest_world = world;

		if ( !stock::invert ( world, out.nodes [ node ].rest_inverse ) )
			out.nodes [ node ].rest_inverse = stock::matrix4 ( );

	}

	bool hidden = gltf_hidden ( file, node, out );

	if ( !hidden )
		gltf_fixtures ( file, node, out );

	if ( mesh >= 0 && !hidden && !gltf_mesh ( file, mesh, node, skin, world, out, why ) )
		return false;

	for ( int32_t i = 0; children >= 0 && stock::json_item ( json, children, i ) >= 0; i++ )
		if ( !gltf_node ( file, static_cast < int32_t > ( stock::json_integer_of ( json, stock::json_item ( json, children, i ), -1 ) ), world, depth + 1, out, why ) )
			return false;

	return true;

}

bool models::gltf_mesh ( const gltf_file& file, int32_t mesh, int32_t node, int32_t skin, const stock::matrix4& world, model& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t found = stock::json_item ( json, stock::json_member ( json, 0, "meshes" ), mesh );
	int32_t primitives = stock::json_member ( json, found, "primitives" );

	if ( found < 0 || primitives < 0 ) {

		why = stock::writer ( ).add ( "mesh " ).number ( mesh ).add ( " is missing or has no primitives" ).take ( );

		return false;

	}

	int32_t first_part = out.parts.count ( );
	int32_t first_morph = out.morphs.count ( );

	stock::list < stock::matrix4 > places;

	if ( !gltf_places ( file, node, world, places, why ) )
		return false;

	for ( int32_t i = 0; stock::json_item ( json, primitives, i ) >= 0; i++ ) {

		for ( int32_t c = 0; c < places.count ( ); c++ ) {

			int32_t before = out.parts.count ( );

			if ( !gltf_primitive ( file, stock::json_item ( json, primitives, i ), places [ c ], skin, out, why ) )
				return false;

			if ( c == 0 || before == 0 || out.parts.count ( ) != before + 1 )
				continue;

			out.parts [ before - 1 ].index_count += out.parts [ before ].index_count;
			out.parts.pop ( );

		}

	}

	for ( int32_t p = first_part; p < out.parts.count ( ); p++ )
		out.parts [ p ].node = node;

	gltf_morph_weights ( file, mesh, node, first_morph, out );

	return true;

}

bool models::gltf_places ( const gltf_file& file, int32_t node, const stock::matrix4& world, stock::list < stock::matrix4 >& out, stock::text& why ) {

	const char* const names [ 3 ] = { "TRANSLATION", "ROTATION", "SCALE" };
	const stock::json_document& json = file.json;
	int32_t found = stock::json_item ( json, stock::json_member ( json, 0, "nodes" ), node );
	int32_t many = stock::json_member ( json, stock::json_member ( json, found, "extensions" ), "EXT_mesh_gpu_instancing" );
	int32_t attributes = stock::json_member ( json, many, "attributes" );
	gltf_view views [ 3 ];
	int32_t count = -1;

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t at = gltf_child ( json, attributes, names [ k ], -1 );

		if ( at < 0 )
			continue;

		if ( !gltf_accessor ( file, at, views [ k ], why ) )
			return false;

		if ( views [ k ].components != ( k == 1 ? 4 : 3 ) || ( count >= 0 && views [ k ].count != count ) ) {

			why = stock::text ( "the copies of a mesh do not each have a place, a turn and a size" );

			return false;

		}

		count = views [ k ].count;

	}

	if ( count > GLTF_COPIES_MOST ) {

		why = stock::writer ( ).add ( "a mesh stands in " ).number ( count ).add ( " places, more than the " ).number ( GLTF_COPIES_MOST ).add ( " Lathe takes" ).take ( );

		return false;

	}

	if ( count < 0 )
		out.push ( world );

	for ( int32_t i = 0; i < count; i++ ) {

		float values [ 3 ] [ 4 ] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 0.0f } };

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t a = 0; views [ k ].data && a < views [ k ].components; a++ )
				values [ k ] [ a ] = gltf_value ( views [ k ], i, a );

		stock::transform place;

		place.position = { values [ 0 ] [ 0 ], values [ 0 ] [ 1 ], values [ 0 ] [ 2 ] };
		place.rotation = stock::normalize ( stock::quaternion { values [ 1 ] [ 0 ], values [ 1 ] [ 1 ], values [ 1 ] [ 2 ], values [ 1 ] [ 3 ] } );
		place.scale = { values [ 2 ] [ 0 ], values [ 2 ] [ 1 ], values [ 2 ] [ 2 ] };
		out.push ( world * stock::transform_matrix ( place ) );

	}

	return true;

}

bool models::gltf_tints ( const gltf_file& file, int32_t accessor, int32_t count, gltf_view& out, stock::text& why ) {

	if ( !gltf_accessor ( file, accessor, out, why ) )
		return false;

	if ( ( out.components != 3 && out.components != 4 ) || out.count != count || ( out.component != GLTF_FLOAT && out.component != GLTF_UNSIGNED_BYTE && out.component != GLTF_UNSIGNED_SHORT ) ) {

		why = stock::text ( "the vertex colors must be three or four floats, bytes or shorts for each position" );

		return false;

	}

	out.normalized = true;

	return true;

}

bool models::gltf_primitive ( const gltf_file& file, int32_t primitive, const stock::matrix4& world, int32_t skin, model& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t attributes = stock::json_member ( json, primitive, "attributes" );
	int32_t mode = gltf_child ( json, primitive, "mode", GLTF_TRIANGLES );
	gltf_view positions;
	gltf_view normals;
	gltf_view uvs;
	gltf_view indices;
	gltf_view tangents;
	gltf_view tints;
	gltf_view joints [ 2 ];
	gltf_view weights [ 2 ];
	bool has_tangents = gltf_child ( json, attributes, "TANGENT", -1 ) >= 0;
	bool has_tints = gltf_child ( json, attributes, "COLOR_0", -1 ) >= 0;
	bool has_normals = gltf_child ( json, attributes, "NORMAL", -1 ) >= 0;
	int32_t material = gltf_child ( json, primitive, "material", -1 );
	gltf_unwrap unwrap;

	gltf_unwrap_of ( file, material, unwrap );

	stock::text uv_name = stock::writer ( ).add ( "TEXCOORD_" ).number ( unwrap.set ).take ( );
	int32_t uv_at = gltf_child ( json, attributes, uv_name.get ( ), -1 );
	bool has_uvs = uv_at >= 0;
	bool has_indices = gltf_child ( json, primitive, "indices", -1 ) >= 0;
	int32_t sets = 0;

	if ( mode != GLTF_TRIANGLES && mode != GLTF_TRIANGLE_STRIP && mode != GLTF_TRIANGLE_FAN )
		return true;

	for ( int32_t s = 0; skin >= 0 && s < 2; s++ ) {

		int32_t joint_at = gltf_child ( json, attributes, s == 0 ? "JOINTS_0" : "JOINTS_1", -1 );
		int32_t weight_at = gltf_child ( json, attributes, s == 0 ? "WEIGHTS_0" : "WEIGHTS_1", -1 );

		if ( joint_at < 0 || weight_at < 0 )
			break;

		if ( !gltf_accessor ( file, joint_at, joints [ s ], why ) || !gltf_accessor ( file, weight_at, weights [ s ], why ) )
			return false;

		if ( joints [ s ].components != 4 || weights [ s ].components != 4 || ( joints [ s ].component != GLTF_UNSIGNED_BYTE && joints [ s ].component != GLTF_UNSIGNED_SHORT ) ) {

			why = stock::text ( "joints must be four unsigned bytes or shorts and weights four values" );

			return false;

		}

		sets++;

	}

	if ( sets == 0 )
		skin = -1;

	if ( !gltf_accessor ( file, gltf_child ( json, attributes, "POSITION", -1 ), positions, why ) )
		return false;

	if ( positions.components != 3 || positions.component == GLTF_UNSIGNED_INT ) {

		why = stock::text ( "positions must be three floats, shorts or bytes" );

		return false;

	}

	if ( has_tangents && ( !gltf_accessor ( file, gltf_child ( json, attributes, "TANGENT", -1 ), tangents, why ) || tangents.components != 4 || tangents.count != positions.count ) ) {

		if ( why.empty ( ) )
			why = stock::text ( "the tangents do not match the positions" );

		return false;

	}

	if ( ( has_normals && !gltf_accessor ( file, gltf_child ( json, attributes, "NORMAL", -1 ), normals, why ) ) || ( has_uvs && !gltf_accessor ( file, uv_at, uvs, why ) ) || ( has_indices && !gltf_accessor ( file, gltf_child ( json, primitive, "indices", -1 ), indices, why ) ) )
		return false;

	if ( ( has_normals && ( normals.components != 3 || normals.count != positions.count ) ) || ( has_uvs && ( uvs.components != 2 || uvs.count != positions.count ) ) || ( has_indices && indices.components != 1 ) ) {

		why = stock::text ( "the normals, texture coordinates or indices do not match the positions" );

		return false;

	}

	if ( has_tints && !gltf_tints ( file, gltf_child ( json, attributes, "COLOR_0", -1 ), positions.count, tints, why ) )
		return false;

	for ( int32_t s = 0; s < sets; s++ ) {

		if ( joints [ s ].count != positions.count || weights [ s ].count != positions.count ) {

			why = stock::text ( "the joints or weights do not match the positions" );

			return false;

		}

	}

	if ( static_cast < int64_t > ( out.vertices.count ( ) ) + positions.count > MODEL_VERTICES_MOST ) {

		why = stock::text ( "the model has more vertices than Lathe takes" );

		return false;

	}

	int32_t base = out.vertices.count ( );
	int32_t first_index = out.indices.count ( );
	int32_t listed = has_indices ? indices.count : positions.count;

	for ( int32_t v = 0; v < positions.count; v++ ) {

		model_vertex one;

		for ( int32_t a = 0; a < 3; a++ ) {

			one.position [ a ] = gltf_value ( positions, v, a );
			one.normal [ a ] = has_normals ? gltf_value ( normals, v, a ) : 0.0f;

		}

		if ( has_uvs ) {

			float u = gltf_value ( uvs, v, 0 );
			float d = gltf_value ( uvs, v, 1 );

			one.uv [ 0 ] = unwrap.across [ 0 ] * u + unwrap.across [ 1 ] * d + unwrap.across [ 2 ];
			one.uv [ 1 ] = unwrap.down [ 0 ] * u + unwrap.down [ 1 ] * d + unwrap.down [ 2 ];

		}

		for ( int32_t a = 0; has_tangents && a < 4; a++ )
			one.tangent [ a ] = gltf_value ( tangents, v, a );

		for ( int32_t a = 0; has_tints && a < tints.components; a++ )
			one.tint [ a ] = model_tint ( gltf_value ( tints, v, a ) );

		out.vertices.push ( one );

	}

	for ( int32_t i = 0; i < listed; i++ ) {

		uint32_t index = has_indices ? gltf_index ( indices, i ) : static_cast < uint32_t > ( i );

		if ( index >= static_cast < uint32_t > ( positions.count ) ) {

			why = stock::text ( "an index names a vertex past the positions" );

			return false;

		}

	}

	bool flipped = skin < 0 && stock::determinant ( world ) < 0.0f;

	for ( int32_t i = 0; i < listed; i++ ) {

		int32_t corner [ 3 ] = { -1, -1, -1 };

		if ( mode == GLTF_TRIANGLES ) {

			if ( i % 3 != 0 || i + 2 >= listed )
				continue;

			corner [ 0 ] = i;
			corner [ 1 ] = i + 1;
			corner [ 2 ] = i + 2;

		} else if ( mode == GLTF_TRIANGLE_STRIP ) {

			if ( i + 2 >= listed )
				continue;

			corner [ 0 ] = i;
			corner [ 1 ] = i % 2 == 0 ? i + 1 : i + 2;
			corner [ 2 ] = i % 2 == 0 ? i + 2 : i + 1;

		} else {

			if ( i == 0 || i + 1 >= listed )
				continue;

			corner [ 0 ] = 0;
			corner [ 1 ] = i;
			corner [ 2 ] = i + 1;

		}

		if ( flipped ) {

			int32_t swap = corner [ 1 ];

			corner [ 1 ] = corner [ 2 ];
			corner [ 2 ] = swap;

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.indices.push ( static_cast < uint32_t > ( base ) + ( has_indices ? gltf_index ( indices, corner [ k ] ) : static_cast < uint32_t > ( corner [ k ] ) ) );

	}

	if ( !has_normals )
		model_normals ( out, base, first_index );

	if ( !has_tangents )
		model_tangents ( out, base, first_index );

	if ( !gltf_targets ( file, primitive, base, positions.count, skin < 0 ? &world : nullptr, out, why ) )
		return false;

	if ( skin >= 0 )
		gltf_binds ( joints, weights, sets, skin, base, out );
	else
		model_place ( out, base, world );

	model_part part;

	part.first_index = first_index;
	part.index_count = out.indices.count ( ) - first_index;
	part.skin = skin;
	gltf_material ( file, material, unwrap.set, part, out );

	if ( !has_tints && gltf_material_has ( file, material, "KHR_materials_unlit" ) )
		gltf_unlit ( part );

	if ( part.index_count > 0 )
		out.parts.push ( part );

	return true;

}

bool models::gltf_targets ( const gltf_file& file, int32_t primitive, int32_t base, int32_t count, const stock::matrix4* world, model& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t targets = stock::json_member ( json, primitive, "targets" );
	stock::matrix3 bending;
	stock::matrix3 turning;

	if ( world ) {

		bending = stock::upper ( *world );

		if ( !stock::normal_matrix ( *world, turning ) )
			turning = bending;

	}

	for ( int32_t t = 0; stock::json_item ( json, targets, t ) >= 0; t++ ) {

		int32_t target = stock::json_item ( json, targets, t );
		int32_t moved = gltf_child ( json, target, "POSITION", -1 );
		int32_t turned = gltf_child ( json, target, "NORMAL", -1 );
		gltf_view positions;
		gltf_view normals;
		model_morph made;

		if ( t >= MODEL_MORPHS_MOST ) {

			why = stock::text ( "a mesh has more morph targets than Lathe takes" );

			return false;

		}

		if ( ( moved >= 0 && !gltf_accessor ( file, moved, positions, why ) ) || ( turned >= 0 && !gltf_accessor ( file, turned, normals, why ) ) )
			return false;

		if ( ( moved >= 0 && ( positions.components != 3 || positions.count != count ) ) || ( turned >= 0 && ( normals.components != 3 || normals.count != count ) ) ) {

			why = stock::writer ( ).add ( "morph target " ).number ( t ).add ( " does not have three numbers for each of the mesh's points" ).take ( );

			return false;

		}

		made.target = t;
		made.first_vertex = base;
		made.count = count;
		made.bound = world == nullptr;
		made.positions.fill ( count * 3, 0.0f );
		made.normals.fill ( count * 3, 0.0f );

		for ( int32_t v = 0; v < count; v++ ) {

			stock::vector3 move = { 0.0f, 0.0f, 0.0f };
			stock::vector3 bend = { 0.0f, 0.0f, 0.0f };

			if ( moved >= 0 )
				move = { gltf_value ( positions, v, 0 ), gltf_value ( positions, v, 1 ), gltf_value ( positions, v, 2 ) };

			if ( turned >= 0 )
				bend = { gltf_value ( normals, v, 0 ), gltf_value ( normals, v, 1 ), gltf_value ( normals, v, 2 ) };

			if ( world ) {

				const float* normal = out.vertices [ base + v ].normal;

				move = bending * move;
				bend = model_bend ( turning, { normal [ 0 ], normal [ 1 ], normal [ 2 ] }, bend );

			}

			made.positions [ v * 3 ] = move.x;
			made.positions [ v * 3 + 1 ] = move.y;
			made.positions [ v * 3 + 2 ] = move.z;
			made.normals [ v * 3 ] = bend.x;
			made.normals [ v * 3 + 1 ] = bend.y;
			made.normals [ v * 3 + 2 ] = bend.z;

		}

		if ( turned < 0 )
			made.normals.clear ( );

		out.morphs.push ( stock::move ( made ) );

	}

	return true;

}

void models::gltf_morph_weights ( const gltf_file& file, int32_t mesh, int32_t node, int32_t first_morph, model& out ) {

	const stock::json_document& json = file.json;
	int32_t found = stock::json_item ( json, stock::json_member ( json, 0, "meshes" ), mesh );
	int32_t targets = 0;

	for ( int32_t m = first_morph; m < out.morphs.count ( ); m++ ) {

		out.morphs [ m ].node = node;
		targets = stock::max ( targets, out.morphs [ m ].target + 1 );

	}

	if ( node < 0 || node >= out.nodes.count ( ) || targets == 0 )
		return;

	int32_t given = stock::json_member ( json, stock::json_item ( json, stock::json_member ( json, 0, "nodes" ), node ), "weights" );
	int32_t names = stock::json_member ( json, stock::json_member ( json, found, "extras" ), "targetNames" );
	model_node& holder = out.nodes [ node ];

	if ( given < 0 )
		given = stock::json_member ( json, found, "weights" );

	holder.weights.fill ( targets, 0.0f );
	holder.morph_names.clear ( );

	for ( int32_t t = 0; t < targets; t++ ) {

		const char* name = stock::json_text_of ( json, stock::json_item ( json, names, t ) );

		holder.weights [ t ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, given, t ), 0.0 ) );
		holder.morph_names.push ( stock::text ( name ? name : "" ) );

	}

}

void models::gltf_binds ( const gltf_view* joints, const gltf_view* weights, int32_t sets, int32_t skin, int32_t base, model& out ) {

	while ( out.binds.count ( ) < base )
		out.binds.push ( model_bind ( ) );

	for ( int32_t v = base; v < out.vertices.count ( ); v++ ) {

		const model_vertex& one = out.vertices [ v ];
		model_bind bind;
		int32_t picked [ MODEL_INFLUENCES * 2 ] = { };
		float held [ MODEL_INFLUENCES * 2 ] = { };

		for ( int32_t s = 0; s < sets; s++ ) {

			for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

				picked [ s * MODEL_INFLUENCES + k ] = static_cast < int32_t > ( gltf_value ( joints [ s ], v - base, k ) );
				held [ s * MODEL_INFLUENCES + k ] = gltf_value ( weights [ s ], v - base, k );

			}

		}

		model_influences_keep ( picked, held, sets * MODEL_INFLUENCES );

		for ( int32_t a = 0; a < 3; a++ ) {

			bind.position [ a ] = one.position [ a ];
			bind.normal [ a ] = one.normal [ a ];

		}

		for ( int32_t a = 0; a < 4; a++ )
			bind.tangent [ a ] = one.tangent [ a ];

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			bind.joints [ k ] = picked [ k ];
			bind.weights [ k ] = held [ k ];

		}

		bind.skin = skin;
		out.binds.push ( bind );

	}

}

bool models::gltf_skins ( const gltf_file& file, model& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t skins = stock::json_member ( json, 0, "skins" );

	for ( int32_t s = 0; stock::json_item ( json, skins, s ) >= 0; s++ ) {

		int32_t found = stock::json_item ( json, skins, s );
		int32_t joints = stock::json_member ( json, found, "joints" );
		int32_t binding = gltf_child ( json, found, "inverseBindMatrices", -1 );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, found, "name" ) );
		model_skin made;

		made.name = stock::text ( name ? name : "" );

		for ( int32_t j = 0; stock::json_item ( json, joints, j ) >= 0; j++ ) {

			int64_t node = stock::json_integer_of ( json, stock::json_item ( json, joints, j ), -1 );

			if ( node < 0 || node >= out.nodes.count ( ) || made.joints.count ( ) >= MODEL_JOINTS_MOST ) {

				why = stock::text ( node < 0 || node >= out.nodes.count ( ) ? "a skin names a joint node that does not exist" : "a skin has more joints than Lathe takes" );

				return false;

			}

			made.joints.push ( static_cast < int32_t > ( node ) );

		}

		if ( binding >= 0 ) {

			gltf_view matrices;

			if ( !gltf_accessor ( file, binding, matrices, why ) )
				return false;

			if ( matrices.components != 16 || matrices.component != GLTF_FLOAT || matrices.count < made.joints.count ( ) ) {

				why = stock::text ( "a skin's inverse bind matrices must be one float 4x4 matrix per joint" );

				return false;

			}

			for ( int32_t j = 0; j < made.joints.count ( ); j++ ) {

				stock::matrix4 one;

				for ( int32_t c = 0; c < 4; c++ )
					one.columns [ c ] = { gltf_value ( matrices, j, c * 4 ), gltf_value ( matrices, j, c * 4 + 1 ), gltf_value ( matrices, j, c * 4 + 2 ), gltf_value ( matrices, j, c * 4 + 3 ) };

				made.inverse_binds.push ( one );

			}

		}

		out.skins.push ( made );

	}

	if ( out.binds.empty ( ) )
		return true;

	while ( out.binds.count ( ) < out.vertices.count ( ) )
		out.binds.push ( model_bind ( ) );

	for ( const model_bind& bind : out.binds ) {

		if ( bind.skin < 0 )
			continue;

		if ( bind.skin >= out.skins.count ( ) ) {

			why = stock::text ( "a node names a skin that does not exist" );

			return false;

		}

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			if ( bind.weights [ k ] > 0.0f && ( bind.joints [ k ] < 0 || bind.joints [ k ] >= out.skins [ bind.skin ].joints.count ( ) ) ) {

				why = stock::text ( "a vertex names a joint past its skin's joints" );

				return false;

			}

		}

	}

	model_skin_rest ( out );

	return true;

}

int32_t models::gltf_uv_set ( const gltf_file& file, int32_t use ) {

	int32_t placed = stock::json_member ( file.json, stock::json_member ( file.json, use, "extensions" ), "KHR_texture_transform" );

	return gltf_child ( file.json, placed, "texCoord", gltf_child ( file.json, use, "texCoord", 0 ) );

}

int32_t models::gltf_source ( const gltf_file& file, int32_t use, int32_t set ) {

	const stock::json_document& json = file.json;
	int32_t index = gltf_child ( json, use, "index", -1 );
	int32_t texture = index < 0 ? -1 : stock::json_item ( json, stock::json_member ( json, 0, "textures" ), index );
	int32_t extensions = stock::json_member ( json, texture, "extensions" );

	if ( texture < 0 || gltf_uv_set ( file, use ) != set )
		return -1;

	int32_t dds = gltf_child ( json, stock::json_member ( json, extensions, "MSFT_texture_dds" ), "source", -1 );
	int32_t basis = gltf_child ( json, stock::json_member ( json, extensions, "KHR_texture_basisu" ), "source", dds );
	int32_t webp = gltf_child ( json, stock::json_member ( json, extensions, "EXT_texture_webp" ), "source", basis );

	return gltf_child ( json, texture, "source", webp );

}

void models::gltf_unwrap_of ( const gltf_file& file, int32_t material, gltf_unwrap& out ) {

	const stock::json_document& json = file.json;
	int32_t found = material >= 0 ? stock::json_item ( json, stock::json_member ( json, 0, "materials" ), material ) : -1;
	int32_t surface = stock::json_member ( json, found, "pbrMetallicRoughness" );
	int32_t gloss = stock::json_member ( json, stock::json_member ( json, found, "extensions" ), "KHR_materials_pbrSpecularGlossiness" );
	const int32_t uses [ ] = { stock::json_member ( json, gloss, "diffuseTexture" ), stock::json_member ( json, gloss, "specularGlossinessTexture" ), stock::json_member ( json, surface, "baseColorTexture" ), stock::json_member ( json, found, "normalTexture" ), stock::json_member ( json, surface, "metallicRoughnessTexture" ), stock::json_member ( json, found, "emissiveTexture" ), stock::json_member ( json, found, "occlusionTexture" ) };

	for ( int32_t use : uses ) {

		if ( use < 0 )
			continue;

		int32_t placed = stock::json_member ( json, stock::json_member ( json, use, "extensions" ), "KHR_texture_transform" );
		int32_t offset = stock::json_member ( json, placed, "offset" );
		int32_t scale = stock::json_member ( json, placed, "scale" );
		float size [ 2 ] = { 1.0f, 1.0f };
		float move [ 2 ] = { 0.0f, 0.0f };
		float turned = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, placed, "rotation" ), 0.0 ) );
		float sine = 0.0f;
		float cosine = 1.0f;

		for ( int32_t a = 0; a < 2; a++ ) {

			size [ a ] = scale < 0 ? 1.0f : static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, scale, a ), 1.0 ) );
			move [ a ] = offset < 0 ? 0.0f : static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, offset, a ), 0.0 ) );

		}

		if ( turned != 0.0f )
			stock::sin_cos ( turned, sine, cosine );

		out.set = stock::max ( gltf_uv_set ( file, use ), 0 );
		out.across [ 0 ] = cosine * size [ 0 ];
		out.across [ 1 ] = sine * size [ 1 ];
		out.across [ 2 ] = move [ 0 ];
		out.down [ 0 ] = -sine * size [ 0 ];
		out.down [ 1 ] = cosine * size [ 1 ];
		out.down [ 2 ] = move [ 1 ];

		return;

	}

}

void models::gltf_material ( const gltf_file& file, int32_t material, int32_t set, model_part& part, model& made ) {

	const stock::json_document& json = file.json;
	int32_t found = material >= 0 ? stock::json_item ( json, stock::json_member ( json, 0, "materials" ), material ) : -1;

	if ( found < 0 )
		return;

	const char* name = stock::json_text_of ( json, stock::json_member ( json, found, "name" ) );
	int32_t surface = stock::json_member ( json, found, "pbrMetallicRoughness" );
	int32_t base = stock::json_member ( json, surface, "baseColorFactor" );

	part.material = stock::text ( name ? name : "" );
	part.metal = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, surface, "metallicFactor" ), 1.0 ) );
	part.rough = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, surface, "roughnessFactor" ), 1.0 ) );

	for ( int32_t i = 0; base >= 0 && i < 4; i++ )
		part.color [ i ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, base, i ), 1.0 ) );

	int32_t source = gltf_source ( file, stock::json_member ( json, surface, "baseColorTexture" ), set );
	int32_t bumpy = stock::json_member ( json, found, "normalTexture" );
	int32_t bump_source = gltf_source ( file, bumpy, set );
	int32_t finish_source = gltf_source ( file, stock::json_member ( json, surface, "metallicRoughnessTexture" ), set );

	if ( source >= 0 )
		part.image = gltf_image ( file, source, made );

	if ( bump_source >= 0 ) {

		part.bumps = gltf_image ( file, bump_source, made );
		part.bump_scale = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, bumpy, "scale" ), 1.0 ) );

	}

	if ( finish_source >= 0 )
		part.finish = gltf_image ( file, finish_source, made );

	int32_t glowing = stock::json_member ( json, found, "emissiveFactor" );
	const char* alpha = stock::json_text_of ( json, stock::json_member ( json, found, "alphaMode" ) );

	if ( alpha && stock::text ( alpha ) == "MASK" )
		part.cutout = stock::max ( static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, found, "alphaCutoff" ), 0.5 ) ), 0.0001f );

	int32_t extensions = stock::json_member ( json, found, "extensions" );
	int32_t brighter = stock::json_member ( json, extensions, "KHR_materials_emissive_strength" );
	int32_t passes = stock::json_member ( json, extensions, "KHR_materials_diffuse_transmission" );
	float boost = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, brighter, "emissiveStrength" ), 1.0 ) );

	part.thin = stock::json_number_of ( json, stock::json_member ( json, passes, "diffuseTransmissionFactor" ), 0.0 ) > 0.0;

	for ( int32_t i = 0; glowing >= 0 && i < 3; i++ )
		part.glow [ i ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, glowing, i ), 0.0 ) ) * boost;

	int32_t glow_source = gltf_source ( file, stock::json_member ( json, found, "emissiveTexture" ), set );
	int32_t shaded = stock::json_member ( json, found, "occlusionTexture" );
	int32_t shade_source = gltf_source ( file, shaded, set );

	if ( glow_source >= 0 )
		part.glow_image = gltf_image ( file, glow_source, made );

	if ( shade_source >= 0 ) {

		part.shade_image = gltf_image ( file, shade_source, made );
		part.shade_strength = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, shaded, "strength" ), 1.0 ) );

	}

	int32_t gloss = stock::json_member ( json, extensions, "KHR_materials_pbrSpecularGlossiness" );

	if ( gloss >= 0 )
		gltf_gloss ( file, gloss, material, set, part, made );

}

void models::gltf_gloss ( const gltf_file& file, int32_t gloss, int32_t material, int32_t set, model_part& part, model& made ) {

	const stock::json_document& json = file.json;
	int32_t diffuse = stock::json_member ( json, gloss, "diffuseFactor" );
	int32_t specular = stock::json_member ( json, gloss, "specularFactor" );
	int32_t diffuse_source = gltf_source ( file, stock::json_member ( json, gloss, "diffuseTexture" ), set );
	int32_t gloss_source = gltf_source ( file, stock::json_member ( json, gloss, "specularGlossinessTexture" ), set );
	weave_gloss from;

	for ( int32_t i = 0; diffuse >= 0 && i < 4; i++ )
		from.diffuse [ i ] = stock::clamp ( static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, diffuse, i ), 1.0 ) ), 0.0f, 1.0f );

	for ( int32_t i = 0; specular >= 0 && i < 3; i++ )
		from.specular [ i ] = stock::clamp ( static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, specular, i ), 1.0 ) ), 0.0f, 1.0f );

	from.gloss = stock::clamp ( static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, gloss, "glossinessFactor" ), 1.0 ) ), 0.0f, 1.0f );
	from.diffuse_image = diffuse_source >= 0 ? gltf_image ( file, diffuse_source, made ) : -1;
	from.gloss_image = gloss_source >= 0 ? gltf_image ( file, gloss_source, made ) : -1;
	part.image = -1;
	part.finish = -1;
	weaving_gloss ( made, from, stock::writer ( ).add ( part.material.empty ( ) ? "material" : part.material.get ( ) ).letter ( ' ' ).number ( material ).take ( ), part );

}

bool models::gltf_material_has ( const gltf_file& file, int32_t material, const char* extension ) {

	int32_t found = material >= 0 ? stock::json_item ( file.json, stock::json_member ( file.json, 0, "materials" ), material ) : -1;

	return stock::json_member ( file.json, stock::json_member ( file.json, found, "extensions" ), extension ) >= 0;

}

void models::gltf_unlit ( model_part& part ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		part.glow [ i ] = part.color [ i ];
		part.color [ i ] = 0.0f;

	}

	part.glow_image = part.image;
	part.metal = 0.0f;
	part.rough = 1.0f;
	part.bumps = -1;
	part.finish = -1;
	part.shade_image = -1;

}

void models::gltf_nodes ( const gltf_file& file, model& out ) {

	const stock::json_document& json = file.json;
	int32_t nodes = stock::json_member ( json, 0, "nodes" );

	for ( int32_t i = 0; stock::json_item ( json, nodes, i ) >= 0; i++ ) {

		int32_t found = stock::json_item ( json, nodes, i );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, found, "name" ) );
		model_node made;

		made.name = stock::text ( name ? name : "" );
		made.fixed = stock::json_member ( json, found, "matrix" ) >= 0;
		made.matrix = gltf_node_matrix ( file, found );

		if ( !stock::transform_from_matrix ( made.matrix, made.rest ) )
			made.rest = stock::transform ( );

		out.nodes.push ( made );

	}

	for ( int32_t i = 0; i < out.nodes.count ( ); i++ ) {

		int32_t children = stock::json_member ( json, stock::json_item ( json, nodes, i ), "children" );

		for ( int32_t c = 0; stock::json_item ( json, children, c ) >= 0; c++ ) {

			int64_t child = stock::json_integer_of ( json, stock::json_item ( json, children, c ), -1 );

			if ( child >= 0 && child < out.nodes.count ( ) && child != i )
				out.nodes [ static_cast < int32_t > ( child ) ].parent = i;

		}

	}

}

bool models::gltf_animations ( const gltf_file& file, model& out, stock::text& why ) {

	const stock::json_document& json = file.json;
	int32_t animations = stock::json_member ( json, 0, "animations" );

	for ( int32_t a = 0; stock::json_item ( json, animations, a ) >= 0; a++ ) {

		int32_t found = stock::json_item ( json, animations, a );
		int32_t samplers = stock::json_member ( json, found, "samplers" );
		int32_t channels = stock::json_member ( json, found, "channels" );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, found, "name" ) );
		model_clip clip;

		clip.name = name ? stock::text ( name ) : stock::text ( stock::writer ( ).add ( "clip " ).number ( a ).get ( ) );

		for ( int32_t c = 0; stock::json_item ( json, channels, c ) >= 0; c++ ) {

			int32_t channel = stock::json_item ( json, channels, c );
			int32_t target = stock::json_member ( json, channel, "target" );
			const char* path = stock::json_text_of ( json, stock::json_member ( json, target, "path" ) );
			int32_t sampler = stock::json_item ( json, samplers, gltf_child ( json, channel, "sampler", -1 ) );
			const char* blend = stock::json_text_of ( json, stock::json_member ( json, sampler, "interpolation" ) );
			model_channel made;
			gltf_view times;
			gltf_view values;

			if ( !path || stock::json_member ( json, target, "node" ) < 0 )
				continue;

			stock::text named = stock::text ( path );

			made.node = gltf_child ( json, target, "node", -1 );
			made.path = named == "rotation" ? MODEL_TURN : named == "scale" ? MODEL_SIZE : named == "weights" ? MODEL_WEIGHTS : MODEL_MOVE;
			made.blend = !blend ? MODEL_LINEAR : stock::text ( blend ) == "STEP" ? MODEL_STEP : stock::text ( blend ) == "CUBICSPLINE" ? MODEL_CUBIC : MODEL_LINEAR;

			if ( made.node < 0 || made.node >= out.nodes.count ( ) || sampler < 0 || !gltf_accessor ( file, gltf_child ( json, sampler, "input", -1 ), times, why ) || !gltf_accessor ( file, gltf_child ( json, sampler, "output", -1 ), values, why ) ) {

				if ( why.empty ( ) )
					why = stock::writer ( ).add ( "animation " ).number ( a ).add ( " has a channel without a node or sampler" ).take ( );

				return false;

			}

			if ( made.path == MODEL_WEIGHTS && out.nodes [ made.node ].weights.empty ( ) ) {

				why = stock::writer ( ).add ( "animation " ).number ( a ).add ( " moves the morph weights of a node without morph targets" ).take ( );

				return false;

			}

			int32_t parts = made.path == MODEL_TURN ? 4 : made.path == MODEL_WEIGHTS ? out.nodes [ made.node ].weights.count ( ) : 3;
			int64_t wanted = static_cast < int64_t > ( times.count ) * ( made.blend == MODEL_CUBIC ? 3 : 1 ) * parts;

			made.parts = parts;

			if ( times.components != 1 || static_cast < int64_t > ( values.count ) * values.components != wanted || times.count == 0 || ( made.path != MODEL_WEIGHTS && values.components != parts ) ) {

				why = stock::writer ( ).add ( "animation " ).number ( a ).add ( " has keys and values that do not match" ).take ( );

				return false;

			}

			for ( int32_t k = 0; k < times.count; k++ ) {

				made.times.push ( gltf_value ( times, k, 0 ) );
				clip.length = stock::max ( clip.length, made.times.back ( ) );

			}

			for ( int32_t v = 0; v < values.count; v++ )
				for ( int32_t p = 0; p < values.components; p++ )
					made.values.push ( gltf_value ( values, v, p ) );

			clip.channels.push ( stock::move ( made ) );

		}

		out.clips.push ( stock::move ( clip ) );

	}

	return true;

}

int32_t models::gltf_image ( const gltf_file& file, int32_t source, model& made ) {

	for ( int32_t i = 0; i < made.images.count ( ); i++ )
		if ( made.images [ i ].source == source )
			return made.images [ i ].bytes.empty ( ) ? -1 : i;

	const stock::json_document& json = file.json;
	int32_t image = stock::json_item ( json, stock::json_member ( json, 0, "images" ), source );
	const char* uri = stock::json_text_of ( json, stock::json_member ( json, image, "uri" ) );
	const char* name = stock::json_text_of ( json, stock::json_member ( json, image, "name" ) );
	int32_t chosen_view = gltf_child ( json, image, "bufferView", -1 );
	model_image found;
	stock::text why;

	found.source = source;
	found.name = stock::text ( name ? name : uri ? uri : "" );

	if ( uri ) {

		gltf_uri_bytes ( file, uri, found.bytes, why );

	} else if ( chosen_view >= 0 ) {

		int32_t view = stock::json_item ( json, stock::json_member ( json, 0, "bufferViews" ), chosen_view );
		int32_t buffer = gltf_child ( json, view, "buffer", -1 );
		int64_t start = gltf_child ( json, view, "byteOffset", 0 );
		int64_t length = gltf_child ( json, view, "byteLength", 0 );

		if ( view >= 0 && buffer >= 0 && buffer < file.buffers.count ( ) && start >= 0 && length > 0 && start + length <= file.buffers [ buffer ].count ( ) )
			found.bytes.add ( file.buffers [ buffer ].data ( ) + start, static_cast < int32_t > ( length ) );

	}

	made.images.push ( stock::move ( found ) );

	return made.images.back ( ).bytes.empty ( ) ? -1 : made.images.count ( ) - 1;

}