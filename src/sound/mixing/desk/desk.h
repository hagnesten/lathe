#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/lines/lines.h"
#include "stock/formats/scanning/scanning.h"
#include "sound/effects/catalog/catalog.h"

#define DESK_VERSION 1
#define DESK_EXTENSION ".mixer"
#define DESK_MASTER "master"
#define DESK_BUSES_MOST 64
#define DESK_SENDS_MOST 4
#define DESK_EFFECTS_MOST 4
#define DESK_SILENT -96.0f
#define DESK_LOUDEST 24.0f
#define DESK_VOICES 256
#define DESK_MIXED_VOICES 64
#define DESK_VOICES_MOST 131071
#define DESK_HEARD_MOST 4096
#define DESK_CEILING 0.0f
#define DESK_RELEASE 0.08f
#define DESK_MOODS_MOST 64
#define DESK_MOOD_SECONDS 0.5f
#define DESK_MOOD_SECONDS_MOST 60.0f
#define DESK_CODE_MOST 1000000.0f
#define DESK_DRIVES_MOST 64
#define DESK_POINTS_MOST 16
#define DESK_DRIVE_OVER 0.05f
#define DESK_EVERY_LEAST 0.05f
#define DESK_EVERY_MOST 3600.0f

namespace sound {

	struct desk_send {

		stock::text to;
		float decibels = 0.0f;
		int32_t line = 0;

	};

	struct desk_effect {

		stock::text name;
		effect_kind kind = effect_kind::NONE;
		bool off = false;
		stock::text key;
		stock::text file;
		stock::text code;
		stock::list < stock::text > slots;
		float values [ CATALOG_VALUES_MOST ] = { };
		int32_t line = 0;

	};

	struct desk_bus {

		stock::text name;
		stock::text parent;
		float decibels = 0.0f;
		bool mute = false;
		bool solo = false;
		int32_t heard = 0;
		stock::list < desk_send > sends;
		stock::list < desk_effect > effects;
		int32_t line = 0;

	};

	struct desk_mood_gain {

		stock::text bus;
		float decibels = 0.0f;

	};

	struct desk_mood_effect {

		stock::text bus;
		stock::text effect;
		bool turns = false;
		bool off = false;
		stock::list < stock::text > slots;
		bool set [ CATALOG_VALUES_MOST ] = { };
		float values [ CATALOG_VALUES_MOST ] = { };

	};

	struct desk_mood {

		stock::text name;
		float seconds = DESK_MOOD_SECONDS;
		stock::list < desk_mood_gain > gains;
		stock::list < desk_mood_effect > effects;

	};

	enum class drive_by : int32_t {

		VALUE,
		LEVEL,
		TIME

	};

	struct desk_point {

		float at = 0.0f;
		float to = 0.0f;

	};

	struct desk_drive {

		stock::text bus;
		stock::text effect;
		stock::text setting;
		drive_by by = drive_by::VALUE;
		stock::text source;
		float every = 1.0f;
		float over = DESK_DRIVE_OVER;
		stock::list < desk_point > points;

	};

	struct desk {

		int32_t voices = DESK_VOICES;
		int32_t mixed_voices = DESK_MIXED_VOICES;
		float ceiling = DESK_CEILING;
		float release = DESK_RELEASE;
		stock::text speakers;
		bool stays = false;
		stock::list < desk_bus > buses;
		stock::list < desk_mood > moods;
		stock::list < desk_drive > drives;

	};

	struct desk_reader : stock::lines_scan {

		desk* into = nullptr;

	};

	void desk_start ( desk& made );

	bool desk_read ( const char* letters, int32_t size, desk& out, stock::text& why );

	bool desk_read_line ( desk_reader& reader );

	bool desk_read_bus ( desk_reader& reader );

	bool desk_read_send ( desk_reader& reader );

	bool desk_read_effect ( desk_reader& reader );

	bool desk_read_setting ( desk_reader& reader, desk_effect& made );

	int32_t desk_read_value ( desk_reader& reader, effect_kind kind, const char* others, stock::list < stock::text >& slots, float* values );

	int32_t desk_read_slot ( desk_reader& reader, stock::list < stock::text >& slots, float* values );

	int32_t desk_slot ( stock::list < stock::text >& slots, const stock::text& name );

	const char* desk_value_name ( effect_kind kind, const stock::list < stock::text >& slots, int32_t value );

	int32_t desk_value_count ( effect_kind kind, const stock::list < stock::text >& slots );

	bool desk_read_mood ( desk_reader& reader );

	bool desk_read_mood_gain ( desk_reader& reader, desk_mood& made );

	bool desk_read_mood_effect ( desk_reader& reader, desk_mood& made );

	void desk_say ( stock::writer& into, float value );

	bool desk_check ( const desk& made, stock::text& why );

	bool desk_read_voices ( desk_reader& reader );

	bool desk_read_output ( desk_reader& reader );

	bool desk_read_limiter ( desk_reader& reader );

	void desk_write ( const desk& made, stock::lines_writer& out );

	void desk_write_effect ( const desk_bus& on, const desk_effect& one, stock::lines_writer& out );

	void desk_write_mood ( const desk& made, const desk_mood& one, stock::lines_writer& out );

	int32_t desk_find_mood ( const desk& in, const char* name );

	void desk_lay ( desk& onto, const desk_mood& mood );

	stock::text desk_text ( const desk& made );

	bool desk_name ( const stock::text& name );

	int32_t desk_find ( const desk& in, const char* name );

	int32_t desk_find_effect ( const desk_bus& in, const char* name );

	bool desk_reaches ( const desk& in, int32_t from, int32_t to, bool keys = false );

	float desk_gain ( float decibels );

	bool desk_same ( const desk& one, const desk& other );

}