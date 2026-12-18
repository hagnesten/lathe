#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/sound/sound.h"

#if defined ( __linux__ )

#define LINUX_SOUND_FOLDER "/dev/snd"
#define LINUX_SOUND_CARDS 32
#define LINUX_SOUND_DEVICES_MOST 64
#define LINUX_ALSA_RESUME_TRIES 100
#define LINUX_ALSA_RESUME_PAUSE 10000000ll

namespace os {

	stock::text linux_alsa_path ( int32_t card, int32_t device, bool output );

	bool linux_alsa_devices ( sound_flow flow, stock::list < sound_device_facts >& found );

	bool linux_alsa_first ( sound_flow flow, int32_t& card, int32_t& device );

	bool linux_alsa_probe ( const stock::text& path, int32_t& channels, int32_t& rate );

	bool linux_alsa_open ( sound_stream& stream, int32_t card, int32_t device, int32_t period_frames );

	int64_t linux_alsa_delay ( sound_stream& stream );

	int64_t linux_alsa_transfer ( sound_stream& stream, int32_t count );

	bool linux_alsa_begin ( sound_stream& stream );

	bool linux_alsa_recover ( sound_stream& stream, int64_t result );

	bool linux_alsa_write ( sound_stream& stream );

	bool linux_alsa_read ( sound_stream& stream );

	void linux_alsa_apply_wanted ( sound_stream& stream, bool& running );

	void linux_alsa_run ( sound_stream& stream );

	void linux_alsa_close ( sound_stream& stream );

}

#endif