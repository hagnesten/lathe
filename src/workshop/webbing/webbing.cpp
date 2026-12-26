#include "workshop/webbing/webbing.h"
#include "workshop/webmaking/webmaking.h"
#include "workshop/browsing/browsing.h"
#include "workshop/contouring/contouring.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/rigging/rigging.h"
#include "animation/affine/affine.h"
#include "animation/weights/weights.h"
#include "play/cels/playing/playing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"
#include "world/types/types.h"

void workshop::webbing_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row sprite = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the sprite_2d, as @id; the selected one when left out" };
	const argument_row point = { .name = "point", .kind = argument_kind::WHOLE, .tip = "The point's number, as skin_points lists it", .required = true, .least = 0.0, .most = WEBS_POINTS_MOST };
	const action_row rows [ ] = {
		{
			.name = "skin_outline",
			.title = "Outline mesh",
			.description = "Draws a sprite's mesh around what its picture shows, so nothing empty is drawn and it bends where the picture is. Every part of the picture gets a shape of its own, with points inside for bending. The sprite's bones, weights and shapes are kept. It is one step.",
			.menu = "Component/Character/Outline mesh",
			.keywords = "skin mesh outline trace sprite points triangles polygon deform",
			.needs = editing,
			.run = webbing_outline,
			.arguments = {
				sprite,
				{ .name = "tolerance", .kind = argument_kind::NUMBER, .tip = "How far the mesh may stray from the picture's edge, in pixels; more makes fewer points", .fallback = "2", .least = 0.25, .most = 64.0 },
				{ .name = "margin", .kind = argument_kind::WHOLE, .tip = "How much room it leaves around the picture, in pixels", .fallback = "1", .least = 0.0, .most = 64.0 },
				{ .name = "spacing", .kind = argument_kind::NUMBER, .tip = "How far apart its points are, in pixels; an eighth of the picture's longer side when left out", .least = 2.0, .most = 4096.0 }
			}
		},
		{
			.name = "skin_edit",
			.title = "Edit mesh",
			.description = "Shows the points of the selected sprite's mesh in the 2D scene view, to be changed by hand, or puts them away. Dragging a point moves it, clicking elsewhere adds one, and Alt and a click takes one away. Points can be changed while the sprite is posed.",
			.menu = "Edit/Brushes/Edit mesh",
			.keywords = "skin mesh points edit vertices triangles sprite shape hand",
			.needs = ACTION_NEEDS_WINDOW | editing,
			.run = webbing_edit,
			.arguments = {
				{ .name = "shown", .kind = argument_kind::CHOICE, .tip = "Whether the points are shown; the other way around when left out", .choices = "on off" }
			}
		},
		{
			.name = "skin_points",
			.title = "List mesh points",
			.description = "Lists the points of a sprite's mesh, one on a line: its number, then where it is drawn now across and up in the world.",
			.keywords = "skin mesh points list vertices",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = webbing_points,
			.arguments = { sprite }
		},
		{
			.name = "skin_point_add",
			.title = "Add mesh point",
			.description = "Adds a point to a sprite's mesh where it is drawn now: inside the mesh it divides a triangle, beside it the nearest side grows out to it. A grid becomes a mesh of the sprite's own. It is one step.",
			.keywords = "skin mesh point add vertex",
			.needs = editing,
			.run = webbing_point_add,
			.arguments = {
				sprite,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across in the world, in units", .required = true },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up in the world, in units", .required = true }
			}
		},
		{
			.name = "skin_point_move",
			.title = "Move mesh point",
			.description = "Moves a point of a sprite's mesh over its picture to where the pointer would drag it. It stops where a triangle would turn over. It is one step.",
			.keywords = "skin mesh point move vertex",
			.needs = editing,
			.run = webbing_point_move,
			.arguments = {
				sprite,
				point,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across in the world, in units", .required = true },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up in the world, in units", .required = true }
			}
		},
		{
			.name = "skin_point_remove",
			.title = "Remove mesh point",
			.description = "Takes a point out of a sprite's mesh and closes the triangles over it. A corner of the mesh is cut off. It is one step.",
			.keywords = "skin mesh point remove delete vertex",
			.needs = editing,
			.run = webbing_point_remove,
			.arguments = { sprite, point }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::webbing_read ( const world::world& in, world::entity one, webbing_work& out, stock::text& why ) {

	animation::web mesh;

	if ( !animation::skins_read ( in, one, out.skin, why ) )
		return false;

	out.shaped = animation::molds_is ( in, one );

	if ( out.shaped && !animation::molds_read ( in, one, out.shapes, why ) )
		return false;

	animation::skins_web ( in, one, out.skin, mesh );

	if ( mesh.points.count ( ) > WEBS_POINTS_MOST ) {

		why = stock::writer ( ).add ( "a grid of " ).number ( mesh.points.count ( ) ).add ( " points is too fine to change by hand; outline it first" ).take ( );

		return false;

	}

	out.skin.mesh = mesh;
	out.skin.own = true;
	animation::molds_fit ( out.shapes, out.skin );

	return true;

}

bool workshop::webbing_store ( world::world& in, world::entity one, const webbing_work& work, stock::text& why ) {

	if ( !animation::webs_sound ( work.skin.mesh, why ) )
		return false;

	if ( animation::skins_mesh_write ( in, one, work.skin.mesh, work.skin.vertices ) && ( !work.shaped || animation::molds_write ( in, one, work.shapes ) ) )
		return true;

	why = stock::text ( "the mesh could not be stored" );

	return false;

}

void workshop::webbing_capture ( const world::world& in, world::entity one, webbing_before& out ) {

	out.skin = journal_capture ( in, one, in.types.skin_2d );
	out.shapes = animation::molds_is ( in, one ) ? journal_capture ( in, one, in.types.morph_2d ) : stock::text ( );

}

bool workshop::webbing_record ( document& doc, uint64_t id, const webbing_before& before, const char* title ) {

	const world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, id );
	bool changed = journal_capture ( in, one, in.types.skin_2d ) != before.skin;

	if ( changed )
		journal_record ( doc, id, in.types.skin_2d, before.skin, title );

	if ( changed && !before.shapes.empty ( ) && journal_capture ( in, one, in.types.morph_2d ) != before.shapes )
		journal_record ( doc, id, in.types.morph_2d, before.shapes, title );

	return changed;

}

bool workshop::webbing_ready ( document& doc, uint64_t id, stock::text& why ) {

	const world::world& in = *doc.in;
	world::entity one = id ? journal_entity ( doc, id ) : world::entity ( );

	if ( !one.valid ( ) || in.types.sprite_2d < 0 || !world::world_has ( in, one, in.types.sprite_2d ) ) {

		why = stock::text ( "pick an entity with a sprite_2d" );

		return false;

	}

	if ( animation::skins_is ( in, one ) || journal_add ( doc, id, "skin_2d" ) )
		return true;

	why = doc.problem;

	return false;

}

bool workshop::webbing_place ( const world::world& in, world::entity one, const animation::skin_data& skin, double x, double y, stock::vector2& out ) {

	animation::skin_mesh shown;
	animation::web drawn;
	animation::web_share share;
	stock::list < animation::web_side > sides;
	float size [ 2 ] = { };
	float pivot [ 2 ] = { };
	double turned = 0.0;

	if ( !animation::skins_mesh ( in, one, shown ) )
		return false;

	drawn.corners = shown.triangles;

	for ( int32_t i = 0; i + 1 < shown.points.count ( ); i += 2 )
		drawn.points.push ( { static_cast < float > ( shown.points [ i ] - x ), static_cast < float > ( shown.points [ i + 1 ] - y ) } );

	for ( int32_t t = 0; t + 2 < drawn.corners.count ( ); t += 3 )
		turned += animation::webs_turn ( drawn.points [ drawn.corners [ t ] ], drawn.points [ drawn.corners [ t + 1 ] ], drawn.points [ drawn.corners [ t + 2 ] ] );

	for ( int32_t t = 0; turned < 0.0 && t + 2 < drawn.corners.count ( ); t += 3 )
		stock::swap ( drawn.corners [ t + 1 ], drawn.corners [ t + 2 ] );

	bool inside = animation::webs_find ( drawn, { 0.0f, 0.0f }, share ) >= 0;

	if ( !inside ) {

		animation::webs_sides ( drawn, sides );
		animation::webs_carry ( drawn, sides, { 0.0f, 0.0f }, share );

	}

	stock::vector2 near;

	out = stock::vector2 ( );

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t from = share.from [ k ];

		out = out + stock::vector2 { shown.corners [ from * 2 ], shown.corners [ from * 2 + 1 ] } * share.part [ k ];
		near = near + drawn.points [ from ] * share.part [ k ];

	}

	if ( inside )
		return true;

	animation::affine_2d back;
	float across = 0.0f;
	float up = 0.0f;

	animation::skins_sprite ( in, one, size, pivot );

	if ( size [ 0 ] == 0.0f || size [ 1 ] == 0.0f || !animation::affine_invert ( animation::skins_lean ( in, one, skin, share.from [ share.part [ 1 ] > 0.5f ? 1 : 0 ] ), back ) )
		return false;

	animation::affine_relative ( back, -near.x, -near.y, across, up );
	out = out + stock::vector2 { across / size [ 0 ], up / size [ 1 ] };

	return true;

}

bool workshop::webbing_shift ( const world::world& in, world::entity one, const animation::skin_data& skin, int32_t which, double across, double up, stock::vector2& out ) {

	animation::affine_2d back;
	float size [ 2 ] = { };
	float pivot [ 2 ] = { };
	float right = 0.0f;
	float high = 0.0f;

	animation::skins_sprite ( in, one, size, pivot );

	if ( size [ 0 ] == 0.0f || size [ 1 ] == 0.0f || !animation::affine_invert ( animation::skins_lean ( in, one, skin, which ), back ) )
		return false;

	animation::affine_relative ( back, static_cast < float > ( across ), static_cast < float > ( up ), right, high );
	out = { stock::clamp ( skin.mesh.points [ which ].x + right / size [ 0 ], 0.0f, 1.0f ), stock::clamp ( skin.mesh.points [ which ].y + high / size [ 1 ], 0.0f, 1.0f ) };

	return true;

}

bool workshop::webbing_add ( webbing_work& work, stock::vector2 at, stock::text& why ) {

	animation::web_share share;
	animation::skin_vertex leaning;

	if ( !animation::webs_add ( work.skin.mesh, at, share, why ) )
		return false;

	if ( work.skin.weighted ) {

		animation::weights_mix ( work.skin.vertices, share, leaning );
		work.skin.vertices.push ( leaning );

	}

	for ( animation::mold_shape& shape : work.shapes.shapes ) {

		for ( int32_t c = 0; c < 2; c++ ) {

			float moved = 0.0f;

			for ( int32_t k = 0; k < 3; k++ )
				moved += shape.moves [ share.from [ k ] * 2 + c ] * share.part [ k ];

			shape.moves.push ( moved );

		}

	}

	work.shapes.rows = static_cast < uint32_t > ( work.skin.mesh.points.count ( ) );

	return true;

}

bool workshop::webbing_remove ( webbing_work& work, int32_t which, stock::text& why ) {

	stock::list < int32_t > kept;

	if ( !animation::webs_remove ( work.skin.mesh, which, kept, why ) )
		return false;

	if ( work.skin.weighted ) {

		stock::list < animation::skin_vertex > left;

		for ( int32_t from : kept )
			left.push ( work.skin.vertices [ from ] );

		work.skin.vertices = stock::move ( left );

	}

	for ( animation::mold_shape& shape : work.shapes.shapes ) {

		stock::list < float > left;

		for ( int32_t from : kept ) {

			left.push ( shape.moves [ from * 2 ] );
			left.push ( shape.moves [ from * 2 + 1 ] );

		}

		shape.moves = stock::move ( left );

	}

	work.shapes.rows = static_cast < uint32_t > ( work.skin.mesh.points.count ( ) );

	return true;

}

void workshop::webbing_swap ( webbing_work& work, const animation::web& mesh ) {

	animation::web before = work.skin.mesh;
	stock::list < animation::web_side > sides;
	stock::list < animation::skin_vertex > leaning;

	animation::webs_sides ( before, sides );

	for ( int32_t i = 0; work.skin.weighted && i < mesh.points.count ( ); i++ ) {

		animation::web_share share;

		animation::webs_carry ( before, sides, mesh.points [ i ], share );
		animation::weights_mix ( work.skin.vertices, share, leaning.emplace ( ) );

	}

	work.skin.vertices = stock::move ( leaning );
	work.skin.mesh = mesh;
	work.skin.own = true;
	animation::molds_carry ( work.shapes, before, work.skin );

}

bool workshop::webbing_picture ( const world::world& in, world::entity one, const stock::text& root, image::picture& out, image::silhouette_window& window ) {

	lathe::sprite_2d sprite;

	if ( !world::cells_read ( in, one, in.types.sprite_2d, sprite ) || !contouring_load ( root, world::cells_text ( in, sprite.picture ), out ) )
		return false;

	uint32_t columns = stock::clamp < uint32_t > ( sprite.columns, 1u, TYPES_SPRITE_SHEET_MOST );
	uint32_t rows = stock::clamp < uint32_t > ( sprite.rows, 1u, TYPES_SPRITE_SHEET_MOST );
	uint32_t frame = sprite.frame % ( columns * rows );
	float part [ 4 ] = { static_cast < float > ( frame % columns ) / static_cast < float > ( columns ), static_cast < float > ( frame / columns ) / static_cast < float > ( rows ), 1.0f / static_cast < float > ( columns ), 1.0f / static_cast < float > ( rows ) };

	play::cel_window ( in, one, part );
	window.x = stock::clamp ( static_cast < int32_t > ( stock::round ( part [ 0 ] * static_cast < float > ( out.width ) ) ), 0, out.width );
	window.y = stock::clamp ( static_cast < int32_t > ( stock::round ( part [ 1 ] * static_cast < float > ( out.height ) ) ), 0, out.height );
	window.width = stock::min ( static_cast < int32_t > ( stock::round ( part [ 2 ] * static_cast < float > ( out.width ) ) ), out.width - window.x );
	window.height = stock::min ( static_cast < int32_t > ( stock::round ( part [ 3 ] * static_cast < float > ( out.height ) ) ), out.height - window.y );

	return window.width > 0 && window.height > 0;

}

bool workshop::webbing_begin ( action_context& at, const action_values& given, uint64_t& id, world::entity& one, webbing_work& work, webbing_before& before, action_result& out ) {

	const char* named = given.get ( "id" );

	id = named && named [ 0 ] ? actions_id ( named ) : at.selection.empty ( ) ? 0 : at.selection [ 0 ];

	if ( !webbing_ready ( *at.doc, id, out.message ) )
		return false;

	one = journal_entity ( *at.doc, id );
	webbing_capture ( *at.doc->in, one, before );

	return webbing_read ( *at.doc->in, one, work, out.message );

}

bool workshop::webbing_finish ( action_context& at, uint64_t id, const webbing_work& work, const webbing_before& before, const char* title, action_result& out ) {

	world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );

	if ( !webbing_store ( in, one, work, out.message ) )
		return false;

	webbing_record ( *at.doc, id, before, title );

	return true;

}

bool workshop::webbing_outline ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	webbing_work work;
	webbing_before before;
	webmaking_wish wish;
	image::picture pixels;
	image::silhouette_window window;
	lathe::sprite_2d sprite;
	animation::web made;
	const char* named = given.get ( "id" );
	world::world& in = *at.doc->in;

	id = named && named [ 0 ] ? actions_id ( named ) : at.selection.empty ( ) ? 0 : at.selection [ 0 ];

	if ( !webbing_ready ( *at.doc, id, out.message ) )
		return false;

	one = journal_entity ( *at.doc, id );
	webbing_capture ( in, one, before );

	if ( !animation::skins_read ( in, one, work.skin, out.message ) )
		return false;

	work.shaped = animation::molds_is ( in, one );

	if ( work.shaped && !animation::molds_read ( in, one, work.shapes, out.message ) )
		return false;

	if ( !webbing_picture ( in, one, browsing_root ( *at.game ), pixels, window ) ) {

		out.message = stock::text ( "the sprite's picture cannot be read" );

		return false;

	}

	animation::skins_web ( in, one, work.skin, work.skin.mesh );
	world::cells_read ( in, one, in.types.sprite_2d, sprite );
	wish.tolerance = static_cast < float > ( rigging_number ( given, "tolerance", 2.0 ) );
	wish.margin = static_cast < int32_t > ( rigging_number ( given, "margin", 1.0 ) );
	wish.spacing = static_cast < float > ( rigging_number ( given, "spacing", 0.0 ) );
	wish.stretch = static_cast < float > ( window.width ) / static_cast < float > ( window.height );

	if ( !webmaking_outline ( pixels, window, wish, made, out.message ) )
		return false;

	for ( stock::vector2& point : made.points )
		point = { sprite.flip_x ? 1.0f - point.x : point.x, sprite.flip_y ? 1.0f - point.y : point.y };

	for ( int32_t t = 0; sprite.flip_x != sprite.flip_y && t + 2 < made.corners.count ( ); t += 3 )
		stock::swap ( made.corners [ t + 1 ], made.corners [ t + 2 ] );

	webbing_swap ( work, made );

	if ( !webbing_finish ( at, id, work, before, "Outline mesh", out ) )
		return false;

	out.message = stock::writer ( ).add ( "outlined " ).add ( naming_title ( in, one ) ).add ( " with " ).number ( made.points.count ( ) ).add ( " points and " ).number ( made.corners.count ( ) / 3 ).add ( " triangles" ).take ( );

	return true;

}

bool workshop::webbing_point_add ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	webbing_work work;
	webbing_before before;
	stock::vector2 place;

	if ( !webbing_begin ( at, given, id, one, work, before, out ) )
		return false;

	if ( !webbing_place ( *at.doc->in, one, work.skin, rigging_number ( given, "x", 0.0 ), rigging_number ( given, "y", 0.0 ), place ) ) {

		out.message = stock::text ( "the mesh is folded flat there" );

		return false;

	}

	if ( !webbing_add ( work, place, out.message ) || !webbing_finish ( at, id, work, before, "Add mesh point", out ) )
		return false;

	out.value = stock::writer ( ).number ( work.skin.mesh.points.count ( ) - 1 ).take ( );
	out.message = stock::writer ( ).add ( "added point " ).add ( out.value ).add ( " to the mesh of " ).add ( naming_title ( *at.doc->in, one ) ).take ( );

	return true;

}

bool workshop::webbing_point_move ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	webbing_work work;
	webbing_before before;
	animation::skin_mesh shown;
	stock::vector2 place;
	int32_t which = static_cast < int32_t > ( rigging_number ( given, "point", 0.0 ) );

	if ( !webbing_begin ( at, given, id, one, work, before, out ) )
		return false;

	const world::world& in = *at.doc->in;

	if ( which >= work.skin.mesh.points.count ( ) || !animation::skins_mesh ( in, one, shown ) ) {

		out.message = stock::writer ( ).add ( "the mesh has no point " ).number ( which ).take ( );

		return false;

	}

	if ( !webbing_shift ( in, one, work.skin, which, rigging_number ( given, "x", 0.0 ) - shown.points [ which * 2 ], rigging_number ( given, "y", 0.0 ) - shown.points [ which * 2 + 1 ], place ) || !animation::webs_move ( work.skin.mesh, which, place ) ) {

		out.message = stock::text ( "a triangle would turn over there" );

		return false;

	}

	if ( !webbing_finish ( at, id, work, before, "Move mesh point", out ) )
		return false;

	out.message = stock::writer ( ).add ( "moved point " ).number ( which ).add ( " of " ).add ( naming_title ( in, one ) ).take ( );

	return true;

}

bool workshop::webbing_point_remove ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	webbing_work work;
	webbing_before before;
	int32_t which = static_cast < int32_t > ( rigging_number ( given, "point", 0.0 ) );

	if ( !webbing_begin ( at, given, id, one, work, before, out ) || !webbing_remove ( work, which, out.message ) || !webbing_finish ( at, id, work, before, "Remove mesh point", out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed point " ).number ( which ).add ( " of " ).add ( naming_title ( *at.doc->in, one ) ).add ( ", " ).number ( work.skin.mesh.points.count ( ) ).add ( " are left" ).take ( );

	return true;

}

bool workshop::webbing_points ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	const char* named = given.get ( "id" );
	uint64_t id = named && named [ 0 ] ? actions_id ( named ) : at.selection.empty ( ) ? 0 : at.selection [ 0 ];
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	animation::skin_mesh shown;
	stock::writer lines;

	if ( !one.valid ( ) || !animation::skins_is ( in, one ) || !animation::skins_mesh ( in, one, shown ) ) {

		out.message = stock::text ( "pick a sprite with a mesh" );

		return false;

	}

	for ( int32_t i = 0; i + 1 < shown.points.count ( ); i += 2 )
		lines.number ( i / 2 ).letter ( ' ' ).real ( stock::round ( shown.points [ i ] * 10000.0 ) / 10000.0 ).letter ( ' ' ).real ( stock::round ( shown.points [ i + 1 ] * 10000.0 ) / 10000.0 ).letter ( '\n' );

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( shown.points.count ( ) / 2 ).add ( " points and " ).number ( shown.triangles.count ( ) / 3 ).add ( " triangles" ).take ( );

	return true;

}

bool workshop::webbing_edit ( action_context& at, const action_values& given, action_result& out ) {

	const char* shown = given.get ( "shown" );
	bool wanted = shown && shown [ 0 ] ? stock::equal ( shown, "on" ) : !at.webs->held;

	if ( wanted && ( at.selection.empty ( ) || !webbing_ready ( *at.doc, at.selection [ 0 ], out.message ) ) ) {

		out.message = stock::text ( "pick an entity with a sprite_2d" );

		return false;

	}

	at.webs->held = wanted;

	if ( wanted && at.brush )
		at.brush->tool = BRUSHES_NONE;

	if ( wanted && at.weights )
		at.weights->held = false;

	if ( wanted && at.molds )
		at.molds->held = false;

	out.message = stock::text ( wanted ? "drag a point to move it, click to add one, Alt and click to remove one" : "back to selecting and moving" );

	return true;

}