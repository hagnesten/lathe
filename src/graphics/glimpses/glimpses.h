#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "fonts/raster/coverage/coverage.h"
#include "graphics/vistas/vistas.h"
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
		int32_t top = 0;
		int32_t bottom = 0;
		bool flat = false;
		bool deep = false;
		stock::vector3 toward = VISTAS_TOWARD;
		stock::vector3 key = VISTAS_KEY;
		stock::list < float > colors;
		stock::list < float > depths;

	};

	struct glimpse_look {

		const models::model_part* part = nullptr;
		const image::picture* shown = nullptr;
		const image::picture* glowing = nullptr;

	};

	bool glimpses_takes ( const stock::text& path );

	bool glimpses_make ( const stock::text& path, int32_t side, image::picture& out, stock::text& why, stock::list < stock::text >& uses );

	bool glimpses_model ( const models::model& of, int32_t side, image::picture& out, const vista& view = vista ( ) );

	void glimpses_rooted ( const stock::text& path, stock::text& root, stock::text& relative );

	bool glimpses_material ( const stock::text& path, models::model& out, stock::text& why, stock::list < stock::text >& uses );

	bool glimpses_dress ( const stock::text& root, const stock::text& relative, models::model& out, models::model_part& part, float* placing, stock::text& why, stock::list < stock::text >& uses );

	float glimpses_light ( float shown );

	void glimpses_ball ( models::model& out );

	bool glimpses_font ( const stock::list < uint8_t >& bytes, int32_t side, image::picture& out );

	bool glimpses_sound ( const sound::clip& from, int32_t side, image::picture& out );

	bool glimpses_colored ( const fonts::face& font, int32_t side, image::picture& out );

	bool glimpses_letters ( const fonts::face& font, stock::list < uint32_t >& out );

	void glimpses_open ( const models::model& of, stock::list < image::picture >& out );

	bool glimpses_points ( const models::model& of, int32_t side, const vista& view, stock::list < vista_corner >& out );

	bool glimpses_fit ( const models::model& of, int32_t side, const vista& view, stock::list < vista_corner >& out );

	void glimpses_behind ( const vista& view, glimpse_sheet& into );

	void glimpses_triangle ( const vista_corner* const ( &corners ) [ 3 ], const glimpse_look& look, glimpse_sheet& into );

	void glimpses_shown ( const vista_corner& at, const glimpse_look& look, float* out );

	void glimpses_pixel ( const vista_corner& at, const glimpse_look& look, const glimpse_sheet& on, float* under, float& depth );

	void glimpses_flat ( const float* color, float cover, float* under );

	void glimpses_sample ( const image::picture* from, const float* uv, float* out );

	bool glimpses_settle ( const glimpse_sheet& from, int32_t side, image::picture& out );

}