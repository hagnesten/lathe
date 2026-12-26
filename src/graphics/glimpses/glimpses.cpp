#include "graphics/glimpses/glimpses.h"
#include "content/cooking/serving/serving.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "fonts/file/tints/tints.h"
#include "graphics/dioramas/dioramas.h"
#include "graphics/glazes/glazes.h"
#include "graphics/packs/packs.h"
#include "graphics/splats/sketching/sketching.h"
#include "image/resize/resize.h"
#include "image/transfer/transfer.h"
#include "ink/letters/letters.h"
#include "models/loading/loading.h"
#include "models/materials/materials.h"
#include "models/splats/opening/opening.h"
#include "os/files/files/files.h"
#include "sound/formats/reading/reading.h"
#include "sound/songs/notes/notes.h"
#include "sound/sources/sets/sets.h"
#include "sound/tones/tone/tone.h"
#include "sound/tracked/module/module.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool graphics::glimpses_takes ( const stock::text& path ) {

	content::asset_kind kind = content::kinds_of ( path );

	if ( kind == content::asset_kind::SOUND )
		return !sound::tone_known ( path ) && !sound::sets_known ( path ) && !sound::notes_known ( path ) && !sound::tracked_known ( path );

	return kind == content::asset_kind::MODEL || kind == content::asset_kind::SPLATS || kind == content::asset_kind::FONT || models::material_is ( path ) || dioramas_is ( path );

}

bool graphics::glimpses_make ( const stock::text& path, int32_t side, image::picture& out, stock::text& why, stock::list < stock::text >& uses ) {

	models::model made;
	sound::clip heard;
	stock::list < uint8_t > bytes;
	content::asset_kind kind = content::kinds_of ( path );
	vista view;
	bool pressed = kind == content::asset_kind::SOUND && !stock::equal_folded ( stock::path_extension ( path ).get ( ), "wav" );

	if ( !content::mounting_fits ( path, pressed ? GLIMPSES_PRESSED_MOST : GLIMPSES_FILE_MOST, "a file drawn small", why ) )
		return false;

	if ( kind == content::asset_kind::SOUND ) {

		if ( content::mounting_load ( path, bytes, &why ) == os::file_error::NONE && sound::reading_clip ( bytes.data ( ), bytes.count ( ), heard, why ) && glimpses_sound ( heard, side, out ) )
			return true;

	} else if ( kind == content::asset_kind::FONT ) {

		if ( content::mounting_load ( path, bytes, &why ) == os::file_error::NONE && glimpses_font ( bytes, side, out ) )
			return true;

	} else if ( dioramas_is ( path ) ) {

		if ( dioramas_read ( path, made, view, why ) && glimpses_model ( made, side, out, view ) )
			return true;

	} else if ( models::splats_is ( path ) ) {

		models::splat_cloud cloud;

		if ( models::splats_load ( path, cloud, why ) && sketching_draw ( cloud, side, out ) )
			return true;

	} else if ( models::material_is ( path ) && glazes_draw ( path, side, out, uses ) ) {

		return true;

	} else if ( models::material_is ( path ) ? glimpses_material ( path, made, why, uses ) : models::model_load ( path, made, why ) ) {

		if ( glimpses_model ( made, side, out ) )
			return true;

	}

	if ( why.empty ( ) )
		why = stock::writer ( ).add ( path ).add ( " has nothing to draw" ).take ( );

	return false;

}

bool graphics::glimpses_model ( const models::model& of, int32_t side, image::picture& out, const vista& view ) {

	stock::list < image::picture > shown;
	stock::list < vista_corner > points;
	glimpse_sheet sheet;
	stock::text why;
	bool seated = view.way == vista_way::SEAT || view.way == vista_way::LEVEL;

	if ( side <= 0 || !models::model_valid ( of, why ) || !glimpses_points ( of, side * GLIMPSES_FINER, view, points ) )
		return false;

	glimpses_open ( of, shown );
	sheet.side = side * GLIMPSES_FINER;
	sheet.flat = view.way == vista_way::FACING || view.way == vista_way::LEVEL;
	sheet.deep = view.way == vista_way::SEAT && view.seat.height <= 0.0f;
	sheet.bottom = sheet.side;
	sheet.toward = view.toward;
	sheet.key = view.key;
	sheet.colors.fill ( sheet.side * sheet.side * 4, 0.0f );
	sheet.depths.fill ( sheet.side * sheet.side, -stock::float_most );

	if ( seated )
		glimpses_behind ( view, sheet );

	for ( int32_t clear = 0; clear < 2; clear++ ) {

		for ( const models::model_part& part : of.parts ) {

			glimpse_look look;

			if ( ( !sheet.flat && part.color [ 3 ] < 1.0f ) != ( clear == 1 ) )
				continue;

			look.part = &part;
			look.shown = part.image >= 0 && part.image < shown.count ( ) ? &shown [ part.image ] : nullptr;
			look.glowing = part.glow_image >= 0 && part.glow_image < shown.count ( ) ? &shown [ part.glow_image ] : nullptr;

			for ( int32_t i = part.first_index; i + 2 < part.first_index + part.index_count; i += 3 ) {

				const vista_corner* const corners [ 3 ] = { &points [ static_cast < int32_t > ( of.indices [ i ] ) ], &points [ static_cast < int32_t > ( of.indices [ i + 1 ] ) ], &points [ static_cast < int32_t > ( of.indices [ i + 2 ] ) ] };

				if ( !seated ) {

					glimpses_triangle ( corners, look, sheet );

					continue;

				}

				vista_corner cut [ VISTAS_CORNERS_MOST ];
				int32_t count = vistas_cut ( view, corners, cut );

				for ( int32_t k = 0; k < count; k++ )
					vistas_project ( view, sheet.side, cut [ k ] );

				for ( int32_t k = 1; k + 1 < count; k++ ) {

					const vista_corner* const fan [ 3 ] = { &cut [ 0 ], &cut [ k ], &cut [ k + 1 ] };

					glimpses_triangle ( fan, look, sheet );

				}

			}

		}

	}

	return glimpses_settle ( sheet, side, out );

}

void graphics::glimpses_rooted ( const stock::text& path, stock::text& root, stock::text& relative ) {

	if ( content::serving_root ( stock::path_normalize ( path ), root ) && stock::path_relative_to ( stock::path_normalize ( path ), root, relative ) )
		return;

	root = stock::path_parent ( path );
	relative = stock::path_name ( path );

}

bool graphics::glimpses_material ( const stock::text& path, models::model& out, stock::text& why, stock::list < stock::text >& uses ) {

	stock::text root;
	stock::text relative;
	float placing [ 4 ];

	glimpses_rooted ( path, root, relative );
	glimpses_ball ( out );

	if ( !glimpses_dress ( root, relative, out, out.parts [ 0 ], placing, why, uses ) )
		return false;

	for ( models::model_vertex& one : out.vertices )
		for ( int32_t k = 0; k < 2; k++ )
			one.uv [ k ] = one.uv [ k ] * placing [ k ] + placing [ k + 2 ];

	return true;

}

bool graphics::glimpses_dress ( const stock::text& root, const stock::text& relative, models::model& out, models::model_part& part, float* placing, stock::text& why, stock::list < stock::text >& uses ) {

	const int32_t taken [ 2 ] = { 0, 3 };
	models::material look;
	stock::list < stock::text > files;
	bool read = models::material_load ( root, relative, look, files, why );

	for ( const stock::text& file : files )
		uses.push ( stock::path_normalize ( file ) );

	if ( !read )
		return false;

	part.color [ 3 ] = look.blend == models::material_blend::SOLID ? 1.0f : look.color [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		part.color [ k ] = glimpses_light ( look.color [ k ] );
		part.glow [ k ] = glimpses_light ( look.glow [ k ] ) * look.glow_strength;

	}

	part.metal = look.metal;
	part.rough = look.rough;
	part.cutout = look.cutout;

	for ( int32_t k = 0; k < 2; k++ ) {

		models::model_image one;
		stock::text problem;

		placing [ k ] = look.tiling [ k ];
		placing [ k + 2 ] = look.offset [ k ];

		if ( look.pictures [ taken [ k ] ].empty ( ) )
			continue;

		stock::text file = stock::path_normalize ( stock::path_join ( root, look.pictures [ taken [ k ] ] ) );

		uses.push ( file );

		if ( content::mounting_load ( file, one.bytes, &problem ) != os::file_error::NONE )
			continue;

		( k == 0 ? part.image : part.glow_image ) = out.images.count ( );
		out.images.push ( stock::move ( one ) );

	}

	return true;

}

float graphics::glimpses_light ( float shown ) {

	return static_cast < float > ( image::srgb_to_linear ( static_cast < double > ( stock::max ( shown, 0.0f ) ) ) );

}

void graphics::glimpses_ball ( models::model& out ) {

	models::model_part part;

	for ( int32_t y = 0; y <= GLIMPSES_BALL_DOWN; y++ ) {

		for ( int32_t x = 0; x <= GLIMPSES_BALL_AROUND; x++ ) {

			models::model_vertex one;
			float across = static_cast < float > ( x ) / GLIMPSES_BALL_AROUND;
			float down = static_cast < float > ( y ) / GLIMPSES_BALL_DOWN;
			float ring = stock::sin ( down * stock::pi_float );

			one.normal [ 0 ] = ring * stock::sin ( across * stock::tau_float );
			one.normal [ 1 ] = stock::cos ( down * stock::pi_float );
			one.normal [ 2 ] = ring * stock::cos ( across * stock::tau_float );
			one.uv [ 0 ] = across * 2.0f;
			one.uv [ 1 ] = down;

			for ( int32_t k = 0; k < 3; k++ )
				one.position [ k ] = one.normal [ k ];

			out.vertices.push ( one );

			if ( x == GLIMPSES_BALL_AROUND || y == GLIMPSES_BALL_DOWN )
				continue;

			uint32_t a = static_cast < uint32_t > ( y * ( GLIMPSES_BALL_AROUND + 1 ) + x );
			uint32_t b = a + GLIMPSES_BALL_AROUND + 1;
			const uint32_t corners [ 6 ] = { a, b, b + 1, a, b + 1, a + 1 };

			out.indices.add ( corners, 6 );

		}

	}

	part.index_count = out.indices.count ( );
	out.parts.push ( stock::move ( part ) );

}

bool graphics::glimpses_font ( const stock::list < uint8_t >& bytes, int32_t side, image::picture& out ) {

	fonts::face font;
	fonts::raster_work work;
	fonts::outline whole;
	fonts::coverage drawn;
	stock::list < uint32_t > letters;
	float along = 0.0f;

	if ( side <= 0 || !fonts::face_open ( fonts::view { bytes.data ( ), bytes.count ( ) }, 0, font ) || font.units_per_em <= 0 )
		return false;

	if ( glimpses_colored ( font, side, out ) )
		return true;

	if ( !glimpses_letters ( font, letters ) )
		return false;

	for ( uint32_t glyph : letters ) {

		fonts::outline one;
		fonts::placement moved;

		if ( fonts::face_outline ( font, glyph, one ) ) {

			moved.dx = along;
			fonts::outline_transform ( one, moved );
			fonts::outline_add ( whole, one );

		}

		along += static_cast < float > ( fonts::face_glyph_metrics ( font, glyph ).advance );

	}

	fonts::extent box = fonts::outline_extent ( whole );
	float size = stock::max ( stock::max ( box.x_most - box.x_least, box.y_most - box.y_least ), static_cast < float > ( font.units_per_em ) * GLIMPSES_FONT_EDGE );

	if ( !box.any || !stock::is_finite ( size ) || !fonts::raster_outline ( whole, static_cast < float > ( side ) * GLIMPSES_FONT_EDGE / size, 0.0f, work, drawn ) || drawn.width <= 0 || drawn.height <= 0 || drawn.width > side || drawn.height > side || !out.create ( side, side, image::layout::RGBA8 ) )
		return false;

	int32_t left = ( side - drawn.width ) / 2;
	int32_t top = ( side - drawn.height ) / 2;

	for ( int32_t i = 0; i < side * side * 4; i++ )
		out.pixels [ i ] = i % 4 == 3 ? 0 : GLIMPSES_FONT_SHADE;

	for ( int32_t y = 0; y < drawn.height; y++ )
		for ( int32_t x = 0; x < drawn.width; x++ )
			out.pixels [ ( ( top + y ) * side + left + x ) * 4 + 3 ] = drawn.values [ y * drawn.width + x ];

	return true;

}

bool graphics::glimpses_sound ( const sound::clip& from, int32_t side, image::picture& out ) {

	const uint8_t shade [ 3 ] = { GLIMPSES_SOUND_SHADE };
	int32_t bars = side >= GLIMPSES_BARS ? GLIMPSES_BARS : 0;
	int32_t step = side / GLIMPSES_BARS;
	int32_t wide = stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( step ) * GLIMPSES_BAR_SHARE ) );
	stock::list < float > heights;
	float most = 0.0f;

	if ( bars <= 0 || from.frames <= 0 || from.channels <= 0 || !out.create ( side, side, image::layout::RGBA8 ) )
		return false;

	heights.fill ( bars, 0.0f );

	for ( int32_t c = 0; c < from.channels; c++ ) {

		const float* samples = from.plane ( c );

		for ( int32_t i = 0; i < from.frames; i++ ) {

			float& height = heights [ static_cast < int32_t > ( static_cast < int64_t > ( i ) * bars / from.frames ) ];

			if ( stock::is_finite ( samples [ i ] ) )
				height = stock::max ( height, stock::abs ( samples [ i ] ) );

		}

	}

	for ( float height : heights )
		most = stock::max ( most, height );

	for ( int32_t i = 0; i < side * side * 4; i++ )
		out.pixels [ i ] = i % 4 == 3 ? 0 : shade [ i % 4 ];

	int32_t first = ( side - ( bars - 1 ) * step - wide ) / 2;

	for ( int32_t b = 0; b < bars; b++ ) {

		int32_t half = stock::max ( stock::max ( 1, wide / 2 ), most > 0.0f ? static_cast < int32_t > ( heights [ b ] / most * static_cast < float > ( side ) * GLIMPSES_FONT_EDGE * 0.5f ) : 0 );

		for ( int32_t y = stock::max ( side / 2 - half, 0 ); y < stock::min ( side / 2 + half, side ); y++ )
			for ( int32_t x = 0; x < wide; x++ )
				out.pixels [ ( y * side + first + b * step + x ) * 4 + 3 ] = 255;

	}

	return true;

}

bool graphics::glimpses_colored ( const fonts::face& font, int32_t side, image::picture& out ) {

	const float ink [ 3 ] = { GLIMPSES_FONT_SHADE / 255.0f, GLIMPSES_FONT_SHADE / 255.0f, GLIMPSES_FONT_SHADE / 255.0f };
	const uint32_t wanted [ 2 ] = { 0x1F600, 'A' };
	uint32_t glyph = 0;
	ink::letter_picture drawn;

	if ( !fonts::tints_any ( font ) )
		return false;

	for ( uint32_t letter : wanted )
		if ( glyph == 0 && fonts::tints_kind ( font, fonts::face_glyph ( font, letter ) ) != fonts::tint_kind::NONE )
			glyph = fonts::face_glyph ( font, letter );

	for ( int32_t i = 1; glyph == 0 && i < font.glyph_count; i++ )
		if ( fonts::tints_kind ( font, static_cast < uint32_t > ( i ) ) != fonts::tint_kind::NONE )
			glyph = static_cast < uint32_t > ( i );

	float size = static_cast < float > ( side ) * GLIMPSES_FONT_EDGE;

	if ( glyph == 0 || !ink::letters_paint ( font, glyph, size, ink, drawn ) || drawn.width <= 0 || drawn.height <= 0 )
		return false;

	int32_t most = stock::max ( drawn.width, drawn.height );

	if ( most > static_cast < int32_t > ( size ) && ( !ink::letters_paint ( font, glyph, size * stock::floor ( size ) / static_cast < float > ( most + 1 ), ink, drawn ) || drawn.width > side || drawn.height > side ) )
		return false;

	if ( !out.create ( side, side, image::layout::RGBA8 ) )
		return false;

	for ( int32_t i = 0; i < side * side * 4; i++ )
		out.pixels [ i ] = 0;

	for ( int32_t y = 0; y < drawn.height; y++ )
		stock::bytes_copy ( out.pixels + ( static_cast < int64_t > ( ( side - drawn.height ) / 2 + y ) * side + ( side - drawn.width ) / 2 ) * 4, drawn.rgba.data ( ) + static_cast < int64_t > ( y ) * drawn.width * 4, drawn.width * 4 );

	return true;

}

bool graphics::glimpses_letters ( const fonts::face& font, stock::list < uint32_t >& out ) {

	const uint32_t wanted [ 2 ] = { 'A', 'g' };

	for ( uint32_t letter : wanted )
		if ( uint32_t glyph = fonts::face_glyph ( font, letter ) )
			out.push ( glyph );

	for ( int32_t i = 1; out.empty ( ) && i < font.glyph_count; i++ ) {

		fonts::outline one;

		if ( fonts::face_outline ( font, static_cast < uint32_t > ( i ), one ) && !one.empty ( ) )
			out.push ( static_cast < uint32_t > ( i ) );

	}

	return !out.empty ( );

}

void graphics::glimpses_open ( const models::model& of, stock::list < image::picture >& out ) {

	stock::list < uint8_t > used;

	used.fill ( of.images.count ( ), 0 );
	out.resize ( of.images.count ( ) );

	for ( const models::model_part& part : of.parts ) {

		if ( part.image >= 0 && part.image < used.count ( ) )
			used [ part.image ] = 1;

		if ( part.glow_image >= 0 && part.glow_image < used.count ( ) )
			used [ part.glow_image ] = 1;

	}

	for ( int32_t i = 0; i < used.count ( ); i++ ) {

		image::picture whole;

		if ( !used [ i ] || of.images [ i ].bytes.empty ( ) || !packs_open ( of.images [ i ].bytes, true, whole ) || whole.empty ( ) )
			continue;

		float scale = stock::min ( 1.0f, static_cast < float > ( GLIMPSES_PICTURE_SIDE ) / static_cast < float > ( stock::max ( whole.width, whole.height ) ) );
		int32_t width = stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( whole.width ) * scale ) );
		int32_t height = stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( whole.height ) * scale ) );

		if ( scale == 1.0f )
			out [ i ] = stock::move ( whole );
		else
			image::resize ( whole, width, height, image::filter::BOX, out [ i ] );

	}

}

bool graphics::glimpses_points ( const models::model& of, int32_t side, const vista& view, stock::list < vista_corner >& out ) {

	if ( view.way == vista_way::AROUND || view.way == vista_way::FACING )
		return glimpses_fit ( of, side, view, out );

	for ( const models::model_vertex& vertex : of.vertices ) {

		vista_corner one;

		one.at = vistas_seen ( view, stock::vector3 { vertex.position [ 0 ], vertex.position [ 1 ], vertex.position [ 2 ] } );
		one.normal = { vertex.normal [ 0 ], vertex.normal [ 1 ], vertex.normal [ 2 ] };
		one.uv [ 0 ] = vertex.uv [ 0 ];
		one.uv [ 1 ] = vertex.uv [ 1 ];
		one.tint = models::model_tint_color ( vertex );
		out.push ( one );

	}

	return true;

}

void graphics::glimpses_behind ( const vista& view, glimpse_sheet& into ) {

	int32_t rows = into.side * VISTAS_DOWN / VISTAS_ACROSS;

	into.top = ( into.side - rows ) / 2;
	into.bottom = into.top + rows;

	for ( int32_t y = into.top; y < into.bottom; y++ ) {

		float down = 1.0f - 2.0f * ( static_cast < float > ( y - into.top ) + 0.5f ) / static_cast < float > ( rows );

		for ( int32_t x = 0; x < into.side; x++ )
			vistas_behind ( view, 2.0f * ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( into.side ) - 1.0f, down, into.colors.data ( ) + ( y * into.side + x ) * 4 );

	}

}

bool graphics::glimpses_fit ( const models::model& of, int32_t side, const vista& view, stock::list < vista_corner >& out ) {

	const stock::vector3 toward = view.way == vista_way::FACING ? stock::vector3 { 0.0f, 0.0f, 1.0f } : stock::normalize ( view.toward );
	const stock::vector3 right = stock::normalize ( stock::cross ( stock::vector3 { 0.0f, 1.0f, 0.0f }, toward ) );
	const stock::vector3 up = stock::cross ( toward, right );
	float low [ 2 ] = { stock::float_most, stock::float_most };
	float high [ 2 ] = { -stock::float_most, -stock::float_most };

	for ( const models::model_vertex& vertex : of.vertices ) {

		vista_corner one;
		stock::vector3 at = { vertex.position [ 0 ], vertex.position [ 1 ], vertex.position [ 2 ] };

		one.at = { stock::dot ( at, right ), stock::dot ( at, up ), stock::dot ( at, toward ) };
		one.normal = { vertex.normal [ 0 ], vertex.normal [ 1 ], vertex.normal [ 2 ] };
		one.uv [ 0 ] = vertex.uv [ 0 ];
		one.uv [ 1 ] = vertex.uv [ 1 ];
		one.tint = models::model_tint_color ( vertex );
		out.push ( one );

	}

	for ( uint32_t index : of.indices ) {

		const stock::vector3& at = out [ static_cast < int32_t > ( index ) ].at;

		if ( !stock::is_finite ( at.x ) || !stock::is_finite ( at.y ) || !stock::is_finite ( at.z ) )
			continue;

		low [ 0 ] = stock::min ( low [ 0 ], at.x );
		low [ 1 ] = stock::min ( low [ 1 ], at.y );
		high [ 0 ] = stock::max ( high [ 0 ], at.x );
		high [ 1 ] = stock::max ( high [ 1 ], at.y );

	}

	float size = stock::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] );

	if ( !( size > 0.0f ) || !stock::is_finite ( size ) )
		return false;

	float scale = static_cast < float > ( side ) * GLIMPSES_EDGE / size;
	float half = static_cast < float > ( side ) * 0.5f;

	for ( vista_corner& one : out )
		one.at = { half + ( one.at.x - low [ 0 ] * 0.5f - high [ 0 ] * 0.5f ) * scale, half - ( one.at.y - low [ 1 ] * 0.5f - high [ 1 ] * 0.5f ) * scale, one.at.z * scale };

	return true;

}

void graphics::glimpses_triangle ( const vista_corner* const ( &corners ) [ 3 ], const glimpse_look& look, glimpse_sheet& into ) {

	const stock::vector3& a = corners [ 0 ]->at;
	const stock::vector3& b = corners [ 1 ]->at;
	const stock::vector3& c = corners [ 2 ]->at;
	float area = ( b.x - a.x ) * ( c.y - a.y ) - ( c.x - a.x ) * ( b.y - a.y );
	float most = static_cast < float > ( into.side - 1 );

	if ( !stock::is_finite ( area + a.z + b.z + c.z ) || area == 0.0f )
		return;

	int32_t first_x = static_cast < int32_t > ( stock::clamp ( stock::min ( a.x, stock::min ( b.x, c.x ) ), 0.0f, most ) );
	int32_t first_y = stock::max ( static_cast < int32_t > ( stock::clamp ( stock::min ( a.y, stock::min ( b.y, c.y ) ), 0.0f, most ) ), into.top );
	int32_t last_x = static_cast < int32_t > ( stock::clamp ( stock::max ( a.x, stock::max ( b.x, c.x ) ), 0.0f, most ) );
	int32_t last_y = stock::min ( static_cast < int32_t > ( stock::clamp ( stock::max ( a.y, stock::max ( b.y, c.y ) ), 0.0f, most ) ), into.bottom - 1 );

	into.work += static_cast < int64_t > ( last_x - first_x + 1 ) * stock::max ( last_y - first_y + 1, 0 );

	if ( into.work > GLIMPSES_WORK_MOST )
		return;

	for ( int32_t y = first_y; y <= last_y; y++ ) {

		for ( int32_t x = first_x; x <= last_x; x++ ) {

			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float v = ( ( px - a.x ) * ( c.y - a.y ) - ( c.x - a.x ) * ( py - a.y ) ) / area;
			float w = ( ( b.x - a.x ) * ( py - a.y ) - ( px - a.x ) * ( b.y - a.y ) ) / area;
			float u = 1.0f - v - w;
			int32_t at = y * into.side + x;
			float depth = a.z * u + b.z * v + c.z * w;

			if ( !( u >= 0.0f && v >= 0.0f && w >= 0.0f ) || !( depth > into.depths [ at ] ) )
				continue;

			vista_corner here;

			if ( into.deep ) {

				u /= depth;
				v /= depth;
				w /= depth;

			}

			here.at.z = depth;
			here.normal = corners [ 0 ]->normal * u + corners [ 1 ]->normal * v + corners [ 2 ]->normal * w;
			here.uv [ 0 ] = corners [ 0 ]->uv [ 0 ] * u + corners [ 1 ]->uv [ 0 ] * v + corners [ 2 ]->uv [ 0 ] * w;
			here.uv [ 1 ] = corners [ 0 ]->uv [ 1 ] * u + corners [ 1 ]->uv [ 1 ] * v + corners [ 2 ]->uv [ 1 ] * w;
			here.tint = corners [ 0 ]->tint * u + corners [ 1 ]->tint * v + corners [ 2 ]->tint * w;

			if ( into.flat ) {

				float color [ 4 ];

				glimpses_shown ( here, look, color );

				for ( int32_t k = 0; k < 4; k++ )
					color [ k ] *= look.part->color [ k ];

				glimpses_flat ( color, stock::clamp ( color [ 3 ], 0.0f, 1.0f ), into.colors.data ( ) + at * 4 );

			} else
				glimpses_pixel ( here, look, into, into.colors.data ( ) + at * 4, into.depths [ at ] );

		}

	}

}

void graphics::glimpses_pixel ( const vista_corner& at, const glimpse_look& look, const glimpse_sheet& on, float* under, float& depth ) {

	const stock::vector3 toward = stock::normalize ( on.toward );
	const stock::vector3 key = stock::normalize ( on.key );
	float color [ 4 ];
	float glow [ 4 ];
	float lit [ 3 ];

	glimpses_shown ( at, look, color );
	glimpses_sample ( look.glowing, at.uv, glow );

	if ( look.part->cutout > 0.0f && color [ 3 ] * look.part->color [ 3 ] < look.part->cutout )
		return;

	float length = stock::length ( at.normal );
	stock::vector3 normal = length > 0.0f && stock::is_finite ( length ) ? at.normal / length : toward;

	if ( stock::dot ( normal, toward ) < 0.0f )
		normal = normal * -1.0f;

	float light = 0.22f + normal.y * 0.1f + stock::max ( stock::dot ( normal, key ), 0.0f ) * 0.55f;
	float shine = stock::max ( stock::dot ( normal, stock::normalize ( key + toward ) ), 0.0f );
	float cover = look.part->color [ 3 ] < 1.0f ? stock::clamp ( look.part->color [ 3 ] * color [ 3 ], 0.0f, 1.0f ) : 1.0f;

	shine *= shine;
	shine *= shine;
	shine *= shine;
	shine = shine * shine * ( ( 1.0f - stock::clamp ( look.part->rough, 0.0f, 1.0f ) ) * 0.12f + look.part->metal * 0.3f );

	for ( int32_t k = 0; k < 3; k++ )
		lit [ k ] = color [ k ] * look.part->color [ k ] * light + shine + glow [ k ] * look.part->glow [ k ];

	glimpses_flat ( lit, cover, under );

	if ( cover == 1.0f )
		depth = at.at.z;

}

void graphics::glimpses_shown ( const vista_corner& at, const glimpse_look& look, float* out ) {

	const float tint [ 4 ] = { at.tint.x, at.tint.y, at.tint.z, at.tint.w };

	glimpses_sample ( look.shown, at.uv, out );

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] *= tint [ k ];

}

void graphics::glimpses_flat ( const float* color, float cover, float* under ) {

	for ( int32_t k = 0; k < 3; k++ )
		under [ k ] = stock::clamp ( color [ k ], 0.0f, 1.0f ) * cover + under [ k ] * ( 1.0f - cover );

	under [ 3 ] = cover + under [ 3 ] * ( 1.0f - cover );

}

void graphics::glimpses_sample ( const image::picture* from, const float* uv, float* out ) {

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = 1.0f;

	if ( !from || from->empty ( ) || !stock::is_finite ( uv [ 0 ] ) || !stock::is_finite ( uv [ 1 ] ) )
		return;

	int32_t x = stock::clamp ( static_cast < int32_t > ( ( uv [ 0 ] - stock::floor ( uv [ 0 ] ) ) * static_cast < float > ( from->width ) ), 0, from->width - 1 );
	int32_t y = stock::clamp ( static_cast < int32_t > ( ( uv [ 1 ] - stock::floor ( uv [ 1 ] ) ) * static_cast < float > ( from->height ) ), 0, from->height - 1 );
	const uint8_t* texel = from->pixels + ( y * from->width + x ) * 4;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = image::transfer_now.linear [ texel [ k ] ];

	out [ 3 ] = static_cast < float > ( texel [ 3 ] ) / 255.0f;

}

bool graphics::glimpses_settle ( const glimpse_sheet& from, int32_t side, image::picture& out ) {

	const float share = 1.0f / ( GLIMPSES_FINER * GLIMPSES_FINER );

	if ( !out.create ( side, side, image::layout::RGBA8 ) )
		return false;

	for ( int32_t i = 0; i < side * side; i++ ) {

		float total [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		for ( int32_t s = 0; s < GLIMPSES_FINER * GLIMPSES_FINER; s++ ) {

			int32_t at = ( ( i / side * GLIMPSES_FINER + s / GLIMPSES_FINER ) * from.side + i % side * GLIMPSES_FINER + s % GLIMPSES_FINER ) * 4;

			for ( int32_t k = 0; k < 4; k++ )
				total [ k ] += from.colors [ at + k ] * share;

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.pixels [ i * 4 + k ] = image::srgb8_from_linear ( total [ 3 ] > 0.0f ? stock::min ( total [ k ] / total [ 3 ], 1.0f ) : 0.0f );

		out.pixels [ i * 4 + 3 ] = image::unit_to_8 ( total [ 3 ] );

	}

	return true;

}