#include "tests/speech_tests/speech_tests.h"
#include "sound/speech/listening/listening.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

void tests::speech_made ( stock::list < float >& out ) {

	out.resize ( SPEECH_FRAMES * SPEECH_HOP );

	double turn = 0.0;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		double seconds = static_cast < double > ( i ) / SPEECH_RATE;
		double pitch = 120.0 + 25.0 * stock::sin ( seconds * 9.0 );
		double loud = 0.5 + 0.5 * stock::sin ( seconds * 20.0 );
		double sum = 0.0;

		turn += pitch / SPEECH_RATE;

		for ( int32_t h = 1; h <= 24; h++ ) {

			double place = pitch * h;
			double first = ( place - 600.0 ) / 200.0;
			double second = ( place - 1700.0 ) / 300.0;

			sum += ( 1.0 / ( 1.0 + first * first ) + 0.5 / ( 1.0 + second * second ) ) * stock::sin ( stock::tau * turn * h );

		}

		out [ i ] = static_cast < float > ( sum * loud * 0.12 );

	}

}

double tests::speech_apart ( const stock::list < float >& was, const stock::list < float >& heard ) {

	double sound = 0.0;
	double wrong = 0.0;

	for ( int32_t i = SPEECH_HOP * 2; i < was.count ( ); i++ ) {

		double before = was [ i - SPEECH_HOP ];
		double off = heard [ i ] - before;

		sound += before * before;
		wrong += off * off;

	}

	return 10.0 * stock::log10 ( sound / wrong );

}

void tests::odds_come_back_and_likely_bits_cost_little ( check& report ) {

	stock::random_state random = stock::random_seeded ( 41 );
	stock::list < uint8_t > bits;
	stock::odds_writer out;
	uint16_t rare = ODDS_ONE / 2;
	bool same = true;

	for ( int32_t i = 0; i < 8000; i++ )
		bits.push ( stock::random_next ( random ) % 50u == 0u ? 1 : 0 );

	for ( int32_t i = 0; i < bits.count ( ); i++ )
		out.bit ( rare, bits [ i ] != 0 );

	out.plain ( 0xABCDEu, 20 );
	out.finish ( );

	stock::odds_reader in ( out.bytes.data ( ), out.bytes.count ( ) );

	rare = ODDS_ONE / 2;

	for ( int32_t i = 0; i < bits.count ( ) && same; i++ )
		same = in.bit ( rare ) == ( bits [ i ] != 0 );

	report.expect ( same && in.plain ( 20 ) == 0xABCDEu, "eight thousand bits and a plain number after them read back as written" );
	report.expect ( out.bytes.count ( ) < 220, stock::text ( stock::writer ( ).add ( "one in fifty set holds 141 bytes of news, and takes " ).number ( out.bytes.count ( ) ).get ( ) ).get ( ) );

	stock::odds_writer full;

	full.plain ( 0xFFFFFFFFu, 32 );
	full.plain ( 0xFFFFFFFFu, 32 );
	full.finish ( );

	stock::odds_reader again ( full.bytes.data ( ), full.bytes.count ( ) );

	report.expect ( again.plain ( 32 ) == 0xFFFFFFFFu && again.plain ( 32 ) == 0xFFFFFFFFu, "a carry runs back through bytes that are full" );

	stock::odds_reader none ( nullptr, 0 );

	report.expect ( none.plain ( 32 ) == 0u, "and reading nothing gives zeros" );

}

void tests::a_forward_transform_and_its_inverse_give_the_sound_back ( check& report ) {

	sound::vorbis_transform plan;
	stock::random_state random = stock::random_seeded ( 7 );
	float block [ 64 ] = { };
	float spectrum [ 32 ] = { };
	double worst = 0.0;

	sound::transform_prepare ( plan, 64 );

	for ( float& one : block )
		one = static_cast < float > ( static_cast < int32_t > ( stock::random_next ( random ) % 2001u ) - 1000 ) / 1000.0f;

	sound::transform_forward ( plan, block, spectrum );

	for ( int32_t k = 0; k < 32; k++ ) {

		double sum = 0.0;

		for ( int32_t i = 0; i < 64; i++ )
			sum += block [ i ] * stock::cos ( stock::tau / 64.0 * ( i + 0.5 + 16.0 ) * ( k + 0.5 ) );

		worst = stock::max ( worst, stock::abs ( sum / 16.0 - spectrum [ k ] ) );

	}

	report.expect ( worst < 1.0e-5, "the forward transform is the sum that defines it, over a quarter of the block" );

	float back [ 64 ] = { };

	sound::transform_inverse ( plan, spectrum, back );
	worst = 0.0;

	for ( int32_t i = 0; i < 16; i++ )
		worst = stock::max ( worst, static_cast < double > ( stock::abs ( back [ i ] - ( block [ i ] - block [ 31 - i ] ) ) ) );

	report.expect ( worst < 1.0e-5, "and its inverse gives a block's first half less its mirror image, which the block before cancels" );

}

void tests::speech_comes_back_close_within_its_bytes ( check& report ) {

	const int32_t budgets [ 3 ] = { 40, 64, 160 };
	const double least [ 3 ] = { 6.0, 10.0, 20.0 };
	stock::list < float > said;
	stock::list < float > heard;

	speech_made ( said );
	heard.resize ( said.count ( ) );

	for ( int32_t b = 0; b < 3; b++ ) {

		sound::talker from;
		sound::listener to;
		stock::list < uint8_t > bytes;
		int32_t most = 0;

		sound::talking_begin ( from );
		sound::listening_begin ( to );

		for ( int32_t i = 0; i < SPEECH_FRAMES; i++ ) {

			sound::talking_frame ( from, said.data ( ) + i * SPEECH_HOP, budgets [ b ], bytes );
			sound::listening_frame ( to, bytes.data ( ), bytes.count ( ), heard.data ( ) + i * SPEECH_HOP );
			most = stock::max ( most, bytes.count ( ) );

		}

		double apart = speech_apart ( said, heard );

		report.expect ( most <= budgets [ b ] && apart > least [ b ], stock::text ( stock::writer ( ).add ( "frames of at most " ).number ( most ).add ( " bytes come back one frame later, " ).fixed ( apart, 1 ).add ( " dB above what is wrong with them" ).get ( ) ).get ( ) );

	}

	sound::talker still;
	stock::list < uint8_t > bytes;
	float quiet [ SPEECH_HOP ] = { };

	sound::talking_begin ( still );
	sound::talking_frame ( still, quiet, 64, bytes );
	report.expect ( bytes.count ( ) <= 4 && sound::talking_loudness ( quiet ) == 0.0f, "silence takes next to nothing" );

}

void tests::lost_speech_fades_and_damaged_speech_stays_bounded ( check& report ) {

	sound::talker from;
	sound::listener to;
	stock::list < float > said;
	stock::list < uint8_t > bytes;
	stock::random_state random = stock::random_seeded ( 99 );
	float out [ SPEECH_HOP ] = { };

	speech_made ( said );
	sound::talking_begin ( from );
	sound::listening_begin ( to );

	for ( int32_t i = 0; i < 10; i++ ) {

		sound::talking_frame ( from, said.data ( ) + i * SPEECH_HOP, 64, bytes );
		sound::listening_frame ( to, bytes.data ( ), bytes.count ( ), out );

	}

	float before = sound::talking_loudness ( out );

	sound::listening_miss ( to, out );

	float first = sound::talking_loudness ( out );

	for ( int32_t i = 0; i < LISTENING_MISSED_MOST + 1; i++ )
		sound::listening_miss ( to, out );

	report.expect ( before > 0.01f && first > before * 0.2f && first < before * 2.0f, "the first frame that is lost is covered by what came before it" );
	report.expect ( sound::talking_loudness ( out ) == 0.0f, "and after six there is silence" );

	bool bounded = true;

	for ( int32_t i = 0; i < 3000; i++ ) {

		if ( i % 2 == 0 ) {

			bytes.resize ( static_cast < int32_t > ( stock::random_next ( random ) % 300u ) );

			for ( uint8_t& one : bytes )
				one = static_cast < uint8_t > ( stock::random_next ( random ) );

		} else {

			sound::talking_frame ( from, said.data ( ) + i % SPEECH_FRAMES * SPEECH_HOP, 64, bytes );
			bytes [ static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( bytes.count ( ) ) ) ] ^= static_cast < uint8_t > ( 1u << ( stock::random_next ( random ) % 8u ) );

		}

		sound::listening_frame ( to, bytes.data ( ), bytes.count ( ), out );

		for ( float one : out )
			bounded = bounded && one >= -1.0f && one <= 1.0f;

	}

	report.expect ( bounded, "three thousand random and damaged frames give nothing louder than full scale" );

}

void tests::speech_tests ( suite& into ) {

	into.add ( "odds_come_back_and_likely_bits_cost_little", odds_come_back_and_likely_bits_cost_little );
	into.add ( "a_forward_transform_and_its_inverse_give_the_sound_back", a_forward_transform_and_its_inverse_give_the_sound_back );
	into.add ( "speech_comes_back_close_within_its_bytes", speech_comes_back_close_within_its_bytes );
	into.add ( "lost_speech_fades_and_damaged_speech_stays_bounded", lost_speech_fades_and_damaged_speech_stays_bounded );

}