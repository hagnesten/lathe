#include "tests/wav_tests/wav_tests.h"
#include "sound/formats/wav/wav.h"
#include "stock/essentials/endian/endian.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void tests::wav_build ( stock::list < uint8_t >& out, uint16_t code, int32_t channels, int32_t rate, int32_t bits, const uint8_t* data, int32_t data_size, bool odd_chunk ) {

	int32_t extra = odd_chunk ? 12 : 0;
	int32_t total = 12 + 24 + extra + 8 + data_size + ( data_size & 1 );

	out.clear ( );
	out.fill ( total, 0 );

	uint8_t* at = out.data ( );

	stock::write_le32 ( at, 0x46464952u );
	stock::write_le32 ( at + 4, static_cast < uint32_t > ( total - 8 ) );
	stock::write_le32 ( at + 8, 0x45564157u );
	at += 12;

	if ( odd_chunk ) {

		stock::write_le32 ( at, 0x5453494Cu );
		stock::write_le32 ( at + 4, 3 );
		at [ 8 ] = 'a';
		at [ 9 ] = 'b';
		at [ 10 ] = 'c';
		at += 12;

	}

	stock::write_le32 ( at, 0x20746D66u );
	stock::write_le32 ( at + 4, 16 );
	stock::write_le16 ( at + 8, code );
	stock::write_le16 ( at + 10, static_cast < uint16_t > ( channels ) );
	stock::write_le32 ( at + 12, static_cast < uint32_t > ( rate ) );
	stock::write_le32 ( at + 16, static_cast < uint32_t > ( rate * channels * bits / 8 ) );
	stock::write_le16 ( at + 20, static_cast < uint16_t > ( channels * bits / 8 ) );
	stock::write_le16 ( at + 22, static_cast < uint16_t > ( bits ) );
	at += 24;
	stock::write_le32 ( at, 0x61746164u );
	stock::write_le32 ( at + 4, static_cast < uint32_t > ( data_size ) );

	for ( int32_t i = 0; i < data_size; i++ )
		at [ 8 + i ] = data [ i ];

}

void tests::wav_round_trips_every_kind ( check& report ) {

	sound::clip source;

	if ( !report.expect ( source.make ( 3, 44100, 1000 ), "a clip is made" ) )
		return;

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t f = 0; f < 1000; f++ )
			source.plane ( c ) [ f ] = c == 2 ? ( f % 2 == 0 ? 1.0f : -1.0f ) : 0.9f * stock::sin ( static_cast < float > ( f ) * 0.05f * static_cast < float > ( c + 1 ) );

	source.set_loop ( 100, 900 );

	const sound::wav_kind kinds [ 3 ] = { sound::wav_kind::PCM_16, sound::wav_kind::PCM_24, sound::wav_kind::FLOAT_32 };
	const float steps [ 3 ] = { 1.0f / 32768.0f, 1.0f / 8388608.0f, 0.0f };
	const int32_t depths [ 3 ] = { 16, 24, 32 };

	for ( int32_t k = 0; k < 3; k++ ) {

		stock::list < uint8_t > bytes;
		sound::clip back;
		sound::wav_facts facts;

		report.expect ( sound::wav_write ( source, kinds [ k ], bytes ), "the clip is written" );

		sound::wav_status status = sound::wav_read ( bytes.data ( ), bytes.count ( ), back, facts );

		if ( !report.expect ( status == sound::wav_status::OK, sound::wav_status_name ( status ) ) )
			continue;

		float worst = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t f = 0; f < 1000; f++ )
				worst = stock::max ( worst, stock::abs ( back.plane ( c ) [ f ] - source.plane ( c ) [ f ] ) );

		report.expect ( facts.channels == 3 && facts.sample_rate == 44100 && facts.frames == 1000 && facts.bits == depths [ k ] && facts.real == ( k == 2 ) && !facts.cut, "the format reads back" );
		report.expect ( worst <= steps [ k ], "samples come back within one step, +1 clamping to the top code" );
		report.expect ( back.loop_start == 100 && back.loop_end == 900, "and the loop with them" );

	}

}

void tests::wav_reads_other_depths_and_skips_chunks ( check& report ) {

	const uint8_t eight [ 5 ] = { 0, 64, 128, 192, 255 };
	stock::list < uint8_t > bytes;
	sound::clip back;
	sound::wav_facts facts;

	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 8000, 8, eight, 5, true );
	report.expect ( sound::wav_read ( bytes.data ( ), bytes.count ( ), back, facts ) == sound::wav_status::OK && back.frames == 5, "an 8-bit file after an odd-sized chunk reads" );
	report.expect ( back.plane ( 0 ) [ 0 ] == -1.0f && back.plane ( 0 ) [ 2 ] == 0.0f && back.plane ( 0 ) [ 3 ] == 0.5f, "8-bit samples are unsigned around 128" );

	uint8_t wide [ 32 ] = { };

	stock::write_le64 ( wide, stock::double_bits ( 0.25 ) );
	stock::write_le64 ( wide + 8, stock::double_bits ( -0.75 ) );
	stock::write_le64 ( wide + 16, stock::double_bits ( 1.5 ) );
	stock::write_le64 ( wide + 24, stock::double_bits ( 0.0 ) );
	tests::wav_build ( bytes, WAV_FORMAT_FLOAT, 2, 96000, 64, wide, 32, false );
	report.expect ( sound::wav_read ( bytes.data ( ), bytes.count ( ), back, facts ) == sound::wav_status::OK && facts.bits == 64 && back.channels == 2 && back.frames == 2, "64-bit float files read" );
	report.expect ( back.plane ( 0 ) [ 0 ] == 0.25f && back.plane ( 1 ) [ 0 ] == -0.75f && back.plane ( 0 ) [ 1 ] == 1.5f, "channels come out of their interleaving, values above 1 kept" );

	uint8_t whole [ 8 ] = { };

	stock::write_le32 ( whole, 0x80000000u );
	stock::write_le32 ( whole + 4, 0x40000000u );
	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 48000, 32, whole, 8, false );
	report.expect ( sound::wav_read ( bytes.data ( ), bytes.count ( ), back, facts ) == sound::wav_status::OK && back.plane ( 0 ) [ 0 ] == -1.0f && back.plane ( 0 ) [ 1 ] == 0.5f, "32-bit whole samples" );

	const uint8_t cut [ 6 ] = { 1, 0, 2, 0, 3, 0 };

	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 22050, 16, cut, 6, false );
	bytes.cut ( bytes.count ( ) - 3 );
	report.expect ( sound::wav_read ( bytes.data ( ), bytes.count ( ), back, facts ) == sound::wav_status::OK && facts.cut && back.frames == 1, "a cut file gives the whole frames it has and says so" );

}

void tests::wav_refuses_damaged_files ( check& report ) {

	const uint8_t data [ 4 ] = { 0, 0, 0, 0 };
	stock::list < uint8_t > bytes;
	sound::clip back;
	sound::wav_facts facts;

	auto status = [ & ] ( ) {

		return sound::wav_read ( bytes.data ( ), bytes.count ( ), back, facts );

	};

	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 8000, 16, data, 4, false );
	bytes [ 0 ] = 'X';
	report.expect ( status ( ) == sound::wav_status::NOT_WAVE, "a file that is not RIFF" );
	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 8000, 16, data, 4, false );
	bytes [ 8 ] = 'X';
	report.expect ( status ( ) == sound::wav_status::NOT_WAVE, "a RIFF file that is not WAVE" );
	tests::wav_build ( bytes, 0x55, 1, 8000, 16, data, 4, false );
	report.expect ( status ( ) == sound::wav_status::UNSUPPORTED, "a compressed format" );
	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 8000, 12, data, 4, false );
	report.expect ( status ( ) == sound::wav_status::DAMAGED, "a depth that is not whole bytes" );
	tests::wav_build ( bytes, WAV_FORMAT_PCM, 0, 8000, 16, data, 4, false );
	report.expect ( status ( ) == sound::wav_status::DAMAGED, "no channels" );
	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 8000, 16, data, 4, false );
	stock::write_le16 ( bytes.data ( ) + 12 + 20, 3 );
	report.expect ( status ( ) == sound::wav_status::DAMAGED, "a block size that does not match" );
	tests::wav_build ( bytes, WAV_FORMAT_PCM, 1, 8000, 16, data, 4, false );
	stock::write_le32 ( bytes.data ( ) + 36, 0x61746144u );
	report.expect ( status ( ) == sound::wav_status::DAMAGED, "no data chunk" );
	report.expect ( sound::wav_read ( nullptr, 0, back, facts ) == sound::wav_status::NOT_WAVE && back.frames == 0, "nothing at all" );

}

void tests::wav_survives_random_damage ( check& report ) {

	sound::clip source;
	stock::list < uint8_t > clean;
	stock::random_state random = stock::random_seeded ( 71 );

	source.make ( 2, 32000, 64 );
	source.set_loop ( 4, 60 );

	if ( !report.expect ( sound::wav_write ( source, sound::wav_kind::PCM_24, clean ), "a small file is written" ) )
		return;

	stock::list < uint8_t > copy;
	sound::clip back;
	sound::wav_facts facts;
	bool sane = true;

	for ( int32_t round = 0; round < 20000 && sane; round++ ) {

		copy = clean;

		for ( int32_t i = 0; i < 3; i++ )
			copy [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( copy.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		int32_t cut = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( copy.count ( ) + 1 ) ) );

		if ( sound::wav_read ( copy.data ( ), cut, back, facts ) == sound::wav_status::OK )
			sane = back.frames == facts.frames && back.channels == facts.channels && ( !back.has_loop ( ) || back.loop_end <= back.frames );

	}

	report.expect ( sane, "damaged and cut files never read outside and give consistent clips" );

}

void tests::wav_tests ( suite& into ) {

	into.add ( "wav_round_trips_every_kind", wav_round_trips_every_kind );
	into.add ( "wav_reads_other_depths_and_skips_chunks", wav_reads_other_depths_and_skips_chunks );
	into.add ( "wav_refuses_damaged_files", wav_refuses_damaged_files );
	into.add ( "wav_survives_random_damage", wav_survives_random_damage );

}