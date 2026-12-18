#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

namespace tests {

	bool obj_bench ( stock::text& root );

	void obj_reads_faces_materials_and_maps ( check& report );

	void obj_makes_normals_when_the_file_has_none ( check& report );

	void obj_refuses_broken_files ( check& report );

	void obj_lists_the_files_it_needs ( check& report );

	void obj_tests ( suite& into );

}