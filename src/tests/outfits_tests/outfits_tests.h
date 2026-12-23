#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "models/model/model.h"
#include "models/outfits/listing/listing.h"
#include "workshop/project/project.h"
#include "stock/math/vectors/vectors.h"

#define OUTFITS_TILE 16

namespace tests {

	struct outfits_piece {

		const char* joints [ 2 ] = { "Root", "Head" };
		float heights [ 2 ] = { 0.0f, 1.0f };
		const char* materials [ 2 ] = { "Skin", "Hair" };
		uint32_t colors [ 2 ] = { 0xff0000u, 0x0000ffu };
		const char* morph = nullptr;
		float across = 1.0f;

	};

	extern const char* const outfits_test_file;

	void outfits_picture_file ( uint32_t color, stock::list < uint8_t >& out );

	void outfits_piece_file ( const outfits_piece& of, stock::list < uint8_t >& file );

	bool outfits_folder ( check& report, stock::text& root );

	bool outfits_open ( check& report, const stock::text& root, const char* worn, models::model& out );

	bool outfits_find ( const models::model& in, stock::vector3 at, stock::vector3& color );

	bool outfits_bench_open ( check& report, figures_bench& made, workshop::project& game );

	stock::text outfits_bench_path ( const figures_bench& made );

	void outfits_read_write_and_refuse ( check& report );

	void outfits_say_what_is_worn_in_their_path ( check& report );

	void outfits_pieces_follow_the_bodys_joints ( check& report );

	void outfits_hide_what_is_covered ( check& report );

	void outfits_shapes_move_the_body_and_what_is_worn ( check& report );

	void outfits_paint_one_picture_for_all ( check& report );

	void outfits_repeat_a_picture_that_tiles ( check& report );

	void outfits_are_read_again_when_a_piece_changes ( check& report );

	void outfits_ship_as_they_are_with_their_pieces ( check& report );

	void outfit_actions_edit_the_file_and_undo ( check& report );

	bool outfits_bench_dress ( check& report, figures_bench& made );

	void outfits_are_worn_by_the_game_and_rewind ( check& report );

	void outfit_rows_wear_and_edit_in_the_inspector ( check& report );

	void outfits_tests ( suite& into );

}