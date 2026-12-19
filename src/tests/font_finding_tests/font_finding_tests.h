#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace tests {

	bool finding_font ( const char* family, const char* style, int32_t weight, bool mono, stock::list < uint8_t >& out );

	bool finding_save ( const stock::text& root, const char* name, const stock::list < uint8_t >& bytes );

	bool finding_save_text ( const stock::text& root, const char* name, const char* words );

	void font_config_reads_folders_includes_and_prefixes ( check& report );

	void font_config_walk_follows_includes_once_in_order ( check& report );

	void font_files_are_listed_once_with_font_extensions ( check& report );

	void system_fonts_are_picked_by_family_then_style ( check& report );

	void system_fonts_on_this_machine_give_text_code_and_icons ( check& report );

	void icon_font_has_an_outline_for_every_code_inside_the_em ( check& report );

	void icon_font_strokes_land_on_whole_pixels ( check& report );

	void font_finding_tests ( suite& into );

}