#include "workshop/views/weights/weights.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/bones/bones.h"
#include "workshop/weighting/weighting.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/bones/bones.h"
#include "animation/skins/skins.h"
#include "animation/weights/weights.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/input/input.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_weights_skin ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.scene.space || !made.scene.weights.held )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	if ( !one.valid ( ) || !animation::skins_is ( in, one ) || in.types.sprite_2d < 0 || !world::world_has ( in, one, in.types.sprite_2d ) )
		return world::entity ( );

	return one;

}

void workshop::views_weights_color ( float share, float* out ) {

	const float none [ 3 ] = { 0.16f, 0.32f, 0.92f };
	const float half [ 3 ] = { 0.98f, 0.86f, 0.22f };
	const float full [ 3 ] = { 0.96f, 0.26f, 0.18f };
	float amount = stock::clamp ( share, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = amount < 0.5f ? stock::lerp ( none [ c ], half [ c ], amount * 2.0f ) : stock::lerp ( half [ c ], full [ c ], amount * 2.0f - 1.0f );

	out [ 3 ] = 1.0f;

}

void workshop::views_weights_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	world::entity skin = views_weights_skin ( made, in );
	animation::skin_data data;
	animation::skin_mesh mesh;
	stock::text why;

	if ( !skin.valid ( ) || !animation::skins_read ( in, skin, data, why ) || !animation::skins_mesh ( in, skin, mesh ) )
		return;

	world::entity bone = made.scene.weights.bone ? world::scenes_find ( in, made.scene.weights.bone ) : world::entity ( );
	int32_t slot = bone.valid ( ) ? animation::skins_slot_of ( data, bone ) : -1;
	int32_t first = 0;

	while ( first < SKINS_BONES && !data.bones [ first ].valid ( ) )
		first++;

	if ( slot >= 0 )
		views_bones_bone ( made, in, bone, paint, x, y, width, height, gui::style_color ( made.look, gui::tone::ACCENT ), 3.0f );

	for ( int32_t i = 0; i + 1 < mesh.points.count ( ) / 2 + 1 && i * 2 + 1 < mesh.points.count ( ); i++ ) {

		float share = 0.0f;
		float color [ 4 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		if ( slot >= 0 )
			share = data.weighted ? animation::weights_of ( data.vertices [ i ], slot ) : slot == first ? 1.0f : 0.0f;

		views_weights_color ( share, color );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ i * 2 ], mesh.points [ i * 2 + 1 ], sx, sy );
		graphics::canvas_circle ( paint, sx, sy, WEIGHTS_VIEW_DOT, color );

	}

	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;

	if ( px < x || py < y || px >= x + width || py >= y + height )
		return;

	graphics::shape ring = graphics::shape_circle ( px, py, made.scene.weights.radius * static_cast < float > ( made.scene.camera.scale ), gui::style_color ( made.look, made.scene.weights.mode == BRUSHES_WEIGHTS_REMOVE ? gui::tone::TEXT : gui::tone::ACCENT ) );

	ring.outline = 1.5f;
	graphics::canvas_shape ( paint, ring );

}

bool workshop::views_weights_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	weight_brush& brush = made.scene.weights;

	if ( !made.doc || !made.doc->in || made.play.playing ) {

		brush.stroking = false;

		return false;

	}

	world::world& in = *made.doc->in;
	double wx = 0.0;
	double wy = 0.0;
	stock::text why;

	views_scene_to_world ( made.scene.camera, x, y, width, height, ui.pointer.x, ui.pointer.y, wx, wy );

	if ( brush.stroking ) {

		world::entity held = world::scenes_find ( in, brush.id );
		world::entity bone = world::scenes_find ( in, brush.bone );

		if ( ui.pointer.down && held.valid ( ) && bone.valid ( ) ) {

			if ( weighting_dab ( in, held, bone, wx, wy, brush.radius, brush.strength, brush.mode, why ) > 0 )
				brush.dabs++;

			return true;

		}

		views_weights_finish ( made, in );

		return true;

	}

	world::entity skin = views_weights_skin ( made, in );

	if ( !skin.valid ( ) )
		return false;

	bool started = ui.pointer.down && !ui.was_down;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	animation::skin_data data;

	if ( !started || !over || !animation::skins_read ( in, skin, data, why ) )
		return false;

	world::entity bone = brush.bone ? world::scenes_find ( in, brush.bone ) : world::entity ( );

	if ( !bone.valid ( ) || animation::skins_slot_of ( data, bone ) < 0 ) {

		for ( int32_t s = 0; s < SKINS_BONES && !( bone.valid ( ) && animation::skins_slot_of ( data, bone ) >= 0 ); s++ )
			bone = data.bones [ s ];

		brush.bone = bone.valid ( ) ? world::scene_key ( in, bone ) : 0;

	}

	if ( !bone.valid ( ) )
		return true;

	brush.id = made.selected;
	brush.before = journal_capture ( in, skin, in.types.skin_2d );
	brush.stroking = true;
	brush.dabs = weighting_dab ( in, skin, bone, wx, wy, brush.radius, brush.strength, brush.mode, why ) > 0 ? 1 : 0;

	return true;

}

void workshop::views_weights_finish ( shell& made, world::world& in ) {

	weight_brush& brush = made.scene.weights;
	world::entity held = world::scenes_find ( in, brush.id );

	brush.stroking = false;

	if ( !held.valid ( ) )
		return;

	stock::text after = journal_capture ( in, held, in.types.skin_2d );

	if ( after == brush.before )
		return;

	journal_record ( *made.doc, brush.id, in.types.skin_2d, brush.before, "Paint weights" );

	world::entity bone = world::scenes_find ( in, brush.bone );

	shell_say ( made, stock::writer ( ).add ( "painted " ).add ( naming_title ( in, held ) ).add ( "'s weights for " ).add ( bone.valid ( ) ? naming_title ( in, bone ).get ( ) : "a bone" ).get ( ) );

}

void workshop::views_weights_tools ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !made.doc || !made.selected || made.play.playing )
		return;

	world::entity skin = world::scenes_find ( *in, made.selected );
	animation::skin_data data;
	stock::text why;

	if ( !skin.valid ( ) || !animation::skins_held ( *in, skin ) || !animation::skins_read ( *in, skin, data, why ) )
		return;

	int32_t room = gui::row ( ui, "weights rule", 0.0f );

	ui.nodes [ room ].padding = 3.0f;

	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	const char* titles [ 3 ] = { "Add weight", "Remove weight", "Smooth weights" };
	const char* lines [ 3 ] = { "weights_brush mode=add", "weights_brush mode=remove", "weights_brush mode=smooth" };
	const gui::glyph shapes [ 3 ] = { gui::glyph::BRUSH, gui::glyph::ERASER, gui::glyph::BUCKET };

	for ( int32_t i = 0; i < 3; i++ )
		if ( views_space_tool_button ( made, titles [ i ], "weights_brush", shapes [ i ], made.scene.weights.held && made.scene.weights.mode == i ) )
			shell_act ( made, lines [ i ] );

	if ( !made.scene.weights.held )
		return;

	stock::list < stock::text > names;
	stock::list < uint64_t > keys;
	int32_t picked = -1;

	for ( int32_t s = 0; s < SKINS_BONES; s++ ) {

		if ( !data.bones [ s ].valid ( ) )
			continue;

		uint64_t key = world::scene_key ( *in, data.bones [ s ] );

		if ( key == made.scene.weights.bone )
			picked = names.count ( );

		names.push ( naming_title ( *in, data.bones [ s ] ) );
		keys.push ( key );

	}

	if ( names.empty ( ) )
		return;

	int32_t chosen = picked < 0 ? 0 : picked;

	if ( gui::choice ( ui, "weights bone", names [ chosen ].get ( ), names, chosen ) || picked < 0 )
		shell_act ( made, action_line ( "weights_pick" ).entity ( "bone", keys [ chosen ] ) );

}