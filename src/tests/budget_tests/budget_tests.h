#pragma once

#include "tests/suite/suite.h"

#define BUDGET_CLIENTS 64
#define BUDGET_ENTITIES 1000
#define BUDGET_MOVING 250
#define BUDGET_RATE 64
#define BUDGET_WARM_SECONDS 6
#define BUDGET_MEASURED_SECONDS 4

namespace tests {

	void server_keeps_its_budget_with_64_clients_and_1000_entities ( check& report );

	void budget_tests ( suite& into );

}