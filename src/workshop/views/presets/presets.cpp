#include "workshop/views/presets/presets.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/adding/adding.h"
#include "workshop/naming/naming.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/writer/writer.h"

void workshop::views_presets ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "presets", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text wanted;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float most = last && last->width > 0.0f ? last->width - made.look.space * 2.0f : PRESETS_TEXT_MOST;

	gui::grow ( ui, box, 1.0f );

	if ( !made.doc || !made.at ) {

		gui::label ( ui, "No scene is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	stock::text folder = presetting_folder ( *made.at );

	if ( folder.empty ( ) ) {

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Presets are kept in a project; open one to keep components as presets" ), most ).get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	presetting_state& kept = made.presets;

	if ( kept.stale || !( kept.read_for == folder ) ) {

		presetting_list ( folder, kept.files );
		kept.read_for = folder;
		kept.stale = false;

	}

	views_presets_bar ( made, most, wanted );

	if ( kept.files.empty ( ) ) {

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "No presets yet. A preset keeps a component's values under a name, to apply to other entities or to start new ones from." ), most ).get ( ), gui::tone::TEXT_DIM );

	} else {

		int32_t list = gui::scroller ( ui, "preset rows", made.look.space_small );

		gui::grow ( ui, list, 1.0f );

		for ( int32_t i = 0; i < kept.files.count ( ); i++ ) {

			const preset_file& file = kept.files [ i ];

			if ( file.type.starts ( TUNING_PRESETS ) )
				continue;

			int32_t count = file.presets.count ( );
			int32_t folded = kept.folded.find ( file.type );
			stock::writer total;

			total.number ( count ).add ( count == 1 ? " preset" : " presets" );

			if ( gui::fold ( ui, "preset type", naming_label ( file.type.get ( ) ).get ( ), "", total.get ( ), folded < 0, i ) ) {

				if ( folded >= 0 )
					kept.folded.remove ( folded );
				else
					kept.folded.push ( file.type );

			}

			for ( int32_t k = 0; folded < 0 && k < count; k++ )
				views_presets_row ( made, file, file.presets [ k ], wanted );

		}

		gui::end ( ui );

	}

	gui::end ( ui );

	if ( !wanted.empty ( ) ) {

		if ( wanted.starts ( "preset_save" ) )
			kept.typed = stock::text ( );

		shell_act ( made, wanted.get ( ) );

	}

}

void workshop::views_presets_bar ( shell& made, float most, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const world::world* in = made.doc ? made.doc->in : nullptr;
	world::entity one = in && made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );

	if ( !one.valid ( ) ) {

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Select an entity to keep one of its components as a preset" ), most ).get ( ), gui::tone::TEXT_DIM );

		return;

	}

	stock::list < stock::text > names;
	stock::list < stock::text > titles;
	int32_t shown = 0;
	int32_t picked = -1;

	for ( int32_t type = 0; type < in->types.types.count ( ); type++ ) {

		const world::type_record& record = in->types.types [ type ];

		if ( !world::scene_saved ( *in, type ) || type == in->types.name || record.fields.empty ( ) || !world::world_has ( *in, one, type ) )
			continue;

		if ( record.name == made.presets.chosen )
			shown = names.count ( );

		names.push ( record.name );
		titles.push ( naming_label ( record.name.get ( ) ) );

	}

	if ( names.empty ( ) )
		return;

	made.presets.chosen = names [ shown ];

	int32_t bar = gui::row ( ui, "presets bar", made.look.space );
	stock::text typed;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( gui::choice ( ui, "preset component", titles [ shown ].get ( ), titles, picked ) && picked >= 0 && picked < names.count ( ) )
		made.presets.chosen = names [ picked ];

	int32_t field = ui.nodes.count ( );
	gui::field_end named = gui::text_field ( ui, "preset name", made.presets.typed.get ( ), typed );

	gui::field_hint ( ui, field, "Name of a new preset" );
	gui::grow ( ui, field, 1.0f );

	if ( gui::field_kept ( named ) )
		made.presets.typed = typed;

	if ( ( shell_button ( made, "Save preset", "preset_save" ) || named == gui::field_end::ENTERED ) && !made.presets.typed.empty ( ) )
		wanted = action_line ( "preset_save" ).entity ( "id", made.selected ).text ( "type", made.presets.chosen ).text ( "name", made.presets.typed ).take ( );

	gui::end ( ui );

}

void workshop::views_presets_row ( shell& made, const preset_file& file, const preset_record& one, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::writer key;
	bool fallback = file.fallback == one.name;

	key.add ( "preset " ).add ( file.type ).letter ( ' ' ).add ( one.name );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::icon ( ui, "kind", views_adding_glyph ( file.type ), ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t named = gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT );

	gui::grow ( ui, named, 1.0f );
	ui.nodes [ named ].cut_end = true;

	if ( fallback )
		gui::label ( ui, "Default", gui::tone::ACCENT );

	if ( shell_icon_tool ( made, "Apply to the selected entities", "preset_apply", gui::glyph::CHECK, gui::tone::TEXT_DIM, !made.chosen.empty ( ) && !made.play.playing ) )
		wanted = action_line ( "preset_apply" ).text ( "type", file.type ).text ( "name", one.name ).take ( );

	if ( shell_icon_tool ( made, fallback ? "Stop starting new components from this preset" : "Start new components from this preset", "preset_default", gui::glyph::PIN, fallback ? gui::tone::ACCENT : gui::tone::TEXT_DIM ) )
		wanted = action_line ( "preset_default" ).text ( "type", file.type ).text ( "name", fallback ? stock::text ( ) : one.name ).take ( );

	if ( shell_icon_tool ( made, "Delete this preset", "preset_delete", gui::glyph::REMOVE, gui::tone::TEXT_DIM ) )
		wanted = action_line ( "preset_delete" ).text ( "type", file.type ).text ( "name", one.name ).take ( );

	gui::end ( ui );

}