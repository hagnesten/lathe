#include "tests/sound_files_tests/sound_files_tests.h"
#include "tests/flac_tools/flac_tools.h"
#include "sound/formats/aiff/aiff.h"
#include "sound/formats/flac/frames/frames.h"
#include "sound/formats/reading/reading.h"
#include "sound/formats/wav/wav.h"
#include "image/output/output.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/essentials/endian/endian.h"

void tests::sound_files_waves ( stock::list < int64_t >* samples, int32_t channels, int32_t frames, int32_t bits, uint32_t seed ) {

	stock::random_state random = stock::random_seeded ( seed );
	int64_t top = 1ll << ( bits - 1 );

	for ( int32_t c = 0; c < channels; c++ ) {

		int64_t value = 0;

		samples [ c ].clear ( );

		for ( int32_t i = 0; i < frames; i++ ) {

			value += static_cast < int64_t > ( stock::random_next ( random ) % 2001 ) * top / 40000 - top / 40;

			if ( value >= top || value < -top )
				value = 0;

			samples [ c ].push ( i == frames / 2 ? -top : i == frames / 2 + 1 ? top - 1 : value );

		}

	}

}

bool tests::sound_files_same ( const sound::clip& made, const stock::list < int64_t >* samples, int32_t channels, int32_t bits ) {

	if ( made.channels != channels || made.frames != samples [ 0 ].count ( ) )
		return false;

	for ( int32_t c = 0; c < channels; c++ )
		for ( int32_t i = 0; i < made.frames; i++ )
			if ( made.plane ( c ) [ i ] != static_cast < float > ( samples [ c ] [ i ] ) / static_cast < float > ( 1ll << ( bits - 1 ) ) )
				return false;

	return true;

}

bool tests::sound_files_survive ( const stock::list < uint8_t >& good, uint32_t seed ) {

	stock::random_state random = stock::random_seeded ( seed );

	for ( int32_t round = 0; round < SOUND_FILES_ROUNDS; round++ ) {

		stock::list < uint8_t > hurt;
		sound::clip made;
		stock::text why;
		uint32_t size = static_cast < uint32_t > ( good.count ( ) );

		hurt.add ( good.data ( ), good.count ( ) );

		if ( round % 3 == 0 )
			hurt.cut ( static_cast < int32_t > ( stock::random_next ( random ) % size ) );
		else
			for ( int32_t i = 0; i < round % 5 + 1; i++ )
				hurt [ static_cast < int32_t > ( stock::random_next ( random ) % ( round % 2 ? stock::min ( size, 80u ) : size ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		if ( !sound::reading_clip ( hurt.data ( ), hurt.count ( ), made, why ) && why.empty ( ) )
			return false;

	}

	return true;

}

void tests::sound_files_wav ( uint16_t code, int32_t channels, int32_t block, int32_t bits, const stock::list < uint8_t >& extra, const stock::list < uint8_t >& data, int32_t counted, stock::list < uint8_t >& out ) {

	out.clear ( );
	image::put_bytes ( out, "RIFF", 4 );
	image::put_le32 ( out, static_cast < uint32_t > ( 4 + 8 + 18 + extra.count ( ) + 12 + 8 + data.count ( ) ) );
	image::put_bytes ( out, "WAVEfmt ", 8 );
	image::put_le32 ( out, static_cast < uint32_t > ( 18 + extra.count ( ) ) );
	image::put_le16 ( out, code );
	image::put_le16 ( out, static_cast < uint32_t > ( channels ) );
	image::put_le32 ( out, 22050 );
	image::put_le32 ( out, 22050 );
	image::put_le16 ( out, static_cast < uint32_t > ( block ) );
	image::put_le16 ( out, static_cast < uint32_t > ( bits ) );
	image::put_le16 ( out, static_cast < uint32_t > ( extra.count ( ) ) );
	out.add ( extra.data ( ), extra.count ( ) );
	image::put_bytes ( out, "fact", 4 );
	image::put_le32 ( out, 4 );
	image::put_le32 ( out, static_cast < uint32_t > ( counted ) );
	image::put_bytes ( out, "data", 4 );
	image::put_le32 ( out, static_cast < uint32_t > ( data.count ( ) ) );
	out.add ( data.data ( ), data.count ( ) );

}

void tests::sound_files_aiff ( const char* packing, int32_t channels, uint32_t frames, int32_t bits, const stock::list < uint8_t >& data, bool looped, stock::list < uint8_t >& out ) {

	out.clear ( );
	image::put_bytes ( out, "FORM", 4 );
	image::put_be32 ( out, 0 );
	image::put_bytes ( out, packing ? "AIFC" : "AIFF", 4 );

	if ( looped ) {

		image::put_bytes ( out, "MARK", 4 );
		image::put_be32 ( out, 20 );
		image::put_be16 ( out, 2 );
		image::put_be16 ( out, 7 );
		image::put_be32 ( out, 1 );
		image::put_bytes ( out, "\x04" "from" "\x00", 6 );
		image::put_be16 ( out, 9 );
		image::put_be32 ( out, 3 );
		image::put_bytes ( out, "\x01" "z", 2 );
		stock::write_be32 ( out.data ( ) + 16, static_cast < uint32_t > ( out.count ( ) - 20 ) );
		image::put_bytes ( out, "INST", 4 );
		image::put_be32 ( out, 20 );
		image::put_zeros ( out, 8 );
		image::put_be16 ( out, AIFF_LOOP_ONWARD );
		image::put_be16 ( out, 7 );
		image::put_be16 ( out, 9 );
		image::put_zeros ( out, 6 );

	}

	image::put_bytes ( out, "COMM", 4 );
	image::put_be32 ( out, packing ? 24 : 18 );
	image::put_be16 ( out, static_cast < uint32_t > ( channels ) );
	image::put_be32 ( out, frames );
	image::put_be16 ( out, static_cast < uint32_t > ( bits ) );
	image::put_be16 ( out, 0x400e );
	image::put_be32 ( out, 0xac440000u );
	image::put_be32 ( out, 0 );

	if ( packing ) {

		image::put_bytes ( out, packing, 4 );
		image::put_be16 ( out, 0 );

	}

	image::put_bytes ( out, "SSND", 4 );
	image::put_be32 ( out, static_cast < uint32_t > ( 8 + data.count ( ) ) );
	image::put_be32 ( out, 0 );
	image::put_be32 ( out, 0 );
	out.add ( data.data ( ), data.count ( ) );
	stock::write_be32 ( out.data ( ) + 4, static_cast < uint32_t > ( out.count ( ) - 8 ) );

}

void tests::flac_reads_the_example_of_its_specification ( check& report ) {

	const uint8_t file [ ] = { 0x66, 0x4c, 0x61, 0x43, 0x80, 0x00, 0x00, 0x22, 0x10, 0x00, 0x10, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x0f, 0x0a, 0xc4, 0x42, 0xf0, 0x00, 0x00, 0x00, 0x01, 0x3e, 0x84, 0xb4, 0x18, 0x07, 0xdc, 0x69, 0x03, 0x07, 0x58, 0x6a, 0x3d, 0xad, 0x1a, 0x2e, 0x0f, 0xff, 0xf8, 0x69, 0x18, 0x00, 0x00, 0xbf, 0x03, 0x58, 0xfd, 0x03, 0x12, 0x8b, 0xaa, 0x9a };
	sound::clip made;
	stock::text why;

	if ( !report.expect ( sound::reading_clip ( file, sizeof ( file ), made, why ), why.get ( ) ) )
		return;

	report.expect ( made.channels == 2 && made.sample_rate == 44100 && made.frames == 1, "one stereo frame at 44.1 kHz" );
	report.expect ( made.plane ( 0 ) [ 0 ] == 25588.0f / 32768.0f && made.plane ( 1 ) [ 0 ] == 10416.0f / 32768.0f, "with the two samples the specification works out" );

}

void tests::flac_reads_every_way_of_packing ( check& report ) {

	stock::list < int64_t > samples [ 6 ];
	stock::list < uint8_t > bytes;
	stock::text why;

	auto same = [ & ] ( const flac_plan& plan, int32_t channels ) {

		sound::clip made;

		flac_build ( plan, samples, channels, bytes );

		return sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.sample_rate == plan.rate && sound_files_same ( made, samples, channels, plan.bits );

	};

	flac_plan plan;

	sound_files_waves ( samples, 2, 1000, 16, 11 );
	plan.shape = flac_shape::VERBATIM;
	report.expect ( same ( plan, 2 ), "samples stored as they are, the last block a short one" );
	plan.shape = flac_shape::FIXED;

	for ( plan.order = 0; plan.order <= 4; plan.order++ )
		report.expect ( same ( plan, 2 ), "each of the five fixed predictors" );

	plan.shape = flac_shape::LINEAR;

	for ( plan.order = 1; plan.order <= 4; plan.order++ )
		report.expect ( same ( plan, 2 ), "a predictor with weights in the file" );

	plan.order = 3;

	for ( plan.arrangement = FLAC_LEFT_SIDE; plan.arrangement <= FLAC_MIDDLE_SIDE; plan.arrangement++ )
		report.expect ( same ( plan, 2 ), "stereo kept as a channel and a difference" );

	plan.arrangement = FLAC_SIDE_RIGHT;
	plan.raw_part = true;
	report.expect ( same ( plan, 2 ), "a partition stored without Rice codes" );
	plan.counted = false;
	report.expect ( same ( plan, 2 ), "a stream that does not say how long it is" );
	plan.arrangement = -1;
	plan.block = 5;
	report.expect ( same ( plan, 2 ), "blocks of five frames, numbered past what one byte holds" );
	plan = flac_plan ( );

	const int32_t depths [ 4 ] = { 8, 12, 20, 24 };

	for ( int32_t bits : depths ) {

		plan.bits = bits;
		sound_files_waves ( samples, 6, 700, bits, static_cast < uint32_t > ( bits ) );
		report.expect ( same ( plan, 6 ), "six channels of another depth" );

	}

	plan.bits = 32;
	plan.arrangement = FLAC_MIDDLE_SIDE;
	plan.shape = flac_shape::VERBATIM;
	sound_files_waves ( samples, 2, 700, 32, 32 );
	report.expect ( same ( plan, 2 ), "32-bit samples, whose difference takes 33" );
	plan = flac_plan ( );
	plan.wasted = 3;
	sound_files_waves ( samples, 1, 600, 16, 5 );

	for ( int64_t& value : samples [ 0 ] )
		value &= ~7ll;

	report.expect ( same ( plan, 1 ), "low bits that are always zero left out" );

	bit_writer quiet;
	sound::bit_reader from;
	int64_t held [ 16 ] = { };

	bits_put ( quiet, 0, 8 );
	bits_put ( quiet, 0xfffb, 16 );
	from.bytes = quiet.bytes.data ( );
	from.size = quiet.bytes.count ( );
	report.expect ( sound::flac_channel ( from, 16, 16, held ) && held [ 0 ] == -5 && held [ 15 ] == -5 && from.at == 24, "a channel that never changes is one number" );

}

void tests::flac_reads_an_ogg_wrapping ( check& report ) {

	stock::list < int64_t > samples [ 2 ];
	stock::list < uint8_t > plain;
	stock::list < uint8_t > wrapped;
	sound::clip made;
	stock::text why;
	flac_plan plan;

	sound_files_waves ( samples, 2, 1000, 16, 3 );
	flac_build ( plan, samples, 2, plain );
	flac_build_ogg ( plain, wrapped );
	report.expect ( sound::reading_clip ( wrapped.data ( ), wrapped.count ( ), made, why ) && sound_files_same ( made, samples, 2, 16 ), "FLAC in Ogg pages gives the same samples" );

}

void tests::flac_refuses_damage ( check& report ) {

	stock::list < int64_t > samples [ 2 ];
	stock::list < uint8_t > bytes;
	sound::clip made;
	stock::text why;
	flac_plan plan;

	sound_files_waves ( samples, 2, 1000, 16, 21 );
	flac_build ( plan, samples, 2, bytes );
	bytes [ bytes.count ( ) / 2 ] ^= 1;
	report.expect ( !sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && !why.empty ( ), "one bit changed in the middle is caught by the frame's checksum" );
	bytes [ bytes.count ( ) / 2 ] ^= 1;
	report.expect ( !sound::reading_clip ( bytes.data ( ), bytes.count ( ) - 1, made, why ), "a file a byte short is refused" );
	report.expect ( sound_files_survive ( bytes, 91 ), "random damage is refused or read without going wrong" );

	for ( int32_t round = 0; round < SOUND_FILES_ROUNDS; round++ ) {

		stock::random_state random = stock::random_seeded ( static_cast < uint64_t > ( round ) + 1 );
		uint8_t noise [ 64 ];
		int64_t held [ 256 ];
		sound::bit_reader from { noise, sizeof ( noise ), 0 };

		for ( uint8_t& one : noise )
			one = static_cast < uint8_t > ( stock::random_next ( random ) );

		noise [ 0 ] = static_cast < uint8_t > ( round % 2 ? 16 + round % 9 : 64 + round % 63 );
		sound::flac_channel ( from, 4 + round % 30, 256, held );

	}

	report.expect ( true, "and noise behind the checksums does no harm" );

}

void tests::wav_reads_companded_and_adaptive_samples ( check& report ) {

	stock::list < uint8_t > extra;
	stock::list < uint8_t > data;
	stock::list < uint8_t > bytes;
	sound::clip made;
	stock::text why;

	image::put_bytes ( data, "\xd5\x55\xaa\x2a\xc5", 5 );
	sound_files_wav ( WAV_FORMAT_A_LAW, 1, 1, 8, extra, data, 5, bytes );
	report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.frames == 5, "an A-law file reads" );
	report.expect ( made.samples [ 0 ] == 8.0f / 32768.0f && made.samples [ 1 ] == -8.0f / 32768.0f && made.samples [ 2 ] == 32256.0f / 32768.0f && made.samples [ 3 ] == -32256.0f / 32768.0f && made.samples [ 4 ] == 264.0f / 32768.0f, "with the values of G.711" );
	data.clear ( );
	image::put_bytes ( data, "\xff\x7f\x80\x00\xef", 5 );
	sound_files_wav ( WAV_FORMAT_MU_LAW, 1, 1, 8, extra, data, 5, bytes );
	report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.frames == 5, "a mu-law file reads" );
	report.expect ( made.samples [ 0 ] == 0.0f && made.samples [ 1 ] == 0.0f && made.samples [ 2 ] == 32124.0f / 32768.0f && made.samples [ 3 ] == -32124.0f / 32768.0f && made.samples [ 4 ] == 132.0f / 32768.0f, "with the values of G.711" );

	data.clear ( );
	image::put_le16 ( data, 100 );
	image::put_le16 ( data, 0 );
	image::put_le16 ( data, 0xff9c );
	image::put_le16 ( data, 0 );
	image::put_bytes ( data, "\x74\x00\x00\x00\x0f\x00\x00\x00", 8 );
	image::put_le16 ( extra, 9 );
	sound_files_wav ( WAV_FORMAT_IMA, 2, 16, 4, extra, data, 3, bytes );
	report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.frames == 3 && made.channels == 2, "an IMA file reads as many frames as it says" );
	report.expect ( made.plane ( 0 ) [ 0 ] == 100.0f / 32768.0f && made.plane ( 0 ) [ 1 ] == 107.0f / 32768.0f && made.plane ( 0 ) [ 2 ] == 123.0f / 32768.0f, "nibble 4 at step 7 adds 7, then nibble 7 at step 9 adds 16" );
	report.expect ( made.plane ( 1 ) [ 0 ] == -100.0f / 32768.0f && made.plane ( 1 ) [ 1 ] == -111.0f / 32768.0f, "and the second channel goes its own way" );
	report.expect ( sound_files_survive ( bytes, 5 ), "random damage does no harm" );

	extra.clear ( );
	image::put_le16 ( extra, 6 );
	image::put_le16 ( extra, 2 );
	image::put_le16 ( extra, 256 );
	image::put_le16 ( extra, 0 );
	image::put_le16 ( extra, 512 );
	image::put_le16 ( extra, 0xff00 );
	data.clear ( );
	image::put8 ( data, 1 );
	image::put_le16 ( data, 16 );
	image::put_le16 ( data, 300 );
	image::put_le16 ( data, 200 );
	image::put_bytes ( data, "\x1f\x40", 2 );
	sound_files_wav ( WAV_FORMAT_MICROSOFT, 1, 9, 4, extra, data, 6, bytes );
	report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.frames == 6, "a Microsoft adaptive file reads" );
	report.expect ( made.samples [ 0 ] == 200.0f / 32768.0f && made.samples [ 1 ] == 300.0f / 32768.0f && made.samples [ 2 ] == 416.0f / 32768.0f && made.samples [ 3 ] == 516.0f / 32768.0f && made.samples [ 4 ] == 680.0f / 32768.0f && made.samples [ 5 ] == 844.0f / 32768.0f, "carrying the line on, corrected by the nibble times the spread" );
	report.expect ( sound_files_survive ( bytes, 6 ), "random damage does no harm" );

}

void tests::aiff_reads_every_packing ( check& report ) {

	stock::list < uint8_t > data;
	stock::list < uint8_t > bytes;
	sound::clip made;
	stock::text why;

	auto reads = [ & ] ( const char* packing, int32_t channels, uint32_t frames, int32_t bits ) {

		sound_files_aiff ( packing, channels, frames, bits, data, false, bytes );

		return sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.sample_rate == 44100 && made.channels == channels;

	};

	image::put_be16 ( data, 0x4000 );
	image::put_be16 ( data, 0xc000 );
	report.expect ( reads ( nullptr, 2, 1, 16 ) && made.plane ( 0 ) [ 0 ] == 0.5f && made.plane ( 1 ) [ 0 ] == -0.5f, "16-bit samples, high byte first" );
	report.expect ( reads ( "sowt", 1, 2, 16 ) && made.samples [ 0 ] == 64.0f / 32768.0f && made.samples [ 1 ] == 192.0f / 32768.0f, "and low byte first" );
	report.expect ( reads ( nullptr, 1, 4, 8 ) && made.samples [ 0 ] == 0.5f && made.samples [ 2 ] == -0.5f, "8-bit samples, which have a sign here" );
	image::put_be16 ( data, 0x2000 );
	report.expect ( reads ( "in24", 1, 2, 16 ) && made.samples [ 0 ] == static_cast < float > ( 0x4000c0 ) / 8388608.0f && made.samples [ 1 ] == 0x2000 / 8388608.0f, "24-bit samples" );
	data.clear ( );
	image::put_be32 ( data, 0x3f400000u );
	image::put_be32 ( data, 0xc0000000u );
	report.expect ( reads ( "fl32", 1, 2, 32 ) && made.samples [ 0 ] == 0.75f && made.samples [ 1 ] == -2.0f, "32-bit floats" );
	report.expect ( reads ( "fl64", 1, 1, 64 ) && made.frames == 1, "64-bit floats" );
	report.expect ( reads ( "ulaw", 1, 8, 16 ) && made.frames == 8, "mu-law" );
	data.clear ( );
	image::put_be16 ( data, 0x0080 );
	image::put8 ( data, 0x74 );
	image::put_zeros ( data, 31 );
	report.expect ( reads ( "ima4", 1, 1, 16 ) && made.frames == 64 && made.samples [ 0 ] == 135.0f / 32768.0f && made.samples [ 1 ] == 151.0f / 32768.0f, "Apple's IMA packets, 64 frames in 34 bytes" );
	report.expect ( !reads ( "MAC6", 1, 1, 16 ) && !why.empty ( ), "a packing Lathe does not know is refused by name" );

}

void tests::aiff_reads_its_loop ( check& report ) {

	stock::list < uint8_t > data;
	stock::list < uint8_t > bytes;
	sound::clip made;
	stock::text why;

	image::put_zeros ( data, 8 );
	sound_files_aiff ( nullptr, 1, 4, 16, data, true, bytes );
	report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ) && made.loop_start == 1 && made.loop_end == 3, "the loop runs between the two marks the instrument names" );
	report.expect ( sound_files_survive ( bytes, 14 ), "random damage does no harm" );

}

double tests::sound_files_power ( const sound::clip& of, int32_t channel ) {

	double sum = 0.0;

	for ( int32_t i = 0; i < of.frames; i++ )
		sum += static_cast < double > ( of.plane ( channel ) [ i ] ) * static_cast < double > ( of.plane ( channel ) [ i ] );

	return sum;

}

bool tests::mp3_reads ( const mp3_plan& plan, sound::clip& out, check& report ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	mp3_build ( plan, bytes );

	return report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), out, why ), why.get ( ) );

}

void tests::mp3_plays_each_line_at_its_pitch_and_strength ( check& report ) {

	const int32_t lines [ 4 ] = { 20, 100, 301, 420 };

	for ( int32_t halved = 0; halved < 2; halved++ ) {

		for ( int32_t line : lines ) {

			mp3_plan plan;
			sound::clip made;
			int32_t turns = 0;

			plan.halved = halved > 0;
			plan.frames = 40;
			plan.notes [ 0 ].line = line;

			if ( !mp3_reads ( plan, made, report ) )
				return;

			int32_t size = plan.halved ? 576 : 1152;

			for ( int32_t i = 2 * size + 1; i < made.frames; i++ )
				if ( ( made.plane ( 0 ) [ i - 1 ] < 0.0f ) != ( made.plane ( 0 ) [ i ] < 0.0f ) )
					turns++;

			double wanted = ( line + 0.5 ) * ( made.frames - 2 * size ) / 576.0;
			double granules = made.frames / 576.0;

			report.expect ( made.channels == 1 && made.sample_rate == ( plan.halved ? 22050 : 44100 ) && made.frames == size * plan.frames, "every frame gives its samples" );
			report.expect ( stock::abs ( turns - wanted ) < wanted * 0.06, "a line sounds at its own place between nothing and half the rate" );
			report.expect ( stock::abs ( sound_files_power ( made, 0 ) / ( 288.0 / 1024.0 * granules ) - 1.0 ) < 0.03, "a line of strength one gives 288 of energy a granule" );

		}

	}

}

void tests::mp3_joins_two_channels ( check& report ) {

	mp3_plan plan;
	sound::clip mid;
	sound::clip side;
	sound::clip shared;
	sound::clip brief;

	plan.mode = MP3_JOINT;
	plan.joint = 2;
	plan.notes [ 0 ].line = 60;

	if ( !mp3_reads ( plan, mid, report ) )
		return;

	double whole = sound_files_power ( mid, 0 );

	report.expect ( whole > 0.0 && sound_files_power ( mid, 1 ) == whole, "the middle alone sounds the same on both sides" );
	plan.notes [ 0 ].line = -1;
	plan.notes [ 1 ].line = 60;

	if ( !mp3_reads ( plan, side, report ) )
		return;

	bool turned = side.frames > 0;

	for ( int32_t i = 0; i < side.frames; i++ )
		turned = turned && side.plane ( 0 ) [ i ] == -side.plane ( 1 ) [ i ] && side.plane ( 0 ) [ i ] == mid.plane ( 0 ) [ i ];

	report.expect ( turned, "the side alone sounds turned over on the right" );
	plan.joint = 1;
	plan.notes [ 0 ].line = 60;
	plan.notes [ 1 ].line = -1;
	plan.notes [ 1 ].packing = 15;
	plan.notes [ 1 ].scale = 2;

	if ( !mp3_reads ( plan, shared, report ) )
		return;

	double left = sound_files_power ( shared, 0 );
	double right = sound_files_power ( shared, 1 );

	report.expect ( stock::abs ( left / right - 1.0 / 3.0 ) < 0.001, "a place two steps from the right is tan 30 degrees louder there" );
	plan.mode = 0;
	plan.joint = 0;
	plan.notes [ 1 ] = plan.notes [ 0 ];
	plan.notes [ 1 ].block = MP3_BLOCK_SHORT;
	report.expect ( mp3_reads ( plan, brief, report ) && sound_files_power ( brief, 1 ) > 0.0 && sound_files_power ( brief, 1 ) < sound_files_power ( brief, 0 ) * 0.4, "a line of a short block lasts a third as long" );

}

void tests::mp3_reads_sound_kept_in_earlier_frames ( check& report ) {

	for ( int32_t halved = 0; halved < 2; halved++ ) {

		mp3_plan plan;
		sound::clip apart;
		sound::clip kept;

		plan.halved = halved > 0;
		plan.notes [ 0 ].line = 200;

		if ( !mp3_reads ( plan, apart, report ) )
			return;

		plan.reserved = true;

		if ( !mp3_reads ( plan, kept, report ) )
			return;

		report.expect ( kept.frames == apart.frames && stock::bytes_equal ( kept.plane ( 0 ), apart.plane ( 0 ), kept.frames * static_cast < int64_t > ( sizeof ( float ) ) ), "sound written ahead into earlier frames reads the same" );

	}

}

void tests::mp3_leaves_out_what_the_encoder_added ( check& report ) {

	mp3_plan plan;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > tagged;
	sound::clip whole;
	sound::clip made;
	stock::text why;

	plan.notes [ 0 ].line = 90;
	mp3_build ( plan, plain );
	image::put_bytes ( tagged, "ID3\x04\x00\x00\x00\x00\x01\x05", 10 );
	image::put_zeros ( tagged, 133 );
	tagged.add ( plain.data ( ), 21 );
	image::put_bytes ( tagged, "Info\x00\x00\x00\x00Lathe1.00", 17 );
	image::put_zeros ( tagged, 12 );
	image::put_bytes ( tagged, "\x24\x03\xe8", 3 );
	image::put_zeros ( tagged, 417 - 21 - 32 );
	tagged.add ( plain.data ( ), plain.count ( ) );

	if ( !report.expect ( sound::reading_clip ( plain.data ( ), plain.count ( ), whole, why ) && sound::reading_clip ( tagged.data ( ), tagged.count ( ), made, why ), why.get ( ) ) )
		return;

	report.same ( made.frames, 12 * 1152 - 576 - 1000, "576 samples before the sound and 1000 after it are left out" );
	report.expect ( stock::bytes_equal ( made.plane ( 0 ), whole.plane ( 0 ) + 576 + 529, made.frames * static_cast < int64_t > ( sizeof ( float ) ) ), "with the 529 samples a decoder is late" );

}

void tests::mp3_survives_damage ( check& report ) {

	mp3_plan plan;
	stock::list < uint8_t > bytes;
	stock::random_state random = stock::random_seeded ( 21 );

	plan.mode = MP3_JOINT;
	plan.reserved = true;

	for ( int32_t kind = 0; kind < 16; kind++ ) {

		plan.halved = ( kind & 1 ) != 0;
		plan.joint = kind >> 1 & 3;
		plan.notes [ 0 ].line = 340;
		plan.notes [ 1 ].line = 12;
		plan.notes [ 1 ].block = kind & 8 ? MP3_BLOCK_SHORT : 0;
		mp3_build ( plan, bytes );
		report.expect ( sound_files_survive ( bytes, static_cast < uint32_t > ( 30 + kind ) ), "random damage does no harm" );

		for ( int32_t i = 0; i < bytes.count ( ); i++ )
			if ( i % ( plan.halved ? 208 : 417 ) >= 4 )
				bytes [ i ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		sound::clip made;
		stock::text why;

		report.expect ( sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why ), "frames filled with noise still read" );

	}

}

void tests::sound_files_tests ( suite& into ) {

	into.add ( "flac_reads_the_example_of_its_specification", flac_reads_the_example_of_its_specification );
	into.add ( "flac_reads_every_way_of_packing", flac_reads_every_way_of_packing );
	into.add ( "flac_reads_an_ogg_wrapping", flac_reads_an_ogg_wrapping );
	into.add ( "flac_refuses_damage", flac_refuses_damage );
	into.add ( "mp3_plays_each_line_at_its_pitch_and_strength", mp3_plays_each_line_at_its_pitch_and_strength );
	into.add ( "mp3_joins_two_channels", mp3_joins_two_channels );
	into.add ( "mp3_reads_sound_kept_in_earlier_frames", mp3_reads_sound_kept_in_earlier_frames );
	into.add ( "mp3_leaves_out_what_the_encoder_added", mp3_leaves_out_what_the_encoder_added );
	into.add ( "mp3_survives_damage", mp3_survives_damage );
	into.add ( "wav_reads_companded_and_adaptive_samples", wav_reads_companded_and_adaptive_samples );
	into.add ( "aiff_reads_every_packing", aiff_reads_every_packing );
	into.add ( "aiff_reads_its_loop", aiff_reads_its_loop );

}