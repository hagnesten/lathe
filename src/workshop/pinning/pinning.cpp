#include "workshop/pinning/pinning.h"
#include "workshop/arranging/arranging.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::pinning_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "field_pin",
			.title = "Pin field",
			.shape = gui::glyph::PIN,
			.description = "Shows a field at the top of the inspector whenever the selected entity has it, on this computer and in every project. Given one that is pinned, it takes it down or moves it.",
			.keywords = "favorite top often used inspector unpin",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = pinning_pin,
			.arguments = {
				{ .name = "field", .tip = "The field, as type.field", .required = true },
				{ .name = "pin", .kind = argument_kind::CHOICE, .tip = "The other one when left out", .choices = "on off" },
				{ .name = "at", .kind = argument_kind::WHOLE, .tip = "Its place among the pinned ones, from 0; the end when left out", .least = 0.0, .most = PINNING_MOST }
			}
		}
	};

	actions_rows ( registry, rows );

}

stock::text workshop::pinning_key ( const stock::text& type, const stock::text& field ) {

	return stock::writer ( ).add ( type ).letter ( '.' ).add ( field ).take ( );

}

bool workshop::pinning_known ( const world::world& in, const stock::text& key, int32_t& type, int32_t& field ) {

	int32_t dot = key.find ( "." );

	type = dot > 0 ? world::types_find ( in.types, key.part ( 0, dot ).get ( ) ) : -1;
	field = -1;

	for ( int32_t i = 0; type >= 0 && i < in.types.types [ type ].fields.count ( ); i++ )
		if ( in.types.types [ type ].fields [ i ].name == key.get ( ) + dot + 1 )
			field = i;

	return field >= 0;

}

bool workshop::pinning_file ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, PINNING_FILE );

	return true;

}

bool workshop::pinning_load ( pin_state& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document found;

	if ( out.kept.empty ( ) || os::file_load ( out.kept, bytes ) != os::file_error::NONE )
		return false;

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), found ) || !stock::lines_heads ( found, "pins" ) || stock::lines_version ( found ) != PINNING_FILE_VERSION )
		return false;

	out.fields.clear ( );

	for ( int32_t i = 1; i < stock::lines_count ( found ) && out.fields.count ( ) < PINNING_MOST; i++ ) {

		stock::text field;

		if ( stock::lines_word_is ( found, i, 0, "field" ) && stock::lines_words ( found, i, 1, field ) && out.fields.find ( field ) < 0 )
			out.fields.push ( field );

	}

	return true;

}

bool workshop::pinning_save ( const pin_state& from, stock::text& why ) {

	stock::lines_writer lines;

	if ( from.kept.empty ( ) )
		return true;

	stock::lines_word ( lines, "lathe" );
	stock::lines_word ( lines, "pins" );
	stock::lines_integer ( lines, PINNING_FILE_VERSION );
	stock::lines_end ( lines );

	for ( const stock::text& field : from.fields ) {

		stock::lines_word ( lines, "field" );
		stock::lines_text ( lines, field.get ( ), field.size ( ) );
		stock::lines_end ( lines );

	}

	if ( os::folder_ready ( stock::path_parent ( from.kept ) ) && os::file_replace ( from.kept, lines.out.get ( ), lines.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( from.kept ).take ( );

	return false;

}

bool workshop::pinning_pin ( action_context& at, const action_values& given, action_result& out ) {

	stock::text key ( given.get ( "field" ) );
	stock::text wanted ( given.get ( "pin" ) );
	int32_t type = -1;
	int32_t field = -1;

	if ( !at.pins ) {

		out.message = stock::text ( "only the editor's window has an inspector" );

		return false;

	}

	int32_t found = at.pins->fields.find ( key );

	if ( found < 0 && !pinning_known ( *at.doc->in, key, type, field ) ) {

		out.message = stock::writer ( ).add ( "there is no field " ).add ( key ).add ( "; write it as type.field" ).take ( );

		return false;

	}

	bool placed = given.has ( "at" );
	bool on = wanted.empty ( ) ? found < 0 || placed : wanted == "on";

	if ( on && found < 0 && at.pins->fields.count ( ) >= PINNING_MOST ) {

		out.message = stock::writer ( ).add ( "at most " ).number ( PINNING_MOST ).add ( " fields can be pinned" ).take ( );

		return false;

	}

	if ( found >= 0 && ( !on || placed ) )
		at.pins->fields.remove ( found );

	if ( on && ( found < 0 || placed ) ) {

		int32_t place = placed ? static_cast < int32_t > ( arranging_number ( given.get ( "at" ) ) ) : at.pins->fields.count ( );

		at.pins->fields.insert ( stock::clamp ( place, 0, at.pins->fields.count ( ) ), key );

	}

	out.message = stock::writer ( ).add ( key ).add ( on ? " is pinned to the top of the inspector" : " is no longer pinned" ).take ( );

	return pinning_save ( *at.pins, out.message );

}