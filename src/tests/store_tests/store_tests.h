#pragma once

#include "tests/suite/suite.h"
#include "world/store/store.h"

namespace tests {

	void store_hands_out_and_reuses_blocks ( check& report );

	void store_resizes_in_place_or_by_moving ( check& report );

	void store_holds_texts ( check& report );

	void store_follows_components_and_snapshots ( check& report );

	void store_tests ( suite& into );

}