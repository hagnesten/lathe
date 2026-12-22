#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define MIXER_STRIP 176.0f
#define MIXER_STRIP_LEAST 144.0f
#define MIXER_SIDE 256.0f
#define MIXER_NAME_WIDTH 96.0f
#define MIXER_LEVEL_WIDTH 48.0f
#define MIXER_LETTER 24.0f
#define MIXER_FADER_LEAST 152.0f
#define MIXER_THUMB 10.0f
#define MIXER_THUMB_WIDTH 32.0f
#define MIXER_TRACK 4.0f
#define MIXER_METER 10.0f
#define MIXER_MARK_WIDTH 28.0f
#define MIXER_MARKS 7
#define MIXER_STOPS 6
#define MIXER_NEW_MOOD "New mood"
#define MIXER_NO_MOOD "None"
#define MIXER_NO_LIMIT "All"
#define MIXER_DEVICE "As the device"
#define MIXER_VOICES_SHOWN 64
#define MIXER_BAR_WIDE 560.0f

namespace workshop {

	struct mixer_dial {

		float least = 0.0f;
		float most = 0.0f;
		float width = 0.0f;
		bool whole = false;
		bool open = false;
		bool fine = false;
		const char* none = nullptr;
		stock::text line;

	};

	extern const float mixer_stops [ MIXER_STOPS ] [ 2 ];

	extern const int32_t mixer_marks [ MIXER_MARKS ];

	void views_mixer ( shell& made );

	void views_mixer_missing ( shell& made, stock::text& wanted );

	void views_mixer_bar ( shell& made, stock::text& wanted );

	void views_mixer_strips ( shell& made, bool below, stock::text& wanted );

	void views_mixer_strip ( shell& made, int32_t bus, float width, int32_t effects, int32_t sends, stock::text& wanted );

	void views_mixer_effect_row ( shell& made, int32_t bus, int32_t effect, stock::text& wanted );

	void views_mixer_send_row ( shell& made, int32_t bus, int32_t send, stock::text& wanted );

	void views_mixer_heard_row ( shell& made, int32_t bus, stock::text& wanted );

	void views_mixer_level_row ( shell& made, int32_t bus, stock::text& wanted );

	void views_mixer_side ( shell& made, bool below, stock::text& wanted );

	void views_mixer_code ( shell& made, const sound::desk_effect& one, const stock::text& target, stock::text& wanted );

	void views_mixer_effect ( shell& made, int32_t bus, int32_t effect, stock::text& wanted );

	void views_mixer_mood ( shell& made, stock::text& wanted );

	void views_mixer_limits ( shell& made, stock::text& wanted );

	void views_mixer_output ( shell& made, stock::text& wanted );

	void views_mixer_loudness ( shell& made );

	void views_mixer_voices ( shell& made );

	int32_t views_mixer_read ( shell& made, const char* key, int32_t index, const char* name, const char* value, gui::tone tone );

	void views_mixer_named ( shell& made, const char* words );

	void views_mixer_dial ( shell& made, const char* key, float& value, const mixer_dial& how, stock::text& wanted );

	bool views_mixer_letter ( shell& made, const char* letter, const char* tip, bool on );

	void views_mixer_blank ( shell& made, const char* key, int32_t index );

	void views_mixer_fill ( gui::context& ui, int32_t at );

	stock::text views_mixer_target ( const shell& made, const char* action, int32_t bus );

	stock::text views_mixer_free ( const shell& made, const char* stem );

	float views_mixer_place ( float decibels );

	float views_mixer_decibels ( float place );

	void views_mixer_fade ( shell& made, int32_t bus, const gui::node& box, stock::text& wanted );

	void views_mixer_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

}