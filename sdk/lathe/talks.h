#pragma once

#include "basics.h"
#include "quests.h"

#define LATHE_TALK_ANSWERS 4
#define LATHE_TALK_HOPS 32

namespace lathe {

	struct talk {

		int32_t line = -1;
		uint32_t word = 0;
		float time = 0.0f;
		uint32_t spare = 0;
		entity other;

		bool going ( ) const {

			return line >= 0;

		}

		void end ( ) {

			line = -1;
			time = 0.0f;
			other = entity ( );

		}

		template < typename list >
		auto row ( const list& lines ) const {

			auto found = lines.begin ( );

			if ( line < 0 || line >= lines.count ( ) )
				found = nullptr;
			else
				found += line;

			return found;

		}

		template < typename list >
		bool go ( const list& lines, const char* key, facts& known ) {

			const char* to = key;

			line = -1;
			time = 0.0f;

			for ( int32_t hop = 0; hop < LATHE_TALK_HOPS && to && to [ 0 ]; hop++ ) {

				auto found = lines.find ( to );

				if ( !found )
					break;

				if ( !known.holds ( found->needs ) ) {

					to = found->otherwise;

					continue;

				}

				line = static_cast < int32_t > ( found - lines.begin ( ) );
				known.learn ( found->learns );
				word = name_key ( found->sends ).key;

				return true;

			}

			end ( );

			return false;

		}

		template < typename list >
		bool begin ( const list& lines, const char* key, facts& known, entity with = entity ( ) ) {

			bool fine = go ( lines, key, known );

			other = fine ? with : entity ( );

			return fine;

		}

		template < typename row_of >
		const char* answer_of ( const row_of& from, int32_t which ) const {

			return which == 0 ? from.answer_1 : which == 1 ? from.answer_2 : which == 2 ? from.answer_3 : which == 3 ? from.answer_4 : "";

		}

		template < typename row_of >
		const char* goes_of ( const row_of& from, int32_t which ) const {

			return which == 0 ? from.goes_1 : which == 1 ? from.goes_2 : which == 2 ? from.goes_3 : which == 3 ? from.goes_4 : "";

		}

		template < typename row_of >
		const char* asks_of ( const row_of& from, int32_t which ) const {

			return which == 0 ? from.asks_1 : which == 1 ? from.asks_2 : which == 2 ? from.asks_3 : which == 3 ? from.asks_4 : "";

		}

		template < typename list >
		bool offers ( const list& lines, int32_t answer, const facts& known ) const {

			auto now = row ( lines );

			const char* says = now ? answer_of ( *now, answer ) : "";

			return says && says [ 0 ] && known.holds ( asks_of ( *now, answer ) );

		}

		template < typename list >
		bool asks ( const list& lines, const facts& known ) const {

			for ( int32_t i = 0; i < LATHE_TALK_ANSWERS; i++ )
				if ( offers ( lines, i, known ) )
					return true;

			return false;

		}

		template < typename list >
		bool next ( const list& lines, facts& known ) {

			auto now = row ( lines );

			return now && !asks ( lines, known ) && go ( lines, now->next, known );

		}

		template < typename list >
		bool answer ( const list& lines, int32_t which, facts& known ) {

			return offers ( lines, which, known ) && go ( lines, goes_of ( *row ( lines ), which ), known );

		}

		int32_t letters ( const char* says, float speed = 40.0f ) const {

			int32_t most = static_cast < int32_t > ( time * speed );
			int32_t at = 0;

			for ( int32_t seen = 0; says && says [ at ]; at++ ) {

				if ( ( static_cast < uint8_t > ( says [ at ] ) & 0xC0u ) == 0x80u )
					continue;

				if ( seen++ >= most )
					break;

			}

			return at;

		}

	};

}