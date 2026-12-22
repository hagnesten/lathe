#include "sound/formats/vorbis/decoding/decoding.h"
#include "sound/formats/ogg/ogg.h"
#include "stock/strings/writer/writer.h"

bool sound::decoding_start ( vorbis_decoder& decoder, const uint8_t* identity, int64_t identity_size, const uint8_t* comments, int64_t comments_size, const uint8_t* setup, int64_t setup_size, stock::text& why ) {

	decoder = vorbis_decoder ( );

	if ( !setup_identity ( identity, identity_size, decoder.setup, why ) || !setup_comments ( comments, comments_size, decoder.setup, why ) || !setup_read ( setup, setup_size, decoder.setup, why ) )
		return false;

	int32_t channels = decoder.setup.channels;

	for ( int32_t k = 0; k < 2; k++ ) {

		if ( !transform_prepare ( decoder.transforms [ k ], decoder.setup.blocks [ k ] ) ) {

			why = stock::text ( "a block size is not a power of two" );

			return false;

		}

		transform_slope ( decoder.setup.blocks [ k ] / 2, decoder.slopes [ k ] );

	}

	decoder.previous.resize ( channels );
	decoder.spectra.resize ( channels );
	decoder.planes.resize ( channels );
	decoder.floors.resize ( channels );
	decoder.silent.resize ( channels );
	decoder.curve.resize ( decoder.setup.blocks [ 1 ] / 2 );
	decoder.block.resize ( decoder.setup.blocks [ 1 ] );

	for ( int32_t c = 0; c < channels; c++ )
		decoder.spectra [ c ].resize ( decoder.setup.blocks [ 1 ] / 2 );

	return true;

}

void sound::decoding_restart ( vorbis_decoder& decoder ) {

	decoder.previous_size = 0;
	decoder.frames = 0;

	for ( stock::list < float >& plane : decoder.planes )
		plane.clear ( );

}

bool sound::decoding_packet ( vorbis_decoder& decoder, const uint8_t* bytes, int64_t size ) {

	const vorbis_setup& setup = decoder.setup;
	vorbis_bits from = vorbis_bits_over ( bytes, size );
	int32_t channels = setup.channels;

	if ( vorbis_read ( from, 1 ) != 0 || from.ended )
		return false;

	int32_t chosen = static_cast < int32_t > ( vorbis_read ( from, vorbis_ilog ( static_cast < uint32_t > ( setup.modes.count ( ) - 1 ) ) ) );

	if ( from.ended || chosen >= setup.modes.count ( ) )
		return false;

	const vorbis_mode& mode = setup.modes [ chosen ];
	const vorbis_mapping& mapping = setup.mappings [ mode.mapping ];
	int32_t kind = mode.long_block ? 1 : 0;
	int32_t size_now = setup.blocks [ kind ];
	int32_t half = size_now / 2;
	bool long_before = true;
	bool long_after = true;

	if ( mode.long_block ) {

		long_before = vorbis_read ( from, 1 ) != 0;
		long_after = vorbis_read ( from, 1 ) != 0;

	}

	if ( from.ended )
		return false;

	for ( int32_t c = 0; c < channels; c++ ) {

		const vorbis_floor& floor = setup.floors [ mapping.floors [ mapping.mux [ c ] ] ];

		floors_decode ( setup, floor, from, decoder.floors [ c ] );
		decoder.silent [ c ] = !decoder.floors [ c ].used;

		float* spectrum = decoder.spectra [ c ].data ( );

		for ( int32_t i = 0; i < half; i++ )
			spectrum [ i ] = 0.0f;

	}

	for ( int32_t i = 0; i < mapping.magnitudes.count ( ); i++ ) {

		int32_t magnitude = mapping.magnitudes [ i ];
		int32_t angle = mapping.angles [ i ];

		if ( !decoder.silent [ magnitude ] || !decoder.silent [ angle ] ) {

			decoder.silent [ magnitude ] = false;
			decoder.silent [ angle ] = false;

		}

	}

	for ( int32_t s = 0; s < mapping.submaps; s++ ) {

		float* vectors [ RESIDUES_CHANNELS_MOST ] = { };
		bool skip [ RESIDUES_CHANNELS_MOST ] = { };
		int32_t count = 0;

		for ( int32_t c = 0; c < channels && count < RESIDUES_CHANNELS_MOST; c++ ) {

			if ( mapping.mux [ c ] != s )
				continue;

			vectors [ count ] = decoder.spectra [ c ].data ( );
			skip [ count ] = decoder.silent [ c ];
			count++;

		}

		residues_decode ( setup, setup.residues [ mapping.residues [ s ] ], from, vectors, skip, count, half, decoder.work );

	}

	for ( int32_t i = mapping.magnitudes.count ( ) - 1; i >= 0; i-- ) {

		float* magnitudes = decoder.spectra [ mapping.magnitudes [ i ] ].data ( );
		float* angles = decoder.spectra [ mapping.angles [ i ] ].data ( );

		for ( int32_t j = 0; j < half; j++ ) {

			float m = magnitudes [ j ];
			float a = angles [ j ];

			if ( m > 0.0f ) {

				if ( a > 0.0f ) {

					angles [ j ] = m - a;

				} else {

					angles [ j ] = m;
					magnitudes [ j ] = m + a;

				}

			} else {

				if ( a > 0.0f ) {

					angles [ j ] = m + a;

				} else {

					angles [ j ] = m;
					magnitudes [ j ] = m - a;

				}

			}

		}

	}

	int32_t before = decoder.previous_size;
	int32_t left = mode.long_block && !long_before ? setup.blocks [ 0 ] / 2 : half;
	int32_t right = mode.long_block && !long_after ? setup.blocks [ 0 ] / 2 : half;
	const float* left_slope = decoder.slopes [ left == half ? kind : 0 ].data ( );
	const float* right_slope = decoder.slopes [ right == half ? kind : 0 ].data ( );

	for ( int32_t c = 0; c < channels; c++ ) {

		float* spectrum = decoder.spectra [ c ].data ( );
		float* block = decoder.block.data ( );

		if ( decoder.floors [ c ].used ) {

			const vorbis_floor& floor = setup.floors [ mapping.floors [ mapping.mux [ c ] ] ];

			floors_curve ( floor, decoder.floors [ c ], half, decoder.curve.data ( ) );

			for ( int32_t i = 0; i < half; i++ )
				spectrum [ i ] *= decoder.curve [ i ];

		} else {

			for ( int32_t i = 0; i < half; i++ )
				spectrum [ i ] = 0.0f;

		}

		transform_inverse ( decoder.transforms [ kind ], spectrum, block );
		transform_window ( block, size_now, left_slope, left, right_slope, right );

		stock::list < float >& kept = decoder.previous [ c ];
		stock::list < float >& plane = decoder.planes [ c ];

		if ( before > 0 ) {

			int32_t length = before / 4 + size_now / 4;
			int32_t shift = before / 4 - size_now / 4;
			int32_t start = plane.count ( );

			plane.resize ( start + length );

			for ( int32_t t = 0; t < length; t++ ) {

				float value = t < kept.count ( ) ? kept [ t ] : 0.0f;
				int32_t at = t - shift;

				if ( at >= 0 && at < size_now )
					value += block [ at ];

				plane [ start + t ] = value;

			}

		}

		kept.resize ( half );

		for ( int32_t i = 0; i < half; i++ )
			kept [ i ] = block [ half + i ];

	}

	if ( before > 0 )
		decoder.frames += before / 4 + size_now / 4;

	decoder.previous_size = size_now;

	return true;

}

bool sound::decoding_ogg ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	ogg_stream stream;
	vorbis_decoder decoder;

	if ( !ogg_read ( bytes, size, stream, why ) )
		return false;

	if ( stream.packets.count ( ) < 3 ) {

		why = stock::text ( "the Ogg file has fewer than the three Vorbis headers" );

		return false;

	}

	const uint8_t* base = stream.bytes.data ( );
	const ogg_packet* heads = stream.packets.data ( );

	if ( !decoding_start ( decoder, base + heads [ 0 ].from, heads [ 0 ].size, base + heads [ 1 ].from, heads [ 1 ].size, base + heads [ 2 ].from, heads [ 2 ].size, why ) )
		return false;

	for ( int32_t i = 3; i < stream.packets.count ( ); i++ ) {

		decoding_packet ( decoder, base + stream.packets [ i ].from, stream.packets [ i ].size );

		if ( decoder.frames > DECODING_FRAMES_MOST ) {

			why = stock::text ( "the sound is too long" );

			return false;

		}

	}

	int64_t frames = decoder.frames;

	if ( stream.last_granule >= 0 && stream.last_granule < frames )
		frames = stream.last_granule;

	if ( frames <= 0 || !out.make ( decoder.setup.channels, decoder.setup.sample_rate, static_cast < int32_t > ( frames ) ) ) {

		why = stock::text ( "the Vorbis stream holds no sound" );

		return false;

	}

	for ( int32_t c = 0; c < decoder.setup.channels; c++ ) {

		float* plane = out.plane ( setup_channel ( decoder.setup.channels, c ) );
		const stock::list < float >& from = decoder.planes [ c ];

		for ( int64_t i = 0; i < frames; i++ )
			plane [ i ] = i < from.count ( ) ? from [ static_cast < int32_t > ( i ) ] : 0.0f;

	}

	if ( decoder.setup.loop_end > decoder.setup.loop_start && decoder.setup.loop_end <= frames )
		out.set_loop ( static_cast < int32_t > ( decoder.setup.loop_start ), static_cast < int32_t > ( decoder.setup.loop_end ) );

	return true;

}