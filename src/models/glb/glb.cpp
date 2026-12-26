#include "models/glb/glb.h"
#include "models/embedding/embedding.h"
#include "models/fixtures/fixtures.h"
#include "models/gltf/gltf.h"
#include "os/files/files/files.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::glb_save ( const model& from, const stock::text& path, stock::text& why ) {

	bool whole = stock::equal_folded ( stock::path_extension ( path ).get ( ), "glb" );
	stock::text side = stock::writer ( ).add ( stock::path_stem ( path ) ).add ( ".bin" ).take ( );
	stock::list < uint8_t > main;
	stock::list < uint8_t > beside;

	if ( !whole && !stock::equal_folded ( stock::path_extension ( path ).get ( ), "gltf" ) ) {

		why = stock::text ( "a model is written to a .glb or .gltf file" );

		return false;

	}

	if ( !glb_write ( from, whole ? nullptr : side.get ( ), main, beside, why ) )
		return false;

	stock::text where = stock::path_join ( stock::path_parent ( path ), side );

	if ( !whole && !beside.empty ( ) && os::file_replace ( where, beside ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( where ).take ( );

		return false;

	}

	if ( os::file_replace ( path, main ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	return true;

}

bool models::glb_write ( const model& from, const char* side, stock::list < uint8_t >& out, stock::list < uint8_t >& beside, stock::text& why ) {

	glb_file file;
	stock::list < int32_t > places;

	out.clear ( );
	beside.clear ( );
	file.from = &from;
	places.fill ( from.vertices.count ( ), -1 );
	file.images.fill ( from.images.count ( ), -1 );

	for ( int32_t node = 0; node <= from.nodes.count ( ); node++ ) {

		int32_t before = file.parts.count ( );

		for ( int32_t p = 0; p < from.parts.count ( ); p++ )
			if ( glb_node_of ( from, from.parts [ p ].node ) == node && !glb_part_add ( file, p, places ) ) {

				why = file.why;

				return false;

			}

		if ( file.parts.count ( ) > before )
			file.holders.push ( node );

		file.loose = node == from.nodes.count ( ) && file.parts.count ( ) > before;

	}

	for ( const model_skin& skin : from.skins ) {

		stock::list < float > matrices;

		for ( const stock::matrix4& bind : skin.inverse_binds )
			for ( int32_t c = 0; c < 4; c++ ) {

				matrices.push ( bind.columns [ c ].x );
				matrices.push ( bind.columns [ c ].y );
				matrices.push ( bind.columns [ c ].z );
				matrices.push ( bind.columns [ c ].w );

			}

		file.binds.push ( skin.inverse_binds.count ( ) == skin.joints.count ( ) ? glb_floats ( file, matrices, 16, 0, false ) : -1 );

	}

	glb_fixtures ( file );
	glb_motion ( file );
	glb_print ( file, side );

	stock::writer& said = file.json.out;

	while ( said.size ( ) % 4 != 0 )
		said.letter ( ' ' );

	while ( file.bytes.count ( ) % 4 != 0 )
		file.bytes.push ( 0 );

	if ( !file.why.empty ( ) || static_cast < int64_t > ( said.size ( ) ) + file.bytes.count ( ) > GLB_BYTES_MOST ) {

		why = file.why.empty ( ) ? stock::text ( "the model is too large for one glTF file" ) : file.why;

		return false;

	}

	const uint8_t* letters = reinterpret_cast < const uint8_t* > ( said.get ( ) );

	if ( side ) {

		out.add ( letters, said.size ( ) );
		beside = stock::move ( file.bytes );

		return true;

	}

	bool filled = !file.bytes.empty ( );
	uint32_t words [ 5 ] = { GLTF_MAGIC, 2, static_cast < uint32_t > ( 20 + said.size ( ) + ( filled ? 8 + file.bytes.count ( ) : 0 ) ), static_cast < uint32_t > ( said.size ( ) ), GLTF_JSON_CHUNK };
	uint32_t rest [ 2 ] = { static_cast < uint32_t > ( file.bytes.count ( ) ), GLTF_BIN_CHUNK };

	out.reserve ( static_cast < int32_t > ( words [ 2 ] ) );
	out.add ( reinterpret_cast < const uint8_t* > ( words ), sizeof ( words ) );
	out.add ( letters, said.size ( ) );

	if ( filled ) {

		out.add ( reinterpret_cast < const uint8_t* > ( rest ), sizeof ( rest ) );
		out.add ( file.bytes.data ( ), file.bytes.count ( ) );

	}

	return true;

}

int32_t models::glb_node_of ( const model& from, int32_t node ) {

	return node >= 0 && node < from.nodes.count ( ) ? node : from.nodes.count ( );

}

int32_t models::glb_span_add ( glb_file& file, const void* bytes, int64_t length, int32_t target ) {

	glb_span made;

	while ( file.bytes.count ( ) % 4 != 0 )
		file.bytes.push ( 0 );

	if ( file.bytes.count ( ) + length > GLB_BYTES_MOST ) {

		file.why = stock::text ( "the model is too large for one glTF file" );

		return -1;

	}

	made.offset = file.bytes.count ( );
	made.length = static_cast < int32_t > ( length );
	made.target = target;
	file.bytes.add ( static_cast < const uint8_t* > ( bytes ), made.length );
	file.spans.push ( made );

	return file.spans.count ( ) - 1;

}

int32_t models::glb_floats ( glb_file& file, const stock::list < float >& values, int32_t parts, int32_t target, bool bounded ) {

	glb_list made;

	if ( values.empty ( ) )
		return -1;

	made.component = GLTF_FLOAT;
	made.parts = parts;
	made.count = values.count ( ) / parts;
	made.bounded = bounded;

	for ( int32_t i = 0; bounded && i < values.count ( ); i++ ) {

		if ( i < parts ) {

			made.low.push ( values [ i ] );
			made.high.push ( values [ i ] );

		}

		made.low [ i % parts ] = stock::min ( made.low [ i % parts ], values [ i ] );
		made.high [ i % parts ] = stock::max ( made.high [ i % parts ], values [ i ] );

	}

	made.span = glb_span_add ( file, values.data ( ), static_cast < int64_t > ( values.count ( ) ) * 4, target );

	if ( made.span < 0 )
		return -1;

	file.lists.push ( stock::move ( made ) );

	return file.lists.count ( ) - 1;

}

bool models::glb_part_add ( glb_file& file, int32_t part, stock::list < int32_t >& places ) {

	const model& from = *file.from;
	const model_part& one = from.parts [ part ];
	stock::list < int32_t > used;
	glb_part made;

	if ( one.first_index < 0 || one.index_count <= 0 || one.index_count > from.indices.count ( ) - one.first_index )
		return true;

	bool mirrored = one.skin < 0 && one.node >= 0 && one.node < from.nodes.count ( ) && stock::determinant ( from.nodes [ one.node ].rest_inverse ) < 0.0f;

	made.part = part;
	glb_corners ( file, one, mirrored, places, used, made );
	glb_vertices ( file, one, used, made );
	glb_targets ( file, one, places, used.count ( ), made );
	made.material = glb_material_of ( file, part );

	for ( int32_t v : used )
		places [ v ] = -1;

	file.parts.push ( stock::move ( made ) );

	return file.why.empty ( );

}

void models::glb_corners ( glb_file& file, const model_part& part, bool mirrored, stock::list < int32_t >& places, stock::list < int32_t >& used, glb_part& made ) {

	const model& from = *file.from;
	stock::list < uint32_t > corners;
	stock::list < uint16_t > small;
	glb_list listed;

	corners.reserve ( part.index_count );

	for ( int32_t i = 0; i + 2 < part.index_count; i += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t at = part.first_index + i + ( mirrored && k > 0 ? 3 - k : k );
			uint32_t vertex = from.indices [ at ];

			if ( vertex >= static_cast < uint32_t > ( from.vertices.count ( ) ) ) {

				file.why = stock::text ( "the model names a point it does not have" );

				return;

			}

			int32_t& place = places [ static_cast < int32_t > ( vertex ) ];

			if ( place < 0 ) {

				place = used.count ( );
				used.push ( static_cast < int32_t > ( vertex ) );

			}

			corners.push ( static_cast < uint32_t > ( place ) );

		}

	listed.count = corners.count ( );
	listed.component = used.count ( ) < 65535 ? GLTF_UNSIGNED_SHORT : GLTF_UNSIGNED_INT;

	if ( listed.component == GLTF_UNSIGNED_SHORT ) {

		small.reserve ( corners.count ( ) );

		for ( uint32_t corner : corners )
			small.push ( static_cast < uint16_t > ( corner ) );

		listed.span = glb_span_add ( file, small.data ( ), static_cast < int64_t > ( small.count ( ) ) * 2, GLB_INDICES );

	} else {

		listed.span = glb_span_add ( file, corners.data ( ), static_cast < int64_t > ( corners.count ( ) ) * 4, GLB_INDICES );

	}

	file.lists.push ( listed );
	made.indices = file.lists.count ( ) - 1;

}

void models::glb_vertices ( glb_file& file, const model_part& part, const stock::list < int32_t >& used, glb_part& made ) {

	const model& from = *file.from;
	bool bent = part.skin >= 0 && part.skin < from.skins.count ( ) && from.binds.count ( ) == from.vertices.count ( );
	bool placed = !bent && part.node >= 0 && part.node < from.nodes.count ( );
	stock::matrix4 back = placed ? from.nodes [ part.node ].rest_inverse : stock::matrix4 ( );
	stock::matrix3 straight = stock::upper ( back );
	stock::matrix3 turning = placed ? stock::transpose ( stock::upper ( from.nodes [ part.node ].rest_world ) ) : stock::matrix3 ( );
	float hand = stock::determinant ( straight ) < 0.0f ? -1.0f : 1.0f;
	stock::list < float > positions;
	stock::list < float > normals;
	stock::list < float > tangents;
	stock::list < float > uvs;
	stock::list < float > weights;
	stock::list < uint16_t > joints;
	stock::list < uint16_t > tints;
	bool tinted = false;

	for ( int32_t v : used ) {

		const model_vertex& one = from.vertices [ v ];
		const float* place = bent ? from.binds [ v ].position : one.position;
		const float* facing = bent ? from.binds [ v ].normal : one.normal;
		const float* along = bent ? from.binds [ v ].tangent : one.tangent;
		stock::vector3 where = stock::transform_point ( back, { place [ 0 ], place [ 1 ], place [ 2 ] } );
		stock::vector3 normal = stock::normalize ( turning * stock::vector3 { facing [ 0 ], facing [ 1 ], facing [ 2 ] } );
		stock::vector3 tangent = stock::normalize ( straight * stock::vector3 { along [ 0 ], along [ 1 ], along [ 2 ] } );
		float handed = along [ 3 ] * hand < 0.0f ? -1.0f : 1.0f;

		if ( stock::length_squared ( normal ) == 0.0f )
			normal = { 0.0f, 1.0f, 0.0f };

		if ( stock::length_squared ( tangent ) == 0.0f )
			tangent = stock::any_perpendicular ( normal );

		const float row [ 12 ] = { where.x, where.y, where.z, normal.x, normal.y, normal.z, tangent.x, tangent.y, tangent.z, handed, one.uv [ 0 ], one.uv [ 1 ] };

		positions.add ( row, 3 );
		normals.add ( row + 3, 3 );
		tangents.add ( row + 6, 4 );
		uvs.add ( row + 10, 2 );
		tints.add ( one.tint, 4 );
		tinted = tinted || model_tinted ( from, v, 1 );

		for ( int32_t k = 0; bent && k < MODEL_INFLUENCES; k++ ) {

			joints.push ( static_cast < uint16_t > ( from.binds [ v ].weights [ k ] > 0.0f ? from.binds [ v ].joints [ k ] : 0 ) );
			weights.push ( from.binds [ v ].weights [ k ] );

		}

	}

	made.positions = glb_floats ( file, positions, 3, GLB_VERTICES, true );
	made.normals = glb_floats ( file, normals, 3, GLB_VERTICES, false );
	made.tangents = glb_floats ( file, tangents, 4, GLB_VERTICES, false );
	made.uvs = glb_floats ( file, uvs, 2, GLB_VERTICES, false );

	if ( tinted )
		made.tints = glb_shorts ( file, tints, 4, true );

	if ( !bent || joints.empty ( ) )
		return;

	made.joints = glb_shorts ( file, joints, MODEL_INFLUENCES, false );
	made.weights = glb_floats ( file, weights, MODEL_INFLUENCES, GLB_VERTICES, false );

}

int32_t models::glb_shorts ( glb_file& file, const stock::list < uint16_t >& values, int32_t parts, bool normalized ) {

	glb_list made;

	made.component = GLTF_UNSIGNED_SHORT;
	made.parts = parts;
	made.count = values.count ( ) / parts;
	made.normalized = normalized;
	made.span = glb_span_add ( file, values.data ( ), static_cast < int64_t > ( values.count ( ) ) * 2, GLB_VERTICES );

	if ( made.span < 0 )
		return -1;

	file.lists.push ( stock::move ( made ) );

	return file.lists.count ( ) - 1;

}

void models::glb_targets ( glb_file& file, const model_part& part, const stock::list < int32_t >& places, int32_t count, glb_part& made ) {

	const model& from = *file.from;

	if ( part.node < 0 || part.node >= from.nodes.count ( ) )
		return;

	const model_node& node = from.nodes [ part.node ];
	stock::matrix3 straight = stock::upper ( node.rest_inverse );
	stock::matrix3 turning = stock::transpose ( stock::upper ( node.rest_world ) );

	for ( int32_t t = 0; t < node.weights.count ( ); t++ ) {

		stock::list < float > moves;
		stock::list < float > bends;
		glb_target target;
		bool bent = false;

		moves.fill ( count * 3, 0.0f );
		bends.fill ( count * 3, 0.0f );

		for ( const model_morph& morph : from.morphs ) {

			if ( morph.node != part.node || morph.target != t )
				continue;

			bent = bent || !morph.normals.empty ( );

			for ( int32_t i = 0; i < morph.count; i++ ) {

				int32_t vertex = model_morph_vertex ( morph, i );
				int32_t place = vertex >= 0 && vertex < places.count ( ) ? places [ vertex ] : -1;

				if ( place < 0 )
					continue;

				stock::vector3 move = { morph.positions [ i * 3 ], morph.positions [ i * 3 + 1 ], morph.positions [ i * 3 + 2 ] };
				stock::vector3 bend;

				if ( !morph.normals.empty ( ) )
					bend = { morph.normals [ i * 3 ], morph.normals [ i * 3 + 1 ], morph.normals [ i * 3 + 2 ] };

				if ( !morph.bound ) {

					const float* normal = from.vertices [ vertex ].normal;

					move = straight * move;
					bend = model_bend ( turning, { normal [ 0 ], normal [ 1 ], normal [ 2 ] }, bend );

				}

				const float row [ 6 ] = { move.x, move.y, move.z, bend.x, bend.y, bend.z };

				stock::bytes_copy ( moves.data ( ) + place * 3, row, 12 );
				stock::bytes_copy ( bends.data ( ) + place * 3, row + 3, 12 );

			}

		}

		target.positions = glb_floats ( file, moves, 3, GLB_VERTICES, true );
		target.normals = bent ? glb_floats ( file, bends, 3, GLB_VERTICES, false ) : -1;
		made.targets.push ( target );

	}

}

int32_t models::glb_material_of ( glb_file& file, int32_t part ) {

	const model& from = *file.from;
	const model_part& one = from.parts [ part ];
	const int32_t images [ 5 ] = { one.image, one.bumps, one.finish, one.glow_image, one.shade_image };

	for ( int32_t m = 0; m < file.materials.count ( ); m++ )
		if ( embedding_same_look ( from.parts [ file.materials [ m ] ], one ) )
			return m;

	for ( int32_t image : images )
		if ( image >= 0 && image < from.images.count ( ) && file.images [ image ] < 0 )
			glb_image_add ( file, image );

	file.materials.push ( part );

	return file.materials.count ( ) - 1;

}

bool models::glb_image_add ( glb_file& file, int32_t image ) {

	stock::list < uint8_t > bytes;
	glb_picture made;

	if ( !embedding_picture ( file.from->images [ image ], bytes, made.jpeg ) )
		return false;

	made.name = stock::path_stem ( file.from->images [ image ].name );
	made.span = glb_span_add ( file, bytes.data ( ), bytes.count ( ), 0 );

	if ( made.span < 0 )
		return false;

	file.images [ image ] = file.pictures.count ( );
	file.pictures.push ( stock::move ( made ) );

	return true;

}

void models::glb_fixtures ( glb_file& file ) {

	const model& from = *file.from;

	for ( int32_t i = 0; i < from.cameras.count ( ) + from.lamps.count ( ); i++ ) {

		int32_t lamp = i - from.cameras.count ( );
		glb_extra made;

		made.parent = lamp < 0 ? from.cameras [ i ].node : from.lamps [ lamp ].node;
		made.camera = lamp < 0 ? i : -1;
		made.lamp = lamp < 0 ? -1 : lamp;
		made.ahead = lamp < 0 ? from.cameras [ i ].ahead : from.lamps [ lamp ].ahead;
		made.up = lamp < 0 ? from.cameras [ i ].up : from.lamps [ lamp ].up;
		file.extras.push ( made );

	}

}

void models::glb_motion ( glb_file& file ) {

	for ( const model_clip& clip : file.from->clips ) {

		stock::list < int32_t > keys;
		stock::list < int32_t > values;

		for ( const model_channel& channel : clip.channels ) {

			keys.push ( glb_floats ( file, channel.times, 1, 0, true ) );
			values.push ( glb_floats ( file, channel.values, channel.path == MODEL_TURN ? 4 : channel.path == MODEL_WEIGHTS ? 1 : 3, 0, false ) );

		}

		file.keys.push ( stock::move ( keys ) );
		file.values.push ( stock::move ( values ) );

	}

}

void models::glb_print ( glb_file& file, const char* side ) {

	const model& from = *file.from;
	stock::json_writer& json = file.json;
	bool bright = false;

	for ( int32_t part : file.materials )
		bright = bright || stock::max ( stock::max ( from.parts [ part ].glow [ 0 ], from.parts [ part ].glow [ 1 ] ), from.parts [ part ].glow [ 2 ] ) > 1.0f;

	stock::json_begin_object ( json );
	stock::json_key ( json, "asset" );
	stock::json_begin_object ( json );
	stock::json_key ( json, "version" );
	stock::json_write_text ( json, "2.0" );
	stock::json_key ( json, "generator" );
	stock::json_write_text ( json, "Lathe" );
	stock::json_end ( json );

	bool thin = false;

	for ( int32_t part : file.materials )
		thin = thin || from.parts [ part ].thin;

	if ( bright || thin || !from.lamps.empty ( ) ) {

		stock::json_key ( json, "extensionsUsed" );
		stock::json_begin_list ( json );

		if ( bright )
			stock::json_write_text ( json, "KHR_materials_emissive_strength" );

		if ( thin )
			stock::json_write_text ( json, "KHR_materials_diffuse_transmission" );

		if ( !from.lamps.empty ( ) )
			stock::json_write_text ( json, "KHR_lights_punctual" );

		stock::json_end ( json );

	}

	glb_print_nodes ( file );
	glb_print_meshes ( file );
	glb_print_materials ( file );
	glb_print_images ( file );
	glb_print_skins ( file );
	glb_print_clips ( file );
	glb_print_cameras ( file );
	glb_print_lamps ( file );
	glb_print_lists ( file );

	if ( !file.bytes.empty ( ) ) {

		stock::json_key ( json, "buffers" );
		stock::json_begin_list ( json );
		stock::json_begin_object ( json );
		stock::json_key ( json, "byteLength" );
		stock::json_write_integer ( json, ( file.bytes.count ( ) + 3 ) / 4 * 4 );

		if ( side ) {

			stock::json_key ( json, "uri" );
			stock::json_write_text ( json, glb_uri ( side ).get ( ) );

		}

		stock::json_end ( json );
		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_numbers ( stock::json_writer& json, const char* name, const float* values, int32_t count ) {

	stock::json_key ( json, name );
	stock::json_begin_list ( json );

	for ( int32_t i = 0; i < count; i++ )
		stock::json_write_number ( json, stock::is_finite ( values [ i ] ) ? values [ i ] : 0.0f );

	stock::json_end ( json );

}

bool models::glb_moved ( const model& from, int32_t node ) {

	for ( const model_clip& clip : from.clips )
		for ( const model_channel& channel : clip.channels )
			if ( channel.node == node && channel.path != MODEL_WEIGHTS )
				return true;

	return false;

}

void models::glb_print_nodes ( glb_file& file ) {

	const model& from = *file.from;
	stock::json_writer& json = file.json;
	int32_t total = from.nodes.count ( ) + ( file.loose ? 1 : 0 );

	if ( total == 0 )
		return;

	stock::json_key ( json, "scene" );
	stock::json_write_integer ( json, 0 );
	stock::json_key ( json, "scenes" );
	stock::json_begin_list ( json );
	stock::json_begin_object ( json );
	stock::json_key ( json, "nodes" );
	stock::json_begin_list ( json );

	for ( int32_t n = 0; n < total; n++ )
		if ( n >= from.nodes.count ( ) || from.nodes [ n ].parent < 0 )
			stock::json_write_integer ( json, n );

	stock::json_end ( json );
	stock::json_end ( json );
	stock::json_end ( json );
	stock::json_key ( json, "nodes" );
	stock::json_begin_list ( json );

	for ( int32_t n = 0; n < total; n++ )
		glb_print_node ( file, n );

	for ( const glb_extra& extra : file.extras ) {

		stock::transform place;

		place.rotation = stock::look_rotation ( extra.ahead, extra.up );
		stock::json_begin_object ( json );
		glb_print_place ( file, place );

		if ( extra.camera >= 0 ) {

			stock::json_key ( json, "camera" );
			stock::json_write_integer ( json, extra.camera );

		} else {

			stock::json_key ( json, "extensions" );
			stock::json_begin_object ( json );
			stock::json_key ( json, "KHR_lights_punctual" );
			stock::json_begin_object ( json );
			stock::json_key ( json, "light" );
			stock::json_write_integer ( json, extra.lamp );
			stock::json_end ( json );
			stock::json_end ( json );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_node ( glb_file& file, int32_t node ) {

	const model& from = *file.from;
	stock::json_writer& json = file.json;
	int32_t mesh = file.holders.find ( node );
	int32_t skin = -1;
	int32_t first_extra = from.nodes.count ( ) + ( file.loose ? 1 : 0 );
	bool parent = false;

	stock::json_begin_object ( json );

	if ( node < from.nodes.count ( ) ) {

		const model_node& one = from.nodes [ node ];

		if ( !one.name.empty ( ) ) {

			stock::json_key ( json, "name" );
			stock::json_write_text ( json, one.name.get ( ) );

		}

		if ( one.fixed && !glb_moved ( from, node ) )
			glb_numbers ( json, "matrix", &one.matrix.columns [ 0 ].x, 16 );
		else
			glb_print_place ( file, one.rest );

	}

	for ( const glb_part& part : file.parts )
		if ( glb_node_of ( from, from.parts [ part.part ].node ) == node && part.joints >= 0 )
			skin = from.parts [ part.part ].skin;

	if ( mesh >= 0 ) {

		stock::json_key ( json, "mesh" );
		stock::json_write_integer ( json, mesh );

	}

	if ( skin >= 0 ) {

		stock::json_key ( json, "skin" );
		stock::json_write_integer ( json, skin );

	}

	for ( int32_t i = 0; i < from.nodes.count ( ) + file.extras.count ( ); i++ ) {

		int32_t extra = i - from.nodes.count ( );

		if ( ( extra < 0 ? from.nodes [ i ].parent : file.extras [ extra ].parent ) != node )
			continue;

		if ( !parent ) {

			stock::json_key ( json, "children" );
			stock::json_begin_list ( json );

		}

		parent = true;
		stock::json_write_integer ( json, extra < 0 ? i : first_extra + extra );

	}

	if ( parent )
		stock::json_end ( json );

	stock::json_end ( json );

}

void models::glb_print_place ( glb_file& file, const stock::transform& place ) {

	const float moved [ 3 ] = { place.position.x, place.position.y, place.position.z };
	const float turned [ 4 ] = { place.rotation.x, place.rotation.y, place.rotation.z, place.rotation.w };
	const float sized [ 3 ] = { place.scale.x, place.scale.y, place.scale.z };

	if ( moved [ 0 ] != 0.0f || moved [ 1 ] != 0.0f || moved [ 2 ] != 0.0f )
		glb_numbers ( file.json, "translation", moved, 3 );

	if ( turned [ 3 ] != 1.0f )
		glb_numbers ( file.json, "rotation", turned, 4 );

	if ( sized [ 0 ] != 1.0f || sized [ 1 ] != 1.0f || sized [ 2 ] != 1.0f )
		glb_numbers ( file.json, "scale", sized, 3 );

}

void models::glb_print_meshes ( glb_file& file ) {

	const model& from = *file.from;
	stock::json_writer& json = file.json;

	if ( file.holders.empty ( ) )
		return;

	stock::json_key ( json, "meshes" );
	stock::json_begin_list ( json );

	for ( int32_t node : file.holders ) {

		stock::json_begin_object ( json );
		stock::json_key ( json, "primitives" );
		stock::json_begin_list ( json );

		for ( const glb_part& part : file.parts )
			if ( glb_node_of ( from, from.parts [ part.part ].node ) == node )
				glb_print_part ( file, part );

		stock::json_end ( json );

		if ( node < from.nodes.count ( ) && !from.nodes [ node ].weights.empty ( ) ) {

			const model_node& one = from.nodes [ node ];

			glb_numbers ( json, "weights", one.weights.data ( ), one.weights.count ( ) );
			stock::json_key ( json, "extras" );
			stock::json_begin_object ( json );
			stock::json_key ( json, "targetNames" );
			stock::json_begin_list ( json );

			for ( int32_t t = 0; t < one.weights.count ( ); t++ )
				stock::json_write_text ( json, t < one.morph_names.count ( ) ? one.morph_names [ t ].get ( ) : "" );

			stock::json_end ( json );
			stock::json_end ( json );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_part ( glb_file& file, const glb_part& one ) {

	stock::json_writer& json = file.json;
	const char* names [ 7 ] = { "POSITION", "NORMAL", "TANGENT", "TEXCOORD_0", "COLOR_0", "JOINTS_0", "WEIGHTS_0" };
	const int32_t lists [ 7 ] = { one.positions, one.normals, one.tangents, one.uvs, one.tints, one.joints, one.weights };

	stock::json_begin_object ( json );
	stock::json_key ( json, "attributes" );
	stock::json_begin_object ( json );

	for ( int32_t i = 0; i < 7; i++ )
		if ( lists [ i ] >= 0 ) {

			stock::json_key ( json, names [ i ] );
			stock::json_write_integer ( json, lists [ i ] );

		}

	stock::json_end ( json );
	stock::json_key ( json, "indices" );
	stock::json_write_integer ( json, one.indices );
	stock::json_key ( json, "material" );
	stock::json_write_integer ( json, one.material );

	if ( !one.targets.empty ( ) ) {

		stock::json_key ( json, "targets" );
		stock::json_begin_list ( json );

		for ( const glb_target& target : one.targets ) {

			stock::json_begin_object ( json );
			stock::json_key ( json, "POSITION" );
			stock::json_write_integer ( json, target.positions );

			if ( target.normals >= 0 ) {

				stock::json_key ( json, "NORMAL" );
				stock::json_write_integer ( json, target.normals );

			}

			stock::json_end ( json );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_texture ( glb_file& file, const char* name, int32_t image, const char* extra, float value ) {

	stock::json_writer& json = file.json;

	if ( image < 0 || image >= file.images.count ( ) || file.images [ image ] < 0 )
		return;

	stock::json_key ( json, name );
	stock::json_begin_object ( json );
	stock::json_key ( json, "index" );
	stock::json_write_integer ( json, file.images [ image ] );

	if ( extra && value != 1.0f ) {

		stock::json_key ( json, extra );
		stock::json_write_number ( json, value );

	}

	stock::json_end ( json );

}

void models::glb_print_materials ( glb_file& file ) {

	stock::json_writer& json = file.json;

	if ( file.materials.empty ( ) )
		return;

	stock::json_key ( json, "materials" );
	stock::json_begin_list ( json );

	for ( int32_t at : file.materials ) {

		const model_part& one = file.from->parts [ at ];
		float strength = stock::max ( stock::max ( one.glow [ 0 ], one.glow [ 1 ] ), one.glow [ 2 ] );
		float glow [ 3 ] = { };
		float color [ 4 ] = { };

		for ( int32_t i = 0; i < 4; i++ )
			color [ i ] = stock::clamp ( one.color [ i ], 0.0f, 1.0f );

		for ( int32_t i = 0; i < 3; i++ )
			glow [ i ] = stock::clamp ( strength > 1.0f ? one.glow [ i ] / strength : one.glow [ i ], 0.0f, 1.0f );

		stock::json_begin_object ( json );

		if ( !one.material.empty ( ) ) {

			stock::json_key ( json, "name" );
			stock::json_write_text ( json, one.material.get ( ) );

		}

		stock::json_key ( json, "pbrMetallicRoughness" );
		stock::json_begin_object ( json );
		glb_numbers ( json, "baseColorFactor", color, 4 );
		stock::json_key ( json, "metallicFactor" );
		stock::json_write_number ( json, stock::clamp ( one.metal, 0.0f, 1.0f ) );
		stock::json_key ( json, "roughnessFactor" );
		stock::json_write_number ( json, stock::clamp ( one.rough, 0.0f, 1.0f ) );
		glb_print_texture ( file, "baseColorTexture", one.image, nullptr, 1.0f );
		glb_print_texture ( file, "metallicRoughnessTexture", one.finish, nullptr, 1.0f );
		stock::json_end ( json );
		glb_print_texture ( file, "normalTexture", one.bumps, "scale", one.bump_scale );
		glb_print_texture ( file, "occlusionTexture", one.shade_image, "strength", one.shade_strength );
		glb_print_texture ( file, "emissiveTexture", one.glow_image, nullptr, 1.0f );

		if ( strength > 0.0f )
			glb_numbers ( json, "emissiveFactor", glow, 3 );

		if ( one.cutout > 0.0f || color [ 3 ] < 1.0f ) {

			stock::json_key ( json, "alphaMode" );
			stock::json_write_text ( json, one.cutout > 0.0f ? "MASK" : "BLEND" );

		}

		if ( one.cutout > 0.0f ) {

			stock::json_key ( json, "alphaCutoff" );
			stock::json_write_number ( json, one.cutout );

		}

		if ( strength > 1.0f || one.thin ) {

			stock::json_key ( json, "extensions" );
			stock::json_begin_object ( json );

			if ( strength > 1.0f ) {

				stock::json_key ( json, "KHR_materials_emissive_strength" );
				stock::json_begin_object ( json );
				stock::json_key ( json, "emissiveStrength" );
				stock::json_write_number ( json, strength );
				stock::json_end ( json );

			}

			if ( one.thin ) {

				stock::json_key ( json, "KHR_materials_diffuse_transmission" );
				stock::json_begin_object ( json );
				stock::json_key ( json, "diffuseTransmissionFactor" );
				stock::json_write_number ( json, MODEL_THIN_THROUGH );
				stock::json_end ( json );

			}

			stock::json_end ( json );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_images ( glb_file& file ) {

	stock::json_writer& json = file.json;

	if ( file.pictures.empty ( ) )
		return;

	stock::json_key ( json, "textures" );
	stock::json_begin_list ( json );

	for ( int32_t i = 0; i < file.pictures.count ( ); i++ ) {

		stock::json_begin_object ( json );
		stock::json_key ( json, "source" );
		stock::json_write_integer ( json, i );
		stock::json_end ( json );

	}

	stock::json_end ( json );
	stock::json_key ( json, "images" );
	stock::json_begin_list ( json );

	for ( const glb_picture& one : file.pictures ) {

		stock::json_begin_object ( json );

		if ( !one.name.empty ( ) ) {

			stock::json_key ( json, "name" );
			stock::json_write_text ( json, one.name.get ( ) );

		}

		stock::json_key ( json, "mimeType" );
		stock::json_write_text ( json, one.jpeg ? "image/jpeg" : "image/png" );
		stock::json_key ( json, "bufferView" );
		stock::json_write_integer ( json, one.span );
		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_skins ( glb_file& file ) {

	stock::json_writer& json = file.json;
	const model& from = *file.from;

	if ( from.skins.empty ( ) )
		return;

	stock::json_key ( json, "skins" );
	stock::json_begin_list ( json );

	for ( int32_t s = 0; s < from.skins.count ( ); s++ ) {

		stock::json_begin_object ( json );

		if ( !from.skins [ s ].name.empty ( ) ) {

			stock::json_key ( json, "name" );
			stock::json_write_text ( json, from.skins [ s ].name.get ( ) );

		}

		stock::json_key ( json, "joints" );
		stock::json_begin_list ( json );

		for ( int32_t joint : from.skins [ s ].joints )
			stock::json_write_integer ( json, joint );

		stock::json_end ( json );

		if ( file.binds [ s ] >= 0 ) {

			stock::json_key ( json, "inverseBindMatrices" );
			stock::json_write_integer ( json, file.binds [ s ] );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_clips ( glb_file& file ) {

	stock::json_writer& json = file.json;
	const model& from = *file.from;
	const char* paths [ 4 ] = { "translation", "rotation", "scale", "weights" };
	const char* blends [ 3 ] = { "STEP", "LINEAR", "CUBICSPLINE" };
	bool any = false;

	for ( int32_t c = 0; c < from.clips.count ( ); c++ ) {

		const model_clip& clip = from.clips [ c ];

		if ( clip.channels.empty ( ) )
			continue;

		if ( !any ) {

			stock::json_key ( json, "animations" );
			stock::json_begin_list ( json );

		}

		any = true;
		stock::json_begin_object ( json );

		if ( !clip.name.empty ( ) ) {

			stock::json_key ( json, "name" );
			stock::json_write_text ( json, clip.name.get ( ) );

		}

		stock::json_key ( json, "samplers" );
		stock::json_begin_list ( json );

		for ( int32_t i = 0; i < clip.channels.count ( ); i++ ) {

			stock::json_begin_object ( json );
			stock::json_key ( json, "input" );
			stock::json_write_integer ( json, file.keys [ c ] [ i ] );
			stock::json_key ( json, "output" );
			stock::json_write_integer ( json, file.values [ c ] [ i ] );
			stock::json_key ( json, "interpolation" );
			stock::json_write_text ( json, blends [ stock::clamp ( clip.channels [ i ].blend, MODEL_STEP, MODEL_CUBIC ) ] );
			stock::json_end ( json );

		}

		stock::json_end ( json );
		stock::json_key ( json, "channels" );
		stock::json_begin_list ( json );

		for ( int32_t i = 0; i < clip.channels.count ( ); i++ ) {

			stock::json_begin_object ( json );
			stock::json_key ( json, "sampler" );
			stock::json_write_integer ( json, i );
			stock::json_key ( json, "target" );
			stock::json_begin_object ( json );
			stock::json_key ( json, "node" );
			stock::json_write_integer ( json, clip.channels [ i ].node );
			stock::json_key ( json, "path" );
			stock::json_write_text ( json, paths [ stock::clamp ( clip.channels [ i ].path, MODEL_MOVE, MODEL_WEIGHTS ) ] );
			stock::json_end ( json );
			stock::json_end ( json );

		}

		stock::json_end ( json );
		stock::json_end ( json );

	}

	if ( any )
		stock::json_end ( json );

}

void models::glb_print_cameras ( glb_file& file ) {

	stock::json_writer& json = file.json;

	if ( file.from->cameras.empty ( ) )
		return;

	stock::json_key ( json, "cameras" );
	stock::json_begin_list ( json );

	for ( const model_camera& one : file.from->cameras ) {

		stock::json_begin_object ( json );
		stock::json_key ( json, "type" );
		stock::json_write_text ( json, "perspective" );
		stock::json_key ( json, "perspective" );
		stock::json_begin_object ( json );
		stock::json_key ( json, "yfov" );
		stock::json_write_number ( json, stock::radians ( static_cast < double > ( one.field ) ) );
		stock::json_key ( json, "znear" );
		stock::json_write_number ( json, one.near );
		stock::json_key ( json, "zfar" );
		stock::json_write_number ( json, one.far );
		stock::json_end ( json );
		stock::json_end ( json );

	}

	stock::json_end ( json );

}

void models::glb_print_lamps ( glb_file& file ) {

	stock::json_writer& json = file.json;
	const char* kinds [ 3 ] = { "directional", "point", "spot" };

	if ( file.from->lamps.empty ( ) )
		return;

	stock::json_key ( json, "extensions" );
	stock::json_begin_object ( json );
	stock::json_key ( json, "KHR_lights_punctual" );
	stock::json_begin_object ( json );
	stock::json_key ( json, "lights" );
	stock::json_begin_list ( json );

	for ( const model_lamp& one : file.from->lamps ) {

		float power = ( one.kind == lamp_kind::SUN ? one.strength : fixture_lamp_power ( one ) ) * FIXTURE_LUMENS_PER_WATT * stock::pi_float;

		stock::json_begin_object ( json );
		stock::json_key ( json, "type" );
		stock::json_write_text ( json, kinds [ static_cast < int32_t > ( one.kind ) ] );
		glb_numbers ( json, "color", one.color, 3 );
		stock::json_key ( json, "intensity" );
		stock::json_write_number ( json, power );

		if ( one.kind != lamp_kind::SUN ) {

			stock::json_key ( json, "range" );
			stock::json_write_number ( json, one.range );

		}

		if ( one.kind == lamp_kind::SPOT ) {

			stock::json_key ( json, "spot" );
			stock::json_begin_object ( json );
			stock::json_key ( json, "innerConeAngle" );
			stock::json_write_number ( json, stock::radians ( static_cast < double > ( one.inner ) * 0.5 ) );
			stock::json_key ( json, "outerConeAngle" );
			stock::json_write_number ( json, stock::radians ( static_cast < double > ( one.cone ) * 0.5 ) );
			stock::json_end ( json );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );
	stock::json_end ( json );
	stock::json_end ( json );

}

stock::text models::glb_uri ( const char* name ) {

	const char* digits = "0123456789ABCDEF";
	stock::writer out;

	for ( int32_t i = 0; name [ i ]; i++ ) {

		uint8_t one = static_cast < uint8_t > ( name [ i ] );
		bool plain = ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == '-' || one == '_' || one == '.' || one == '~';

		if ( plain )
			out.letter ( name [ i ] );
		else
			out.letter ( '%' ).letter ( digits [ one >> 4 ] ).letter ( digits [ one & 15 ] );

	}

	return out.take ( );

}

const char* models::glb_shape ( int32_t parts ) {

	return parts == 1 ? "SCALAR" : parts == 2 ? "VEC2" : parts == 3 ? "VEC3" : parts == 4 ? "VEC4" : "MAT4";

}

void models::glb_print_lists ( glb_file& file ) {

	stock::json_writer& json = file.json;

	if ( file.lists.empty ( ) )
		return;

	stock::json_key ( json, "accessors" );
	stock::json_begin_list ( json );

	for ( const glb_list& one : file.lists ) {

		stock::json_begin_object ( json );
		stock::json_key ( json, "bufferView" );
		stock::json_write_integer ( json, one.span );
		stock::json_key ( json, "componentType" );
		stock::json_write_integer ( json, one.component );
		stock::json_key ( json, "count" );
		stock::json_write_integer ( json, one.count );
		stock::json_key ( json, "type" );
		stock::json_write_text ( json, glb_shape ( one.parts ) );

		if ( one.normalized ) {

			stock::json_key ( json, "normalized" );
			stock::json_write_truth ( json, true );

		}

		if ( one.bounded ) {

			glb_numbers ( json, "min", one.low.data ( ), one.low.count ( ) );
			glb_numbers ( json, "max", one.high.data ( ), one.high.count ( ) );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );
	stock::json_key ( json, "bufferViews" );
	stock::json_begin_list ( json );

	for ( const glb_span& one : file.spans ) {

		stock::json_begin_object ( json );
		stock::json_key ( json, "buffer" );
		stock::json_write_integer ( json, 0 );
		stock::json_key ( json, "byteOffset" );
		stock::json_write_integer ( json, one.offset );
		stock::json_key ( json, "byteLength" );
		stock::json_write_integer ( json, one.length );

		if ( one.target != 0 ) {

			stock::json_key ( json, "target" );
			stock::json_write_integer ( json, one.target );

		}

		stock::json_end ( json );

	}

	stock::json_end ( json );

}