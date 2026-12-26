#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::film > [ ] = {

		ROWS_FIELD ( lathe::film, file, .asset = TYPES_ASSET_FILM, .tip = "A film, a GIF, the first of a numbered row of pictures such as shot_0001.png, or the web address of a film" ),
		ROWS_FIELD ( lathe::film, screen, .tip = "The picture name that shows it; empty is the name of the file" ),
		ROWS_FIELD ( lathe::film, bus, .tip = "The mixer bus its sound plays through; empty is the master" ),
		ROWS_FIELD ( lathe::film, time, .step = 0.1f, .least = 0.0, .most = 360000.0, .tip = "Seconds from its start" ),
		ROWS_FIELD ( lathe::film, length, .tip = "Seconds it runs, filled in as it plays" ),
		ROWS_FIELD ( lathe::film, speed, .least = 0.05, .most = 8.0, .tip = "The sound keeps its pitch" ),
		ROWS_FIELD ( lathe::film, volume, .least = 0.0, .most = 4.0 ),
		ROWS_FIELD ( lathe::film, playing ),
		ROWS_FIELD ( lathe::film, loop ),
		ROWS_FIELD ( lathe::film, ended, .tip = "Turns on when it reaches its end, and off when it plays again" ),
		ROWS_FIELD ( lathe::film, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::cutscene > [ ] = {

		ROWS_FIELD ( lathe::cutscene, length, .least = 0.0, .tip = "How long it lasts, in seconds" ),
		ROWS_FIELD ( lathe::cutscene, rate, .least = 1.0, .most = 240.0, .tip = "The frames a second its parts snap to in the editor" ),
		ROWS_FIELD ( lathe::cutscene, time, .least = 0.0, .tip = "Where it is, in seconds" ),
		ROWS_FIELD ( lathe::cutscene, speed, .least = 0.0, .tip = "How fast it plays; 1 is normal" ),
		ROWS_FIELD ( lathe::cutscene, playing, .tip = "Plays; the game sets it, or it starts with the scene when it is on here" ),
		ROWS_FIELD ( lathe::cutscene, loop, .tip = "Starts over at its end" ),
		ROWS_FIELD ( lathe::cutscene, driven, .tip = "Whether another cutscene plays it; the engine keeps it" ),
		ROWS_FIELD ( lathe::cutscene, spare, .spare = true ),
		ROWS_FIELD ( lathe::cutscene, seen, .tip = "How far it has been played; the engine keeps it" )

	};

	template < >
	inline constexpr const char* rows_words < lathe::cut_kind > [ ] = { "camera", "sound", "words", "motion", "clip", "show", "hide", "send", "scene" };

	template < >
	inline constexpr field_row rows_fields < lathe::cut_part > [ ] = {

		ROWS_FIELD ( lathe::cut_part, target, .tip = "The entity it acts on: the camera that is live, the one that moves, shows, hides or sounds, or the cutscene inside this one" ),
		ROWS_FIELD ( lathe::cut_part, with, .tip = "The clip_2d entity the target's animator plays, for the clip kind" ),
		ROWS_FIELD ( lathe::cut_part, file, .asset = TYPES_ASSET_SOUND, .tip = "The sound that plays, for the sound kind" ),
		ROWS_FIELD ( lathe::cut_part, words, .tip = "The subtitle or its key, the name of the motion inside the target's model, or the word that is sent" ),
		ROWS_FIELD ( lathe::cut_part, speaker, .tip = "Who says the subtitle" ),
		ROWS_FIELD ( lathe::cut_part, kind, .names = rows_names < lathe::cut_kind > ( ), .tip = "What it does" ),
		ROWS_FIELD ( lathe::cut_part, lane, .least = 0.0, .most = 63.0, .tip = "The line it stands on; of two cameras at once the one on the higher line is live" ),
		ROWS_FIELD ( lathe::cut_part, start, .least = 0.0, .tip = "When it begins, in seconds" ),
		ROWS_FIELD ( lathe::cut_part, length, .least = 0.0, .tip = "How long it lasts, in seconds" ),
		ROWS_FIELD ( lathe::cut_part, ease, .least = 0.0, .tip = "Seconds the view takes to move to this camera, or a motion to fade in; 0 cuts" ),
		ROWS_FIELD ( lathe::cut_part, from, .least = 0.0, .tip = "Where in the motion, clip or cutscene it starts, in seconds" ),
		ROWS_FIELD ( lathe::cut_part, value, .tip = "How loud the sound is, or the number sent with the word" ),
		ROWS_FIELD ( lathe::cut_part, speed, .least = 0.0, .tip = "How fast the sound, motion, clip or cutscene plays" ),
		ROWS_FIELD ( lathe::cut_part, loop, .tip = "The motion starts over when it is shorter than the part" ),
		ROWS_FIELD ( lathe::cut_part, active, .tip = "Whether it is acting; the engine keeps it" ),
		ROWS_FIELD ( lathe::cut_part, spare, .spare = true ),
		ROWS_FIELD ( lathe::cut_part, held, .tip = "What it puts back at its end; the engine keeps it" )

	};

}