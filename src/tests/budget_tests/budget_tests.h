#pragma once

#include "tests/suite/suite.h"

#define BUDGET_CLIENTS 64
#define BUDGET_ENTITIES 1000
#define BUDGET_MOVING 250
#define BUDGET_STEER_TICKS 64
#define BUDGET_WARM_SECONDS 6
#define BUDGET_MEASURED_SECONDS 10

namespace tests {

	double budget_share ( const stock::list < int64_t >& times, double share );

	void budget_match ( check& report, int32_t rate, double byte_budget );

	void server_keeps_its_budget_with_64_clients_and_1000_entities ( check& report );

	void server_keeps_its_budget_at_128_ticks_a_second ( check& report );

	void budget_tests ( suite& into );

}