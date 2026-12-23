#include "workshop/views/reaches/reaches.h"
#include "workshop/pacing/pacing.h"
#include "workshop/views/game/game.h"
#include "workshop/views/scene/scene.h"
#include "play/drawing/drawing.h"
#include "play/camerawork/pursuing/pursuing.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"

void workshop::views_reaches_draw ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height ) {

	lathe::camera_2d lens;
	play::drawing_box part;

	if ( !world::cells_read ( in, one, in.types.camera_2d, lens ) )
		return;

	const float* color = gui::style_color ( made.look, gui::tone::ACCENT );
	const float faint [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], 0.6f };
	float aspect = pacing_shape_aspect ( made.game_shape, made.at ? made.at->game : nullptr, GAME_ASPECT, 1.0f );
	float across = REACHES_VIEW_HEIGHT * aspect;

	if ( play::drawing_part ( lens.view, across, REACHES_VIEW_HEIGHT, part ) )
		across = REACHES_VIEW_HEIGHT * part.width / part.height;

	play::drawing_camera camera = play::drawing_camera_read ( in, one, across, REACHES_VIEW_HEIGHT );
	float grow = static_cast < float > ( made.scene.camera.scale );
	float seen = play::drawing_frame_of ( camera, across, REACHES_VIEW_HEIGHT ).scale;
	float wide = stock::round ( across / seen * grow );
	float tall = stock::round ( REACHES_VIEW_HEIGHT / seen * grow );
	float sx = 0.0f;
	float sy = 0.0f;
	lathe::follow_2d follow;

	views_scene_to_screen ( made.scene.camera, x, y, width, height, camera.x, camera.y, sx, sy );
	graphics::canvas_frame ( paint, stock::round ( sx - wide * 0.5f ), stock::round ( sy - tall * 0.5f ), wide, tall, 0.0f, 1.0f, color );

	if ( !play::pursuing_read ( in, one, follow ) || follow.box.x <= 0.0f || follow.box.y <= 0.0f )
		return;

	views_scene_to_screen ( made.scene.camera, x, y, width, height, camera.x - follow.offset.x, camera.y - follow.offset.y, sx, sy );
	wide = stock::round ( follow.box.x * grow );
	tall = stock::round ( follow.box.y * grow );
	graphics::canvas_frame ( paint, stock::round ( sx - wide * 0.5f ), stock::round ( sy - tall * 0.5f ), wide, tall, 0.0f, 1.0f, faint );

}