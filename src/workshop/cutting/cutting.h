#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/cuts/cuts.h"
#include "sound/sources/clip/clip.h"
#include "workshop/actions/actions.h"

#define CUTTING_BLOCK 256
#define CUTTING_QUIET 0.01

namespace workshop {

	enum class cutting_grip : int32_t {

		NONE,
		START,
		END,
		FADE_IN,
		FADE_OUT,
		LOOP_START,
		LOOP_END,
		LOOP,
		PAN

	};

	struct cutting_sheet {

		stock::text path;
		stock::text full;
		int64_t stamp = -1;
		int64_t size = -1;
		int64_t side_stamp = -1;
		bool ready = false;
		stock::text problem;
		sound::clip source;
		stock::list < float > peaks;
		content::sound_cut file;
		content::sound_cut laid;
		float raise = 1.0f;
		float loudest = 0.0f;
		cutting_grip grip = cutting_grip::NONE;
		float drag_x = 0.0f;
		double first = 0.0;
		double across = 0.0;
		bool loops = false;
		bool quiet = false;

	};

	struct cutting_edit {

		stock::text full;
		content::sidecar side;
		stock::text before;
		content::sound_cut made;
		sound::clip own;
		const sound::clip* source = nullptr;

	};

	void cutting_register ( action_registry& registry );

	bool cutting_takes ( const stock::text& path );

	bool cutting_open ( action_context& at, const action_values& given, cutting_edit& out, stock::text& why );

	bool cutting_store ( action_context& at, cutting_edit& edit, const char* title, action_result& out );

	bool cutting_show ( action_context& at, const action_values& given, action_result& out );

	bool cutting_set ( action_context& at, const action_values& given, action_result& out );

	bool cutting_clear ( action_context& at, const action_values& given, action_result& out );

	bool cutting_load ( const stock::text& full, sound::clip& out, stock::text& why );

	double cutting_end ( const content::sound_cut& cut, double length );

	void cutting_fit ( content::sound_cut& cut, double length );

	float cutting_level ( const content::sound_cut& cut, double length, double second );

	double cutting_near_quiet ( const sound::clip& source, double second );

	void cutting_look ( cutting_sheet& sheet, const project* game );

	void cutting_peaks ( cutting_sheet& sheet );

	void cutting_loudest ( cutting_sheet& sheet, const project& game );

	void cutting_span ( const cutting_sheet& sheet, int32_t channel, int32_t first, int32_t last, float& low, float& high );

}