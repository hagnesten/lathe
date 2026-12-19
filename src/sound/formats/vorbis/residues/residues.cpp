#include "sound/formats/vorbis/residues/residues.h"

bool sound::residues_partition ( const vorbis_book& book, int32_t type, vorbis_bits& from, float* vector, int32_t offset, int32_t size, int32_t length ) {

	int32_t dimensions = book.dimensions;

	if ( type == 0 ) {

		int32_t step = size / dimensions;

		for ( int32_t k = 0; k < step; k++ ) {

			const float* values = books_vector ( book, books_decode ( book, from ) );

			if ( !values )
				return false;

			for ( int32_t d = 0; d < dimensions; d++ ) {

				int32_t at = offset + k + d * step;

				if ( at < length )
					vector [ at ] += values [ d ];

			}

		}

		return true;

	}

	int32_t i = 0;

	while ( i < size ) {

		const float* values = books_vector ( book, books_decode ( book, from ) );

		if ( !values )
			return false;

		for ( int32_t d = 0; d < dimensions && i < size; d++, i++ )
			if ( offset + i < length )
				vector [ offset + i ] += values [ d ];

	}

	return true;

}

bool sound::residues_pass ( const vorbis_setup& setup, const vorbis_residue& residue, vorbis_bits& from, float* const* vectors, const bool* skip, int32_t channels, int32_t length, residue_work& work ) {

	int32_t begin = residue.begin < length ? residue.begin : length;
	int32_t end = residue.end < length ? residue.end : length;
	const vorbis_book& classbook = setup.books [ residue.classbook ];
	int32_t per_word = classbook.dimensions;
	int32_t partitions = ( end - begin ) / residue.partition_size;
	int32_t stride = partitions + per_word;
	int32_t type = residue.type == 0 ? 0 : 1;

	if ( partitions <= 0 || per_word <= 0 )
		return true;

	work.classes.resize ( channels * stride );

	for ( int32_t pass = 0; pass < 8; pass++ ) {

		int32_t p = 0;

		while ( p < partitions ) {

			if ( pass == 0 ) {

				for ( int32_t c = 0; c < channels; c++ ) {

					if ( skip [ c ] )
						continue;

					int32_t word = books_decode ( classbook, from );

					if ( word < 0 )
						return false;

					for ( int32_t i = per_word - 1; i >= 0; i-- ) {

						work.classes [ c * stride + p + i ] = word % residue.classifications;
						word /= residue.classifications;

					}

				}

			}

			for ( int32_t i = 0; i < per_word && p < partitions; i++, p++ ) {

				for ( int32_t c = 0; c < channels; c++ ) {

					if ( skip [ c ] )
						continue;

					int32_t book = residue.books [ work.classes [ c * stride + p ] * 8 + pass ];

					if ( book < 0 )
						continue;

					if ( !residues_partition ( setup.books [ book ], type, from, vectors [ c ], begin + p * residue.partition_size, residue.partition_size, length ) )
						return false;

				}

			}

		}

	}

	return true;

}

void sound::residues_decode ( const vorbis_setup& setup, const vorbis_residue& residue, vorbis_bits& from, float* const* vectors, const bool* skip, int32_t channels, int32_t half, residue_work& work ) {

	if ( residue.type != 2 ) {

		residues_pass ( setup, residue, from, vectors, skip, channels, half, work );

		return;

	}

	bool any = false;

	for ( int32_t c = 0; c < channels; c++ )
		any = any || !skip [ c ];

	if ( !any )
		return;

	int32_t length = half * channels;
	float* woven [ 1 ] = { nullptr };
	bool none [ 1 ] = { false };

	work.woven.resize ( length );

	for ( int32_t i = 0; i < length; i++ )
		work.woven [ i ] = 0.0f;

	woven [ 0 ] = work.woven.data ( );
	residues_pass ( setup, residue, from, woven, none, 1, length, work );

	for ( int32_t i = 0; i < half; i++ )
		for ( int32_t c = 0; c < channels; c++ )
			vectors [ c ] [ i ] = work.woven [ i * channels + c ];

}