#include "program/preferring/preferring.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "workshop/display/display.h"
#include "workshop/editors/editors.h"
#include "workshop/pacing/pacing.h"

bool program::preference_values::operator== ( const preference_values& other ) const {

	return theme == other.theme && stats == other.stats && frame_cap == other.frame_cap && check_off == other.check_off && hdr == other.hdr && code_editor == other.code_editor;

}

bool program::preferring_file ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, PREFERRING_FILE );

	return true;

}

void program::preferring_read ( const stock::text& path, preference_values& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document read;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return;

	stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read );

	for ( int32_t line = 0; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* value = stock::lines_token_at ( read, line, 1 );

		if ( !value )
			continue;

		if ( stock::lines_word_is ( read, line, 0, "frames" ) && value->kind == stock::lines_kind::NUMBER && value->whole )
			out.frame_cap = workshop::pacing_rate_value ( workshop::pacing_rate_index ( static_cast < int32_t > ( value->integer ) ) );

		if ( value->kind != stock::lines_kind::TEXT )
			continue;

		stock::text said ( stock::lines_letters ( read, value ) );
		gpu::color_range range = gpu::color_range::STANDARD;

		if ( stock::lines_word_is ( read, line, 0, "theme" ) )
			out.theme = stock::max ( workshop::arranging_theme_find ( said.get ( ) ), ARRANGING_THEME_SYSTEM );
		else if ( stock::lines_word_is ( read, line, 0, "stats" ) )
			out.stats = said == "on";
		else if ( stock::lines_word_is ( read, line, 0, "checking" ) )
			out.check_off = said == "off";
		else if ( stock::lines_word_is ( read, line, 0, "hdr" ) )
			out.hdr = static_cast < int32_t > ( gpu::color_range_parse ( said.get ( ), range ) ? range : gpu::color_range::STANDARD );
		else if ( stock::lines_word_is ( read, line, 0, "editor" ) )
			out.code_editor = workshop::editors_parse ( said.get ( ) );

	}

}

bool program::preferring_keep ( const stock::text& path, const preference_values& values ) {

	stock::lines_writer lines;
	stock::text folder = stock::path_parent ( path );

	stock::lines_word ( lines, "lathe" );
	stock::lines_word ( lines, "appearance" );
	stock::lines_integer ( lines, 1 );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "theme" );
	stock::lines_text ( lines, workshop::arranging_theme_name ( values.theme ) );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "stats" );
	stock::lines_text ( lines, values.stats ? "on" : "off" );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "frames" );
	stock::lines_integer ( lines, values.frame_cap );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "checking" );
	stock::lines_text ( lines, values.check_off ? "off" : "on" );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "hdr" );
	stock::lines_text ( lines, gpu::color_range_name ( static_cast < gpu::color_range > ( stock::clamp ( values.hdr, 0, DISPLAY_RANGES - 1 ) ) ) );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "editor" );
	stock::lines_text ( lines, workshop::editors_name ( values.code_editor ) );
	stock::lines_end ( lines );

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE )
		return false;

	return os::file_replace ( path, lines.out.get ( ), lines.out.size ( ) ) == os::file_error::NONE;

}

program::preference_values program::preferring_of ( const workshop::shell& made ) {

	preference_values values;

	values.theme = made.theme_mode;
	values.stats = made.stats_shown;
	values.frame_cap = made.frame_cap;
	values.check_off = made.check_off;
	values.hdr = made.hdr_range;
	values.code_editor = made.code_editor;

	return values;

}