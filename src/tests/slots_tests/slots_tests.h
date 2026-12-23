#pragma once

#include "play/slots/slots.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"

namespace tests {

	bool slots_bytes ( const char* title, stock::list < uint8_t >& out );

	void save_slots_are_written_listed_and_read ( check& report );

	void save_slots_show_damaged_ones_with_the_reason ( check& report );

	void deleted_saves_can_be_brought_back ( check& report );

	void a_save_that_cannot_be_written_keeps_the_old_one ( check& report );

	void slots_tests ( suite& into );

}