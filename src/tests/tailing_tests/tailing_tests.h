#pragma once

#include "tests/suite/suite.h"
#include "ship/bundle/bundle.h"
#include "graphics/canvas/canvas.h"
#include "program/tailing/tailing.h"
#include "ship/player/player.h"
#include "stock/strings/text/text.h"

#define TAILING_HERO "0f1e2d3c4b5a69780011223344556677"

namespace tests {

	bool tailing_ship ( check& report, const char* name, stock::text& root, ship::ship_result& made, const char* part = nullptr );

	void following_stands_in_for_packed_files ( check& report );

	void tailing_reloads_a_shipped_game ( check& report );

	bool tailing_change ( const stock::text& game, const char* file, const char* words, program::tailing_state& tail, ship::player_state& played, graphics::canvas& paint );

	bool tailing_holds ( const ship::player_state& played, const char* line );

	void tailing_takes_a_changed_scene_in ( check& report );

	void tailing_tests ( suite& into );

}