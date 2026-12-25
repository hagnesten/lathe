#include "gui/strokes/strokes.h"
#include "gui/widgets/icon/icon.h"
#include "stock/math/scalar/scalar.h"

constinit const gui::stroke gui::strokes_table [ STROKES_COUNT ] = {

	{ glyph::BOX, stroke_kind::FRAME, { 3.0f, 3.0f, 10.0f, 10.0f, 1.0f } },
	{ glyph::ENTITY, stroke_kind::FRAME, { 3.0f, 3.0f, 10.0f, 10.0f, 1.0f } },
	{ glyph::CIRCLE, stroke_kind::FRAME, { 3.0f, 3.0f, 10.0f, 10.0f, 5.0f } },
	{ glyph::SPHERE, stroke_kind::FRAME, { 3.0f, 3.0f, 10.0f, 10.0f, 5.0f } },
	{ glyph::FOLDER, stroke_kind::SOLID, { 1.0f, 3.0f, 6.0f, 3.0f, 1.0f } },
	{ glyph::FOLDER, stroke_kind::SOLID, { 1.0f, 4.5f, 14.0f, 9.5f, 1.0f } },
	{ glyph::PICTURE, stroke_kind::FRAME, { 1.0f, 3.0f, 14.0f, 10.0f, 0.5f } },
	{ glyph::PICTURE, stroke_kind::DOT, { 5.0f, 6.5f, 1.2f } },
	{ glyph::PICTURE, stroke_kind::PATH, { 2.0f, 12.0f, 6.5f, 8.0f, 9.5f, 11.0f, 11.5f, 9.0f, 14.0f, 12.0f }, 5 },
	{ glyph::SOUND, stroke_kind::SOLID, { 2.5f, 6.0f, 3.0f, 4.0f } },
	{ glyph::SOUND, stroke_kind::PATH, { 5.5f, 6.0f, 8.5f, 3.0f, 8.5f, 13.0f, 5.5f, 10.0f }, 4 },
	{ glyph::SOUND, stroke_kind::PATH, { 11.0f, 5.5f, 12.0f, 8.0f, 11.0f, 10.5f }, 3 },
	{ glyph::SOUND, stroke_kind::PATH, { 13.0f, 4.0f, 14.5f, 8.0f, 13.0f, 12.0f }, 3 },
	{ glyph::GAME, stroke_kind::FRAME, { 1.0f, 4.5f, 14.0f, 7.0f, 3.0f } },
	{ glyph::GAME, stroke_kind::PATH, { 3.5f, 8.0f, 6.5f, 8.0f }, 2 },
	{ glyph::GAME, stroke_kind::PATH, { 5.0f, 6.5f, 5.0f, 9.5f }, 2 },
	{ glyph::GAME, stroke_kind::DOT, { 10.5f, 7.0f, 0.9f } },
	{ glyph::GAME, stroke_kind::DOT, { 12.0f, 9.0f, 0.9f } },
	{ glyph::REPLAY, stroke_kind::FRAME, { 2.0f, 2.0f, 12.0f, 12.0f, 6.0f } },
	{ glyph::REPLAY, stroke_kind::PATH, { 6.5f, 5.0f, 11.0f, 8.0f, 6.5f, 11.0f, 6.5f, 5.0f }, 4 },
	{ glyph::PLANE, stroke_kind::PATH, { 1.5f, 11.5f, 5.5f, 4.5f, 14.5f, 4.5f, 10.5f, 11.5f, 1.5f, 11.5f }, 5 },
	{ glyph::CYLINDER, stroke_kind::FRAME, { 2.5f, 1.0f, 11.0f, 4.5f, 2.25f } },
	{ glyph::CYLINDER, stroke_kind::PATH, { 3.0f, 3.25f, 3.0f, 12.5f, 4.75f, 14.5f, 11.25f, 14.5f, 13.0f, 12.5f, 13.0f, 3.25f }, 6 },
	{ glyph::CONE, stroke_kind::PATH, { 2.0f, 12.75f, 8.0f, 0.75f, 14.0f, 12.75f }, 3 },
	{ glyph::CONE, stroke_kind::FRAME, { 1.5f, 10.5f, 13.0f, 4.5f, 2.25f } },
	{ glyph::CAPSULE, stroke_kind::FRAME, { 4.5f, 1.0f, 7.0f, 14.0f, 3.5f } },
	{ glyph::TORUS, stroke_kind::FRAME, { 1.0f, 3.5f, 14.0f, 9.0f, 4.5f } },
	{ glyph::TORUS, stroke_kind::FRAME, { 5.0f, 6.5f, 6.0f, 3.0f, 1.5f } },
	{ glyph::RULER, stroke_kind::FRAME, { 1.0f, 5.0f, 14.0f, 6.0f, 0.5f } },
	{ glyph::RULER, stroke_kind::PATH, { 4.5f, 5.5f, 4.5f, 8.0f }, 2 },
	{ glyph::RULER, stroke_kind::PATH, { 8.0f, 5.5f, 8.0f, 9.0f }, 2 },
	{ glyph::RULER, stroke_kind::PATH, { 11.5f, 5.5f, 11.5f, 8.0f }, 2 },
	{ glyph::AXES, stroke_kind::PATH, { 5.5f, 1.5f, 5.5f, 10.5f, 14.5f, 10.5f }, 3 },
	{ glyph::AXES, stroke_kind::PATH, { 5.5f, 10.5f, 1.5f, 14.5f }, 2 },
	{ glyph::AXES, stroke_kind::PATH, { 3.5f, 3.5f, 5.5f, 1.5f, 7.5f, 3.5f }, 3 },
	{ glyph::AXES, stroke_kind::PATH, { 12.5f, 8.5f, 14.5f, 10.5f, 12.5f, 12.5f }, 3 },
	{ glyph::MAGNET, stroke_kind::PATH, { 2.5f, 2.5f, 2.5f, 8.5f, 4.25f, 12.0f, 8.0f, 13.5f, 11.75f, 12.0f, 13.5f, 8.5f, 13.5f, 2.5f }, 7 },
	{ glyph::MAGNET, stroke_kind::PATH, { 6.0f, 2.5f, 6.0f, 8.5f, 6.75f, 9.75f, 8.0f, 10.25f, 9.25f, 9.75f, 10.0f, 8.5f, 10.0f, 2.5f }, 7 },
	{ glyph::MAGNET, stroke_kind::PATH, { 2.5f, 2.5f, 6.0f, 2.5f }, 2 },
	{ glyph::MAGNET, stroke_kind::PATH, { 10.0f, 2.5f, 13.5f, 2.5f }, 2 },
	{ glyph::MAGNET, stroke_kind::PATH, { 2.5f, 5.5f, 6.0f, 5.5f }, 2 },
	{ glyph::MAGNET, stroke_kind::PATH, { 10.0f, 5.5f, 13.5f, 5.5f }, 2 },
	{ glyph::SIDES, stroke_kind::FRAME, { 3.0f, 3.0f, 10.0f, 10.0f, 0.5f } },
	{ glyph::SIDES, stroke_kind::SOLID, { 1.5f, 6.5f, 3.0f, 3.0f } },
	{ glyph::SIDES, stroke_kind::SOLID, { 11.5f, 6.5f, 3.0f, 3.0f } },
	{ glyph::SIDES, stroke_kind::SOLID, { 6.5f, 1.5f, 3.0f, 3.0f } },
	{ glyph::SIDES, stroke_kind::SOLID, { 6.5f, 11.5f, 3.0f, 3.0f } },
	{ glyph::TAKE, stroke_kind::PATH, { 2.0f, 5.5f, 2.0f, 2.0f, 5.5f, 2.0f }, 3 },
	{ glyph::TAKE, stroke_kind::PATH, { 10.5f, 2.0f, 14.0f, 2.0f, 14.0f, 5.5f }, 3 },
	{ glyph::TAKE, stroke_kind::PATH, { 14.0f, 10.5f, 14.0f, 14.0f, 10.5f, 14.0f }, 3 },
	{ glyph::TAKE, stroke_kind::PATH, { 5.5f, 14.0f, 2.0f, 14.0f, 2.0f, 10.5f }, 3 },
	{ glyph::TAKE, stroke_kind::SOLID, { 5.5f, 5.5f, 5.0f, 5.0f } },
	{ glyph::SCATTER, stroke_kind::SOLID, { 2.0f, 2.5f, 4.0f, 4.0f } },
	{ glyph::SCATTER, stroke_kind::SOLID, { 9.5f, 1.5f, 4.0f, 4.0f } },
	{ glyph::SCATTER, stroke_kind::SOLID, { 5.5f, 9.5f, 4.0f, 4.0f } },
	{ glyph::SCATTER, stroke_kind::SOLID, { 11.5f, 8.5f, 3.0f, 3.0f } },
	{ glyph::COLUMNS, stroke_kind::FRAME, { 1.5f, 2.5f, 13.0f, 11.0f, 1.0f } },
	{ glyph::COLUMNS, stroke_kind::PATH, { 6.0f, 2.5f, 6.0f, 13.5f }, 2 },
	{ glyph::COLUMNS, stroke_kind::PATH, { 10.0f, 2.5f, 10.0f, 13.5f }, 2 },
	{ glyph::TREE, stroke_kind::PATH, { 8.0f, 1.5f, 13.0f, 11.5f, 3.0f, 11.5f, 8.0f, 1.5f }, 4 },
	{ glyph::TREE, stroke_kind::PATH, { 8.0f, 11.5f, 8.0f, 14.5f }, 2 },
	{ glyph::BRUSH, stroke_kind::PATH, { 11.5f, 1.5f, 14.5f, 4.5f, 6.0f, 13.0f, 1.5f, 14.5f, 3.0f, 10.0f, 11.5f, 1.5f }, 6 },
	{ glyph::BRUSH, stroke_kind::PATH, { 9.5f, 3.5f, 12.5f, 6.5f }, 2 },
	{ glyph::ERASER, stroke_kind::PATH, { 9.5f, 2.0f, 14.5f, 7.0f, 7.5f, 14.0f, 2.5f, 9.0f, 9.5f, 2.0f }, 5 },
	{ glyph::ERASER, stroke_kind::PATH, { 5.5f, 6.0f, 10.5f, 11.0f }, 2 },
	{ glyph::ERASER, stroke_kind::PATH, { 7.5f, 14.5f, 14.5f, 14.5f }, 2 },
	{ glyph::BUCKET, stroke_kind::PATH, { 1.25f, 7.75f, 6.75f, 2.25f, 12.25f, 7.75f, 6.75f, 13.25f, 1.25f, 7.75f, 12.25f, 7.75f }, 6 },
	{ glyph::BUCKET, stroke_kind::DOT, { 13.25f, 12.25f, 1.4f } },
	{ glyph::PIN, stroke_kind::FRAME, { 5.0f, 1.5f, 6.0f, 5.5f, 1.0f } },
	{ glyph::PIN, stroke_kind::PATH, { 5.0f, 7.0f, 3.0f, 8.5f, 13.0f, 8.5f, 11.0f, 7.0f }, 4 },
	{ glyph::PIN, stroke_kind::PATH, { 8.0f, 8.5f, 8.0f, 14.5f }, 2 },
	{ glyph::ERROR, stroke_kind::FRAME, { 1.5f, 1.5f, 13.0f, 13.0f, 6.5f } },
	{ glyph::ERROR, stroke_kind::PATH, { 5.5f, 5.5f, 10.5f, 10.5f }, 2 },
	{ glyph::ERROR, stroke_kind::PATH, { 10.5f, 5.5f, 5.5f, 10.5f }, 2 },
	{ glyph::INFO, stroke_kind::FRAME, { 1.5f, 1.5f, 13.0f, 13.0f, 6.5f } },
	{ glyph::INFO, stroke_kind::PATH, { 8.0f, 7.0f, 8.0f, 11.5f }, 2 },
	{ glyph::INFO, stroke_kind::DOT, { 8.0f, 4.8f, 0.9f } },
	{ glyph::BRANCH, stroke_kind::FRAME, { 2.7f, 1.2f, 3.6f, 3.6f, 1.8f } },
	{ glyph::BRANCH, stroke_kind::FRAME, { 2.7f, 11.2f, 3.6f, 3.6f, 1.8f } },
	{ glyph::BRANCH, stroke_kind::FRAME, { 9.7f, 3.2f, 3.6f, 3.6f, 1.8f } },
	{ glyph::BRANCH, stroke_kind::PATH, { 4.5f, 4.8f, 4.5f, 11.2f, 11.5f, 8.0f, 11.5f, 6.8f }, 4 },
	{ glyph::EYE, stroke_kind::PATH, { 1.0f, 8.0f, 2.6f, 5.6f, 5.0f, 4.0f, 8.0f, 3.5f, 11.0f, 4.0f, 13.4f, 5.6f, 15.0f, 8.0f }, 7 },
	{ glyph::EYE, stroke_kind::PATH, { 1.0f, 8.0f, 2.6f, 10.4f, 5.0f, 12.0f, 8.0f, 12.5f, 11.0f, 12.0f, 13.4f, 10.4f, 15.0f, 8.0f }, 7 },
	{ glyph::EYE, stroke_kind::FRAME, { 5.75f, 5.75f, 4.5f, 4.5f, 2.25f } },
	{ glyph::HIDDEN, stroke_kind::PATH, { 1.0f, 8.0f, 2.6f, 5.6f, 5.0f, 4.0f, 8.0f, 3.5f, 11.0f, 4.0f, 13.4f, 5.6f, 15.0f, 8.0f }, 7 },
	{ glyph::HIDDEN, stroke_kind::PATH, { 1.0f, 8.0f, 2.6f, 10.4f, 5.0f, 12.0f, 8.0f, 12.5f, 11.0f, 12.0f, 13.4f, 10.4f, 15.0f, 8.0f }, 7 },
	{ glyph::HIDDEN, stroke_kind::FRAME, { 5.75f, 5.75f, 4.5f, 4.5f, 2.25f } },
	{ glyph::HIDDEN, stroke_kind::PATH, { 2.0f, 14.0f, 14.0f, 2.0f }, 2 },
	{ glyph::LOCK, stroke_kind::FRAME, { 3.0f, 7.0f, 10.0f, 7.5f, 1.0f } },
	{ glyph::LOCK, stroke_kind::PATH, { 5.0f, 7.0f, 5.0f, 4.5f, 6.5f, 2.0f, 9.5f, 2.0f, 11.0f, 4.5f, 11.0f, 7.0f }, 6 },
	{ glyph::LOCK, stroke_kind::PATH, { 8.0f, 9.75f, 8.0f, 11.75f }, 2 },
	{ glyph::LINK, stroke_kind::FRAME, { 0.5f, 5.0f, 7.0f, 6.0f, 3.0f } },
	{ glyph::LINK, stroke_kind::FRAME, { 8.5f, 5.0f, 7.0f, 6.0f, 3.0f } },
	{ glyph::LINK, stroke_kind::PATH, { 5.0f, 8.0f, 11.0f, 8.0f }, 2 },
	{ glyph::DROPPER, stroke_kind::PATH, { 9.0f, 4.5f, 2.75f, 10.75f, 2.0f, 14.0f, 5.25f, 13.25f, 11.5f, 7.0f }, 5 },
	{ glyph::DROPPER, stroke_kind::PATH, { 7.5f, 3.0f, 13.0f, 8.5f }, 2 },
	{ glyph::DROPPER, stroke_kind::PATH, { 9.75f, 5.25f, 12.0f, 2.25f, 13.75f, 4.0f, 10.75f, 6.25f }, 4 },
	{ glyph::WHEELS, stroke_kind::FRAME, { 4.0f, 1.5f, 8.0f, 8.0f, 4.0f } },
	{ glyph::WHEELS, stroke_kind::FRAME, { 1.0f, 6.5f, 8.0f, 8.0f, 4.0f } },
	{ glyph::WHEELS, stroke_kind::FRAME, { 7.0f, 6.5f, 8.0f, 8.0f, 4.0f } },
	{ glyph::LAYERS, stroke_kind::PATH, { 1.5f, 5.0f, 8.0f, 1.5f, 14.5f, 5.0f, 8.0f, 8.5f, 1.5f, 5.0f }, 5 },
	{ glyph::LAYERS, stroke_kind::PATH, { 1.5f, 8.0f, 8.0f, 11.5f, 14.5f, 8.0f }, 3 },
	{ glyph::LAYERS, stroke_kind::PATH, { 1.5f, 11.0f, 8.0f, 14.5f, 14.5f, 11.0f }, 3 },
	{ glyph::CHART, stroke_kind::PATH, { 1.5f, 14.5f, 14.5f, 14.5f }, 2 },
	{ glyph::CHART, stroke_kind::FRAME, { 2.5f, 8.5f, 2.5f, 4.0f, 0.5f } },
	{ glyph::CHART, stroke_kind::FRAME, { 6.75f, 2.0f, 2.5f, 10.5f, 0.5f } },
	{ glyph::CHART, stroke_kind::FRAME, { 11.0f, 5.5f, 2.5f, 7.0f, 0.5f } },
	{ glyph::HEADER, stroke_kind::PATH, { 3.0f, 1.5f, 9.5f, 1.5f, 13.0f, 5.0f, 13.0f, 14.5f, 3.0f, 14.5f, 3.0f, 1.5f }, 6 },
	{ glyph::HEADER, stroke_kind::PATH, { 6.0f, 6.0f, 6.0f, 12.5f }, 2 },
	{ glyph::HEADER, stroke_kind::PATH, { 6.0f, 9.5f, 7.5f, 8.5f, 9.5f, 8.5f, 10.0f, 9.5f, 10.0f, 12.5f }, 5 },
	{ glyph::SHADER, stroke_kind::PATH, { 3.0f, 1.5f, 9.5f, 1.5f, 13.0f, 5.0f, 13.0f, 14.5f, 3.0f, 14.5f, 3.0f, 1.5f }, 6 },
	{ glyph::SHADER, stroke_kind::PATH, { 8.0f, 6.5f, 11.0f, 9.5f, 8.0f, 12.5f, 5.0f, 9.5f, 8.0f, 6.5f }, 5 },
	{ glyph::TEXT_FILE, stroke_kind::PATH, { 3.0f, 1.5f, 9.5f, 1.5f, 13.0f, 5.0f, 13.0f, 14.5f, 3.0f, 14.5f, 3.0f, 1.5f }, 6 },
	{ glyph::TEXT_FILE, stroke_kind::PATH, { 5.0f, 7.0f, 11.0f, 7.0f }, 2 },
	{ glyph::TEXT_FILE, stroke_kind::PATH, { 5.0f, 9.5f, 11.0f, 9.5f }, 2 },
	{ glyph::TEXT_FILE, stroke_kind::PATH, { 5.0f, 12.0f, 11.0f, 12.0f }, 2 },
	{ glyph::FILE, stroke_kind::FRAME, { 3.0f, 1.0f, 10.0f, 14.0f, 0.5f } },
	{ glyph::SCENE, stroke_kind::FRAME, { 3.0f, 1.0f, 10.0f, 14.0f, 0.5f } },
	{ glyph::SCENE, stroke_kind::DOT, { 6.5f, 6.5f, 1.5f } },
	{ glyph::SCENE, stroke_kind::SOLID, { 7.5f, 9.0f, 3.0f, 3.0f } },
	{ glyph::CODE, stroke_kind::FRAME, { 3.0f, 1.0f, 10.0f, 14.0f, 0.5f } },
	{ glyph::CODE, stroke_kind::PATH, { 7.0f, 6.0f, 5.5f, 8.0f, 7.0f, 10.0f }, 3 },
	{ glyph::CODE, stroke_kind::PATH, { 9.0f, 6.0f, 10.5f, 8.0f, 9.0f, 10.0f }, 3 },
	{ glyph::LIST, stroke_kind::FRAME, { 3.0f, 1.0f, 10.0f, 14.0f, 0.5f } },
	{ glyph::LIST, stroke_kind::PATH, { 5.0f, 5.5f, 11.0f, 5.5f }, 2 },
	{ glyph::LIST, stroke_kind::PATH, { 5.0f, 8.0f, 11.0f, 8.0f }, 2 },
	{ glyph::LIST, stroke_kind::PATH, { 5.0f, 10.5f, 11.0f, 10.5f }, 2 },
	{ glyph::CURVE, stroke_kind::PATH, { 2.5f, 13.0f, 5.0f, 12.5f, 6.75f, 10.75f, 8.0f, 8.0f, 9.25f, 5.25f, 11.0f, 3.5f, 13.5f, 3.0f }, 7 },
	{ glyph::CURVE, stroke_kind::DOT, { 2.5f, 13.0f, 1.75f } },
	{ glyph::CURVE, stroke_kind::DOT, { 13.5f, 3.0f, 1.75f } },
	{ glyph::GLOBE, stroke_kind::FRAME, { 1.5f, 1.5f, 13.0f, 13.0f, 6.5f } },
	{ glyph::GLOBE, stroke_kind::FRAME, { 5.0f, 1.5f, 6.0f, 13.0f, 3.0f } },
	{ glyph::GLOBE, stroke_kind::PATH, { 1.5f, 8.0f, 14.5f, 8.0f }, 2 }

};

void gui::strokes_draw ( glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint ) {

	float u = size / STROKES_GRID;
	float line = stock::max ( 1.0f, ICON_LINE * u * 0.75f );

	for ( const stroke& one : strokes_table ) {

		if ( one.shape != shape )
			continue;

		const float* at = one.at;
		float left = x + at [ 0 ] * u;
		float top = y + at [ 1 ] * u;

		if ( one.kind == stroke_kind::FRAME )
			graphics::canvas_frame ( paint, left, top, at [ 2 ] * u, at [ 3 ] * u, at [ 4 ] * u, line, ink );
		else if ( one.kind == stroke_kind::SOLID )
			graphics::canvas_rounded ( paint, left, top, at [ 2 ] * u, at [ 3 ] * u, at [ 4 ] * u, ink );
		else if ( one.kind == stroke_kind::DOT )
			graphics::canvas_circle ( paint, left, top, at [ 2 ] * u, ink );

		for ( int32_t i = 1; i < one.points; i++ )
			graphics::canvas_line ( paint, x + at [ i * 2 - 2 ] * u, y + at [ i * 2 - 1 ] * u, x + at [ i * 2 ] * u, y + at [ i * 2 + 1 ] * u, line, ink );

	}

}