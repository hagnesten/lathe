#include "workshop/views/faces/faces.h"
#include "workshop/calling/calling.h"
#include "workshop/views/body/body.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_faces_row ( shell& made, const animation::face_map& map, const stock::text& control, bool joint, int32_t index ) {

	gui::context& ui = made.ui;
	face_sheet& sheet = made.animation.face;
	bool chosen = sheet.control == control && ( sheet.channel != animation::face_channel::WEIGHT ) == joint;
	stock::writer drivers;
	animation::face_channel first = animation::face_channel::TURN_X;

	for ( const animation::face_row& row : map.rows ) {

		if ( ( row.to.channel != animation::face_channel::WEIGHT ) != joint || !( row.to.name == control ) )
			continue;

		if ( drivers.size ( ) == 0 )
			first = row.to.channel;

		for ( const animation::face_source& one : row.from )
			drivers.add ( drivers.size ( ) > 0 ? ", " : "" ).add ( faces_said ( one.of ) );

	}

	int32_t line = gui::row ( ui, "face control", made.look.space, made.look.space_small, index );

	if ( gui::nodes_press ( ui, line ) ) {

		sheet.control = control;
		sheet.channel = joint ? first : animation::face_channel::WEIGHT;

	}

	gui::align ( ui, line, gui::node_align::CENTER );
	ui.nodes [ line ].radius = made.look.radius;
	ui.nodes [ line ].fill = chosen ? gui::tone::ACCENT_SOFT : ui.nodes [ line ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ line ].want_height = made.look.control_height;

	int32_t name = gui::label ( ui, control.get ( ) );

	ui.nodes [ name ].inset = made.look.space_small;
	gui::size ( ui, name, FACES_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );

	int32_t held = gui::label ( ui, drivers.size ( ) > 0 ? drivers.get ( ) : "None", drivers.size ( ) > 0 ? gui::tone::TEXT : gui::tone::TEXT_DIM, 1 );

	gui::grow ( ui, held, 1.0f );
	gui::keep_start ( ui, held );
	gui::end ( ui );

}

void workshop::views_faces_controls ( shell& made, const animation::shelf_model& model, const animation::shelf_face& face ) {

	gui::context& ui = made.ui;
	const animation::skeleton& bones = model.bones;
	stock::list < int32_t > joints = animation::faces_joints ( bones, model.body.parts [ ANATOMY_HEAD ] );
	int32_t index = 0;

	gui::scroller ( ui, "face controls", 0.0f, made.look.space_small );
	gui::label ( ui, "Face control and what drives it", gui::tone::TEXT_DIM );

	for ( int32_t m = 0; m < bones.morphs.count ( ); m++ )
		if ( animation::skeletons_morph_find ( bones, bones.morphs [ m ].key ) == m )
			views_faces_row ( made, face.map, bones.morphs [ m ].name, false, index++ );

	for ( int32_t joint : joints )
		views_faces_row ( made, face.map, bones.joints [ joint ].name, true, index++ );

	if ( index == 0 )
		gui::label ( ui, "The model has no morph targets and no joints below its head", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_faces_range ( shell& made, const face_range& range, int32_t index, const stock::text& line, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "face range", made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );

	for ( int32_t f = 0; f < 2; f++ ) {

		stock::writer shown;
		stock::text typed;
		int32_t title = gui::label ( ui, f == 0 ? range.title : "to", gui::tone::TEXT_DIM, f );

		if ( f == 0 )
			gui::size ( ui, title, FACES_RANGE_WIDTH, 0.0f );

		shown.real ( range.values [ f ] );

		int32_t field = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "face value", shown.get ( ), typed, f ) ) && !typed.empty ( ) && !( typed == shown.get ( ) ) )
			wanted = stock::writer ( ).add ( line ).add ( action_line ( "" ).text ( range.names [ f ], typed ).take ( ) ).take ( );

		gui::grow ( ui, field, 1.0f );

	}

	gui::end ( ui );

}

void workshop::views_faces_source ( shell& made, const animation::face_source& one, const stock::text& target, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const face_range ranges [ 2 ] = { { "Reads", { "low", "high" }, { one.low, one.high } }, { "Sets", { "least", "most" }, { one.least, one.most } } };
	stock::text source = action_line ( "" ).text ( "from", one.of.name ).text ( "from_channel", animation::faces_channel_name ( one.of.channel ) ).take ( );
	int32_t head = gui::row ( ui, "face source", made.look.space_small, 0.0f, index );

	gui::align ( ui, head, gui::node_align::CENTER );

	int32_t name = gui::label ( ui, faces_said ( one.of ).get ( ) );

	gui::grow ( ui, name, 1.0f );
	gui::keep_start ( ui, name );

	if ( gui::button ( ui, "Remove" ) )
		wanted = stock::writer ( ).add ( "face_map_remove" ).add ( target ).add ( source ).take ( );

	gui::end ( ui );

	stock::text line = stock::writer ( ).add ( "face_map_set" ).add ( target ).add ( source ).take ( );

	for ( int32_t r = 0; r < 2; r++ )
		views_faces_range ( made, ranges [ r ], index * 2 + r, line, wanted );

}

void workshop::views_faces_sources ( shell& made, uint64_t id, const animation::shelf_model& model, const animation::shelf_face& face, stock::text& wanted ) {

	gui::context& ui = made.ui;
	face_sheet& sheet = made.animation.face;
	bool joint = sheet.channel != animation::face_channel::WEIGHT;
	bool there = joint ? animation::skeletons_find ( model.bones, sheet.control.get ( ) ) >= 0 : animation::skeletons_morph_find ( model.bones, animation::machines_key ( sheet.control.get ( ) ) ) >= 0;

	gui::scroller ( ui, "face sources", made.look.space_small, made.look.space_small );

	if ( sheet.control.empty ( ) || !there ) {

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Pick a control of this face to choose what drives it" ), BODY_NOTE_WIDTH ).get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	animation::face_control to = { .name = sheet.control, .channel = sheet.channel };

	gui::label ( ui, stock::writer ( ).add ( "What drives " ).add ( sheet.control ).get ( ), gui::tone::TEXT_DIM );

	if ( joint ) {

		stock::list < stock::text > channels;
		int32_t picked = static_cast < int32_t > ( sheet.channel ) - 1;

		for ( int32_t c = 1; c < static_cast < int32_t > ( animation::face_channel::COUNT ); c++ )
			channels.push ( stock::text ( animation::faces_channel_title ( static_cast < animation::face_channel > ( c ) ) ) );

		if ( gui::choice ( ui, "face channel", channels [ picked ].get ( ), channels, picked ) && picked >= 0 && picked < channels.count ( ) )
			sheet.channel = static_cast < animation::face_channel > ( picked + 1 );

	}

	stock::text target = action_line ( "" ).entity ( "id", id ).text ( "path", face.map.path ).text ( "to", to.name ).text ( "channel", animation::faces_channel_name ( to.channel ) ).take ( );
	int32_t row = animation::faces_row_find ( face.map, to );
	stock::list < stock::text > names;
	stock::list < int32_t > which;
	int32_t added = -1;

	for ( int32_t s = 0; row >= 0 && s < face.map.rows [ row ].from.count ( ); s++ )
		views_faces_source ( made, face.map.rows [ row ].from [ s ], target, s, wanted );

	for ( int32_t i = 0; i < face.from.count ( ); i++ ) {

		if ( row >= 0 && animation::faces_source_find ( face.map.rows [ row ], face.from [ i ].of ) >= 0 )
			continue;

		names.push ( faces_said ( face.from [ i ].of ) );
		which.push ( i );

	}

	if ( face.from.empty ( ) )
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "No clip of the other model moves its face" ), BODY_NOTE_WIDTH ).get ( ), gui::tone::TEXT_DIM );
	else if ( !names.empty ( ) && gui::choice ( ui, "face source add", "Add a source", names, added ) && added >= 0 && added < which.count ( ) )
		wanted = stock::writer ( ).add ( "face_map_set" ).add ( target ).add ( action_line ( "" ).text ( "from", face.from [ which [ added ] ].of.name ).text ( "from_channel", animation::faces_channel_name ( face.from [ which [ added ] ].of.channel ) ).take ( ) ).take ( );

	gui::end ( ui );

}