#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/files/packets/packets.h"
#include "sound/formats/opus/reading/reading.h"
#include "sound/formats/vorbis/decoding/decoding.h"
#include "sound/sources/supply/supply.h"

#define VOICING_HEAD 44
#define VOICING_CHANNELS_MOST 8
#define VOICING_BYTES_MOST 0xffffff00ll
#define VOICING_GAP 0.05
#define VOICING_NEAR 48000
#define VOICING_TICK 0.001
#define VOICING_SETUPS 3
#define VOICING_OPUS_BOX 11
#define VOICING_OPUS_EARLY 0.08

namespace films {

	struct voicing {

		const sound::supply* from = nullptr;
		const track* of = nullptr;
		bool ( *more ) ( void* given ) = nullptr;
		void ( *jump ) ( void* given, double time ) = nullptr;
		void* given = nullptr;
		sound::vorbis_decoder decoder;
		sound::opus_reading opus;
		int32_t channels = 0;
		int32_t rate = 0;
		int64_t frames = 0;
		int32_t next = 0;
		int64_t at = 0;
		stock::list < float > ready;
		stock::list < uint8_t > bytes;
		uint8_t head [ VOICING_HEAD ] = { };

	};

	bool voicing_open ( voicing& to, const sound::supply& from, const track& of, double length, stock::text& why );

	bool voicing_setups ( voicing& to, stock::text& why );

	bool voicing_opus ( voicing& to, stock::text& why );

	const stock::list < float >* voicing_planes ( voicing& of );

	void voicing_head ( voicing& to );

	bool voicing_more ( voicing& of );

	void voicing_seek ( voicing& of, int64_t frame );

	bool voicing_step ( voicing& of );

	void voicing_whole ( voicing& of );

	void voicing_cut ( voicing& of, int64_t frames );

	bool voicing_reach ( voicing& of, int64_t frame );

	os::file_error voicing_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

}