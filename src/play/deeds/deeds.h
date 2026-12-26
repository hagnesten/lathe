#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "play/minds/minds.h"

#define DEEDS_EXTENSION ".deeds"
#define DEEDS_FILE_MOST ( 1 << 20 )
#define DEEDS_MOST 128
#define DEEDS_STEPS_MOST 32
#define DEEDS_SECONDS_LEAST 0.01f

namespace play {

	enum class deed_start : uint8_t {

		START,
		EVERY,
		PRESS,
		TOUCH,
		LEAVE,
		HEAR,
		BECOME,
		COUNT

	};

	enum class deed_act : uint8_t {

		SET,
		ADD,
		FIELD,
		GROW,
		MAKE,
		REMOVE,
		ON,
		OFF,
		SEND,
		WAIT,
		SCENE,
		SAY,
		GIVE,
		TAKE,
		COUNT

	};

	struct deed_step {

		deed_act act = deed_act::SET;
		stock::text who;
		stock::text word;
		stock::text value;
		float amount = 0.0f;

	};

	struct deed {

		stock::text name;
		deed_start start = deed_start::START;
		stock::text word;
		float seconds = 1.0f;
		mind_node tests;
		stock::list < deed_step > steps;

	};

	struct deed_book {

		stock::list < mind_fact > values;
		stock::list < deed > deeds;
		uint64_t stamp = 0;

	};

	const char* deeds_start_name ( deed_start start );

	const char* deeds_act_name ( deed_act act );

	bool deeds_start_find ( const char* name, deed_start& out );

	bool deeds_act_find ( const char* name, deed_act& out );

	bool deeds_start_worded ( deed_start start );

	bool deeds_act_who ( deed_act act );

	bool deeds_act_word ( deed_act act );

	bool deeds_act_value ( deed_act act );

	bool deeds_act_amount ( deed_act act );

	bool deeds_read ( const char* letters, int32_t size, deed_book& out, stock::text& why );

	bool deeds_read_deed ( const stock::json_document& json, int32_t node, deed_book& into, stock::text& why );

	bool deeds_read_step ( const stock::json_document& json, int32_t node, deed& into, stock::text& why );

	stock::text deeds_worded ( const stock::json_document& json, int32_t node );

	void deeds_settle ( deed_book& of );

	bool deeds_known ( const deed_book& of, const stock::text& value );

	bool deeds_fine ( const deed_book& of, stock::text& why );

	const char* deeds_wrong ( const deed_book& of, const deed& one );

	const char* deeds_wrong_step ( const deed_book& of, const deed_step& one );

	void deeds_write ( const deed_book& from, stock::text& out );

	void deeds_write_deed ( const deed& from, stock::json_writer& to );

	stock::text deeds_title ( const deed& of );

	stock::text deeds_step_title ( const deed_step& of );

}