#include "workshop/views/inspector/inspector.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/number/number.h"
#include "stock/math/scalar/scalar.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::views_inspector ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "inspector", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, side, 1.0f );

	const world::world* shown_world = shell_world ( made );
	world::entity one = shown_world && made.selected ? world::scenes_find ( *shown_world, made.selected ) : world::entity ( );

	if ( !one.valid ( ) ) {

		gui::label ( ui, "Nothing selected", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	const world::world& in = *shown_world;
	stock::writer title;
	stock::text pending;

	title.letter ( '@' ).natural ( made.selected );
	gui::label ( ui, views_entity_name ( in, one ).get ( ) );
	gui::label ( ui, title.get ( ), gui::tone::TEXT_DIM );
	gui::scroller ( ui, "fields", made.look.space_small );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		if ( !world::scene_saved ( in, type ) || !world::world_has ( in, one, type ) )
			continue;

		const world::type_record& record = in.types.types [ type ];
		const uint8_t* cell = world::world_read ( in, one, type );

		gui::panel ( ui, record.name.get ( ), gui::tone::RAISED, made.look.space_small, made.look.space );

		int32_t header = gui::row ( ui, "header", made.look.space );

		gui::align ( ui, header, gui::node_align::CENTER );
		gui::label ( ui, record.name.get ( ) );
		gui::space ( ui, "gap", 1.0f );

		if ( !made.play.playing && type != in.types.parent && gui::button ( ui, "Remove" ) )
			pending = stock::text ( stock::writer ( ).add ( "component_remove id=@" ).natural ( made.selected ).add ( " type=" ).add ( record.name ).get ( ) );

		gui::end ( ui );

		for ( int32_t f = 0; cell && f < record.fields.count ( ); f++ ) {

			const world::field_record& field = record.fields [ f ];

			int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );

			gui::align ( ui, row, gui::node_align::CENTER );

			int32_t name = gui::label ( ui, field.name.get ( ), gui::tone::TEXT_DIM );

			gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );

			stock::writer key;
			stock::text edited;
			stock::text shown = views_field_text ( in, field, cell + field.offset );
			stock::list < stock::text > parts;
			bool whole = false;
			int32_t style = views_field_style ( in, field, shown, parts, whole );

			key.add ( record.name ).letter ( '.' ).add ( field.name );

			int32_t place = ui.nodes.count ( );
			bool committed = false;

			if ( made.play.playing ) {

				gui::grow ( ui, gui::label ( ui, shown.get ( ) ), 1.0f );

			} else if ( style == INSPECTOR_CHECK ) {

				if ( gui::check ( ui, key.get ( ), shown == "true" ) )
					pending = views_field_line ( made.selected, key.get ( ), stock::text ( shown == "true" ? "false" : "true" ) );

				gui::space ( ui, "after", 1.0f );

			} else if ( style == INSPECTOR_NUMBERS ) {

				views_inspector_numbers ( made, key.get ( ), field.name == "color", parts, whole, pending );

			} else {

				committed = gui::text_field ( ui, key.get ( ), shown.get ( ), edited );
				gui::grow ( ui, place, 1.0f );

			}

			gui::end ( ui );

			if ( committed && !( edited == shown ) )
				pending = views_field_line ( made.selected, key.get ( ), edited );

		}

		gui::end ( ui );

	}

	if ( !made.play.playing ) {

		int32_t tools = gui::column ( ui, "entity tools", made.look.space_small );
		stock::text wanted;
		int32_t place = ui.nodes.count ( );

		ui.nodes [ tools ].inset = made.look.space;

		bool named = gui::text_field ( ui, "add component", "", wanted );

		gui::field_hint ( ui, place, "Add component" );

		if ( named && !wanted.empty ( ) )
			pending = stock::text ( stock::writer ( ).add ( "component_add id=@" ).natural ( made.selected ).add ( " type=" ).add ( wanted ).get ( ) );

		gui::row ( ui, "entity actions", made.look.space );
		gui::space ( ui, "gap", 1.0f );

		if ( gui::button ( ui, "Destroy entity" ) )
			pending = stock::text ( stock::writer ( ).add ( "entity_destroy id=@" ).natural ( made.selected ).get ( ) );

		gui::end ( ui );
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

}

int32_t workshop::views_field_style ( const world::world& in, const world::field_record& field, const stock::text& shown, stock::list < stock::text >& parts, bool& whole ) {

	parts.clear ( );
	whole = false;

	if ( field.kind == world::field_kind::BOOLEAN && field.count == 1 )
		return INSPECTOR_CHECK;

	world::field_kind kind = field.kind;
	int32_t count = field.count;

	if ( field.kind == world::field_kind::RECORD && field.count == 1 ) {

		const world::type_record* inner = world::types_at ( in.types, field.record );

		if ( !inner || inner->fields.empty ( ) )
			return INSPECTOR_TEXT;

		kind = inner->fields [ 0 ].kind;
		count = inner->fields.count ( );

		for ( const world::field_record& one : inner->fields )
			if ( one.kind != kind || one.count != 1 )
				return INSPECTOR_TEXT;

	}

	if ( kind < world::field_kind::INT8 || kind > world::field_kind::FLOAT64 )
		return INSPECTOR_TEXT;

	int32_t from = 0;

	for ( int32_t i = 0; i <= shown.size ( ); i++ ) {

		if ( i < shown.size ( ) && shown [ i ] != ' ' )
			continue;

		if ( i > from )
			parts.push ( shown.part ( from, i - from ) );

		from = i + 1;

	}

	if ( parts.count ( ) != count ) {

		parts.clear ( );

		return INSPECTOR_TEXT;

	}

	whole = kind != world::field_kind::FLOAT32 && kind != world::field_kind::FLOAT64;

	return INSPECTOR_NUMBERS;

}

void workshop::views_inspector_numbers ( shell& made, const char* key, bool color, const stock::list < stock::text >& parts, bool whole, stock::text& pending ) {

	gui::context& ui = made.ui;
	const char* names [ 4 ] = { "x", "y", "z", "w" };
	double values [ INSPECTOR_PARTS_MOST ] = { };

	for ( int32_t i = 0; i < parts.count ( ) && i < INSPECTOR_PARTS_MOST; i++ )
		gui::number_read ( parts [ i ], values [ i ] );

	if ( color && parts.count ( ) == 4 ) {

		float shade [ 4 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ), static_cast < float > ( values [ 3 ] ) };

		gui::swatch ( ui, "swatch", shade, CHECK_SIZE + 4.0f );

	}

	for ( int32_t i = 0; i < parts.count ( ) && i < INSPECTOR_PARTS_MOST; i++ ) {

		double changed = values [ i ];
		stock::writer part_key;

		part_key.add ( key ).letter ( '.' ).number ( i );

		int32_t pair = gui::row ( ui, part_key.get ( ), made.look.space_small );

		gui::grow ( ui, pair, 1.0f );
		gui::align ( ui, pair, gui::node_align::CENTER );

		if ( parts.count ( ) > 1 && parts.count ( ) <= 4 && !color )
			gui::label ( ui, names [ i ], gui::tone::TEXT_DIM, i );

		int32_t place = ui.nodes.count ( );
		int32_t done = gui::number ( ui, part_key.get ( ), parts [ i ].get ( ), values [ i ], whole ? 1.0 : INSPECTOR_STEP, changed, i );

		gui::grow ( ui, place, 1.0f );
		gui::end ( ui );

		if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_NONE )
			continue;

		stock::writer values_line;

		for ( int32_t j = 0; j < parts.count ( ); j++ ) {

			if ( j > 0 )
				values_line.letter ( ' ' );

			if ( j != i )
				values_line.add ( parts [ j ] );
			else if ( done == NUMBER_WRONG )
				values_line.add ( ui.editing );
			else if ( whole )
				values_line.number ( static_cast < int64_t > ( stock::round ( changed ) ) );
			else
				values_line.real ( stock::round ( changed * 1000.0 ) / 1000.0 );

		}

		stock::text line = views_field_line ( made.selected, key, stock::text ( values_line.get ( ) ) );

		if ( done == NUMBER_DRAGGING ) {

			if ( !made.scrubbing && made.doc ) {

				workshop::journal_begin ( *made.doc, "Set field", made.at ? made.at->actor.get ( ) : "" );
				made.scrubbing = true;

			}

			actions_command ( *made.registry, *made.at, line.get ( ) );

		} else if ( made.scrubbing && made.doc ) {

			shell_act ( made, line.get ( ) );
			workshop::journal_end ( *made.doc );
			made.scrubbing = false;

		} else {

			pending = line;

		}

	}

}

stock::text workshop::views_field_line ( uint64_t id, const char* key, const stock::text& values ) {

	stock::writer line;

	line.add ( "field_set id=@" ).natural ( id ).add ( " field=" ).add ( key ).add ( " values=\"" );

	for ( int32_t i = 0; i < values.size ( ); i++ ) {

		if ( values [ i ] == '"' || values [ i ] == '\\' )
			line.letter ( '\\' );

		line.letter ( values [ i ] );

	}

	line.letter ( '"' );

	return stock::text ( line.get ( ), line.size ( ) );

}

stock::text workshop::views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at ) {

	stock::lines_writer out;

	world::scene_write_field ( in, field, at, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	return written.starts ( " " ) ? written.part ( 1, written.size ( ) - 1 ) : written;

}