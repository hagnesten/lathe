#include "graphics/dioramas/dioramas.h"
#include "content/cooking/serving/serving.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/glimpses/glimpses.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/patterns/patterns.h"

bool graphics::dioramas_is ( const stock::text& path ) {

	return path.ends ( PATTERNS_EXTENSION );

}

bool graphics::dioramas_read ( const stock::text& path, models::model& out, bool& flat, stock::text& why ) {

	diorama_work work;
	stock::list < uint8_t > bytes;

	if ( content::mounting_load ( path, bytes, &why ) != os::file_error::NONE || !dioramas_gather ( bytes, work.pieces, why ) )
		return false;

	if ( !content::serving_root ( stock::path_normalize ( path ), work.root ) )
		work.root = stock::path_parent ( stock::path_normalize ( path ) );

	for ( int32_t i = 0; i < work.pieces.count ( ); i++ )
		work.known.set ( work.pieces [ i ].id, i );

	flat = dioramas_flat ( work.pieces );
	solids_build ( work.solids );

	for ( int32_t i = 0; i < work.pieces.count ( ) && out.indices.count ( ) < DIORAMAS_CORNERS_MOST; i++ ) {

		const diorama_piece& piece = work.pieces [ i ];
		stock::transform place;

		if ( !dioramas_place ( work, i, place ) )
			continue;

		if ( piece.solid >= 0 )
			dioramas_solid ( work, piece, place, out );

		if ( piece.flat >= 0 )
			dioramas_shape ( piece, place, out );

		if ( !piece.picture.empty ( ) )
			dioramas_sprite ( work, piece, place, out );

		if ( !piece.model.empty ( ) )
			dioramas_model ( work, piece, place, out );

	}

	if ( out.indices.empty ( ) )
		why = stock::writer ( ).add ( path ).add ( " holds nothing that can be seen" ).take ( );

	return !out.indices.empty ( );

}

bool graphics::dioramas_gather ( const stock::list < uint8_t >& bytes, stock::list < diorama_piece >& out, stock::text& why ) {

	stock::lines_document document;

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( document, "scene" ) ) {

		why = "a pattern starts with the line: lathe scene 1";

		return false;

	}

	for ( int32_t i = 1; i < stock::lines_count ( document ); i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( document, i, 0 );

		if ( !one || one->kind != stock::lines_kind::REFERENCE )
			continue;

		if ( stock::lines_word_is ( document, i, 1, "entity" ) ) {

			if ( out.count ( ) >= DIORAMAS_PIECES_MOST )
				break;

			out.push ( diorama_piece ( ) );
			out.back ( ).id = one->reference;

		} else if ( !out.empty ( ) && out.back ( ).id == one->reference )
			dioramas_take ( document, i, out.back ( ) );

	}

	return true;

}

void graphics::dioramas_take ( const stock::lines_document& from, int32_t line, diorama_piece& into ) {

	const stock::lines_token* value = stock::lines_token_at ( from, line, 2 );
	const char* letters = stock::lines_letters ( from, value );
	float four [ 4 ];

	if ( stock::lines_word_is ( from, line, 1, "parent.entity" ) && value && value->kind == stock::lines_kind::REFERENCE )
		into.parent = value->reference;
	else if ( stock::lines_word_is ( from, line, 1, "position.value" ) && dioramas_numbers ( from, line, four, 3 ) )
		into.local.position = { four [ 0 ], four [ 1 ], four [ 2 ] };
	else if ( stock::lines_word_is ( from, line, 1, "rotation.value" ) && dioramas_numbers ( from, line, four, 4 ) )
		into.local.rotation = stock::normalize ( stock::quaternion { four [ 0 ], four [ 1 ], four [ 2 ], four [ 3 ] } );
	else if ( stock::lines_word_is ( from, line, 1, "scale.value" ) && dioramas_numbers ( from, line, four, 3 ) )
		into.local.scale = { four [ 0 ], four [ 1 ], four [ 2 ] };
	else if ( stock::lines_word_is ( from, line, 1, "position_2d.value" ) && dioramas_numbers ( from, line, four, 2 ) )
		into.local.position = { four [ 0 ], four [ 1 ], 0.0f };
	else if ( stock::lines_word_is ( from, line, 1, "rotation_2d.angle" ) && dioramas_numbers ( from, line, four, 1 ) )
		into.local.rotation = { 0.0f, 0.0f, stock::sin ( four [ 0 ] * 0.5f ), stock::cos ( four [ 0 ] * 0.5f ) };
	else if ( stock::lines_word_is ( from, line, 1, "scale_2d.value" ) && dioramas_numbers ( from, line, four, 2 ) )
		into.local.scale = { four [ 0 ], four [ 1 ], 1.0f };
	else if ( stock::lines_word_is ( from, line, 1, "mesh_3d.shape" ) )
		into.solid = dioramas_whole ( from, line, 0, SOLIDS_COUNT - 1, -1 );
	else if ( stock::lines_word_is ( from, line, 1, "mesh_3d.metal" ) )
		dioramas_numbers ( from, line, &into.metal, 1 );
	else if ( stock::lines_word_is ( from, line, 1, "mesh_3d.rough" ) )
		dioramas_numbers ( from, line, &into.rough, 1 );
	else if ( stock::lines_word_is ( from, line, 1, "mesh_3d.color" ) || stock::lines_word_is ( from, line, 1, "shape_2d.color" ) || stock::lines_word_is ( from, line, 1, "sprite_2d.color" ) )
		dioramas_numbers ( from, line, into.color, 4 );
	else if ( stock::lines_word_is ( from, line, 1, "shape_2d.kind" ) )
		into.flat = dioramas_whole ( from, line, 0, 1, -1 );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.size" ) )
		dioramas_numbers ( from, line, into.size, 2 );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.pivot" ) )
		dioramas_numbers ( from, line, into.pivot, 2 );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.frame" ) )
		into.frame = dioramas_whole ( from, line, 0, DIORAMAS_CELLS_MOST, 0 );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.columns" ) )
		into.columns = dioramas_whole ( from, line, 1, DIORAMAS_CELLS_MOST, 1 );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.rows" ) )
		into.rows = dioramas_whole ( from, line, 1, DIORAMAS_CELLS_MOST, 1 );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.flip_x" ) )
		into.flip_x = stock::lines_word_is ( from, line, 2, "true" );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.flip_y" ) )
		into.flip_y = stock::lines_word_is ( from, line, 2, "true" );
	else if ( stock::lines_word_is ( from, line, 1, "sprite_2d.picture" ) && letters )
		into.picture = letters;
	else if ( stock::lines_word_is ( from, line, 1, "model_3d.path" ) && letters )
		into.model = letters;

}

bool graphics::dioramas_numbers ( const stock::lines_document& from, int32_t line, float* out, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( from, line, i + 2 );

		if ( !one || one->kind != stock::lines_kind::NUMBER || !stock::is_finite ( static_cast < float > ( one->number ) ) )
			return false;

	}

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = static_cast < float > ( stock::lines_token_at ( from, line, i + 2 )->number );

	return true;

}

int32_t graphics::dioramas_whole ( const stock::lines_document& from, int32_t line, int32_t least, int32_t most, int32_t otherwise ) {

	const stock::lines_token* one = stock::lines_token_at ( from, line, 2 );

	if ( !one || one->kind != stock::lines_kind::NUMBER || !one->whole || one->integer < least || one->integer > most )
		return otherwise;

	return static_cast < int32_t > ( one->integer );

}

bool graphics::dioramas_place ( const diorama_work& work, int32_t which, stock::transform& out ) {

	int32_t at = which;

	out = work.pieces [ which ].local;

	for ( int32_t deep = 0; work.pieces [ at ].parent != 0; deep++ ) {

		const int32_t* above = work.known.find ( work.pieces [ at ].parent );

		if ( !above || deep >= DIORAMAS_DEEP_MOST )
			return false;

		at = *above;
		out = stock::transform_combine ( work.pieces [ at ].local, out );

	}

	return true;

}

bool graphics::dioramas_flat ( const stock::list < diorama_piece >& pieces ) {

	for ( const diorama_piece& piece : pieces )
		if ( piece.solid >= 0 || !piece.model.empty ( ) )
			return false;

	return true;

}

void graphics::dioramas_solid ( const diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out ) {

	const solid_range& range = work.solids.ranges [ DIORAMAS_LEVEL ] [ piece.solid ];
	models::model_part& part = dioramas_part ( piece, out );

	part.metal = piece.metal;
	part.rough = piece.rough;

	for ( int32_t i = 0; i < range.index_count; i++ ) {

		const solid_point& point = work.solids.points [ static_cast < int32_t > ( work.solids.indices [ range.first_index + i ] ) ];

		dioramas_corner ( place, point.position, point.normal, point.uv, out );

	}

	part.index_count = range.index_count;

}

void graphics::dioramas_shape ( const diorama_piece& piece, const stock::transform& place, models::model& out ) {

	const float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };
	const float uv [ 2 ] = { 0.0f, 0.0f };
	int32_t sides = piece.flat == 1 ? DIORAMAS_CIRCLE : 4;
	float reach = piece.flat == 1 ? 0.5f : 0.5f * stock::sqrt ( 2.0f );
	models::model_part& part = dioramas_part ( piece, out );

	for ( int32_t i = 0; i < sides; i++ ) {

		float from = ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( sides ) * stock::tau_float;
		float to = ( static_cast < float > ( i ) + 1.5f ) / static_cast < float > ( sides ) * stock::tau_float;
		const float corners [ 3 ] [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { stock::cos ( from ) * reach, stock::sin ( from ) * reach, 0.0f }, { stock::cos ( to ) * reach, stock::sin ( to ) * reach, 0.0f } };

		for ( const float ( &corner ) [ 3 ] : corners )
			dioramas_corner ( place, corner, normal, uv, out );

	}

	part.index_count = sides * 3;

}

void graphics::dioramas_sprite ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out ) {

	const int32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	const float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };
	int32_t image = dioramas_image ( work, piece.picture, out );
	int32_t cell = piece.frame % ( piece.columns * piece.rows );

	if ( image < 0 )
		return;

	models::model_part& part = dioramas_part ( piece, out );

	part.image = image;
	part.cutout = DIORAMAS_CUTOUT;

	for ( int32_t i : order ) {

		float x = i == 1 || i == 2 ? 1.0f : 0.0f;
		float y = i >= 2 ? 1.0f : 0.0f;
		const float at [ 3 ] = { ( x - piece.pivot [ 0 ] ) * piece.size [ 0 ], ( y - piece.pivot [ 1 ] ) * piece.size [ 1 ], 0.0f };
		float across = stock::clamp ( piece.flip_x ? 1.0f - x : x, DIORAMAS_INSET, 1.0f - DIORAMAS_INSET );
		float down = stock::clamp ( piece.flip_y ? y : 1.0f - y, DIORAMAS_INSET, 1.0f - DIORAMAS_INSET );
		const float uv [ 2 ] = { ( static_cast < float > ( cell % piece.columns ) + across ) / static_cast < float > ( piece.columns ), ( static_cast < float > ( cell / piece.columns ) + down ) / static_cast < float > ( piece.rows ) };

		dioramas_corner ( place, at, normal, uv, out );

	}

	part.index_count = 6;

}

void graphics::dioramas_model ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out ) {

	stock::text path;
	int32_t which = 0;

	if ( !dioramas_within ( work.root, piece.model, path ) )
		return;

	while ( which < work.files.count ( ) && work.files [ which ].path != path )
		which++;

	if ( which == work.files.count ( ) ) {

		stock::text why;

		if ( which >= DIORAMAS_FILES_MOST || !content::mounting_fits ( path, GLIMPSES_FILE_MOST - work.bytes, "a model drawn small", why ) )
			return;

		diorama_file& fresh = work.files.emplace ( );

		fresh.path = path;
		fresh.read = models::model_load ( path, fresh.made, why ) && models::model_valid ( fresh.made, why );
		fresh.first_image = out.images.count ( );

		if ( fresh.read )
			for ( models::model_image& image : fresh.made.images ) {

				work.bytes += image.bytes.count ( );
				out.images.push ( stock::move ( image ) );

			}

	}

	const diorama_file& file = work.files [ which ];

	if ( !file.read || file.made.indices.count ( ) > DIORAMAS_CORNERS_MOST - out.indices.count ( ) )
		return;

	for ( const models::model_part& from : file.made.parts ) {

		models::model_part part;

		for ( int32_t k = 0; k < 4; k++ )
			part.color [ k ] = from.color [ k ];

		for ( int32_t k = 0; k < 3; k++ )
			part.glow [ k ] = from.glow [ k ];

		part.metal = from.metal;
		part.rough = from.rough;
		part.cutout = from.cutout;
		part.image = from.image >= 0 ? file.first_image + from.image : -1;
		part.glow_image = from.glow_image >= 0 ? file.first_image + from.glow_image : -1;
		part.first_index = out.indices.count ( );
		part.index_count = from.index_count;

		for ( int32_t i = from.first_index; i < from.first_index + from.index_count; i++ ) {

			const models::model_vertex& vertex = file.made.vertices [ static_cast < int32_t > ( file.made.indices [ i ] ) ];

			dioramas_corner ( place, vertex.position, vertex.normal, vertex.uv, out );

		}

		out.parts.push ( stock::move ( part ) );

	}

}

models::model_part& graphics::dioramas_part ( const diorama_piece& piece, models::model& out ) {

	models::model_part& part = out.parts.emplace ( );

	part.first_index = out.indices.count ( );
	part.color [ 3 ] = stock::clamp ( piece.color [ 3 ], 0.0f, 1.0f );

	for ( int32_t k = 0; k < 3; k++ )
		part.color [ k ] = glimpses_light ( piece.color [ k ] );

	return part;

}

void graphics::dioramas_corner ( const stock::transform& place, const float* at, const float* normal, const float* uv, models::model& out ) {

	models::model_vertex made;
	stock::vector3 moved = stock::transform_point ( place, stock::vector3 { at [ 0 ], at [ 1 ], at [ 2 ] } );
	const float scale [ 3 ] = { place.scale.x, place.scale.y, place.scale.z };
	float leaning [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		leaning [ k ] = scale [ k ] != 0.0f ? normal [ k ] / scale [ k ] : 0.0f;

	stock::vector3 turned = stock::rotate ( place.rotation, stock::vector3 { leaning [ 0 ], leaning [ 1 ], leaning [ 2 ] } );

	made.position [ 0 ] = moved.x;
	made.position [ 1 ] = moved.y;
	made.position [ 2 ] = moved.z;
	made.normal [ 0 ] = turned.x;
	made.normal [ 1 ] = turned.y;
	made.normal [ 2 ] = turned.z;
	made.uv [ 0 ] = uv [ 0 ];
	made.uv [ 1 ] = uv [ 1 ];
	out.indices.push ( static_cast < uint32_t > ( out.vertices.count ( ) ) );
	out.vertices.push ( made );

}

int32_t graphics::dioramas_image ( diorama_work& work, const stock::text& relative, models::model& out ) {

	stock::text path;
	stock::text why;
	models::model_image one;

	for ( int32_t i = 0; i < work.pictures.count ( ); i++ )
		if ( work.pictures [ i ] == relative )
			return work.images [ i ];

	if ( work.pictures.count ( ) >= DIORAMAS_FILES_MOST )
		return -1;

	work.pictures.push ( relative );
	work.images.push ( -1 );

	if ( !dioramas_within ( work.root, relative, path ) || !content::mounting_fits ( path, GLIMPSES_FILE_MOST - work.bytes, "a picture drawn small", why ) || content::mounting_load ( path, one.bytes, &why ) != os::file_error::NONE )
		return -1;

	work.bytes += one.bytes.count ( );
	work.images.back ( ) = out.images.count ( );
	out.images.push ( stock::move ( one ) );

	return work.images.back ( );

}

bool graphics::dioramas_within ( const stock::text& root, const stock::text& relative, stock::text& out ) {

	stock::text inside;

	out = stock::path_normalize ( stock::path_join ( root, relative ) );

	return stock::path_within ( out, root, inside );

}