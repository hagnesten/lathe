#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/vorbis/bits/bits.h"
#include "sound/formats/vorbis/setup/setup.h"

#define RESIDUES_CHANNELS_MOST 256

namespace sound {

	struct residue_work {

		stock::list < int32_t > classes;
		stock::list < float > woven;

	};

	void residues_decode ( const vorbis_setup& setup, const vorbis_residue& residue, vorbis_bits& from, float* const* vectors, const bool* skip, int32_t channels, int32_t half, residue_work& work );

	bool residues_pass ( const vorbis_setup& setup, const vorbis_residue& residue, vorbis_bits& from, float* const* vectors, const bool* skip, int32_t channels, int32_t length, residue_work& work );

	bool residues_partition ( const vorbis_book& book, int32_t type, vorbis_bits& from, float* vector, int32_t offset, int32_t size, int32_t length );

}