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

}