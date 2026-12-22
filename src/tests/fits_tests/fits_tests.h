#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "stock/math/vectors/vectors.h"
#include "animation/skeletal/retargeting/retargeting.h"

namespace tests {

	struct fits_pair {

		models::model made;
		animation::skeleton from;
		animation::skeleton to;
		animation::anatomy from_body;
		animation::anatomy to_body;
		animation::retarget_plan plan;

	};

	bool fits_alike ( check& report, fits_pair& into );

	void fits_put_palm ( const fits_pair& in, int32_t side, stock::vector3 at, animation::pose& posed );

	stock::vector3 fits_palm ( const fits_pair& in, const animation::pose& posed, int32_t side );

	float fits_feet_apart ( const fits_pair& in, const animation::pose& posed );

	void hands_touch_a_thicker_body_where_they_touched ( check& report );

	void hands_held_together_stay_together ( check& report );

	void fits_change_the_whole_body_and_its_parts ( check& report );

	void fits_are_kept_in_body_files ( check& report );

	void fits_are_edited_and_undone ( check& report );

	void fit_view_changes_and_resets ( check& report );

	void fits_tests ( suite& into );

}