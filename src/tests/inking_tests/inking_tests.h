#pragma once

#include "tests/suite/suite.h"
#include "tests/lineup_tests/lineup_tests.h"

namespace tests {

	struct inking_stage {

		lineup_bench bench;
		bool threaded = false;
		int32_t frame = 0;
		int32_t change_at = -1;
		int32_t plain = 0;
		int32_t drawn = 0;

	};

	bool inking_file ( const inking_stage& stage, const char* color );

	bool inking_start ( check& report, inking_stage& stage );

	bool inking_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool inking_shot ( check& report, inking_stage& stage, gpu::device on, bool together, int32_t frames, stock::list < uint8_t >& pixels );

	void inking_count ( const stock::list < uint8_t >& pixels, int32_t& full, int32_t& partly );

	void inking_sizes_go_by_steps ( check& report );

	void inking_sprites_are_drawn_as_large_as_shown ( check& report );

	void inking_works_beside_the_frames ( check& report );

	void inking_follows_changed_files ( check& report );

	void inking_tests ( suite& into );

}