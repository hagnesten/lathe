#include "workshop/actions/actions.h"
#include "workshop/shipping/shipping.h"
#include "workshop/logbook/logbook.h"
#include "workshop/sketchbook/sketchbook.h"
#include "workshop/commanding/commanding.h"
#include "workshop/playing/playing.h"
#include "workshop/noting/noting.h"
#include "workshop/networking/networking.h"
#include "workshop/gauging/gauging.h"
#include "workshop/chopping/chopping.h"
#include "workshop/hollowing/hollowing.h"
#include "workshop/landscaping/landscaping.h"
#include "workshop/paving/paving.h"
#include "workshop/plugging/plugging.h"
#include "workshop/scattering/scattering.h"
#include "workshop/blocking/blocking.h"
#include "workshop/lettering/lettering.h"
#include "workshop/ranking/ranking.h"
#include "workshop/auditing/auditing.h"
#include "workshop/directing/directing.h"
#include "workshop/surveying/surveying.h"
#include "workshop/overseeing/overseeing.h"
#include "workshop/stepping/stepping.h"
#include "workshop/stilling/stilling.h"
#include "workshop/hairs/hairs.h"
#include "workshop/reels/reels.h"
#include "workshop/sharing/orders/orders.h"
#include "workshop/assisting/assisting.h"
#include "workshop/early/early.h"
#include "workshop/guessing/guessing.h"
#include "workshop/unseen/unseen.h"
#include "workshop/shooting/shooting.h"
#include "workshop/stowing/stowing.h"
#include "workshop/templating/templating.h"
#include "workshop/patterning/patterning.h"
#include "workshop/placing/placing.h"
#include "workshop/labeling/labeling.h"
#include "workshop/remarks/remarks.h"
#include "workshop/rows/rows.h"
#include "workshop/singles/singles.h"
#include "workshop/selecting/selecting.h"
#include "workshop/recalling/recalling.h"
#include "workshop/paning/paning.h"
#include "workshop/beckoning/beckoning.h"
#include "workshop/pinning/pinning.h"
#include "workshop/tooling/tooling.h"
#include "workshop/arranging/arranging.h"
#include "workshop/browsing/browsing.h"
#include "workshop/filing/filing.h"
#include "workshop/sketching/sketching.h"
#include "workshop/imports/imports.h"
#include "workshop/introducing/introducing.h"
#include "workshop/retaining/retaining.h"
#include "workshop/retaking/retaking.h"
#include "workshop/parting/parting.h"
#include "workshop/raising/raising.h"
#include "workshop/ruling/ruling.h"
#include "workshop/tuning/tuning.h"
#include "workshop/weighing/weighing.h"
#include "workshop/exporting/exporting.h"
#include "workshop/fusing/fusing.h"
#include "workshop/linking/linking.h"
#include "workshop/parcels/parcels.h"
#include "workshop/committing/committing.h"
#include "workshop/history/history.h"
#include "workshop/configuring/configuring.h"
#include "workshop/finding/finding.h"
#include "workshop/opening/opening.h"
#include "workshop/scening/scening.h"
#include "workshop/keying/keying.h"
#include "workshop/enlisting/enlisting.h"
#include "workshop/equipping/equipping.h"
#include "workshop/makers/makers.h"
#include "workshop/making/making.h"
#include "workshop/placeholding/placeholding.h"
#include "workshop/splitting/splitting.h"
#include "workshop/cels/cels.h"
#include "workshop/dicing/dicing.h"
#include "workshop/fronting/fronting.h"
#include "workshop/regioning/regioning.h"
#include "workshop/staying/staying.h"
#include "workshop/stenciling/stenciling.h"
#include "workshop/flattening/flattening.h"
#include "workshop/editors/editors.h"
#include "workshop/inking/inking.h"
#include "workshop/livery/livery.h"
#include "workshop/phrasing/phrasing.h"
#include "workshop/building/building.h"
#include "workshop/hiding/hiding.h"
#include "workshop/switching/switching.h"
#include "workshop/leading/leading.h"
#include "workshop/tagging/tagging.h"
#include "workshop/measuring/measuring.h"
#include "workshop/layering/layering.h"
#include "workshop/shelving/shelving.h"
#include "workshop/revisiting/revisiting.h"
#include "workshop/bookmarking/bookmarking.h"
#include "workshop/presetting/presetting.h"
#include "workshop/ahead/ahead.h"
#include "workshop/columning/columning.h"
#include "workshop/tutoring/tutoring.h"
#include "workshop/ordering/ordering.h"
#include "workshop/turning/turning.h"
#include "workshop/previewing/previewing.h"
#include "workshop/pacing/pacing.h"
#include "workshop/handsets/handsets.h"
#include "workshop/revealing/revealing.h"
#include "workshop/flashing/flashing.h"
#include "workshop/interfacing/interfacing.h"
#include "workshop/display/display.h"
#include "workshop/stamps/stamps.h"
#include "workshop/tiles/tiles.h"
#include "workshop/tilesheets/tilesheets.h"
#include "workshop/tileplaces/tileplaces.h"
#include "workshop/lampwork/lampwork.h"
#include "workshop/grains/grains.h"
#include "workshop/sheets/sheets.h"
#include "workshop/layers/layers.h"
#include "workshop/levels/levels.h"
#include "workshop/wayfinding/wayfinding.h"
#include "workshop/charts/charts.h"
#include "workshop/echoing/echoing.h"
#include "workshop/rigging/rigging.h"
#include "workshop/molding/molding.h"
#include "workshop/webbing/webbing.h"
#include "workshop/weighting/weighting.h"
#include "workshop/contouring/contouring.h"
#include "workshop/skeletons/skeletons.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/resting/resting.h"
#include "workshop/profiling/profiling.h"
#include "workshop/bodies/bodies.h"
#include "workshop/dolls/dolls.h"
#include "workshop/faces/faces.h"
#include "workshop/fits/fits.h"
#include "workshop/fleshing/fleshing.h"
#include "workshop/outfitting/outfitting.h"
#include "workshop/figures/figures.h"
#include "world/records/records.h"
#include "workshop/machining/machining.h"
#include "workshop/choices/choices.h"
#include "workshop/composing/composing.h"
#include "workshop/wiring/wiring.h"
#include "workshop/roving/roving.h"
#include "workshop/deciding/deciding.h"
#include "workshop/enacting/enacting.h"
#include "workshop/paging/paging.h"
#include "workshop/proving/proving.h"
#include "workshop/modding/modding.h"
#include "workshop/items/items.h"
#include "workshop/rehearsing/rehearsing.h"
#include "workshop/stances/stances.h"
#include "workshop/grips/grips.h"
#include "workshop/gestures/gestures.h"
#include "workshop/scripting/scripting.h"
#include "workshop/driving/driving.h"
#include "workshop/mixing/mixing.h"
#include "workshop/looking/looking.h"
#include "workshop/bindings/bindings.h"
#include "workshop/toning/toning.h"
#include "workshop/translating/translating.h"
#include "workshop/harvesting/harvesting.h"
#include "workshop/exchanging/exchanging.h"
#include "workshop/cutting/cutting.h"
#include "workshop/trying/trying.h"
#include "workshop/acting/acting.h"
#include "workshop/testing/testing.h"
#include "workshop/gathering/gathering.h"
#include "workshop/motioning/motioning.h"
#include "workshop/surfacing/surfacing.h"
#include "workshop/planting/planting.h"
#include "workshop/swatches/swatches.h"
#include "workshop/graphing/graphing.h"
#include "workshop/filming/filming.h"
#include "workshop/vaults/vaults.h"
#include "workshop/whitening/whitening.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"

const char* workshop::action_values::get ( const char* name ) const {

	for ( int32_t i = 0; i < names.count ( ); i++ )
		if ( names [ i ] == name )
			return values [ i ].get ( );

	return nullptr;

}

bool workshop::action_values::has ( const char* name ) const {

	for ( const stock::text& one : left_out )
		if ( one == name )
			return false;

	return get ( name ) != nullptr;

}

stock::text workshop::actions_fault ( const action_registry& registry, const action_definition& made ) {

	if ( !actions_name_fine ( made.name.get ( ) ) || !made.run || made.title.empty ( ) )
		return stock::text ( "an action needs a lowercase name of letters, digits and underscores, a title and a run function" );

	if ( actions_find ( registry, made.name.get ( ) ) )
		return stock::text ( stock::writer ( ).add ( "an action named " ).add ( made.name ).add ( " is already registered" ).get ( ) );

	for ( int32_t i = 0; i < made.arguments.count ( ); i++ ) {

		if ( !actions_name_fine ( made.arguments [ i ].name.get ( ) ) || ( made.arguments [ i ].kind == argument_kind::CHOICE && made.arguments [ i ].choices.empty ( ) ) )
			return stock::text ( "every argument needs a fine name, and a choice needs its choices" );

		for ( int32_t j = 0; j < i; j++ )
			if ( made.arguments [ i ].name == made.arguments [ j ].name )
				return stock::text ( "two arguments share a name" );

	}

	return stock::text ( );

}

bool workshop::actions_register ( action_registry& registry, const action_definition& made, stock::text& why ) {

	why = actions_fault ( registry, made );

	if ( !why.empty ( ) ) {

		if ( registry.fault.empty ( ) )
			registry.fault = stock::text ( stock::writer ( ).add ( made.name ).add ( ": " ).add ( why ).get ( ) );

		return false;

	}

	registry.actions.push ( made );
	registry.actions.back ( ).standard = made.shortcut;

	return true;

}

void workshop::actions_row ( action_registry& registry, const action_row& row ) {

	action_definition made;
	stock::text why;

	made.name = stock::text ( row.name );
	made.title = stock::text ( row.title );
	made.shape = row.shape;
	made.description = stock::text ( row.description );
	made.menu = stock::text ( row.menu );
	made.shortcut = stock::text ( row.shortcut );
	made.keywords = stock::text ( row.keywords );
	made.many = stock::text ( row.many );
	made.needs = row.needs;
	made.journaled = row.journaled;
	made.run = row.run;

	for ( const argument_row& one : row.arguments ) {

		if ( !one.name )
			break;

		action_argument argument;

		argument.name = stock::text ( one.name );
		argument.kind = one.kind;
		argument.tip = stock::text ( one.tip );
		argument.required = one.required;
		argument.fallback = stock::text ( one.fallback );
		argument.least = one.least;
		argument.most = one.most;
		argument.listed = one.listed;

		for ( const char* word = one.choices; *word; ) {

			int32_t size = 0;

			while ( word [ size ] && word [ size ] != ' ' )
				size++;

			argument.choices.push ( stock::text ( word, size ) );
			word += word [ size ] ? size + 1 : size;

		}

		made.arguments.push ( argument );

	}

	actions_register ( registry, made, why );

}

const workshop::action_definition* workshop::actions_find ( const action_registry& registry, const char* name ) {

	stock::text wanted ( name ? name : "" );

	if ( wanted.starts ( ACTION_TOOL_PREFIX ) )
		wanted = wanted.part ( 6, wanted.size ( ) - 6 );

	for ( const action_definition& one : registry.actions )
		if ( one.name == wanted )
			return &one;

	return nullptr;

}

bool workshop::actions_parse ( const char* line, stock::text& name, action_values& out, stock::text& why ) {

	stock::text whole ( line ? line : "" );
	int32_t at = 0;
	int32_t size = whole.size ( );

	out = action_values ( );

	auto blank = [ & ] ( ) {

		while ( at < size && ( whole [ at ] == ' ' || whole [ at ] == '\t' ) )
			at++;

	};

	blank ( );

	int32_t start = at;

	while ( at < size && whole [ at ] != ' ' && whole [ at ] != '\t' )
		at++;

	name = whole.part ( start, at - start );

	if ( name.empty ( ) ) {

		why = stock::text ( "the line names no action" );

		return false;

	}

	while ( true ) {

		blank ( );

		if ( at >= size )
			return true;

		start = at;

		while ( at < size && whole [ at ] != '=' && whole [ at ] != ' ' )
			at++;

		if ( at >= size || whole [ at ] != '=' || at == start ) {

			why = stock::text ( "arguments are written as name=value" );

			return false;

		}

		stock::text key = whole.part ( start, at - start );
		stock::writer value;

		at++;

		if ( at < size && whole [ at ] == '"' ) {

			at++;

			bool closed = false;

			while ( at < size ) {

				char letter = whole [ at++ ];

				if ( letter == '\\' && at < size ) {

					value.letter ( whole [ at++ ] );

					continue;

				}

				if ( letter == '"' ) {

					closed = true;

					break;

				}

				value.letter ( letter );

			}

			if ( !closed ) {

				why = stock::text ( "a quoted value is never closed" );

				return false;

			}

		} else {

			while ( at < size && whole [ at ] != ' ' && whole [ at ] != '\t' )
				value.letter ( whole [ at++ ] );

		}

		out.names.push ( key );
		out.values.push ( stock::text ( value.get ( ), value.size ( ) ) );

	}

}

bool workshop::actions_check ( const action_definition& one, const action_values& given, action_values& out, stock::text& why ) {

	out = action_values ( );

	for ( const stock::text& name : given.names ) {

		bool known = false;

		for ( const action_argument& argument : one.arguments )
			known = known || argument.name == name;

		if ( !known ) {

			why = stock::text ( stock::writer ( ).add ( one.name ).add ( " takes no argument named " ).add ( name ).get ( ) );

			return false;

		}

	}

	for ( const action_argument& argument : one.arguments ) {

		const char* value = given.get ( argument.name.get ( ) );
		bool absent = !value || ( !value [ 0 ] && argument.kind != argument_kind::TEXT );
		stock::text kept ( absent ? argument.fallback.get ( ) : value );
		stock::writer said;

		if ( absent && argument.required ) {

			why = stock::text ( said.add ( one.name ).add ( " needs " ).add ( argument.name ).get ( ) );

			return false;

		}

		bool fine = true;

		if ( !kept.empty ( ) ) {

			switch ( argument.kind ) {

				case argument_kind::NUMBER: {

					double number = 0.0;
					stock::scanned read = stock::scan_real ( kept.get ( ), kept.size ( ), number );

					fine = read.fine && read.used == kept.size ( ) && number >= argument.least && number <= argument.most;

					break;

				}

				case argument_kind::WHOLE: {

					int64_t number = 0;
					stock::scanned read = stock::scan_number ( kept.get ( ), kept.size ( ), number );

					fine = read.fine && read.used == kept.size ( ) && static_cast < double > ( number ) >= argument.least && static_cast < double > ( number ) <= argument.most;

					break;

				}

				case argument_kind::TRUTH:

					fine = kept == "true" || kept == "false";

					break;

				case argument_kind::ENTITY:

					fine = kept == "none" || actions_id ( kept.get ( ) ) != 0;

					break;

				case argument_kind::CHOICE:

					fine = false;

					for ( const stock::text& choice : argument.choices )
						fine = fine || choice == kept;

					break;

				default:
					break;

			}

		}

		if ( !fine ) {

			why = stock::text ( said.add ( argument.name ).add ( " has a value it cannot take: " ).add ( kept ).get ( ) );

			return false;

		}

		out.names.push ( argument.name );
		out.values.push ( kept );

		if ( absent )
			out.left_out.push ( argument.name );

	}

	return true;

}

bool workshop::actions_needs_met ( const action_definition& one, const action_context& at, stock::text& why ) {

	if ( ( one.needs & ACTION_NEEDS_DOCUMENT ) && !at.doc ) {

		why = stock::text ( "this needs an open scene" );

		return false;

	}

	if ( one.journaled && ( one.needs & ACTION_NEEDS_DOCUMENT ) && at.sharing && !sharing_editable ( *at.sharing ) ) {

		why = stock::text ( "the host has not let you change this scene" );

		return false;

	}

	if ( ( one.needs & ACTION_NEEDS_SELECTION ) && at.selection.empty ( ) ) {

		why = stock::text ( "this needs a selection" );

		return false;

	}

	if ( ( one.needs & ACTION_NEEDS_STOPPED ) && at.playing ) {

		why = stock::text ( "this cannot run while the game plays" );

		return false;

	}

	if ( ( one.needs & ACTION_NEEDS_PROJECT ) && !at.game ) {

		why = stock::text ( "this needs an open project; start the editor with --project" );

		return false;

	}

	if ( ( one.needs & ACTION_NEEDS_WINDOW ) && !at.layout ) {

		why = stock::text ( "this arranges the editor's window, so it needs lathe --editor" );

		return false;

	}

	if ( ( one.needs & ( ACTION_NEEDS_PLAY_WORLD | ACTION_NEEDS_PLAYING ) ) && ( !at.play || !at.modules ) ) {

		why = stock::text ( "this needs a place to play; the editor and lathe --mcp have one" );

		return false;

	}

	if ( ( one.needs & ACTION_NEEDS_PLAYING ) && !at.play->playing ) {

		why = stock::text ( "this needs the game to be playing; run play_start first" );

		return false;

	}

	return true;

}

workshop::action_result workshop::actions_run ( const action_registry& registry, action_context& at, const char* name, const action_values& given ) {

	action_result result;
	const action_definition* one = actions_find ( registry, name );
	action_values checked;
	stock::text why;

	if ( !one ) {

		result.message = stock::text ( stock::writer ( ).add ( "there is no action named " ).add ( name ? name : "" ).get ( ) );

		return result;

	}

	if ( !actions_needs_met ( *one, at, why ) || !actions_check ( *one, given, checked, why ) ) {

		result.message = why;

		return result;

	}

	bool journal = one->journaled && at.doc && !at.doc->open;
	bool settled = resting_settle ( at );

	if ( journal )
		journal_begin ( *at.doc, one->title.get ( ), at.actor.get ( ) );

	at.running = one->name;
	result.fine = one->run ( at, checked, result );

	if ( settled )
		keyframes_pose ( at );

	if ( result.fine && at.tutoring )
		tutoring_heard ( *at.tutoring, one->name );

	if ( journal ) {

		if ( result.fine )
			journal_end ( *at.doc );
		else
			journal_cancel ( *at.doc );

		if ( !at.doc->trouble.empty ( ) )
			result.message = stock::writer ( ).add ( result.message ).add ( result.message.empty ( ) ? "" : "; " ).add ( at.doc->trouble ).take ( );

		at.doc->trouble = stock::text ( );

	}

	if ( !result.fine && result.message.empty ( ) && at.doc )
		result.message = at.doc->problem;

	return result;

}

workshop::action_result workshop::actions_command ( const action_registry& registry, action_context& at, const char* line ) {

	stock::text name;
	action_values given;
	action_result result;

	if ( !actions_parse ( line, name, given, result.message ) )
		return result;

	return actions_run ( registry, at, name.get ( ), given );

}

void workshop::actions_schema ( const action_definition& one, stock::json_writer& out ) {

	stock::writer tool;

	tool.add ( ACTION_TOOL_PREFIX ).add ( one.name );
	stock::json_begin_object ( out );
	stock::json_key ( out, "name" );
	stock::json_write_text ( out, tool.get ( ) );
	stock::json_key ( out, "description" );
	stock::json_write_text ( out, one.description.empty ( ) ? one.title.get ( ) : one.description.get ( ) );
	stock::json_key ( out, "inputSchema" );
	stock::json_begin_object ( out );
	stock::json_key ( out, "type" );
	stock::json_write_text ( out, "object" );
	stock::json_key ( out, "properties" );
	stock::json_begin_object ( out );

	for ( const action_argument& argument : one.arguments ) {

		const char* kinds [ 6 ] = { "string", "number", "integer", "boolean", "string", "string" };

		stock::json_key ( out, argument.name.get ( ) );
		stock::json_begin_object ( out );
		stock::json_key ( out, "type" );
		stock::json_write_text ( out, kinds [ static_cast < int32_t > ( argument.kind ) % 6 ] );

		if ( !argument.tip.empty ( ) ) {

			stock::json_key ( out, "description" );
			stock::json_write_text ( out, argument.tip.get ( ) );

		}

		if ( argument.kind == argument_kind::CHOICE ) {

			stock::json_key ( out, "enum" );
			stock::json_begin_list ( out );

			for ( const stock::text& choice : argument.choices )
				stock::json_write_text ( out, choice.get ( ) );

			stock::json_end ( out );

		}

		if ( argument.kind == argument_kind::ENTITY ) {

			stock::json_key ( out, "pattern" );
			stock::json_write_text ( out, "^@?[0-9]+$|^none$" );

		}

		stock::json_end ( out );

	}

	stock::json_end ( out );
	stock::json_key ( out, "required" );
	stock::json_begin_list ( out );

	for ( const action_argument& argument : one.arguments )
		if ( argument.required )
			stock::json_write_text ( out, argument.name.get ( ) );

	stock::json_end ( out );
	stock::json_end ( out );
	stock::json_end ( out );

}

void workshop::actions_tools ( const action_registry& registry, stock::json_writer& out ) {

	stock::json_begin_list ( out );

	for ( const action_definition& one : registry.actions )
		actions_schema ( one, out );

	stock::json_end ( out );

}

int32_t workshop::actions_search ( const action_registry& registry, const action_context& at, const char* query, bool only_ready, stock::list < const action_definition* >& out ) {

	stock::writer lowered;
	const char* letters = query ? query : "";

	out.clear ( );

	for ( int32_t i = 0; letters [ i ]; i++ )
		lowered.letter ( letters [ i ] >= 'A' && letters [ i ] <= 'Z' ? static_cast < char > ( letters [ i ] + 32 ) : letters [ i ] );

	stock::text wanted ( lowered.get ( ), lowered.size ( ) );

	for ( const action_definition& one : registry.actions ) {

		stock::text why;

		if ( only_ready && !actions_needs_met ( one, at, why ) )
			continue;

		stock::writer haystack;

		haystack.add ( one.name ).letter ( ' ' ).add ( one.title ).letter ( ' ' ).add ( one.keywords );

		stock::writer folded;

		for ( int32_t i = 0; i < haystack.size ( ); i++ ) {

			char letter = haystack.get ( ) [ i ];

			folded.letter ( letter >= 'A' && letter <= 'Z' ? static_cast < char > ( letter + 32 ) : letter );

		}

		if ( wanted.empty ( ) || stock::text ( folded.get ( ), folded.size ( ) ).find ( wanted.get ( ) ) >= 0 )
			out.push ( &one );

		if ( out.count ( ) >= ACTION_FOUND_MOST )
			break;

	}

	return out.count ( );

}

bool workshop::actions_name_fine ( const char* name ) {

	if ( !name || !name [ 0 ] || ( name [ 0 ] >= '0' && name [ 0 ] <= '9' ) )
		return false;

	for ( int32_t i = 0; name [ i ]; i++ )
		if ( !( ( name [ i ] >= 'a' && name [ i ] <= 'z' ) || ( name [ i ] >= '0' && name [ i ] <= '9' ) || name [ i ] == '_' ) )
			return false;

	return true;

}

workshop::action_argument workshop::actions_argument ( const char* name, argument_kind kind, const char* tip, bool required, const char* fallback ) {

	action_argument made;

	made.name = stock::text ( name );
	made.kind = kind;
	made.tip = stock::text ( tip ? tip : "" );
	made.required = required;
	made.fallback = stock::text ( fallback ? fallback : "" );

	return made;

}

stock::text workshop::actions_quoted ( const stock::text& value ) {

	stock::writer line;

	line.letter ( '"' );

	for ( int32_t i = 0; i < value.size ( ); i++ ) {

		if ( value [ i ] == '"' || value [ i ] == '\\' )
			line.letter ( '\\' );

		line.letter ( value [ i ] );

	}

	line.letter ( '"' );

	return stock::text ( line.get ( ), line.size ( ) );

}

uint64_t workshop::actions_id ( const char* value ) {

	stock::text whole ( value ? value : "" );
	uint64_t id = 0;

	if ( whole.starts ( "@" ) )
		whole = whole.part ( 1, whole.size ( ) - 1 );

	stock::scanned read = stock::scan_natural ( whole.get ( ), whole.size ( ), id );

	return read.fine && read.used == whole.size ( ) ? id : 0;

}

void workshop::actions_builtin ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id", .required = true };
	const argument_row type = { .name = "type", .tip = "The component's type name", .required = true };
	const action_row rows [ ] = {
		{
			.name = "entity_create",
			.title = "Create entity",
			.shape = gui::glyph::ADD,
			.description = "Creates an entity in the open scene, optionally under a parent, and returns its id.",
			.menu = "Entity/Create",
			.shortcut = "Ctrl+Shift+N",
			.keywords = "new add spawn",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_entity_create,
			.arguments = { { .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to create it under, as @id; none for the top", .fallback = "none" } }
		},
		{
			.name = "entity_destroy",
			.title = "Destroy entity",
			.shape = gui::glyph::REMOVE,
			.description = "Destroys an entity that has no children.",
			.menu = "Entity/Destroy",
			.shortcut = "Delete",
			.keywords = "delete remove",
			.many = "selection_destroy",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_entity_destroy,
			.arguments = { id }
		},
		{
			.name = "entity_move",
			.title = "Move entity",
			.shape = gui::glyph::HIERARCHY,
			.description = "Moves an entity under another, or to the top of the scene.",
			.menu = "Entity/Move",
			.keywords = "parent reparent hierarchy",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_entity_move,
			.arguments = {
				id,
				{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The new parent, as @id; none for the top", .fallback = "none" },
				{ .name = "order", .kind = argument_kind::WHOLE, .tip = "Its place among the parent's children", .fallback = "0", .least = 0.0 },
				{ .name = "keep", .kind = argument_kind::TRUTH, .tip = "true keeps it where it stands in the world, changing its own position, turn and size to suit the new parent; false keeps its own values, so it moves with the parent", .fallback = "true" }
			}
		},
		{
			.name = "entity_rename",
			.title = "Rename entity",
			.shape = gui::glyph::RENAME,
			.description = "Names an entity, adding its name component if it has none.",
			.menu = "Entity/Rename",
			.keywords = "name title label call",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_entity_rename,
			.arguments = { id, { .name = "name", .tip = "Its new name", .required = true } }
		},
		{
			.name = "component_add",
			.title = "Add component",
			.shape = gui::glyph::ADD,
			.description = "Adds a component with its default values.",
			.menu = "Component/Add",
			.keywords = "attach",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_component_add,
			.arguments = { id, type }
		},
		{
			.name = "component_remove",
			.title = "Remove component",
			.shape = gui::glyph::REMOVE,
			.description = "Removes a component from an entity.",
			.menu = "Component/Remove",
			.keywords = "detach delete",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_component_remove,
			.arguments = { id, type }
		},
		{
			.name = "component_json",
			.title = "Read component as JSON",
			.description = "Returns a component's values as a JSON object.",
			.menu = "Component/JSON/Read as JSON",
			.keywords = "export copy text",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = actions_component_json,
			.arguments = { id, type }
		},
		{
			.name = "component_fill",
			.title = "Fill component from JSON",
			.description = "Sets a component's fields from a JSON object, adding the component if needed. Nothing changes if any value does not fit.",
			.menu = "Component/JSON/Fill from JSON",
			.keywords = "import paste values",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_component_fill,
			.arguments = { id, type, { .name = "json", .tip = "The values as a JSON object of field names; fields left out keep theirs", .required = true } }
		},
		{
			.name = "field_set",
			.title = "Set field",
			.description = "Sets one field of a component, adding the component if needed.",
			.menu = "Component/Set field",
			.keywords = "value property change",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = actions_field_set,
			.arguments = {
				id,
				{ .name = "field", .tip = "The field, as type.field", .required = true },
				{ .name = "values", .tip = "The value or values, written as in scene files", .required = true }
			}
		},
		{
			.name = "edit_undo",
			.title = "Undo",
			.shape = gui::glyph::UNDO,
			.description = "Undoes the last step.",
			.menu = "Edit/Undo",
			.shortcut = "Ctrl+Z",
			.keywords = "back revert",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = actions_edit_undo
		},
		{
			.name = "edit_redo",
			.title = "Redo",
			.shape = gui::glyph::REDO,
			.description = "Redoes the last undone step.",
			.menu = "Edit/Redo",
			.shortcut = "Ctrl+Y",
			.keywords = "again forward",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = actions_edit_redo
		}
	};

	actions_rows ( registry, rows );
	playing_register ( registry );
	logbook_register ( registry );
	sketchbook_register ( registry );
	commanding_register ( registry );
	networking_register ( registry );
	reels_register ( registry );
	hairs_register ( registry );
	orders_register ( registry );
	assisting_register ( registry );
	shooting_register ( registry );
	guessing_register ( registry );
	early_register ( registry );
	unseen_register ( registry );
	keeping_register ( registry );
	takes_register ( registry );
	stowing_register ( registry );
	templating_register ( registry );
	patterning_register ( registry );
	placing_register ( registry );
	labeling_register ( registry );
	remarks_register ( registry );
	rows_register ( registry );
	translating_register ( registry );
	harvesting_register ( registry );
	exchanging_register ( registry );
	singles_register ( registry );
	selecting_register ( registry );
	recalling_register ( registry );
	paning_register ( registry );
	beckoning_register ( registry );
	pinning_register ( registry );
	tooling_register ( registry );
	shipping_register ( registry );
	weighing_register ( registry );
	arranging_register ( registry );
	browsing_register ( registry );
	filing_register ( registry );
	sketching_register ( registry );
	imports_register ( registry );
	tuning_register ( registry );
	ruling_register ( registry );
	parting_register ( registry );
	introducing_register ( registry );
	retaining_register ( registry );
	linking_register ( registry );
	parcels_register ( registry );
	exporting_register ( registry );
	fusing_register ( registry );
	committing_register ( registry );
	history_register ( registry );
	configuring_register ( registry );
	finding_register ( registry );
	opening_register ( registry );
	scening_register ( registry );
	keying_register ( registry );
	makers_register ( registry );
	vaults_register ( registry );
	filming_register ( registry );
	making_register ( registry );
	placeholding_register ( registry );
	enlisting_register ( registry );
	equipping_register ( registry );
	splitting_register ( registry );
	fronting_register ( registry );
	stenciling_register ( registry );
	cels_register ( registry );
	dicing_register ( registry );
	flattening_register ( registry );
	editors_register ( registry );
	testing_register ( registry );
	acting_register ( registry );
	inking_register ( registry );
	livery_register ( registry );
	phrasing_register ( registry );
	building_register ( registry );
	hiding_register ( registry );
	switching_register ( registry );
	tagging_register ( registry );
	leading_register ( registry );
	measuring_register ( registry );
	layering_register ( registry );
	shelving_register ( registry );
	revisiting_register ( registry );
	bookmarking_register ( registry );
	noting_register ( registry );
	staying_register ( registry );
	regioning_register ( registry );
	presetting_register ( registry );
	ahead_register ( registry );
	columning_register ( registry );
	tutoring_register ( registry );
	ordering_register ( registry );
	turning_register ( registry );
	pacing_register ( registry );
	handsets_register ( registry );
	stilling_register ( registry );
	revealing_register ( registry );
	interfacing_register ( registry );
	flashing_register ( registry );
	previewing_register ( registry );
	whitening_register ( registry );
	display_register ( registry );
	tiles_register ( registry );
	lampwork_register ( registry );
	stamps_register ( registry );
	tilesheets_register ( registry );
	tileplaces_register ( registry );
	grains_register ( registry );
	sheets_register ( registry );
	layers_register ( registry );
	levels_register ( registry );
	retaking_register ( registry );
	wayfinding_register ( registry );
	echoing_register ( registry );
	charts_register ( registry );
	rigging_register ( registry );
	skeletons_register ( registry );
	weighting_register ( registry );
	molding_register ( registry );
	webbing_register ( registry );
	contouring_register ( registry );
	keyframes_register ( registry );
	profiling_register ( registry );
	gauging_register ( registry );
	chopping_register ( registry );
	hollowing_register ( registry );
	landscaping_register ( registry );
	paving_register ( registry );
	blocking_register ( registry );
	lettering_register ( registry );
	ranking_register ( registry );
	auditing_register ( registry );
	directing_register ( registry );
	surveying_register ( registry );
	overseeing_register ( registry );
	plugging_register ( registry );
	scattering_register ( registry );
	stepping_register ( registry );
	figures_register ( registry );
	bodies_register ( registry );
	dolls_register ( registry );
	faces_register ( registry );
	fits_register ( registry );
	fleshing_register ( registry );
	outfitting_register ( registry );
	motioning_register ( registry );
	machining_register ( registry );
	choices_register ( registry );
	composing_register ( registry );
	wiring_register ( registry );
	roving_register ( registry );
	deciding_register ( registry );
	enacting_register ( registry );
	paging_register ( registry );
	proving_register ( registry );
	modding_register ( registry );
	rehearsing_register ( registry );
	items_register ( registry );
	stances_register ( registry );
	grips_register ( registry );
	gestures_register ( registry );
	scripting_register ( registry );
	mixing_register ( registry );
	bindings_register ( registry );
	toning_register ( registry );
	looking_register ( registry );
	cutting_register ( registry );
	trying_register ( registry );
	driving_register ( registry );
	gathering_register ( registry );
	surfacing_register ( registry );
	planting_register ( registry );
	swatches_register ( registry );
	graphing_register ( registry );
	raising_register ( registry );

}

bool workshop::actions_entity_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t parent = actions_id ( given.get ( "parent" ) );
	uint64_t id = journal_create ( *at.doc );

	if ( parent && !journal_move ( *at.doc, id, parent, 0 ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "created" );

	return true;

}

bool workshop::actions_entity_destroy ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );

	if ( !raising_clear ( *at.doc, id ) || !journal_destroy ( *at.doc, id ) )
		return false;

	out.message = stock::text ( "destroyed" );

	return true;

}

bool workshop::actions_entity_move ( action_context& at, const action_values& given, action_result& out ) {

	int64_t order = 0;
	const char* place = given.get ( "order" );
	const char* keep = given.get ( "keep" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	world::placed_transform stood = one.valid ( ) ? play::drawing_place ( *at.doc->in, one ) : world::placed_transform ( );

	stock::scan_number ( place, stock::length ( place ), order );

	if ( !journal_move ( *at.doc, id, actions_id ( given.get ( "parent" ) ), static_cast < int32_t > ( order ) ) )
		return false;

	if ( !( keep && stock::equal ( keep, "false" ) ) && !actions_keep_place ( *at.doc, id, stood ) )
		return false;

	out.message = stock::text ( "moved" );

	return true;

}

bool workshop::actions_keep_place ( document& doc, uint64_t id, const world::placed_transform& wanted ) {

	world::world& in = *doc.in;
	world::entity one = journal_entity ( doc, id );
	world::entity above = one.valid ( ) ? world::hierarchy_parent ( in, one ) : world::entity ( );
	world::placed_transform parent = above.valid ( ) ? play::drawing_place ( in, above ) : world::placed_transform ( );
	stock::quaternion back = stock::conjugate ( stock::normalize ( parent.rotation ) );
	stock::vector3 spread = stock::rotate ( back, stock::relative ( wanted.position, parent.position ) );
	stock::quaternion turn = stock::normalize ( back * stock::normalize ( wanted.rotation ) );
	float position [ 3 ] = { actions_ratio ( spread.x, parent.scale.x ), actions_ratio ( spread.y, parent.scale.y ), actions_ratio ( spread.z, parent.scale.z ) };
	float size [ 3 ] = { actions_ratio ( wanted.scale.x, parent.scale.x ), actions_ratio ( wanted.scale.y, parent.scale.y ), actions_ratio ( wanted.scale.z, parent.scale.z ) };
	bool flat = stock::abs ( turn.x ) < ACTIONS_LEVEL && stock::abs ( turn.y ) < ACTIONS_LEVEL;
	bool turned = !flat || stock::abs ( turn.z ) >= ACTIONS_LEVEL;
	bool sized = size [ 0 ] != 1.0f || size [ 1 ] != 1.0f || size [ 2 ] != 1.0f;
	stock::writer where;
	stock::writer how;
	stock::writer big;
	const char* where_field = nullptr;
	const char* how_field = nullptr;
	const char* big_field = nullptr;

	if ( !one.valid ( ) )
		return true;

	if ( world::world_has ( in, one, in.types.position_2d ) ) {

		where_field = "position_2d.value";
		where.real ( static_cast < double > ( position [ 0 ] ) ).letter ( ' ' ).real ( static_cast < double > ( position [ 1 ] ) );

	} else if ( world::world_has ( in, one, in.types.position ) || position [ 0 ] != 0.0f || position [ 1 ] != 0.0f || position [ 2 ] != 0.0f ) {

		where_field = "position.value";
		where.real ( static_cast < double > ( position [ 0 ] ) ).letter ( ' ' ).real ( static_cast < double > ( position [ 1 ] ) ).letter ( ' ' ).real ( static_cast < double > ( position [ 2 ] ) );

	}

	if ( world::world_has ( in, one, in.types.rotation_2d ) || ( flat && turned && !world::world_has ( in, one, in.types.rotation ) ) ) {

		how_field = "rotation_2d.angle";
		how.real ( play::drawing_turn ( turn ) );

	} else if ( world::world_has ( in, one, in.types.rotation ) || turned ) {

		how_field = "rotation.value";
		how.real ( turn.x ).letter ( ' ' ).real ( turn.y ).letter ( ' ' ).real ( turn.z ).letter ( ' ' ).real ( turn.w );

	}

	if ( world::world_has ( in, one, in.types.scale_2d ) ) {

		big_field = "scale_2d.value";
		big.real ( size [ 0 ] ).letter ( ' ' ).real ( size [ 1 ] );

	} else if ( world::world_has ( in, one, in.types.scale ) || sized ) {

		big_field = "scale.value";
		big.real ( size [ 0 ] ).letter ( ' ' ).real ( size [ 1 ] ).letter ( ' ' ).real ( size [ 2 ] );

	}

	return ( !where_field || journal_set ( doc, id, where_field, where.get ( ) ) ) && ( !how_field || journal_set ( doc, id, how_field, how.get ( ) ) ) && ( !big_field || journal_set ( doc, id, big_field, big.get ( ) ) );

}

float workshop::actions_ratio ( float part, float whole ) {

	return whole != 0.0f ? part / whole : part;

}

bool workshop::actions_component_add ( action_context& at, const action_values& given, action_result& out ) {

	if ( !journal_add ( *at.doc, actions_id ( given.get ( "id" ) ), given.get ( "type" ) ) )
		return false;

	out.message = stock::text ( presetting_apply_default ( at, actions_id ( given.get ( "id" ) ), given.get ( "type" ) ) ? "added from the default preset" : "added" );

	return true;

}

bool workshop::actions_component_remove ( action_context& at, const action_values& given, action_result& out ) {

	if ( !journal_remove ( *at.doc, actions_id ( given.get ( "id" ) ), given.get ( "type" ) ) )
		return false;

	out.message = stock::text ( "removed" );

	return true;

}

bool workshop::actions_entity_rename ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "name" );
	stock::lines_writer quoted;

	if ( !name || !name [ 0 ] ) {

		out.message = stock::text ( "a name cannot be empty" );

		return false;

	}

	stock::lines_text ( quoted, name );

	if ( !journal_set ( *at.doc, actions_id ( given.get ( "id" ) ), "name.value", quoted.out.get ( ) ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "named " ).add ( name ).get ( ) );

	return true;

}

bool workshop::actions_component_json ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	int32_t type = journal_type ( *at.doc, given.get ( "type" ) );

	if ( !one.valid ( ) || type == TYPES_NONE || !world::world_has ( in, one, type ) )
		return journal_fail ( *at.doc, "the entity has no such component" );

	stock::json_writer made;

	world::record_write ( in, in.types.types [ type ], world::world_read ( in, one, type ), made );
	out.message = stock::text ( "read" );
	out.value = made.out.take ( );

	return true;

}

bool workshop::actions_component_fill ( action_context& at, const action_values& given, action_result& out ) {

	if ( !journal_fill ( *at.doc, actions_id ( given.get ( "id" ) ), given.get ( "type" ), given.get ( "json" ) ) )
		return false;

	out.message = stock::text ( "filled" );

	return true;

}

bool workshop::actions_field_set ( action_context& at, const action_values& given, action_result& out ) {

	out.message = stock::text ( "set" );

	if ( !resting_set ( at, actions_id ( given.get ( "id" ) ), given.get ( "field" ), given.get ( "values" ), out.message ) ) {

		out.message = stock::text ( );

		return false;

	}

	return true;

}

bool workshop::actions_edit_undo ( action_context& at, const action_values& given, action_result& out ) {

	if ( at.layout && retracing_undoes ( at.layout_past, at.doc ) ) {

		retracing_undo ( *at.layout_past, *at.layout );
		out.message = stock::text ( "undone, the panels are back as they were" );

		return true;

	}

	if ( at.playing && at.doc->at > 0 && !mixing_step ( at.doc->steps [ at.doc->at - 1 ] ) ) {

		out.message = stock::text ( "the last step changed the scene, which stays as it is while the game plays" );

		return false;

	}

	if ( !journal_undo ( *at.doc ) ) {

		out.message = stock::text ( "there is nothing to undo" );

		return false;

	}

	out.message = stock::text ( "undone" );

	return true;

}

bool workshop::actions_edit_redo ( action_context& at, const action_values& given, action_result& out ) {

	if ( at.layout && retracing_redoes ( at.layout_past, at.doc ) ) {

		retracing_redo ( *at.layout_past, *at.layout );
		out.message = stock::text ( "redone, the panels are arranged again" );

		return true;

	}

	if ( at.playing && at.doc->at < at.doc->steps.count ( ) && !mixing_step ( at.doc->steps [ at.doc->at ] ) ) {

		out.message = stock::text ( "the next step changes the scene, which stays as it is while the game plays" );

		return false;

	}

	if ( !journal_redo ( *at.doc ) ) {

		out.message = stock::text ( "there is nothing to redo" );

		return false;

	}

	out.message = stock::text ( "redone" );

	return true;

}