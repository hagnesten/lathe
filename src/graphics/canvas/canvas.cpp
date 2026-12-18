#include "graphics/canvas/canvas.h"
#include "gpu/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

bool graphics::canvas_start ( canvas& paint, gpu::device on, gpu::format target ) {

	paint = canvas ( );
	paint.on = on;

	if ( !shapes_begin ( paint.shapes, on, target ) ) {

		paint.problem = paint.shapes.problem;

		return false;

	}

	if ( !sprites_begin ( paint.sprites, on, target, true, true ) ) {

		paint.problem = paint.sprites.problem;

		return false;

	}

	if ( !glyphs_begin ( paint.text, on, target ) ) {

		paint.problem = paint.text.problem;

		return false;

	}

	return true;

}

void graphics::canvas_stop ( canvas& paint ) {

	pictures_stop ( paint.pictures, paint.on );
	shapes_end ( paint.shapes );
	sprites_end ( paint.sprites );
	glyphs_end ( paint.text );
	paint = canvas ( );

}

void graphics::canvas_begin ( canvas& paint, int32_t width, int32_t height ) {

	const float same [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };

	shapes_clear ( paint.shapes );
	sprites_clear ( paint.sprites );
	glyphs_clear ( paint.text );
	paint.items.clear ( );
	paint.width = width;
	paint.height = height;
	paint.clips [ 0 ] [ 0 ] = 0;
	paint.clips [ 0 ] [ 1 ] = 0;
	paint.clips [ 0 ] [ 2 ] = width;
	paint.clips [ 0 ] [ 3 ] = height;
	paint.clip_depth = 1;

	for ( int32_t i = 0; i < 6; i++ )
		paint.transforms [ 0 ] [ i ] = same [ i ];

	paint.transform_depth = 1;
	sprites_camera_pixels ( width, height, true, paint.camera );

}

void graphics::canvas_note ( canvas& paint, canvas_kind kind, int32_t first, int32_t count ) {

	if ( count <= 0 )
		return;

	const int32_t* clip = paint.clips [ paint.clip_depth - 1 ];

	if ( !paint.items.empty ( ) ) {

		canvas_item& last = paint.items.back ( );
		bool same_clip = last.clip [ 0 ] == clip [ 0 ] && last.clip [ 1 ] == clip [ 1 ] && last.clip [ 2 ] == clip [ 2 ] && last.clip [ 3 ] == clip [ 3 ];

		if ( last.kind == kind && same_clip && last.first + last.count == first ) {

			last.count += count;

			return;

		}

	}

	canvas_item made;

	made.kind = kind;
	made.first = first;
	made.count = count;

	for ( int32_t i = 0; i < 4; i++ )
		made.clip [ i ] = clip [ i ];

	paint.items.push ( made );

}

void graphics::canvas_place ( const canvas& paint, float x, float y, float& out_x, float& out_y ) {

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	out_x = m [ 0 ] * x + m [ 2 ] * y + m [ 4 ];
	out_y = m [ 1 ] * x + m [ 3 ] * y + m [ 5 ];

}

float graphics::canvas_scale ( const canvas& paint ) {

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	return stock::sqrt ( m [ 0 ] * m [ 0 ] + m [ 1 ] * m [ 1 ] );

}

float graphics::canvas_turn ( const canvas& paint ) {

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	return m [ 1 ] == 0.0f && m [ 0 ] >= 0.0f ? 0.0f : stock::atan2 ( m [ 1 ], m [ 0 ] );

}

void graphics::canvas_shape ( canvas& paint, const shape& one ) {

	shape placed = one;
	float scale = canvas_scale ( paint );

	canvas_place ( paint, one.center [ 0 ], one.center [ 1 ], placed.center [ 0 ], placed.center [ 1 ] );
	placed.size [ 0 ] *= scale;
	placed.size [ 1 ] *= scale;
	placed.radius *= scale;
	placed.outline *= scale;
	placed.angle += canvas_turn ( paint );

	for ( int32_t i = 0; i < 4; i++ )
		placed.gradient [ i ] *= scale;

	placed.layer = 0;
	placed.order = 0.0f;

	int32_t first = paint.shapes.requests.count ( );

	shapes_add ( paint.shapes, placed );
	canvas_note ( paint, canvas_kind::SHAPE, first, 1 );

}

void graphics::canvas_rectangle ( canvas& paint, float x, float y, float width, float height, const float* color ) {

	canvas_shape ( paint, shape_rectangle ( x, y, width, height, color ) );

}

void graphics::canvas_rounded ( canvas& paint, float x, float y, float width, float height, float radius, const float* color ) {

	shape made = shape_rectangle ( x, y, width, height, color );

	made.radius = radius;
	canvas_shape ( paint, made );

}

void graphics::canvas_frame ( canvas& paint, float x, float y, float width, float height, float radius, float thickness, const float* color ) {

	shape made = shape_rectangle ( x, y, width, height, color );

	made.radius = radius;
	made.outline = thickness;
	canvas_shape ( paint, made );

}

void graphics::canvas_circle ( canvas& paint, float x, float y, float radius, const float* color ) {

	canvas_shape ( paint, shape_circle ( x, y, radius, color ) );

}

void graphics::canvas_line ( canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color ) {

	canvas_shape ( paint, shape_line ( x0, y0, x1, y1, width, line_cap::BUTT, color ) );

}

void graphics::canvas_sprite ( canvas& paint, gpu::texture page, const float* source, float x, float y, float width, float height, const float* tint ) {

	sprite one;
	float scale = canvas_scale ( paint );

	one.page = page;

	for ( int32_t i = 0; source && i < 4; i++ )
		one.source [ i ] = source [ i ];

	for ( int32_t i = 0; tint && i < 4; i++ )
		one.tint [ i ] = tint [ i ];

	canvas_place ( paint, x, y, one.position [ 0 ], one.position [ 1 ] );
	one.size [ 0 ] = width * scale;
	one.size [ 1 ] = height * scale;
	one.pivot [ 0 ] = 0.0f;
	one.pivot [ 1 ] = 0.0f;
	one.angle = canvas_turn ( paint );

	int32_t first = paint.sprites.requests.count ( );

	sprites_add ( paint.sprites, one );
	canvas_note ( paint, canvas_kind::SPRITE, first, 1 );

}

bool graphics::canvas_picture ( canvas& paint, const stock::text& path, float x, float y, float width, float height ) {

	int32_t at = pictures_find ( paint.pictures, paint.on, path );

	if ( at < 0 || width <= 0.0f || height <= 0.0f )
		return false;

	const picture_slot& slot = paint.pictures.slots [ at ];
	float scale = stock::min ( width / static_cast < float > ( slot.width ), height / static_cast < float > ( slot.height ) );
	float shown_width = stock::round ( static_cast < float > ( slot.width ) * scale );
	float shown_height = stock::round ( static_cast < float > ( slot.height ) * scale );

	canvas_sprite ( paint, slot.texture, nullptr, x + stock::round ( ( width - shown_width ) * 0.5f ), y + stock::round ( ( height - shown_height ) * 0.5f ), shown_width, shown_height, nullptr );

	return true;

}

void graphics::canvas_text ( canvas& paint, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color ) {

	float place_x = 0.0f;
	float place_y = 0.0f;
	float scale = canvas_scale ( paint );
	int32_t first = paint.text.sprites.requests.count ( );

	canvas_place ( paint, x, y, place_x, place_y );

	if ( stock::abs ( scale - 1.0f ) < CANVAS_SAME_SCALE ) {

		glyphs_add ( paint.text, font, face_id, size, layout, place_x, place_y, color, 0 );

	} else {

		fonts::text_layout scaled = layout;

		for ( fonts::placed_glyph& one : scaled.glyphs ) {

			one.x *= scale;
			one.y *= scale;

		}

		glyphs_add ( paint.text, font, face_id, size * scale, scaled, stock::round ( place_x ), stock::round ( place_y ), color, 0 );

	}

	canvas_note ( paint, canvas_kind::TEXT, first, paint.text.sprites.requests.count ( ) - first );

}

void graphics::canvas_clip_push ( canvas& paint, float x, float y, float width, float height ) {

	if ( paint.clip_depth >= CANVAS_DEPTH )
		return;

	float corners [ 4 ] [ 2 ] = { };
	const float points [ 4 ] [ 2 ] = { { x, y }, { x + width, y }, { x, y + height }, { x + width, y + height } };

	for ( int32_t i = 0; i < 4; i++ )
		canvas_place ( paint, points [ i ] [ 0 ], points [ i ] [ 1 ], corners [ i ] [ 0 ], corners [ i ] [ 1 ] );

	float least_x = stock::min ( stock::min ( corners [ 0 ] [ 0 ], corners [ 1 ] [ 0 ] ), stock::min ( corners [ 2 ] [ 0 ], corners [ 3 ] [ 0 ] ) );
	float most_x = stock::max ( stock::max ( corners [ 0 ] [ 0 ], corners [ 1 ] [ 0 ] ), stock::max ( corners [ 2 ] [ 0 ], corners [ 3 ] [ 0 ] ) );
	float least_y = stock::min ( stock::min ( corners [ 0 ] [ 1 ], corners [ 1 ] [ 1 ] ), stock::min ( corners [ 2 ] [ 1 ], corners [ 3 ] [ 1 ] ) );
	float most_y = stock::max ( stock::max ( corners [ 0 ] [ 1 ], corners [ 1 ] [ 1 ] ), stock::max ( corners [ 2 ] [ 1 ], corners [ 3 ] [ 1 ] ) );
	const int32_t* outer = paint.clips [ paint.clip_depth - 1 ];
	int32_t* made = paint.clips [ paint.clip_depth++ ];
	int32_t left = stock::max ( outer [ 0 ], static_cast < int32_t > ( stock::round ( least_x ) ) );
	int32_t top = stock::max ( outer [ 1 ], static_cast < int32_t > ( stock::round ( least_y ) ) );
	int32_t right = stock::min ( outer [ 0 ] + outer [ 2 ], static_cast < int32_t > ( stock::round ( most_x ) ) );
	int32_t bottom = stock::min ( outer [ 1 ] + outer [ 3 ], static_cast < int32_t > ( stock::round ( most_y ) ) );

	made [ 0 ] = left;
	made [ 1 ] = top;
	made [ 2 ] = stock::max ( 0, right - left );
	made [ 3 ] = stock::max ( 0, bottom - top );

}

void graphics::canvas_clip_pop ( canvas& paint ) {

	if ( paint.clip_depth > 1 )
		paint.clip_depth--;

}

void graphics::canvas_transform_push ( canvas& paint, const float* affine ) {

	if ( paint.transform_depth >= CANVAS_DEPTH )
		return;

	const float* m = paint.transforms [ paint.transform_depth - 1 ];
	float* made = paint.transforms [ paint.transform_depth++ ];

	made [ 0 ] = m [ 0 ] * affine [ 0 ] + m [ 2 ] * affine [ 1 ];
	made [ 1 ] = m [ 1 ] * affine [ 0 ] + m [ 3 ] * affine [ 1 ];
	made [ 2 ] = m [ 0 ] * affine [ 2 ] + m [ 2 ] * affine [ 3 ];
	made [ 3 ] = m [ 1 ] * affine [ 2 ] + m [ 3 ] * affine [ 3 ];
	made [ 4 ] = m [ 0 ] * affine [ 4 ] + m [ 2 ] * affine [ 5 ] + m [ 4 ];
	made [ 5 ] = m [ 1 ] * affine [ 4 ] + m [ 3 ] * affine [ 5 ] + m [ 5 ];

}

void graphics::canvas_transform_pop ( canvas& paint ) {

	if ( paint.transform_depth > 1 )
		paint.transform_depth--;

}

bool graphics::canvas_upload ( canvas& paint, gpu::commands list ) {

	bool letters = glyphs_upload ( paint.text, list );
	bool pictures = pictures_upload ( paint.pictures, paint.on, list );

	return letters && pictures;

}

bool graphics::canvas_draw ( canvas& paint, gpu::commands list ) {

	bool fine = shapes_prepare ( paint.shapes ) && sprites_prepare ( paint.sprites ) && glyphs_prepare ( paint.text );

	for ( const canvas_item& item : paint.items ) {

		if ( !fine )
			break;

		if ( item.clip [ 2 ] <= 0 || item.clip [ 3 ] <= 0 )
			continue;

		gpu::scissor_set ( list, item.clip [ 0 ], item.clip [ 1 ], item.clip [ 2 ], item.clip [ 3 ] );

		switch ( item.kind ) {

			case canvas_kind::SHAPE: fine = shapes_draw_span ( paint.shapes, list, paint.camera, 1.0f, 1.0f, item.first, item.count ); break;
			case canvas_kind::SPRITE: fine = sprites_draw_span ( paint.sprites, list, paint.camera, item.first, item.count ); break;
			case canvas_kind::TEXT: fine = glyphs_draw_span ( paint.text, list, paint.camera, item.first, item.count ); break;

		}

	}

	gpu::scissor_set ( list, 0, 0, paint.width, paint.height );

	return fine;

}