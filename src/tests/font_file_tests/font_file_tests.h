#pragma once

#include "tests/suite/suite.h"
#include "fonts/writing/builder/builder.h"
#include "fonts/file/face/face.h"

namespace tests {

	void font_sample ( fonts::font_builder& into, bool cff );

	bool font_sample_bytes ( stock::list < uint8_t >& out, bool cff );

	fonts::view font_view ( const stock::list < uint8_t >& bytes );

	void font_exercise ( const fonts::view& file );

	void built_font_opens_with_its_metrics ( check& report );

	void built_font_gives_outlines_with_exact_areas ( check& report );

	void composite_glyphs_place_their_parts ( check& report );

	void kern_table_gives_pair_values ( check& report );

	void names_decode_to_utf8 ( check& report );

	void cff_font_gives_the_same_outlines_as_glyf ( check& report );

	void cff_charstrings_handle_every_curve_operator ( check& report );

	void cmap_formats_six_thirteen_and_fourteen_map_codes ( check& report );

	void collections_open_each_face ( check& report );

	void truncated_fonts_never_read_outside ( check& report );

	void corrupted_fonts_never_crash ( check& report );

	void font_file_tests ( suite& into );

}