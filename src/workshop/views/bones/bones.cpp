#include "workshop/views/bones/bones.h"
#include "workshop/views/scene/scene.h"
#include "workshop/naming/naming.h"
#include "animation/bones/bones.h"
#include "animation/reaching/reaching.h"
#include "world/links/transforms/transforms.h"
#include "play/drawing/drawing.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"

bool workshop::views_bones_art ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height ) {

	bool skinned = animation::skins_is ( in, one ) && in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d );

	if ( skinned && !views_bones_skin ( made, in, one, paint, x, y, width, height ) )
		views_scene_pictures ( made, in, one, play::drawing_place ( in, one ), paint, x, y, width, height );

	return skinned || animation::bones_is ( in, one );

}

bool workshop::views_bones_entity ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height, bool over ) {

	bool skinned = ( animation::skins_held ( in, one ) || ( ( made.scene.molds.held || made.scene.webs.held ) && animation::skins_is ( in, one ) ) ) && in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d );
	bool bone = animation::bones_is ( in, one );

	if ( !skinned && !bone )
		return false;

	bool chosen = over && made.selected && world::scene_key ( in, one ) == made.selected;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );

	if ( over && !chosen )
		return true;

	if ( skinned ) {

		animation::skin_mesh mesh;

		if ( animation::skins_mesh ( in, one, mesh ) ) {

			views_bones_outline ( made, mesh, paint, x, y, width, height, chosen ? accent : dim, chosen ? 2.0f : 1.0f );

			if ( chosen && !bone ) {

				float sx = 0.0f;
				float sy = 0.0f;
				float right = -1.0e30f;
				float middle = 0.0f;

				for ( int32_t i = 0; i + 1 < mesh.points.count ( ); i += 2 ) {

					views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ i ], mesh.points [ i + 1 ], sx, sy );

					if ( sx > right ) {

						right = sx;
						middle = sy;

					}

				}

				views_scene_tag ( made, paint, naming_title ( in, one ).get ( ), right + made.look.space, middle, x + width );

			}

		}

	}

	if ( bone && chosen ) {

		views_bones_bone ( made, in, one, paint, x, y, width, height, accent, 2.0f );

		float ox = 0.0f;
		float oy = 0.0f;
		float tx = 0.0f;
		float ty = 0.0f;

		views_bones_screen ( made, in, one, x, y, width, height, ox, oy, tx, ty );
		views_scene_tag ( made, paint, naming_title ( in, one ).get ( ), stock::max ( ox, tx ) + made.look.space, ( oy + ty ) * 0.5f, x + width );

	}

	return true;

}

void workshop::views_bones_overlay ( const shell& made, const world::world& in, const stock::list < play::drawing_item >& items, graphics::canvas& paint, float x, float y, float width, float height ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );

	for ( const play::drawing_item& item : items ) {

		world::entity one = item.one;
		animation::reach_goal goal;

		if ( !animation::bones_is ( in, one ) )
			continue;

		if ( animation::reaching_read ( in, one, goal ) ) {

			world::placed_transform aimed = world::transforms_world ( in, goal.target );
			float faint [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], 0.7f };
			float ox = 0.0f;
			float oy = 0.0f;
			float tx = 0.0f;
			float ty = 0.0f;
			float gx = 0.0f;
			float gy = 0.0f;

			views_bones_screen ( made, in, one, x, y, width, height, ox, oy, tx, ty );
			views_scene_to_screen ( made.scene.camera, x, y, width, height, aimed.position.x, aimed.position.y, gx, gy );
			graphics::canvas_line ( paint, tx, ty, gx, gy, 1.0f, faint );

			graphics::shape ring = graphics::shape_circle ( gx, gy, BONES_VIEW_JOINT * 2.0f, faint );

			ring.outline = 1.5f;
			graphics::canvas_shape ( paint, ring );

		}

		views_bones_bone ( made, in, one, paint, x, y, width, height, dim, 1.5f );

	}

}

void workshop::views_bones_screen ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float& ox, float& oy, float& tx, float& ty ) {

	animation::affine_2d place = animation::bones_place ( in, one );
	double tip_x = 0.0;
	double tip_y = 0.0;

	animation::bones_tip ( in, one, tip_x, tip_y );
	views_scene_to_screen ( made.scene.camera, x, y, width, height, place.x, place.y, ox, oy );
	views_scene_to_screen ( made.scene.camera, x, y, width, height, tip_x, tip_y, tx, ty );

}

void workshop::views_bones_bone ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height, const float* color, float thickness ) {

	float ox = 0.0f;
	float oy = 0.0f;
	float tx = 0.0f;
	float ty = 0.0f;

	views_bones_screen ( made, in, one, x, y, width, height, ox, oy, tx, ty );

	float dx = tx - ox;
	float dy = ty - oy;
	float span = stock::sqrt ( dx * dx + dy * dy );
	float faint [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], color [ 3 ] * 0.3f };

	if ( span < 1.0f ) {

		graphics::canvas_circle ( paint, ox, oy, BONES_VIEW_JOINT, color );

		return;

	}

	float side = stock::clamp ( span * 0.12f, BONES_VIEW_WIDTH_LEAST, BONES_VIEW_WIDTH_MOST ) * 0.5f;
	float nx = -dy / span * side;
	float ny = dx / span * side;
	float wide_x = ox + dx * 0.2f;
	float wide_y = oy + dy * 0.2f;
	const float kite [ 4 ] [ 2 ] = { { ox, oy }, { wide_x + nx, wide_y + ny }, { tx, ty }, { wide_x - nx, wide_y - ny } };
	graphics::shape body = graphics::shape_line ( ox + dx * 0.1f, oy + dy * 0.1f, ox + dx * 0.8f, oy + dy * 0.8f, side, graphics::line_cap::ROUND, faint );

	graphics::canvas_shape ( paint, body );

	for ( int32_t c = 0; c < 4; c++ )
		graphics::canvas_line ( paint, kite [ c ] [ 0 ], kite [ c ] [ 1 ], kite [ ( c + 1 ) % 4 ] [ 0 ], kite [ ( c + 1 ) % 4 ] [ 1 ], thickness, color );

	graphics::canvas_circle ( paint, ox, oy, BONES_VIEW_JOINT, color );

}

bool workshop::views_bones_skin ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height ) {

	stock::list < float > points;
	stock::list < float > corners;
	code::module_mesh mesh;

	if ( !play::drawing_skin ( in, one, views_scene_view_frame ( made, x, y, width, height ), points, corners, mesh ) )
		return false;

	return graphics::canvas_game_mesh ( paint, stock::text ( mesh.path ), mesh.points, mesh.corners, mesh.count, mesh.color, mesh.crisp );

}

void workshop::views_bones_outline ( const shell& made, const animation::skin_mesh& mesh, graphics::canvas& paint, float x, float y, float width, float height, const float* color, float thickness ) {

	int32_t across = static_cast < int32_t > ( mesh.columns ) + 1;
	int32_t up = static_cast < int32_t > ( mesh.rows ) + 1;
	stock::list < int32_t > ring;
	stock::list < animation::web_side > sides;

	if ( mesh.own ) {

		animation::web shape;

		shape.corners = mesh.triangles;
		animation::webs_sides ( shape, sides );

	}

	if ( !mesh.own && mesh.points.count ( ) < across * up * 2 )
		return;

	for ( int32_t c = 0; !mesh.own && c < across - 1; c++ )
		ring.push ( c );

	for ( int32_t r = 0; !mesh.own && r < up - 1; r++ )
		ring.push ( r * across + across - 1 );

	for ( int32_t c = across - 1; !mesh.own && c > 0; c-- )
		ring.push ( ( up - 1 ) * across + c );

	for ( int32_t r = up - 1; !mesh.own && r > 0; r-- )
		ring.push ( r * across );

	for ( int32_t i = 0; i < stock::max ( ring.count ( ), sides.count ( ) ); i++ ) {

		int32_t a = mesh.own ? sides [ i ].from : ring [ i ];
		int32_t b = mesh.own ? sides [ i ].to : ring [ ( i + 1 ) % ring.count ( ) ];
		float ax = 0.0f;
		float ay = 0.0f;
		float bx = 0.0f;
		float by = 0.0f;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ a * 2 ], mesh.points [ a * 2 + 1 ], ax, ay );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ b * 2 ], mesh.points [ b * 2 + 1 ], bx, by );
		graphics::canvas_line ( paint, ax, ay, bx, by, thickness, color );

	}

}

bool workshop::views_bones_inside ( const animation::skin_mesh& mesh, double wx, double wy ) {

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		double ax = mesh.points [ mesh.triangles [ t ] * 2 ];
		double ay = mesh.points [ mesh.triangles [ t ] * 2 + 1 ];
		double bx = mesh.points [ mesh.triangles [ t + 1 ] * 2 ];
		double by = mesh.points [ mesh.triangles [ t + 1 ] * 2 + 1 ];
		double cx = mesh.points [ mesh.triangles [ t + 2 ] * 2 ];
		double cy = mesh.points [ mesh.triangles [ t + 2 ] * 2 + 1 ];
		double first = ( bx - ax ) * ( wy - ay ) - ( by - ay ) * ( wx - ax );
		double second = ( cx - bx ) * ( wy - by ) - ( cy - by ) * ( wx - bx );
		double third = ( ax - cx ) * ( wy - cy ) - ( ay - cy ) * ( wx - cx );
		bool low = first < 0.0 || second < 0.0 || third < 0.0;
		bool high = first > 0.0 || second > 0.0 || third > 0.0;

		if ( !( low && high ) )
			return true;

	}

	return false;

}

int32_t workshop::views_bones_hit ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py ) {

	bool bone = animation::bones_is ( in, one );
	bool skinned = animation::skins_is ( in, one ) && in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d );

	if ( !bone && !skinned )
		return -1;

	if ( bone ) {

		float ox = 0.0f;
		float oy = 0.0f;
		float tx = 0.0f;
		float ty = 0.0f;

		views_bones_screen ( made, in, one, x, y, width, height, ox, oy, tx, ty );

		float span = stock::sqrt ( ( tx - ox ) * ( tx - ox ) + ( ty - oy ) * ( ty - oy ) );
		float reach = stock::max ( BONES_VIEW_REACH, stock::clamp ( span * 0.12f, BONES_VIEW_WIDTH_LEAST, BONES_VIEW_WIDTH_MOST ) * 0.5f );

		if ( animation::bones_distance ( px, py, ox, oy, tx, ty ) <= reach )
			return 1;

	}

	animation::skin_mesh mesh;
	double wx = 0.0;
	double wy = 0.0;

	views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );

	return skinned && animation::skins_mesh ( in, one, mesh ) && views_bones_inside ( mesh, wx, wy ) ? 1 : 0;

}

bool workshop::views_bones_turning ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py ) {

	if ( !animation::bones_is ( in, one ) )
		return false;

	float ox = 0.0f;
	float oy = 0.0f;
	float tx = 0.0f;
	float ty = 0.0f;

	views_bones_screen ( made, in, one, x, y, width, height, ox, oy, tx, ty );

	float dx = tx - ox;
	float dy = ty - oy;
	float span = dx * dx + dy * dy;

	if ( !( span > 1.0f ) || views_bones_hit ( made, in, one, x, y, width, height, px, py ) != 1 )
		return false;

	return ( ( px - ox ) * dx + ( py - oy ) * dy ) / span >= BONES_VIEW_TURN_FROM;

}