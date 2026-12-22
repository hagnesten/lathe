#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "play/sharing/sharing.h"
#include "world/links/transforms/transforms.h"
#include "sdk/lathe/lathe.h"

#define SHARING_ROUNDS 400
#define SHARING_RAYS 10000
#define SHARING_CROWD 40
#define SHARING_QUESTIONS 12
#define SHARING_FLATTENED 120
#define SHARING_REWINDS 120
#define SHARING_ANSWERS 8

namespace tests {

	struct sharing_dice {

		uint32_t state = 7u;

		uint32_t roll ( uint32_t sides );

		double spread ( double reach );

	};

	struct sharing_rays {

		int32_t count = 0;
		int32_t met = 0;
		int64_t taken = 0;

	};

	struct sharing_answer {

		lathe::hit hits [ SHARING_ANSWERS ];
		lathe::passage passages [ SHARING_ANSWERS ];
		int32_t count = 0;

	};

	bool sharing_same_body ( const play::shared_space& a, int32_t i, const play::shared_space& b, int32_t j );

	bool sharing_same ( world::world& game, bool flat, stock::text& why );

	void sharing_edit ( bodies_bench& bench, stock::list < world::entity >& things, sharing_dice& dice );

	void sharing_cast ( world::system_context& context );

	void sharing_keeps_up_with_any_edit ( check& report );

	bool sharing_same_answers ( world::world& game, bool flat, sharing_dice& dice, int32_t& met, stock::text& why );

	void sharing_crowd ( world::world& game, stock::list < world::entity >& things, sharing_dice& dice );

	void sharing_answers_as_a_fresh_space ( check& report );

	void sharing_rewound_answers ( world::world& game, const stock::list < lathe::probe >& asked, const stock::list < world::moved_transform >* moved, stock::list < sharing_answer >& out );

	bool sharing_alike ( const sharing_answer& a, const sharing_answer& b, float slack );

	void sharing_answers_for_bodies_put_elsewhere ( check& report );

	void sharing_follows_a_world_put_back ( check& report );

	void sharing_follows_parents_and_tiles ( check& report );

	void sharing_sees_each_write_of_one_system ( check& report );

	void sharing_casts_ten_thousand_rays_within_budget ( check& report );

	void shared_space_tests ( suite& into );

}