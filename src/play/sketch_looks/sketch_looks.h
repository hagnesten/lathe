#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "fonts/file/face/face.h"
#include "graphics/canvas/canvas.h"
#include "play/drawing/drawing.h"
#include "play/sketches/sketches.h"
#include "world/world/world.h"

#define SKETCH_LOOKS_STEPS 32
#define SKETCH_LOOKS_BEHIND 0.22f
#define SKETCH_LOOKS_LINE 1.5f
#define SKETCH_LOOKS_HEAD 10.0f
#define SKETCH_LOOKS_HEAD_FAR 0.02f
#define SKETCH_LOOKS_HEAD_MOST 0.35f
#define SKETCH_LOOKS_TEXT 13.0f
#define SKETCH_LOOKS_SMALL 11.0f
#define SKETCH_LOOKS_EDGE 5.0f
#define SKETCH_LOOKS_ROUND 4.0f
#define SKETCH_LOOKS_GAP 2.0f
#define SKETCH_LOOKS_LIFT 6.0f
#define SKETCH_LOOKS_WIDE 160.0f
#define SKETCH_LOOKS_TALL 44.0f
#define SKETCH_LOOKS_SCREEN 1080.0f

namespace play {

	enum class sketch_part : uint8_t {

		EVERY,
		FLAT,
		SOLID

	};

	struct sketch_sight {

		bool flat = true;
		drawing_frame frame;
		stock::vector3d eye;
		float matrix [ 16 ] = { };
		sketch_part part = sketch_part::EVERY;
		const fonts::face* font = nullptr;
		uint32_t face = 0;
		float scale = 1.0f;

	};

	struct sketch_spot {

		float x = 0.0f;
		float y = 0.0f;
		float top = 0.0f;

	};

	bool sketch_looks_takes ( sketch_part part, const sketch_mark& mark );

	void sketch_looks_color ( const sketches_state& state, const sketch_mark& mark, float* out );

	sketch_part sketch_looks_part ( world::world& in, bool flat );

	void sketch_looks_outline ( const sketch_mark& mark, bool flat, stock::vector3d eye, stock::list < stock::vector3d >& out );

	void sketch_looks_head ( const sketch_mark& mark, stock::vector3d eye, stock::list < stock::vector3d >& out );

	void sketch_looks_solid ( const sketches_state& state, sketch_part part, stock::vector3d eye, graphics::scene_view& out );

	bool sketch_looks_place ( const sketch_sight& sight, stock::vector3d at, float& x, float& y );

	void sketch_looks_draw ( const sketches_state& state, const sketch_sight& sight, graphics::canvas& paint );

	void sketch_looks_flat ( const sketch_sight& sight, const sketch_mark& mark, const float* color, graphics::canvas& paint );

	float sketch_looks_top ( stock::list < sketch_spot >& spots, float x, float y, float height, float gap );

	float sketch_looks_letters ( const sketch_sight& sight, const char* words, int32_t count, float size, float x, float y, const float* color, graphics::canvas* paint, float& height );

	void sketch_looks_words ( const sketch_sight& sight, const sketch_seen& one, const float* color, stock::list < sketch_spot >& spots, graphics::canvas& paint );

	void sketch_looks_graph ( const sketches_state& state, const sketch_sight& sight, const sketch_seen& one, const float* color, stock::list < sketch_spot >& spots, graphics::canvas& paint );

	void sketch_looks_show ( const sketches_state& state, world::world& in, const fonts::face* font, uint32_t face, float width, float height, graphics::canvas& paint );

}