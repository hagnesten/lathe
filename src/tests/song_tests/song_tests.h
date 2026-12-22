#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace tests {

	void song_part ( stock::list < uint8_t >& out, const char* name, const stock::list < uint8_t >& body );

	void song_words ( stock::list < uint8_t >& out, const int32_t* words, int32_t count );

	void song_make ( const uint8_t* track, int32_t size, int32_t division, stock::list < uint8_t >& out );

	void song_bank ( stock::list < uint8_t >& out );

	double song_loudness ( const float* samples, int32_t from, int32_t count );

	int32_t song_turns ( const float* samples, int32_t from, int32_t count );

	void songs_read_tempo_and_running_status ( check& report );

	void songs_refuse_what_is_damaged ( check& report );

	void songs_read_a_bank_of_instruments ( check& report );

	void songs_play_notes_at_their_pitch_and_time ( check& report );

	void songs_follow_pedal_bend_and_volume ( check& report );

	void songs_loop_and_seek_as_streams ( check& report );

	void songs_play_from_a_game_with_their_instruments ( check& report );

	void song_tests ( suite& all );

}