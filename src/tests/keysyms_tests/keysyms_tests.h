#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void keysyms_pick_by_shift_lock_and_number_lock ( check& report );

	void keysyms_turn_into_text ( check& report );

	void keysym_names_cover_latin_one_unicode_and_numbers ( check& report );

	void keymap_text_gives_each_key_its_symbols ( check& report );

	void keymap_text_cut_or_broken_never_misreads ( check& report );

	extern const char* const keysyms_sample_keymap;

	void keysyms_tests ( suite& into );

}