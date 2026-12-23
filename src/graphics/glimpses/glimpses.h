#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "fonts/raster/coverage/coverage.h"
#include "image/picture/picture.h"
#include "models/model/model.h"
#include "sound/sources/clip/clip.h"

#define GLIMPSES_FILE_MOST 50331648ll
#define GLIMPSES_PRESSED_MOST 4194304ll
#define GLIMPSES_WORK_MOST 1000000000ll
#define GLIMPSES_FINER 2
#define GLIMPSES_PICTURE_SIDE 256
#define GLIMPSES_EDGE 0.94f
#define GLIMPSES_FONT_EDGE 0.8f
#define GLIMPSES_FONT_EM 64.0f
#define GLIMPSES_FONT_SHADE 160
#define GLIMPSES_SOUND_SHADE 232, 120, 158
#define GLIMPSES_BARS 14
#define GLIMPSES_BAR_SHARE 0.6f
#define GLIMPSES_BALL_AROUND 48
#define GLIMPSES_BALL_DOWN 24

namespace graphics {

	struct glimpse_sheet {

		int32_t side = 0;
		int64_t work = 0;
		bool flat = false;
		stock::list < float > colors;
		stock::list < float > depths;

	};

	struct still_point {

		stock::vector3 at;
		stock::vector3 normal;
		float uv [ 2 ] = { 0.0f, 0.0f };

	};

	struct glimpse_look {

		const models::model_part* part = nullptr;
		const image::picture* shown = nullptr;
		const image::picture* glowing = nullptr;

	};

	bool glimpses_takes ( const stock::text& path );

	bool glimpses_make ( const stock::text& path, int32_t side, image::picture& out, stock::text& why );

	bool glimpses_model ( const models::model& of, int32_t side, image::picture& out, bool flat = false );

	bool glimpses_material ( const stock::text& path, models::model& out, stock::text& why );

	float glimpses_light ( float shown );

	void glimpses_ball ( models::model& out );

	bool glimpses_font ( const stock::list < uint8_t >& bytes, int32_t side, image::picture& out );

	bool glimpses_sound ( const sound::clip& from, int32_t side, image::picture& out );

	bool glimpses_letters ( const fonts::face& font, stock::list < uint32_t >& out );

	void glimpses_open ( const models::model& of, stock::list < image::picture >& out );

	bool glimpses_points ( const models::model& of, int32_t side, stock::list < still_point >& out, bool flat = false );

	void glimpses_triangle ( const still_point* const ( &corners ) [ 3 ], const glimpse_look& look, glimpse_sheet& into );

	void glimpses_pixel ( const still_point& at, const glimpse_look& look, float* under, float& depth );

	void glimpses_flat ( const float* color, float cover, float* under );

	void glimpses_sample ( const image::picture* from, const float* uv, float* out );

	bool glimpses_settle ( const glimpse_sheet& from, int32_t side, image::picture& out );

}