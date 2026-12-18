#include "workshop/views/inspector/inspector.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::views_inspector ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "inspector", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::size ( ui, side, SHELL_INSPECTOR_WIDTH, 0.0f );
	gui::label ( ui, "Inspector", gui::tone::TEXT_DIM );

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

			gui::row ( ui, field.name.get ( ), made.look.space );

			int32_t name = gui::label ( ui, field.name.get ( ), gui::tone::TEXT_DIM );

			gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );

			stock::writer key;
			stock::text edited;
			stock::text shown = views_field_text ( in, field, cell + field.offset );

			key.add ( record.name ).letter ( '.' ).add ( field.name );

			int32_t place = ui.nodes.count ( );
			bool committed = false;

			if ( made.play.playing )
				gui::label ( ui, shown.get ( ) );
			else
				committed = gui::text_field ( ui, key.get ( ), shown.get ( ), edited );

			gui::grow ( ui, place, 1.0f );
			gui::end ( ui );

			if ( committed && !( edited == shown ) ) {

				stock::writer line;

				line.add ( "field_set id=@" ).natural ( made.selected ).add ( " field=" ).add ( key.get ( ) ).add ( " values=\"" );

				for ( int32_t i = 0; i < edited.size ( ); i++ ) {

					if ( edited [ i ] == '"' || edited [ i ] == '\\' )
						line.letter ( '\\' );

					line.letter ( edited [ i ] );

				}

				line.letter ( '"' );
				pending = stock::text ( line.get ( ), line.size ( ) );

			}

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

stock::text workshop::views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at ) {

	stock::lines_writer out;

	world::scene_write_field ( in, field, at, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	return written.starts ( " " ) ? written.part ( 1, written.size ( ) - 1 ) : written;

}