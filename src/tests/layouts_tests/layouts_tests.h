#pragma once

#include "tests/suite/suite.h"
#include "world/types/types.h"
#include "code/reflect/model/model.h"
#include "stock/strings/writer/writer.h"

namespace tests {

	void layouts_describe ( const world::type_registry& types, int32_t id, stock::writer& out );

	bool layouts_mirrored ( const world::type_registry& types, int32_t id, const code::model& mirror, const code::model_type& type );

	void layouts_match_the_captured_registry ( check& report );

	void layouts_match_the_model ( check& report );

	void layouts_tests ( suite& into );

}