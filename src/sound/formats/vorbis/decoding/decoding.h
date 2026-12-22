#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"
#include "sound/formats/vorbis/setup/setup.h"
#include "sound/formats/vorbis/floors/floors.h"
#include "sound/formats/vorbis/residues/residues.h"
#include "sound/formats/vorbis/transform/transform.h"

#define DECODING_FRAMES_MOST 345600000

namespace sound {

	struct vorbis_decoder {

		vorbis_setup setup;
		vorbis_transform transforms [ 2 ];
		stock::list < float > slopes [ 2 ];
		stock::list < stock::list < float > > previous;
		int32_t previous_size = 0;
		stock::list < stock::list < float > > spectra;
		stock::list < float > curve;
		stock::list < float > block;
		stock::list < vorbis_floor_data > floors;
		stock::list < bool > silent;
		stock::list < stock::list < float > > planes;
		residue_work work;
		int64_t frames = 0;

	};

	bool decoding_start ( vorbis_decoder& decoder, const uint8_t* identity, int64_t identity_size, const uint8_t* comments, int64_t comments_size, const uint8_t* setup, int64_t setup_size, stock::text& why );

	void decoding_restart ( vorbis_decoder& decoder );

	bool decoding_packet ( vorbis_decoder& decoder, const uint8_t* bytes, int64_t size );

	bool decoding_ogg ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

}