#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "films/picture/picture.h"
#include "image/webp/lossy/lossy.h"
#include "image/webp/tables/tables.h"
#include "video/motion/motion.h"

#define VP8_BLOCKS 16
#define VP8_BUFFERS 4
#define VP8_CHROMA_ODDS 3
#define VP8_KINDS_MOST 3
#define VP8_LUMA_ODDS 4
#define VP8_SLOTS 3
#define VP8_VALUES 400

namespace films {

	enum class vp8_source : uint8_t {

		INSIDE,
		LAST,
		GOLDEN,
		SPARE

	};

	enum class vp8_refill : uint8_t {

		KEEP,
		FROM_LAST,
		FROM_OTHER,
		FROM_THIS

	};

	struct vp8_move {

		int32_t row = 0;
		int32_t column = 0;

		bool operator == ( const vp8_move& other ) const = default;

	};

	struct vp8_square {

		vp8_move moves [ VP8_BLOCKS ];
		uint8_t modes [ VP8_BLOCKS ] = { };
		image::webp_mode luma = image::webp_mode::FLAT;
		image::webp_mode chroma = image::webp_mode::FLAT;
		vp8_source from = vp8_source::INSIDE;
		bool still = false;
		bool pieces = false;
		bool small = false;
		bool empty = false;

	};

	struct vp8_odds {

		uint8_t tokens [ WEBP_PLANES ] [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ];
		uint8_t luma [ VP8_LUMA_ODDS ];
		uint8_t chroma [ VP8_CHROMA_ODDS ];
		uint8_t moves [ 2 ] [ MOTION_ODDS ];

		void begin ( );

	};

	struct vp8_head {

		int32_t kind = 0;
		int64_t first = 0;
		bool key = false;
		bool show = false;
		bool keep_odds = true;
		bool keep_last = true;
		vp8_refill golden = vp8_refill::FROM_THIS;
		vp8_refill spare = vp8_refill::FROM_THIS;
		int32_t moved_odds = 0;
		int32_t last_odds = 0;
		int32_t golden_odds = 0;

	};

	struct vp8_decoder {

		image::webp_frame frame;
		image::webp_plane buffers [ VP8_BUFFERS ] [ 3 ];
		vp8_head head;
		vp8_odds odds;
		vp8_odds saved;
		int32_t slots [ VP8_SLOTS ] = { };
		bool turned [ VP8_SLOTS + 1 ] = { };
		bool soften_apart = false;
		int32_t source_changes [ VP8_SLOTS + 1 ] = { };
		int32_t way_changes [ 4 ] = { };
		stock::list < vp8_square > squares;
		stock::list < uint8_t > segments;
		stock::list < int16_t > values;
		raw_picture shown;
		bool ready = false;

	};

}