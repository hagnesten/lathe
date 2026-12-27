#include "program/preferring/preferring.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "workshop/columning/columning.h"
#include "workshop/display/display.h"
#include "workshop/editors/editors.h"
#include "workshop/inking/inking.h"
#include "workshop/livery/livery.h"
#include "workshop/pacing/pacing.h"

bool program::preference_values::operator== ( const preference_values& other ) const {

	return theme == other.theme && stats == other.stats && frame_cap == other.frame_cap && check_off == other.check_off && hdr == other.hdr && code_editor == other.code_editor && tile_size == other.tile_size && columns == other.columns && language == other.language && code_paint == other.code_paint && editor_paint == other.editor_paint;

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
			out.frame_cap = value->integer > 0 ? workshop::pacing_rate_value ( workshop::pacing_rate_index ( static_cast < int32_t > ( value->integer ) ) ) : PACING_SCREEN;

		if ( stock::lines_word_is ( read, line, 0, "frames" ) && value->kind == stock::lines_kind::TEXT )
			out.frame_cap = stock::text ( stock::lines_letters ( read, value ) ).starts ( "unlimited" ) ? 0 : PACING_SCREEN;

		if ( stock::lines_word_is ( read, line, 0, "code_size" ) && value->kind == stock::lines_kind::NUMBER && value->whole )
			out.code_paint.text = workshop::inking_size ( static_cast < float > ( value->integer ) );

		if ( stock::lines_word_is ( read, line, 0, "code_colors" ) && value->kind == stock::lines_kind::TEXT )
			out.code_paint.scheme = stock::max ( 0, workshop::inking_scheme_find ( stock::text ( stock::lines_letters ( read, value ) ).get ( ) ) );

		bool dark = stock::lines_word_is ( read, line, 0, "code_dark" );
		const stock::lines_token* named = stock::lines_token_at ( read, line, 2 );

		if ( ( dark || stock::lines_word_is ( read, line, 0, "code_light" ) ) && value->kind == stock::lines_kind::NUMBER && value->whole && named ) {

			int32_t tone = workshop::inking_find ( stock::text ( stock::lines_letters ( read, named ) ).get ( ) );

			if ( tone >= 0 )
				out.code_paint.colors [ dark ? 0 : 1 ] [ tone ] = 0xFF000000u | ( static_cast < uint32_t > ( value->integer ) & 0xFFFFFFu );

		}

		bool night = stock::lines_word_is ( read, line, 0, "editor_dark" );

		if ( ( night || stock::lines_word_is ( read, line, 0, "editor_light" ) ) && value->kind == stock::lines_kind::NUMBER && value->whole && named ) {

			int32_t part = workshop::livery_find ( stock::text ( stock::lines_letters ( read, named ) ).get ( ) );

			if ( part >= 0 )
				out.editor_paint.colors [ night ? 0 : 1 ] [ static_cast < int32_t > ( workshop::livery_tone ( part ) ) ] = 0xFF000000u | ( static_cast < uint32_t > ( value->integer ) & 0xFFFFFFu );

		}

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
		else if ( stock::lines_word_is ( read, line, 0, "tiles" ) && workshop::browsing_tile_find ( said.get ( ) ) >= 0 )
			out.tile_size = workshop::browsing_tile_find ( said.get ( ) );
		else if ( stock::lines_word_is ( read, line, 0, "columns" ) )
			out.columns = said;
		else if ( stock::lines_word_is ( read, line, 0, "language" ) )
			out.language = said;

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
	if ( values.frame_cap > 0 )
		stock::lines_integer ( lines, values.frame_cap );
	else
		stock::lines_text ( lines, workshop::pacing_rate_name ( values.frame_cap ).get ( ) );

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
	stock::lines_word ( lines, "tiles" );
	stock::lines_text ( lines, workshop::browsing_tile_name ( values.tile_size ) );
	stock::lines_end ( lines );

	if ( !values.columns.empty ( ) ) {

		stock::lines_word ( lines, "columns" );
		stock::lines_text ( lines, values.columns.get ( ) );
		stock::lines_end ( lines );

	}

	if ( !values.language.empty ( ) ) {

		stock::lines_word ( lines, "language" );
		stock::lines_text ( lines, values.language.get ( ) );
		stock::lines_end ( lines );

	}

	stock::lines_word ( lines, "code_size" );
	stock::lines_integer ( lines, static_cast < int32_t > ( values.code_paint.text ) );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "code_colors" );
	stock::lines_text ( lines, workshop::inking_scheme ( values.code_paint.scheme ) );
	stock::lines_end ( lines );

	for ( int32_t at = 0; at < COLORING_TONES * 2; at++ ) {

		uint32_t color = values.code_paint.colors [ at / COLORING_TONES ] [ at % COLORING_TONES ];

		if ( !color )
			continue;

		stock::lines_word ( lines, at < COLORING_TONES ? "code_dark" : "code_light" );
		stock::lines_integer ( lines, color & 0xFFFFFFu );
		stock::lines_text ( lines, workshop::inking_name ( at % COLORING_TONES ) );
		stock::lines_end ( lines );

	}

	for ( int32_t at = 0; at < LIVERY_TONES * 2; at++ ) {

		uint32_t color = values.editor_paint.colors [ at / LIVERY_TONES ] [ static_cast < int32_t > ( workshop::livery_tone ( at % LIVERY_TONES ) ) ];

		if ( !color )
			continue;

		stock::lines_word ( lines, at < LIVERY_TONES ? "editor_dark" : "editor_light" );
		stock::lines_integer ( lines, color & 0xFFFFFFu );
		stock::lines_text ( lines, workshop::livery_name ( at % LIVERY_TONES ) );
		stock::lines_end ( lines );

	}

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
	values.tile_size = made.content.tile_size;
	values.columns = workshop::columning_join ( made.hierarchy.columns );
	values.language = made.phrases.table.code;
	values.code_paint = made.code_paint;
	values.editor_paint = made.editor_paint;

	return values;

}