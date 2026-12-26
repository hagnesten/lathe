#pragma once

#include "basics.h"
#include "saves.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct saves {

		context* at = nullptr;

		bool keep ( const char* slot, const char* title = "" ) const {

			return ask ( save_act::KEEP, slot, title );

		}

		bool open ( const char* slot ) const {

			return ask ( save_act::OPEN, slot, "" );

		}

		bool drop ( const char* slot ) const {

			return ask ( save_act::DROP, slot, "" );

		}

		bool restore ( const char* slot ) const {

			return ask ( save_act::RESTORE, slot, "" );

		}

		int32_t count ( ) const {

			int32_t number = 0;

			return at->calls->save_ask && at->calls->save_ask ( at, save_act::COUNT, "", "", &number, nullptr ) ? number : 0;

		}

		save_facts look ( int32_t number ) const {

			save_facts out;

			if ( at->calls->save_ask )
				at->calls->save_ask ( at, save_act::LOOK, "", "", &number, &out );

			return out;

		}

		bool has ( const char* slot ) const {

			return ask ( save_act::FIND, slot, "" );

		}

		bool ask ( save_act act, const char* slot, const char* title ) const {

			int32_t number = 0;

			return at->calls->save_ask && at->calls->save_ask ( at, act, slot, title, &number, nullptr );

		}

	};

	struct photos {

		context* at = nullptr;

		bool take ( const char* name = "", int32_t width = 0, int32_t height = 0 ) const {

			const photo_request one = { name, width, height };

			return at->calls->photo_ask && at->calls->photo_ask ( at, &one, nullptr );

		}

		photo_facts look ( ) const {

			photo_facts out;

			if ( at->calls->photo_ask )
				at->calls->photo_ask ( at, nullptr, &out );

			return out;

		}

	};

	struct choices {

		context* at = nullptr;

		float number ( const char* name, float fallback = 0.0f ) const {

			double value = 0.0;

			if ( !ask ( choice_act::NUMBER, name, &value, nullptr ) )
				return fallback;

			return static_cast < float > ( value );

		}

		int32_t whole ( const char* name, int32_t fallback = 0 ) const {

			double value = 0.0;

			if ( !ask ( choice_act::NUMBER, name, &value, nullptr ) || value < -2147483648.0 || value > 2147483647.0 )
				return fallback;

			return static_cast < int32_t > ( value );

		}

		bool on ( const char* name, bool fallback = false ) const {

			double value = 0.0;

			if ( !ask ( choice_act::SWITCH, name, &value, nullptr ) )
				return fallback;

			return value != 0.0;

		}

		const char* words ( const char* name, const char* fallback = "" ) const {

			const char* value = nullptr;

			if ( !ask ( choice_act::WORDS, name, nullptr, &value ) )
				return fallback;

			return value;

		}

		bool has ( const char* name ) const {

			return ask ( choice_act::HAS, name, nullptr, nullptr );

		}

		bool set_number ( const char* name, float value ) const {

			double given = value;

			return ask ( choice_act::SET_NUMBER, name, &given, nullptr );

		}

		bool set_whole ( const char* name, int32_t value ) const {

			double given = value;

			return ask ( choice_act::SET_NUMBER, name, &given, nullptr );

		}

		bool turn ( const char* name, bool value ) const {

			double given = value ? 1.0 : 0.0;

			return ask ( choice_act::SET_SWITCH, name, &given, nullptr );

		}

		bool set_words ( const char* name, const char* value ) const {

			return ask ( choice_act::SET_WORDS, name, nullptr, &value );

		}

		bool drop ( const char* name ) const {

			return ask ( choice_act::DROP, name, nullptr, nullptr );

		}

		bool ask ( choice_act act, const char* name, double* number, const char** words ) const {

			return at->calls->choice_ask && at->calls->choice_ask ( at, act, name, number, words );

		}

	};

}