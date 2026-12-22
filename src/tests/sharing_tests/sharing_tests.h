#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/sharing/session/session.h"

#define SHARING_TEST_STEP 10000000ll
#define SHARING_TEST_EDITORS 3

namespace tests {

	struct sharing_editor {

		journal_bench scene;
		workshop::share_session session;

	};

	struct sharing_bench {

		net::wire_hub hub;
		sharing_editor editors [ SHARING_TEST_EDITORS ];
		int64_t now = 1000000000ll;

		stock::text words ( int32_t editor, uint64_t id );

		bool set ( int32_t editor, uint64_t id, const char* path, const char* values );

	};

	bool sharing_entropy ( void* into, int64_t size );

	bool sharing_open ( sharing_bench& bench, int32_t guests, check& report );

	void sharing_play ( sharing_bench& bench, double seconds );

	bool sharing_agree ( const sharing_bench& bench, int32_t editors );

	void sharing_edit ( sharing_editor& editor, stock::random_state& random );

	void values_changed_by_two_people_are_both_kept ( check& report );

	void editors_far_apart_end_with_the_same_scene ( check& report );

	void undo_takes_back_only_what_its_person_did ( check& report );

	void a_change_is_not_settled_until_it_has_arrived ( check& report );

	void two_moves_that_make_a_circle_keep_the_first ( check& report );

	void watching_guests_cannot_change_the_scene ( check& report );

	void nobody_gets_in_without_the_invitation_and_the_host ( check& report );

	void a_scene_that_drifted_apart_is_sent_again ( check& report );

	void people_and_what_their_tools_do_are_seen_by_all ( check& report );

	void a_followed_person_is_kept_in_view ( check& report );

	void a_tool_finds_the_scene_shared_on_its_computer ( check& report );

	void damaged_sharing_messages_change_nothing ( check& report );

	void sharing_tests ( suite& into );

}