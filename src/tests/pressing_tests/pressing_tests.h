#pragma once

#include "tests/suite/suite.h"
#include "net/sessions/habits/habits.h"
#include "world/schedule/schedule.h"

#define PRESSING_TEST_ROUNDS 40

namespace tests {

	void pressing_hear ( world::system_context& context );

	int32_t pressing_found ( const stock::list < net::odd_timing >& found, uint32_t kind, uint32_t action );

	void pressing_play ( int64_t every, int64_t held, int64_t between, int64_t loose, stock::list < net::odd_timing >& found );

	void a_press_sooner_than_its_wait_is_left_out_at_every_tick_rate ( check& report );

	void one_key_cannot_press_two_actions_marked_alone ( check& report );

	void a_server_leaves_out_presses_a_changed_client_sends ( check& report );

	void timing_no_hand_keeps_is_reported ( check& report );

	void pressing_tests ( suite& into );

}