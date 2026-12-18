#include "workshop/views/inspector/inspector.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::views_inspector ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "inspector", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, side, 1.0f );
	gui::label ( ui, "Inspector", gui::tone::TEXT_DIM );

	world::entity one = made.doc && made.selected ? journal_entity ( *made.doc, made.selected ) : world::entity ( );

	if ( !one.valid ( ) ) {

		gui::label ( ui, "Nothing selected", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	const world::world& in = *made.doc->in;
	stock::writer title;

	title.add ( views_entity_name ( in, one ) ).add ( "   @" ).natural ( made.selected );
	gui::label ( ui, title.get ( ) );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		if ( !world::scene_saved ( in, type ) || !world::world_has ( in, one, type ) )
			continue;

		const world::type_record& record = in.types.types [ type ];
		const uint8_t* cell = world::world_read ( in, one, type );
		gui::panel ( ui, record.name.get ( ), gui::tone::RAISED, made.look.space_small, made.look.space );
		gui::label ( ui, record.name.get ( ) );

		for ( int32_t f = 0; cell && f < record.fields.count ( ); f++ ) {

			const world::field_record& field = record.fields [ f ];

			gui::row ( ui, field.name.get ( ), made.look.space );

			int32_t name = gui::label ( ui, field.name.get ( ), gui::tone::TEXT_DIM );

			gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
			gui::label ( ui, views_field_text ( in, field, cell + field.offset ).get ( ) );
			gui::end ( ui );

		}

		gui::end ( ui );

	}

	gui::end ( ui );

}

stock::text workshop::views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at ) {

	stock::lines_writer out;

	world::scene_write_field ( in, field, at, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	return written.starts ( " " ) ? written.part ( 1, written.size ( ) - 1 ) : written;

}