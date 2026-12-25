#include "workshop/roaming/roaming.h"

constinit const workshop::starter_kit workshop::roaming_kit = {
	.key = "top_down",
	.title = "2D top-down",
	.about = "A player that moves in every direction, seen from above",
	.mark = gui::glyph::MOVE,
	.members = 1ull << 1 | 1ull << 3,
	.player = 3,
	.scene =
		"lathe scene 1\n"
		"@1 entity\n"
		"@1 name.value \"Camera\"\n"
		"@1 position.value 0.0 0.0 0.0\n"
		"@1 camera_2d.height 10.0\n"
		"@2 entity\n"
		"@2 name.value \"Floor\"\n"
		"@2 position.value 0.0 0.0 -1.0\n"
		"@2 scale.value 16.0 9.0 1.0\n"
		"@2 shape_2d.kind 0\n"
		"@2 shape_2d.color 0.12 0.13 0.17 1.0\n"
		"@3 entity\n"
		"@3 name.value \"Player\"\n"
		"@3 position.value 0.0 0.0 0.0\n"
		"@3 scale.value 1.0 1.0 1.0\n"
		"@3 shape_2d.kind 1\n"
		"@3 shape_2d.color 0.35 0.7 1.0 1.0\n"
		"@3 game::player.speed 5.0\n",
	.actions =
		"lathe actions 1\n"
		"action move stick move\n"
		"bind move keys \"A\" \"D\" \"W\" \"S\"\n"
		"bind move keys \"Left\" \"Right\" \"Up\" \"Down\"\n"
		"bind move stick left_x left_y dead 0.22 flip_y\n"
		"bind move buttons dpad_left dpad_right dpad_up dpad_down\n",
	.parts =
		"#pragma once\n"
		"\n"
		"#include \"lathe.h\"\n"
		"\n"
		"namespace game {\n"
		"\n"
		"\tstruct [[lathe::component]] player {\n"
		"\n"
		"\t\tfloat speed = 5.0f;\n"
		"\n"
		"\t};\n"
		"\n"
		"}",
	.header =
		"#pragma once\n"
		"\n"
		"#include \"parts/parts.h\"\n"
		"\n"
		"namespace game {\n"
		"\n"
		"\t[[lathe::system ( tick )]]\n"
		"\tvoid rules_move ( lathe::query < lathe::position&, const player& > players, const lathe::input& given, const lathe::tick& now );\n"
		"\n"
		"}",
	.rules =
		"#include \"rules/rules.h\"\n"
		"\n"
		"void game::rules_move ( lathe::query < lathe::position&, const player& > players, const lathe::input& given, const lathe::tick& now ) {\n"
		"\n"
		"\tfor ( auto [ position, player ] : players ) {\n"
		"\n"
		"\t\tdouble distance = player.speed * now.step;\n"
		"\n"
		"\t\tposition.value.x += given.move.x * distance;\n"
		"\t\tposition.value.y -= given.move.y * distance;\n"
		"\n"
		"\t}\n"
		"\n"
		"}"
};