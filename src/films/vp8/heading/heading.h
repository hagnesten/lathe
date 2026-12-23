#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/vp8/state/state.h"

#define VP8_HEAD 3

namespace films {

	bool vp8_begins ( uint8_t first );

	bool vp8_shows ( uint8_t first );

	bool vp8_head_read ( vp8_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why );

	bool vp8_key_begin ( vp8_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why );

	void vp8_soften_read ( vp8_decoder& of );

	void vp8_refills_read ( vp8_decoder& of );

	void vp8_odds_read ( vp8_decoder& of );

}