#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/sprites/sprites.h"
#include "graphics/shapes/shapes.h"
#include "graphics/glyphs/glyphs.h"
#include "graphics/pictures/pictures.h"

#define CANVAS_DEPTH 32
#define CANVAS_SAME_SCALE 0.001f

namespace graphics {

	enum class canvas_kind : int32_t {

		SHAPE,
		SPRITE,
		TEXT

	};

	struct canvas_item {

		canvas_kind kind = canvas_kind::SHAPE;
		int32_t first = 0;
		int32_t count = 0;
		int32_t clip [ 4 ] = { 0, 0, 0, 0 };

	};

	struct canvas {

		gpu::device on;
		shape_drawer shapes;
		sprite_drawer sprites;
		glyph_drawer text;
		picture_cache pictures;
		stock::list < canvas_item > items;
		int32_t clips [ CANVAS_DEPTH ] [ 4 ] = { };
		int32_t clip_depth = 0;
		float transforms [ CANVAS_DEPTH ] [ 6 ] = { };
		int32_t transform_depth = 0;
		int32_t width = 0;
		int32_t height = 0;
		float camera [ 16 ] = { };
		stock::text problem;

	};

	bool canvas_start ( canvas& paint, gpu::device on, gpu::format target );

	void canvas_stop ( canvas& paint );

	void canvas_begin ( canvas& paint, int32_t width, int32_t height );

	void canvas_note ( canvas& paint, canvas_kind kind, int32_t first, int32_t count );

	void canvas_place ( const canvas& paint, float x, float y, float& out_x, float& out_y );

	float canvas_scale ( const canvas& paint );

	float canvas_turn ( const canvas& paint );

	void canvas_shape ( canvas& paint, const shape& one );

	void canvas_rectangle ( canvas& paint, float x, float y, float width, float height, const float* color );

	void canvas_rounded ( canvas& paint, float x, float y, float width, float height, float radius, const float* color );

	void canvas_frame ( canvas& paint, float x, float y, float width, float height, float radius, float thickness, const float* color );

	void canvas_circle ( canvas& paint, float x, float y, float radius, const float* color );

	void canvas_line ( canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color );

	void canvas_sprite ( canvas& paint, gpu::texture page, const float* source, float x, float y, float width, float height, const float* tint );

	bool canvas_picture ( canvas& paint, const stock::text& path, float x, float y, float width, float height );

	void canvas_text ( canvas& paint, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color );

	void canvas_clip_push ( canvas& paint, float x, float y, float width, float height );

	void canvas_clip_pop ( canvas& paint );

	void canvas_transform_push ( canvas& paint, const float* affine );

	void canvas_transform_pop ( canvas& paint );

	bool canvas_upload ( canvas& paint, gpu::commands list );

	bool canvas_draw ( canvas& paint, gpu::commands list );

}