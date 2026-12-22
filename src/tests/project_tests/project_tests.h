#pragma once

#include "tests/suite/suite.h"
#include "workshop/project/project.h"

namespace tests {

	void project_reads_and_resolves_paths ( check& report );

	void project_texts_are_written_and_read_back ( check& report );

	void project_refuses_mistakes ( check& report );

	void project_ships_from_the_editor ( check& report );

	void project_starter_ships_and_plays ( check& report );

	void project_hub_finds_and_remembers ( check& report );

	void project_zone_write ( stock::list < uint8_t >& out, char version, int32_t wide );

	void project_reads_time_zones ( check& report );

	void project_tests ( suite& into );

}