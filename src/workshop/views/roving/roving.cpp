#include "workshop/views/roving/roving.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/wiring/wiring.h"
#include "workshop/roving/roving.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/characters/characters.h"
#include "play/roving/roving.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/input/input.h"
#include "gui/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::views_roving ( shell& made ) {

	gui::context& ui = made.ui;

	views_roving_follow ( made );

	stock::text why;
	stock::text wanted;
	const animation::shelf_roving* kept = views_roving_kept ( made, why );
	int32_t box = gui::panel ( ui, "rove", gui::tone::PANEL, made.look.space_small, made.look.space_small );

	gui::grow ( ui, box, 1.0f );
	views_roving_bar ( made, kept, wanted );

	int32_t body = gui::row ( ui, "rove body", made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * MACHINE_SIDE_SHARE ), MACHINE_SIDE_LEAST, MACHINE_SIDE ) : MACHINE_SIDE;

	gui::grow ( ui, body, 1.0f );

	int32_t at = gui::viewport ( ui, "rove plot", views_roving_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );

	if ( kept )
		views_roving_side ( made, *kept, side, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );
	else if ( before && kept )
		views_roving_input ( made, *kept, before->x, before->y, before->width, before->height );

}

void workshop::views_roving_follow ( shell& made ) {

	roving_sheet& sheet = made.roving;
	const world::world* in = shell_world ( made );

	stock::text path = in ? views_roving_path ( *in, made.selected ) : stock::text ( );

	if ( made.selected != sheet.followed ) {

		sheet.followed = made.selected;

		if ( !path.empty ( ) ) {

			sheet.character = made.selected;
			sheet.clip = path == sheet.path ? sheet.clip : -1;
			sheet.frame = -1;
			sheet.path = path;

		}

	}

	if ( !in || sheet.path.empty ( ) || views_roving_path ( *in, sheet.character ) == sheet.path )
		return;

	sheet.character = 0;
	sheet.frame = -1;

	if ( !made.doc || !made.doc->in || made.doc->in->types.rove_3d < 0 )
		return;

	stock::list < world::entity > roving;

	play::characters_gather ( *made.doc->in, made.doc->in->types.rove_3d, roving );

	for ( world::entity one : roving ) {

		uint64_t id = world::scene_key ( *made.doc->in, one );

		if ( sheet.character || !( views_roving_path ( *made.doc->in, id ) == sheet.path ) )
			continue;

		sheet.character = id;

	}

}

stock::text workshop::views_roving_path ( const world::world& in, uint64_t id ) {

	world::entity one = id ? world::scenes_find ( in, id ) : world::entity ( );
	lathe::rove_3d rove;

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.rove_3d, rove ) )
		return stock::text ( );

	return stock::text ( world::cells_text ( in, rove.rove ) );

}

const animation::shelf_roving* workshop::views_roving_kept ( const shell& made, stock::text& why ) {

	const roving_sheet& sheet = made.roving;
	const world::world* in = shell_world ( made );
	world::entity one = in && sheet.character ? world::scenes_find ( *in, sheet.character ) : world::entity ( );
	const animation::shelf_roving* kept = one.valid ( ) ? play::roving_of ( *in, one ) : nullptr;
	lathe::animator_3d animator;

	if ( kept && !kept->failed )
		return kept;

	if ( kept )
		why = kept->problem;
	else if ( !one.valid ( ) && !sheet.path.empty ( ) )
		why = stock::writer ( ).add ( "No character in this scene uses " ).add ( sheet.path ).add ( ", so there is no model to measure its clips on" ).take ( );
	else if ( !one.valid ( ) )
		why = stock::text ( "Select a character with a rove_3d, or give one a rove file with Component, Rove" );
	else if ( !world::cells_read ( *in, one, in->types.animator_3d, animator ) )
		why = stock::text ( "Roving plays through an animator_3d, which this character does not have" );
	else if ( world::cells_text ( *in, animator.machine ) [ 0 ] )
		why = stock::text ( "This character's animator plays a machine; take the machine off for roving to choose its clips" );
	else
		why = stock::text ( "This character has no rove file, or its model does not load" );

	return nullptr;

}

stock::text workshop::views_roving_line ( const shell& made, const char* action ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( made.roving.path ) ).take ( );

}

workshop::rove_look workshop::views_roving_look ( const shell& made, const animation::shelf_roving& kept ) {

	const roving_sheet& sheet = made.roving;
	const world::world* in = shell_world ( made );
	world::entity one = in ? world::scenes_find ( *in, sheet.character ) : world::entity ( );
	rove_look look;
	lathe::rove_3d rove;

	look.playing = made.play.playing;

	if ( look.playing && one.valid ( ) && world::cells_read ( *in, one, in->types.rove_3d, rove ) ) {

		animation::animator_input input;

		play::characters_input_read ( *in, world::world_read ( *in, one, in->types.animator_3d ), input );

		if ( !input.next.empty ( ) ) {

			input.clip = input.next;
			input.time = input.next_time;

		}

		look.ask = play::roving_ask ( *in, one, kept, input, { rove.wanted.x, rove.wanted.y, rove.wanted.z } );

	} else {

		look.ask.now = sheet.frame < kept.table.frames.count ( ) ? sheet.frame : -1;
		look.ask.wanted = { sheet.tried [ 0 ], 0.0f, sheet.tried [ 1 ] };

	}

	look.ask.must = false;
	look.picked = animation::roving_search ( kept.made, kept.table, look.ask );

	return look;

}

void workshop::views_roving_bar ( shell& made, const animation::shelf_roving* kept, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "rove bar", made.look.space_small );
	stock::list < stock::text > clips;
	int32_t picked = -1;

	ui.nodes [ bar ].inset = made.look.space;
	gui::size ( ui, bar, 0.0f, made.look.control_height );
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, made.roving.path.empty ( ) ? "No rove file" : made.roving.path.get ( ), gui::tone::TEXT_DIM );

	if ( !kept ) {

		gui::end ( ui );

		return;

	}

	for ( const models::model_clip& clip : kept->model->clips )
		if ( animation::roving_clip_find ( kept->made, clip.name.get ( ) ) < 0 )
			clips.push ( clip.name );

	if ( !clips.empty ( ) && !made.play.playing && gui::choice ( ui, "rove clip add", "Add clip", clips, picked ) && picked >= 0 && picked < clips.count ( ) ) {

		bool loops = animation::roving_loops ( *kept->model, animation::shelf_clip_find ( *kept->model, clips [ picked ].get ( ) ) );

		wanted = stock::writer ( ).add ( views_roving_line ( made, "rove_clip_add" ) ).add ( " clip=" ).add ( actions_quoted ( clips [ picked ] ) ).add ( loops ? "" : " loop=false" ).take ( );

	}

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	gui::space ( ui, "rove gap", 1.0f );

	if ( room && room->width >= ROVE_HINT_ROOM && !made.play.playing )
		gui::label ( ui, "Drag the square to try a speed; click a dot to stand there", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_roving_side ( shell& made, const animation::shelf_roving& kept, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	roving_sheet& sheet = made.roving;
	int32_t side = gui::scroller ( ui, "rove side", made.look.space_small, made.look.space_small );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	views_roving_search ( made, kept );
	gui::label ( ui, "Clips" );

	for ( int32_t c = 0; c < kept.made.clips.count ( ); c++ )
		if ( gui::selectable ( ui, kept.made.clips [ c ].clip.get ( ), c == sheet.clip, c ) )
			sheet.clip = c == sheet.clip ? -1 : c;

	if ( kept.made.clips.empty ( ) )
		gui::label ( ui, "Add a clip to begin", gui::tone::TEXT_DIM );

	if ( sheet.clip >= 0 && sheet.clip < kept.made.clips.count ( ) )
		views_roving_clip ( made, kept, wanted );

	views_roving_settings ( made, kept, wanted );
	gui::end ( ui );

}

bool workshop::views_roving_field ( shell& made, const char* label, const stock::text& shown, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, label, made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, index ), ROVE_LABEL_WIDTH, 0.0f );

	bool kept = gui::field_kept ( gui::text_field ( ui, "rove value", shown.get ( ), typed, index ) ) && !( typed == shown );

	gui::end ( ui );

	return kept;

}

void workshop::views_roving_line_of ( shell& made, const char* label, const stock::text& value, int32_t index ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, label, made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, index ), ROVE_LABEL_WIDTH, 0.0f );
	gui::label ( ui, value.get ( ), gui::tone::TEXT, index );
	gui::end ( ui );

}

void workshop::views_roving_search ( shell& made, const animation::shelf_roving& kept ) {

	gui::context& ui = made.ui;
	roving_sheet& sheet = made.roving;
	rove_look look = views_roving_look ( made, kept );
	const float asked [ 2 ] = { look.ask.wanted.x, look.ask.wanted.z };
	const char* labels [ 2 ] = { "Sideways", "Forward" };

	gui::label ( ui, look.playing ? "Asked for" : "Try" );

	for ( int32_t a = 0; a < 2; a++ ) {

		stock::text shown = stock::writer ( ).fixed ( asked [ a ], look.playing ? 2 : 1 ).take ( );
		stock::text typed;
		float value = 0.0f;

		if ( look.playing )
			views_roving_line_of ( made, labels [ a ], shown, a );
		else if ( views_roving_field ( made, labels [ a ], shown, a, typed ) && stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) )
			sheet.tried [ a ] = value;

	}

	const char* places [ 2 ] = { look.playing ? "Plays" : "From", "Goes to" };
	const char* missing [ 2 ] = { "any pose", look.ask.now >= 0 ? "stays" : "none" };
	const int32_t frames [ 2 ] = { look.ask.now, look.picked.frame };

	for ( int32_t p = 0; p < 2; p++ ) {

		if ( frames [ p ] < 0 ) {

			views_roving_line_of ( made, places [ p ], stock::text ( missing [ p ] ), 2 + p );

			continue;

		}

		const animation::rove_frame& one = kept.table.frames [ frames [ p ] ];

		views_roving_line_of ( made, places [ p ], kept.made.clips [ one.from ].clip, 2 + p );
		views_roving_line_of ( made, "At", stock::writer ( ).fixed ( one.time, 2 ).add ( " s" ).take ( ), 7 + p );

	}

	if ( look.ask.now >= 0 )
		views_roving_line_of ( made, "Staying", stock::writer ( ).fixed ( look.picked.staying, 3 ).take ( ), 4 );

	if ( look.picked.frame >= 0 )
		views_roving_line_of ( made, "Cost", stock::writer ( ).fixed ( look.picked.cost, 3 ).take ( ), 5 );

	views_roving_line_of ( made, "Compared", stock::writer ( ).number ( look.picked.compared ).add ( " of " ).number ( kept.table.frames.count ( ) ).take ( ), 6 );

}

void workshop::views_roving_clip ( shell& made, const animation::shelf_roving& kept, stock::text& wanted ) {

	gui::context& ui = made.ui;
	roving_sheet& sheet = made.roving;
	const animation::rove_clip& one = kept.made.clips [ sheet.clip ];
	stock::text line = stock::writer ( ).add ( views_roving_line ( made, "rove_clip_set" ) ).add ( " clip=" ).add ( actions_quoted ( one.clip ) ).take ( );
	const char* labels [ 3 ] = { "Bias", "Sideways", "Forward" };
	const char* names [ 3 ] = { " bias=", " sideways=", " forward=" };
	const float values [ 3 ] = { one.bias, one.going [ 0 ], one.going [ 1 ] };
	stock::text typed;

	views_roving_line_of ( made, "Length", stock::writer ( ).fixed ( kept.model->clips [ one.clip_at ].length, 2 ).add ( " s" ).take ( ), ROVE_CLIP_INDEX );
	views_roving_line_of ( made, "Poses", stock::writer ( ).number ( kept.table.firsts [ sheet.clip + 1 ] - kept.table.firsts [ sheet.clip ] ).take ( ), ROVE_CLIP_INDEX + 1 );

	int32_t loop = gui::row ( ui, "rove loop", made.look.space_small );

	gui::align ( ui, loop, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Loop", gui::tone::TEXT_DIM, ROVE_CLIP_INDEX ), ROVE_LABEL_WIDTH, 0.0f );

	if ( gui::check ( ui, "rove loops", one.loop ) )
		wanted = stock::writer ( ).add ( line ).add ( one.loop ? " loop=false" : " loop=true" ).take ( );

	gui::end ( ui );

	for ( int32_t v = 0; v < 3; v++ )
		if ( views_roving_field ( made, labels [ v ], stock::writer ( ).real ( values [ v ] ).take ( ), ROVE_CLIP_INDEX + v, typed ) && !typed.empty ( ) )
			wanted = stock::writer ( ).add ( line ).add ( names [ v ] ).add ( actions_quoted ( typed ) ).take ( );

	gui::row ( ui, "rove clip buttons", made.look.space_small );

	if ( gui::button ( ui, "Remove", ROVE_CLIP_INDEX ) ) {

		wanted = stock::writer ( ).add ( views_roving_line ( made, "rove_clip_remove" ) ).add ( " clip=" ).add ( actions_quoted ( one.clip ) ).take ( );
		sheet.clip = -1;
		sheet.frame = -1;

	}

	gui::end ( ui );

}

void workshop::views_roving_settings ( shell& made, const animation::shelf_roving& kept, stock::text& wanted ) {

	const animation::roving& of = kept.made;
	const char* labels [ 6 ] = { "Every", "Fade", "Response", "Keep", "Travel", "Pose" };
	const char* names [ 6 ] = { " every=", " fade=", " response=", " keep=", " travel=", " pose=" };
	const float values [ 6 ] = { of.every, of.fade, of.response, of.keep, of.travel, of.pose };
	stock::writer joints;
	stock::text typed;

	gui::label ( made.ui, "Search" );

	for ( int32_t v = 0; v < 6; v++ )
		if ( views_roving_field ( made, labels [ v ], stock::writer ( ).real ( values [ v ] ).take ( ), ROVE_SETTING_INDEX + v, typed ) && !typed.empty ( ) )
			wanted = stock::writer ( ).add ( views_roving_line ( made, "rove_set" ) ).add ( names [ v ] ).add ( actions_quoted ( typed ) ).take ( );

	for ( int32_t j = 0; j < kept.table.joints.count ( ); j++ )
		joints.add ( j > 0 ? ", " : "" ).add ( kept.model->bones.joints [ kept.table.joints [ j ] ].name );

	gui::label ( made.ui, "Joints compared", gui::tone::TEXT_DIM );

	if ( gui::field_kept ( gui::text_field ( made.ui, "rove joints", joints.get ( ), typed ) ) && !( typed == joints.get ( ) ) )
		wanted = stock::writer ( ).add ( views_roving_line ( made, "rove_set" ) ).add ( " joints=" ).add ( typed.empty ( ) ? stock::text ( "none" ) : actions_quoted ( typed ) ).take ( );

}

workshop::rove_plot workshop::views_roving_plot ( const animation::shelf_roving& kept, float x, float y, float width, float height ) {

	rove_plot plot;
	float farthest = ROVE_LEAST_REACH;

	for ( int32_t f = 0; f < kept.table.frames.count ( ); f++ ) {

		stock::vector3 led = animation::roving_led ( kept.table, f, ROVING_AHEAD - 1 );

		farthest = stock::max ( farthest, stock::max ( stock::abs ( led.x ), stock::abs ( led.z ) ) );

	}

	plot.reach = farthest * ROVE_ROOM;
	plot.scale = stock::max ( stock::min ( width, height ), 1.0f ) * 0.5f / plot.reach;
	plot.middle [ 0 ] = stock::round ( x + width * 0.5f );
	plot.middle [ 1 ] = stock::round ( y + height * 0.5f );

	return plot;

}

void workshop::views_roving_spot ( const rove_plot& plot, float sideways, float forward, float* out ) {

	out [ 0 ] = plot.middle [ 0 ] - sideways * plot.scale;
	out [ 1 ] = plot.middle [ 1 ] - forward * plot.scale;

}

void workshop::views_roving_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	stock::text why;
	const animation::shelf_roving* kept = views_roving_kept ( made, why );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	graphics::canvas_clip_push ( paint, x, y, width, height );

	if ( !kept ) {

		float wrap = width - made.look.space_large * 2.0f;

		views_scene_words ( made, paint, gui::floating_wrap ( made.ui, why, wrap ).get ( ), x + made.look.space_large, y + made.look.space_large, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );
		graphics::canvas_clip_pop ( paint );

		return;

	}

	rove_plot plot = views_roving_plot ( *kept, x, y, width, height );
	rove_look look = views_roving_look ( made, *kept );
	rove_words words;
	float led [ ROVING_PATH ] = { };
	float spot [ 2 ] = { };

	views_roving_draw_rings ( made, paint, plot );
	views_roving_draw_dots ( made, paint, *kept, plot );
	words.from = x;
	words.until = x + width;
	views_roving_draw_names ( made, paint, *kept, plot, words );
	views_roving_draw_speeds ( made, paint, plot, words );

	int32_t frame = look.picked.frame >= 0 ? look.picked.frame : look.ask.now;

	for ( int32_t a = 0; frame >= 0 && a < ROVING_AHEAD; a++ ) {

		stock::vector3 at = animation::roving_led ( kept->table, frame, a );

		led [ a * 2 ] = at.x;
		led [ a * 2 + 1 ] = at.z;

	}

	if ( frame >= 0 )
		views_roving_draw_path ( paint, plot, led, ROVE_PICKED, accent );

	animation::roving_lead ( kept->made, animation::roving_going ( kept->table, look.ask ), look.ask.wanted, led );
	views_roving_draw_path ( paint, plot, led, ROVE_ASKED, text );

	float last = animation::roving_ahead [ ROVING_AHEAD - 1 ];

	views_roving_spot ( plot, look.ask.wanted.x * last, look.ask.wanted.z * last, spot );
	graphics::canvas_rounded ( paint, stock::round ( spot [ 0 ] - ROVE_HANDLE * 0.5f ), stock::round ( spot [ 1 ] - ROVE_HANDLE * 0.5f ), ROVE_HANDLE, ROVE_HANDLE, 3.0f, text );
	graphics::canvas_clip_pop ( paint );

}

void workshop::views_roving_draw_rings ( const shell& made, graphics::canvas& paint, const rove_plot& plot ) {

	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	float last = animation::roving_ahead [ ROVING_AHEAD - 1 ];
	float step = views_roving_step ( plot );
	float across = plot.reach * plot.scale;

	graphics::canvas_line ( paint, plot.middle [ 0 ] - across, plot.middle [ 1 ], plot.middle [ 0 ] + across, plot.middle [ 1 ], 1.0f, border );
	graphics::canvas_line ( paint, plot.middle [ 0 ], plot.middle [ 1 ] - across, plot.middle [ 0 ], plot.middle [ 1 ] + across, 1.0f, border );

	for ( float speed = step; speed * last < plot.reach; speed += step ) {

		float radius = stock::round ( speed * last * plot.scale );

		graphics::canvas_frame ( paint, plot.middle [ 0 ] - radius, plot.middle [ 1 ] - radius, radius * 2.0f, radius * 2.0f, radius, 1.0f, border );

	}

}

void workshop::views_roving_draw_speeds ( const shell& made, graphics::canvas& paint, const rove_plot& plot, rove_words& words ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float last = animation::roving_ahead [ ROVING_AHEAD - 1 ];
	float step = views_roving_step ( plot );

	for ( float speed = step; speed * last < plot.reach; speed += step )
		views_roving_draw_word ( made, paint, words, stock::writer ( ).fixed ( speed, 0 ).add ( " m/s" ).get ( ), plot.middle [ 0 ] + stock::round ( speed * last * plot.scale ) + made.look.space_small, plot.middle [ 1 ] + made.look.space_small, dim );

}

float workshop::views_roving_step ( const rove_plot& plot ) {

	return stock::max ( stock::ceil ( plot.reach / animation::roving_ahead [ ROVING_AHEAD - 1 ] / static_cast < float > ( ROVE_RINGS ) ), 1.0f );

}

bool workshop::views_roving_draw_word ( const shell& made, graphics::canvas& paint, rove_words& words, const char* word, float left, float top, const float* color ) {

	float wide = 0.0f;
	float tall = 0.0f;

	gui::layout_text ( made.ui, word, made.look.text, wide, tall );

	if ( left < words.from || left + wide > words.until )
		return false;

	for ( const stock::vector4& other : words.taken )
		if ( left < other.x + other.z + made.look.space_small && left + wide + made.look.space_small > other.x && top < other.y + other.w && top + tall > other.y )
			return false;

	words.taken.push ( { left, top, wide, tall } );
	views_scene_words ( made, paint, word, left, top, color );

	return true;

}

void workshop::views_roving_draw_dots ( const shell& made, graphics::canvas& paint, const animation::shelf_roving& kept, const rove_plot& plot ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	int32_t count = kept.table.frames.count ( );
	int32_t skip = count / ROVE_DOTS_MOST + 1;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t f = 0; f < count; f += skip ) {

			bool picked = kept.table.frames [ f ].from == made.roving.clip;
			stock::vector3 led = animation::roving_led ( kept.table, f, ROVING_AHEAD - 1 );
			float spot [ 2 ] = { };

			if ( picked != ( pass == 1 ) )
				continue;

			views_roving_spot ( plot, led.x, led.z, spot );
			graphics::canvas_circle ( paint, spot [ 0 ], spot [ 1 ], ROVE_DOT * 0.5f, picked ? accent : dim );

		}

	}

}

void workshop::views_roving_draw_names ( const shell& made, graphics::canvas& paint, const animation::shelf_roving& kept, const rove_plot& plot, rove_words& words ) {

	for ( int32_t n = -1; n < kept.made.clips.count ( ); n++ ) {

		int32_t c = n < 0 ? made.roving.clip : n;

		if ( c < 0 || c >= kept.made.clips.count ( ) || ( n >= 0 && n == made.roving.clip ) || words.taken.count ( ) >= ROVE_NAMES_MOST )
			continue;

		int32_t first = kept.table.firsts [ c ];
		int32_t count = kept.table.firsts [ c + 1 ] - first;
		stock::vector3 led = animation::roving_led ( kept.table, first + count / 2, ROVING_AHEAD - 1 );
		const char* name = kept.made.clips [ c ].clip.get ( );
		float spot [ 2 ] = { };
		float wide = 0.0f;
		float tall = 0.0f;

		views_roving_spot ( plot, led.x, led.z, spot );
		gui::layout_text ( made.ui, name, made.look.text, wide, tall );

		const float* color = gui::style_color ( made.look, c == made.roving.clip ? gui::tone::ACCENT : gui::tone::TEXT_DIM );
		bool before = spot [ 0 ] < plot.middle [ 0 ] - ROVE_DOT;
		float sides [ 2 ] = { stock::round ( spot [ 0 ] + made.look.space ), stock::round ( spot [ 0 ] - made.look.space - wide ) };
		float tops [ 2 ] = { stock::round ( spot [ 1 ] - tall - made.look.space_small ), stock::round ( spot [ 1 ] + made.look.space_small ) };
		bool drawn = false;

		for ( int32_t t = 0; t < 4 && !drawn; t++ )
			drawn = views_roving_draw_word ( made, paint, words, name, sides [ ( t % 2 == 1 ) != before ], tops [ t / 2 ], color );

	}

}

void workshop::views_roving_draw_path ( graphics::canvas& paint, const rove_plot& plot, const float* led, float wide, const float* color ) {

	float from [ 2 ] = { plot.middle [ 0 ], plot.middle [ 1 ] };

	for ( int32_t a = 0; a < ROVING_AHEAD; a++ ) {

		float to [ 2 ] = { };

		views_roving_spot ( plot, led [ a * 2 ], led [ a * 2 + 1 ], to );
		graphics::canvas_line ( paint, from [ 0 ], from [ 1 ], to [ 0 ], to [ 1 ], wide, color );
		graphics::canvas_circle ( paint, to [ 0 ], to [ 1 ], wide + 1.0f, color );
		from [ 0 ] = to [ 0 ];
		from [ 1 ] = to [ 1 ];

	}

}

int32_t workshop::views_roving_at ( const animation::shelf_roving& kept, const rove_plot& plot, float px, float py ) {

	float nearest = ROVE_DOT_PICK * ROVE_DOT_PICK;
	int32_t found = -1;

	for ( int32_t f = 0; f < kept.table.frames.count ( ); f++ ) {

		stock::vector3 led = animation::roving_led ( kept.table, f, ROVING_AHEAD - 1 );
		float spot [ 2 ] = { };

		views_roving_spot ( plot, led.x, led.z, spot );

		float away = ( px - spot [ 0 ] ) * ( px - spot [ 0 ] ) + ( py - spot [ 1 ] ) * ( py - spot [ 1 ] );

		if ( away >= nearest )
			continue;

		nearest = away;
		found = f;

	}

	return found;

}

void workshop::views_roving_input ( shell& made, const animation::shelf_roving& kept, float x, float y, float width, float height ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	roving_sheet& sheet = made.roving;
	rove_plot plot = views_roving_plot ( kept, x, y, width, height );
	float last = animation::roving_ahead [ ROVING_AHEAD - 1 ];
	float handle [ 2 ] = { };

	if ( made.play.playing || !pointer.down ) {

		sheet.dragging = false;

		return;

	}

	if ( sheet.dragging ) {

		float most = plot.reach / last;
		float sideways = stock::round ( ( plot.middle [ 0 ] - pointer.x ) / plot.scale / last / ROVE_SNAP ) * ROVE_SNAP;
		float forward = stock::round ( ( plot.middle [ 1 ] - pointer.y ) / plot.scale / last / ROVE_SNAP ) * ROVE_SNAP;

		sheet.tried [ 0 ] = stock::clamp ( sideways, -most, most );
		sheet.tried [ 1 ] = stock::clamp ( forward, -most, most );

		return;

	}

	if ( made.ui.was_down || !gui::input_hits ( pointer, x, y, width, height ) || gui::nodes_over_block ( made.ui ) )
		return;

	views_roving_spot ( plot, sheet.tried [ 0 ] * last, sheet.tried [ 1 ] * last, handle );

	if ( stock::abs ( pointer.x - handle [ 0 ] ) <= ROVE_HANDLE_PICK && stock::abs ( pointer.y - handle [ 1 ] ) <= ROVE_HANDLE_PICK ) {

		sheet.dragging = true;

		return;

	}

	sheet.frame = views_roving_at ( kept, plot, pointer.x, pointer.y );
	sheet.clip = sheet.frame >= 0 ? kept.table.frames [ sheet.frame ].from : -1;

}