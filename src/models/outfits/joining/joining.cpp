#include "models/outfits/joining/joining.h"
#include "models/outfits/paging/paging.h"
#include "models/loading/loading.h"
#include "content/packs/mounting/mounting.h"
#include "image/transfer/transfer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::outfits_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::text bare = outfits_bare ( path );
	stock::text unknown;
	outfit of;
	outfit_worn worn;

	out = model ( );

	if ( !outfits_file ( bare, of, why ) )
		return false;

	outfits_worn ( of, outfits_words ( path ), worn, unknown );

	return outfits_make ( of, worn, stock::path_parent ( bare ), out, why );

}

bool models::outfits_file ( const stock::text& path, outfit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( content::mounting_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return outfits_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

}

bool models::outfits_make ( const outfit& of, const outfit_worn& worn, const stock::text& folder, model& out, stock::text& why ) {

	for ( int32_t i = -1; i < of.slots.count ( ); i++ ) {

		int32_t choice = i < 0 ? 0 : worn.choices [ i ];

		if ( choice < 0 )
			continue;

		const stock::text& file = i < 0 ? of.body : of.slots [ i ].choices [ choice ].model;
		model piece;

		if ( file.empty ( ) )
			continue;

		if ( outfits_is ( file ) ) {

			why = stock::text ( "an outfit is worn over a model, not over another outfit" );

			return false;

		}

		if ( !model_load ( stock::path_normalize ( stock::path_join ( folder, file ) ), piece, why ) )
			return false;

		outfits_hide ( of, worn, i, piece );
		outfits_tint ( of, worn, piece );

		if ( i < 0 )
			out.clips = stock::move ( piece.clips );

		if ( !outfits_join ( out, piece, why ) )
			return false;

	}

	outfits_shape ( of, worn, out );
	model_skin_rest ( out );
	outfits_tidy ( out );
	outfits_page ( out, of.page );
	model_bounds ( out );

	return model_valid ( out, why );

}

void models::outfits_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::text bare = outfits_bare ( path );
	stock::text folder = stock::path_parent ( bare );
	stock::text why;
	outfit of;

	out.clear ( );

	if ( !outfits_file ( bare, of, why ) )
		return;

	outfits_side_file ( folder, of.body, out );

	for ( const outfit_slot& slot : of.slots )
		for ( const outfit_choice& choice : slot.choices )
			outfits_side_file ( folder, choice.model, out );

}

void models::outfits_side_file ( const stock::text& folder, const stock::text& piece, stock::list < stock::text >& out ) {

	stock::text named = stock::path_normalize ( piece );
	stock::list < stock::text > beside;

	if ( piece.empty ( ) || outfits_is ( piece ) || out.has ( named ) )
		return;

	out.push ( named );
	loading_side_files ( stock::path_join ( folder, named ), beside );

	for ( const stock::text& one : beside ) {

		stock::text near = stock::path_normalize ( stock::path_join ( stock::path_parent ( named ), one ) );

		if ( !out.has ( near ) )
			out.push ( near );

	}

}

bool models::outfits_rests_on ( const stock::text& full, const stock::text& changed ) {

	stock::list < stock::text > beside;
	stock::text bare = outfits_bare ( full );

	if ( !outfits_is ( bare ) )
		return false;

	if ( bare == changed )
		return true;

	outfits_side_files ( bare, beside );

	for ( const stock::text& one : beside )
		if ( stock::path_normalize ( stock::path_join ( stock::path_parent ( bare ), one ) ) == changed )
			return true;

	return false;

}

bool models::outfits_hidden ( const outfit& of, const outfit_worn& worn, int32_t own, const stock::text& material ) {

	for ( int32_t i = 0; i < of.slots.count ( ); i++ )
		if ( i != own && worn.choices [ i ] >= 0 && of.slots [ i ].choices [ worn.choices [ i ] ].hides.has ( material ) )
			return true;

	return false;

}

void models::outfits_hide ( const outfit& of, const outfit_worn& worn, int32_t own, model& from ) {

	stock::list < model_part > kept;

	for ( const model_part& part : from.parts )
		if ( part.material.empty ( ) || !outfits_hidden ( of, worn, own, part.material ) )
			kept.push ( part );

	from.parts = stock::move ( kept );

}

void models::outfits_tint ( const outfit& of, const outfit_worn& worn, model& from ) {

	for ( model_part& part : from.parts ) {

		for ( int32_t t = 0; t < of.tints.count ( ); t++ ) {

			if ( !of.tints [ t ].materials.has ( part.material ) )
				continue;

			for ( int32_t a = 0; a < 3; a++ )
				part.color [ a ] *= image::transfer_now.linear [ ( worn.tints [ t ] >> ( 16 - a * 8 ) ) & 255u ];

		}

	}

}

bool models::outfits_join ( model& into, const model& from, stock::text& why ) {

	int32_t vertices = into.vertices.count ( );
	int32_t indices = into.indices.count ( );
	int32_t images = into.images.count ( );
	stock::list < int32_t > places;

	if ( static_cast < int64_t > ( vertices ) + from.vertices.count ( ) > MODEL_VERTICES_MOST || static_cast < int64_t > ( indices ) + from.indices.count ( ) > MODEL_VERTICES_MOST * 4ll ) {

		why = stock::text ( "what is worn has more points together than Lathe takes in one model" );

		return false;

	}

	outfits_nodes ( into, from, places );
	outfits_points ( into, from, places );

	if ( !into.skins.empty ( ) && into.skins [ 0 ].joints.count ( ) > MODEL_JOINTS_MOST ) {

		why = stock::text ( "what is worn leans on more joints together than Lathe takes in one model" );

		return false;

	}

	for ( uint32_t index : from.indices )
		into.indices.push ( index + static_cast < uint32_t > ( vertices ) );

	for ( const model_image& image : from.images )
		into.images.push ( image );

	for ( const model_part& part : from.parts ) {

		model_part made = part;
		int32_t* pictures [ 5 ] = { &made.image, &made.bumps, &made.finish, &made.glow_image, &made.shade_image };

		for ( int32_t* picture : pictures )
			if ( *picture >= 0 )
				*picture += images;

		made.first_index += indices;
		made.node = part.node >= 0 && part.node < places.count ( ) ? places [ part.node ] : -1;
		made.skin = part.skin >= 0 ? 0 : -1;
		into.parts.push ( stock::move ( made ) );

	}

	return true;

}

void models::outfits_nodes ( model& into, const model& from, stock::list < int32_t >& places ) {

	int32_t before = into.nodes.count ( );

	places.fill ( from.nodes.count ( ), -1 );

	if ( before == 0 ) {

		into.nodes = from.nodes;

		for ( int32_t n = 0; n < places.count ( ); n++ )
			places [ n ] = n;

		return;

	}

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ )
		outfits_node ( into, from, n, before, 0, places );

}

int32_t models::outfits_node ( model& into, const model& from, int32_t node, int32_t before, int32_t depth, stock::list < int32_t >& places ) {

	if ( node < 0 || node >= from.nodes.count ( ) || depth > MODEL_DEPTH_MOST )
		return -1;

	if ( places [ node ] >= 0 )
		return places [ node ];

	const model_node& one = from.nodes [ node ];

	for ( int32_t n = 0; n < before && one.weights.empty ( ) && !one.name.empty ( ); n++ ) {

		if ( into.nodes [ n ].name == one.name ) {

			places [ node ] = n;

			return n;

		}

	}

	model_node made = one;

	made.parent = outfits_node ( into, from, one.parent, before, depth + 1, places );

	if ( made.parent >= 0 ) {

		stock::matrix4 local = from.nodes [ one.parent ].rest_inverse * one.rest_world;

		made.rest_world = into.nodes [ made.parent ].rest_world * local;

		if ( !stock::invert ( made.rest_world, made.rest_inverse ) )
			made.rest_inverse = stock::matrix4 ( );

	}

	places [ node ] = into.nodes.count ( );
	into.nodes.push ( stock::move ( made ) );

	return places [ node ];

}

void models::outfits_points ( model& into, const model& from, const stock::list < int32_t >& places ) {

	int32_t base = into.vertices.count ( );
	stock::list < stock::list < int32_t > > joints;

	into.vertices.add ( from.vertices.data ( ), from.vertices.count ( ) );

	if ( !from.skins.empty ( ) && into.skins.empty ( ) )
		into.skins.push ( model_skin ( ) );

	for ( const model_skin& skin : from.skins ) {

		stock::list < int32_t > held;

		for ( int32_t j = 0; j < skin.joints.count ( ); j++ ) {

			int32_t node = skin.joints [ j ];

			held.push ( outfits_joint ( into.skins [ 0 ], node >= 0 && node < places.count ( ) ? places [ node ] : 0, j < skin.inverse_binds.count ( ) ? skin.inverse_binds [ j ] : stock::matrix4 ( ) ) );

		}

		joints.push ( stock::move ( held ) );

	}

	if ( !into.skins.empty ( ) ) {

		while ( into.binds.count ( ) < base )
			into.binds.push ( model_bind ( ) );

		for ( int32_t v = 0; v < from.vertices.count ( ); v++ ) {

			model_bind bind = v < from.binds.count ( ) ? from.binds [ v ] : model_bind ( );

			for ( int32_t& joint : bind.joints )
				joint = bind.skin >= 0 && bind.skin < joints.count ( ) && joint >= 0 && joint < joints [ bind.skin ].count ( ) ? joints [ bind.skin ] [ joint ] : 0;

			bind.skin = bind.skin >= 0 && bind.skin < joints.count ( ) ? 0 : -1;
			into.binds.push ( bind );

		}

	}

	for ( const model_morph& morph : from.morphs ) {

		model_morph made = morph;

		made.node = morph.node >= 0 && morph.node < places.count ( ) ? places [ morph.node ] : -1;
		made.first_vertex += base;

		for ( int32_t& point : made.points )
			point += base;

		into.morphs.push ( stock::move ( made ) );

	}

	outfits_rigid ( into, from, base, places );

}

void models::outfits_rigid ( model& into, const model& from, int32_t base, const stock::list < int32_t >& places ) {

	stock::list < uint8_t > done;

	if ( base == 0 )
		return;

	done.fill ( from.vertices.count ( ), 0 );

	for ( const model_part& part : from.parts ) {

		model moved;
		stock::list < int32_t > held;

		if ( part.skin >= 0 || part.node < 0 || part.node >= places.count ( ) || places [ part.node ] < 0 )
			continue;

		for ( int32_t i = 0; i < part.index_count; i++ ) {

			int32_t vertex = static_cast < int32_t > ( from.indices [ part.first_index + i ] );

			if ( done [ vertex ] )
				continue;

			done [ vertex ] = 1;
			held.push ( vertex );
			moved.vertices.push ( from.vertices [ vertex ] );

		}

		model_place ( moved, 0, into.nodes [ places [ part.node ] ].rest_world * from.nodes [ part.node ].rest_inverse );

		for ( int32_t i = 0; i < held.count ( ); i++ )
			into.vertices [ base + held [ i ] ] = moved.vertices [ i ];

	}

}

int32_t models::outfits_joint ( model_skin& into, int32_t node, const stock::matrix4& inverse_bind ) {

	for ( int32_t j = 0; j < into.joints.count ( ); j++ ) {

		if ( into.joints [ j ] != node )
			continue;

		float apart = 0.0f;

		for ( int32_t c = 0; c < 4; c++ ) {

			stock::vector4 gap = into.inverse_binds [ j ].columns [ c ] - inverse_bind.columns [ c ];

			apart = stock::max ( apart, stock::max ( stock::max ( stock::abs ( gap.x ), stock::abs ( gap.y ) ), stock::max ( stock::abs ( gap.z ), stock::abs ( gap.w ) ) ) );

		}

		if ( apart < OUTFIT_BIND_SAME )
			return j;

	}

	into.joints.push ( node );
	into.inverse_binds.push ( inverse_bind );

	return into.joints.count ( ) - 1;

}

float models::outfits_shaped ( const outfit& of, const outfit_worn& worn, const stock::text& morph, bool& found ) {

	float total = 0.0f;

	found = false;

	for ( int32_t s = 0; s < of.shapes.count ( ) && !morph.empty ( ); s++ ) {

		if ( !of.shapes [ s ].morphs.has ( morph ) )
			continue;

		total += worn.shapes [ s ];
		found = true;

	}

	return total;

}

void models::outfits_shape ( const outfit& of, const outfit_worn& worn, model& made ) {

	stock::list < model_morph > kept;

	for ( model_morph& morph : made.morphs ) {

		bool found = false;
		float weight = 0.0f;

		if ( morph.node >= 0 && morph.target < made.nodes [ morph.node ].morph_names.count ( ) )
			weight = outfits_shaped ( of, worn, made.nodes [ morph.node ].morph_names [ morph.target ], found );

		if ( !found ) {

			kept.push ( stock::move ( morph ) );

			continue;

		}

		if ( weight != 0.0f )
			outfits_shape_one ( morph, weight, made );

		made.nodes [ morph.node ].weights [ morph.target ] = 0.0f;

	}

	made.morphs = stock::move ( kept );

}

void models::outfits_shape_one ( const model_morph& morph, float weight, model& made ) {

	for ( int32_t i = 0; i < morph.count; i++ ) {

		int32_t vertex = model_morph_vertex ( morph, i );

		if ( vertex < 0 || vertex >= made.vertices.count ( ) || ( morph.bound && vertex >= made.binds.count ( ) ) )
			continue;

		float* place = morph.bound ? made.binds [ vertex ].position : made.vertices [ vertex ].position;
		float* facing = morph.bound ? made.binds [ vertex ].normal : made.vertices [ vertex ].normal;

		for ( int32_t a = 0; a < 3; a++ ) {

			place [ a ] += morph.positions [ i * 3 + a ] * weight;

			if ( !morph.normals.empty ( ) )
				facing [ a ] += morph.normals [ i * 3 + a ] * weight;

		}

		stock::vector3 turned = stock::normalize ( stock::vector3 { facing [ 0 ], facing [ 1 ], facing [ 2 ] } );

		facing [ 0 ] = turned.x;
		facing [ 1 ] = turned.y;
		facing [ 2 ] = turned.z;

	}

}

void models::outfits_tidy ( model& made ) {

	stock::list < int32_t > places;
	stock::list < uint32_t > indices;
	stock::list < model_vertex > vertices;
	stock::list < model_bind > binds;
	stock::list < model_morph > morphs;

	places.fill ( made.vertices.count ( ), -1 );

	for ( const model_part& part : made.parts )
		for ( int32_t i = 0; i < part.index_count; i++ )
			places [ static_cast < int32_t > ( made.indices [ part.first_index + i ] ) ] = 0;

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		if ( places [ v ] < 0 )
			continue;

		places [ v ] = vertices.count ( );
		vertices.push ( made.vertices [ v ] );

		if ( v < made.binds.count ( ) )
			binds.push ( made.binds [ v ] );

	}

	for ( model_part& part : made.parts ) {

		int32_t first = indices.count ( );

		for ( int32_t i = 0; i < part.index_count; i++ )
			indices.push ( static_cast < uint32_t > ( places [ static_cast < int32_t > ( made.indices [ part.first_index + i ] ) ] ) );

		part.first_index = first;

	}

	for ( const model_morph& morph : made.morphs ) {

		model_morph kept;

		kept.node = morph.node;
		kept.target = morph.target;
		kept.bound = morph.bound;

		for ( int32_t i = 0; i < morph.count; i++ ) {

			int32_t vertex = places [ model_morph_vertex ( morph, i ) ];

			if ( vertex < 0 )
				continue;

			kept.points.push ( vertex );
			kept.positions.add ( morph.positions.data ( ) + i * 3, 3 );

			if ( !morph.normals.empty ( ) )
				kept.normals.add ( morph.normals.data ( ) + i * 3, 3 );

		}

		kept.count = kept.points.count ( );

		if ( kept.count > 0 )
			morphs.push ( stock::move ( kept ) );

	}

	made.vertices = stock::move ( vertices );
	made.indices = stock::move ( indices );
	made.binds = stock::move ( binds );
	made.morphs = stock::move ( morphs );

}