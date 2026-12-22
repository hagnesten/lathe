#pragma once

#include "tests/suite/suite.h"
#include "tests/mp3_tools/mp3_tools.h"
#include "stock/containers/list/list.h"
#include "sound/sources/clip/clip.h"

#define SOUND_FILES_ROUNDS 400

namespace tests {

	void sound_files_waves ( stock::list < int64_t >* samples, int32_t channels, int32_t frames, int32_t bits, uint32_t seed );

	bool sound_files_same ( const sound::clip& made, const stock::list < int64_t >* samples, int32_t channels, int32_t bits );

	bool sound_files_survive ( const stock::list < uint8_t >& good, uint32_t seed );

	void sound_files_wav ( uint16_t code, int32_t channels, int32_t block, int32_t bits, const stock::list < uint8_t >& extra, const stock::list < uint8_t >& data, int32_t counted, stock::list < uint8_t >& out );

	void sound_files_aiff ( const char* packing, int32_t channels, uint32_t frames, int32_t bits, const stock::list < uint8_t >& data, bool looped, stock::list < uint8_t >& out );

	void flac_reads_the_example_of_its_specification ( check& report );

	void flac_reads_every_way_of_packing ( check& report );

	void flac_reads_an_ogg_wrapping ( check& report );

	void flac_refuses_damage ( check& report );

	void wav_reads_companded_and_adaptive_samples ( check& report );

	void aiff_reads_every_packing ( check& report );

	void aiff_reads_its_loop ( check& report );

	double sound_files_power ( const sound::clip& of, int32_t channel );

	bool mp3_reads ( const mp3_plan& plan, sound::clip& out, check& report );

	void mp3_plays_each_line_at_its_pitch_and_strength ( check& report );

	void mp3_joins_two_channels ( check& report );

	void mp3_reads_sound_kept_in_earlier_frames ( check& report );

	void mp3_leaves_out_what_the_encoder_added ( check& report );

	void mp3_survives_damage ( check& report );

	void sound_files_tests ( suite& into );

}