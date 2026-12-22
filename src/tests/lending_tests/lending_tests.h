#pragma once

#include "tests/suite/suite.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "net/replication/lending/lending.h"

namespace tests {

	struct lending_bench {

		prediction_bench match;
		world::entity crate;
		uint32_t net = 0;
		world::entity seen;

		bool open ( check& report );

		void move ( double by );

		void steps ( int32_t count );

		double server_x ( ) const;

		double client_x ( ) const;

		void send ( const net::lent_state& given );

	};

	void a_lent_crate_goes_where_its_player_moves_it ( check& report );

	void a_loan_ends_when_its_player_goes_too_fast ( check& report );

	void nobody_moves_what_is_not_lent_to_them ( check& report );

	void a_loan_ends_with_its_players_connection ( check& report );

	void damaged_loans_are_refused ( check& report );

	void lending_tests ( suite& into );

}