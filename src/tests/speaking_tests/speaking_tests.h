#pragma once

#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"

namespace tests {

	void speaking_tone ( const stock::text& path, int32_t frames );

	void speaking_finds_files_by_language ( check& report );

	void speaking_changes_a_sound ( check& report );

	bool speaking_sign ( const stock::text& path, uint8_t red, uint8_t green );

	void speaking_middle ( const stock::text& path, uint8_t* color );

	void speaking_changes_a_picture ( check& report );

	void speaking_files_are_shipped ( check& report );

	void speaking_tests ( suite& into );

}