#include "sound/formats/mp3/synthesis/synthesis.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constexpr int32_t mp3_half_window [ MP3_WINDOW / 2 + 1 ] = {

	0, -1, -1, -1, -1, -1, -1, -2, -2, -2, -2, -3, -3, -4, -4, -5,
	-5, -6, -7, -7, -8, -9, -10, -11, -13, -14, -16, -17, -19, -21, -24, -26,
	-29, -31, -35, -38, -41, -45, -49, -53, -58, -63, -68, -73, -79, -85, -91, -97,
	-104, -111, -117, -125, -132, -139, -147, -154, -161, -169, -176, -183, -190, -196, -202, -208,
	-213, -218, -222, -225, -227, -228, -228, -227, -224, -221, -215, -208, -200, -189, -177, -163,
	-146, -127, -106, -83, -57, -29, 2, 36, 72, 111, 153, 197, 244, 294, 347, 401,
	459, 519, 581, 645, 711, 779, 848, 919, 991, 1064, 1137, 1210, 1283, 1356, 1428, 1498,
	1567, 1634, 1698, 1759, 1817, 1870, 1919, 1962, 2001, 2032, 2057, 2075, 2085, 2087, 2080, 2063,
	2037, 2000, 1952, 1893, 1822, 1739, 1644, 1535, 1414, 1280, 1131, 970, 794, 605, 402, 185,
	-45, -288, -545, -814, -1095, -1388, -1692, -2006, -2330, -2663, -3004, -3351, -3705, -4063, -4425, -4788,
	-5153, -5517, -5879, -6237, -6589, -6935, -7271, -7597, -7910, -8209, -8491, -8755, -8998, -9219, -9416, -9585,
	-9727, -9838, -9916, -9959, -9966, -9935, -9863, -9750, -9592, -9389, -9139, -8840, -8492, -8092, -7640, -7134,
	-6574, -5959, -5288, -4561, -3776, -2935, -2037, -1082, -70, 998, 2122, 3300, 4533, 5818, 7154, 8540,
	9975, 11455, 12980, 14548, 16155, 17799, 19478, 21189, 22929, 24694, 26482, 28289, 30112, 31947, 33791, 35640,
	37489, 39336, 41176, 43006, 44821, 46617, 48390, 50137, 51853, 53534, 55178, 56778, 58333, 59838, 61289, 62684,
	64019, 65290, 66494, 67629, 68692, 69679, 70590, 71420, 72169, 72835, 73415, 73908, 74313, 74630, 74856, 74992,
	75038

};

void sound::mp3_waves_make ( mp3_waves& out ) {

	constexpr double pi = 3.14159265358979323846;

	out = mp3_waves ( );

	for ( int32_t line = 0; line < MP3_SLOTS; line++ ) {

		for ( int32_t n = 0; n < 36; n++ ) {

			double wave = stock::cos ( pi / 72.0 * ( 2 * n + 19 ) * ( 2 * line + 1 ) );
			double wide = stock::sin ( pi / 36.0 * ( n + 0.5 ) );
			double rise = n < 6 ? 0.0 : n < 12 ? stock::sin ( pi / 12.0 * ( n - 5.5 ) ) : 1.0;
			double fall = n < 24 ? 1.0 : n < 30 ? stock::sin ( pi / 12.0 * ( n - 17.5 ) ) : 0.0;

			out.blocks [ 0 ] [ line ] [ n ] = static_cast < float > ( wave * wide );
			out.blocks [ 1 ] [ line ] [ n ] = static_cast < float > ( wave * ( n < 18 ? wide : fall ) );
			out.blocks [ 3 ] [ line ] [ n ] = static_cast < float > ( wave * ( n < 18 ? rise : wide ) );

		}

		for ( int32_t n = 0; n < 12; n++ )
			out.blocks [ MP3_BLOCK_SHORT ] [ line ] [ 6 + line % 3 * 6 + n ] = static_cast < float > ( stock::cos ( pi / 24.0 * ( 2 * n + 7 ) * ( line / 3 * 2 + 1 ) ) * stock::sin ( pi / 12.0 * ( n + 0.5 ) ) );

	}

	for ( int32_t band = 0; band < MP3_BANDS; band++ )
		for ( int32_t n = 0; n < MP3_BANDS * 2; n++ )
			out.phases [ band ] [ n ] = static_cast < float > ( stock::cos ( pi / 64.0 * ( 16 + n ) * ( 2 * band + 1 ) ) );

	for ( int32_t n = 0; n < MP3_WINDOW; n++ )
		out.window [ n ] = static_cast < float > ( mp3_half_window [ stock::min ( n, MP3_WINDOW - n ) ] ) * ( n >> 6 & 1 ? -1.0f : 1.0f ) / 65536.0f;

}

void sound::mp3_synthesize ( const mp3_waves& waves, const mp3_part& part, const float* lines, int32_t used, mp3_voice& voice, float* out ) {

	float slots [ MP3_SLOTS ] [ MP3_BANDS ];

	for ( int32_t band = 0; band < MP3_BANDS; band++ ) {

		int32_t block = part.mixed && band < 2 ? 0 : part.block;
		float made [ MP3_SLOTS * 2 ] = { };

		for ( int32_t line = 0; line < MP3_SLOTS && band * MP3_SLOTS + line < used; line++ ) {

			const float* wave = waves.blocks [ block ] [ line ];
			float value = lines [ band * MP3_SLOTS + line ];

			for ( int32_t n = 0; n < MP3_SLOTS * 2; n++ )
				made [ n ] += value * wave [ n ];

		}

		for ( int32_t slot = 0; slot < MP3_SLOTS; slot++ ) {

			float value = made [ slot ] + voice.overlap [ band ] [ slot ];

			slots [ slot ] [ band ] = band & slot & 1 ? -value : value;
			voice.overlap [ band ] [ slot ] = made [ MP3_SLOTS + slot ];

		}

	}

	for ( int32_t slot = 0; slot < MP3_SLOTS; slot++ )
		mp3_synthesize_slot ( waves, slots [ slot ], voice, out + slot * MP3_BANDS );

}

void sound::mp3_synthesize_slot ( const mp3_waves& waves, const float* bands, mp3_voice& voice, float* out ) {

	voice.slot = ( voice.slot + 1 ) % MP3_PAST;

	float* now = voice.past [ voice.slot ];

	stock::bytes_zero ( now, sizeof ( voice.past [ 0 ] ) );
	stock::bytes_zero ( out, MP3_BANDS * sizeof ( float ) );

	for ( int32_t band = 0; band < MP3_BANDS; band++ )
		for ( int32_t n = 0; bands [ band ] != 0.0f && n < MP3_BANDS * 2; n++ )
			now [ n ] += bands [ band ] * waves.phases [ band ] [ n ];

	for ( int32_t back = 0; back < MP3_PAST; back++ ) {

		const float* past = voice.past [ ( voice.slot + MP3_PAST - back ) % MP3_PAST ] + ( back & 1 ) * MP3_BANDS;
		const float* window = waves.window + back * MP3_BANDS;

		for ( int32_t n = 0; n < MP3_BANDS; n++ )
			out [ n ] += past [ n ] * window [ n ];

	}

}