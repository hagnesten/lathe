#pragma once

#include "basics.h"
#include "bags.h"

#define LATHE_FACTS 32
#define LATHE_QUESTS 16
#define LATHE_QUEST_GOALS 4

namespace lathe {

	struct facts {

		uint32_t keys [ LATHE_FACTS ] = { };
		float values [ LATHE_FACTS ] = { };

		float get ( name_key what, float fallback = 0.0f ) const {

			for ( int32_t i = 0; what.key != 0 && i < LATHE_FACTS; i++ )
				if ( keys [ i ] == what.key )
					return values [ i ];

			return fallback;

		}

		bool on ( name_key what ) const {

			return get ( what ) != 0.0f;

		}

		bool set ( name_key what, float value = 1.0f ) {

			int32_t at = -1;

			for ( int32_t i = 0; i < LATHE_FACTS && at < 0; i++ )
				at = keys [ i ] == what.key ? i : at;

			for ( int32_t i = 0; i < LATHE_FACTS && at < 0; i++ )
				at = keys [ i ] == 0 ? i : at;

			if ( what.key == 0 || at < 0 )
				return false;

			keys [ at ] = what.key;
			values [ at ] = value;

			return true;

		}

		bool add ( name_key what, float amount = 1.0f ) {

			return set ( what, get ( what ) + amount );

		}

		void forget ( name_key what ) {

			for ( int32_t i = 0; i < LATHE_FACTS; i++ ) {

				if ( keys [ i ] != what.key )
					continue;

				keys [ i ] = 0;
				values [ i ] = 0.0f;

			}

		}

		bool holds ( const char* words ) const {

			fact_word one;

			while ( next ( words, one ) ) {

				float now = get ( one.key );
				bool fine = one.sign == '>' ? now > one.value || ( one.same && now == one.value ) : one.sign == '<' ? now < one.value || ( one.same && now == one.value ) : one.sign == '=' ? now == one.value : now != 0.0f;

				if ( fine == one.turned )
					return false;

			}

			return true;

		}

		void learn ( const char* words ) {

			fact_word one;

			while ( next ( words, one ) ) {

				float value = one.sign == '=' ? one.value : one.turned ? 0.0f : 1.0f;

				set ( one.key, one.more ? get ( one.key ) + value : one.less ? get ( one.key ) - value : value );

			}

		}

		struct fact_word {

			uint32_t key = 0;
			float value = 0.0f;
			char sign = 0;
			bool same = false;
			bool more = false;
			bool less = false;
			bool turned = false;

		};

		bool next ( const char*& at, fact_word& out ) const {

			out = fact_word ( );

			while ( at && ( *at == ' ' || *at == ',' ) )
				at++;

			if ( !at || !*at )
				return false;

			if ( *at == '!' ) {

				out.turned = true;
				at++;

			}

			uint32_t hash = 2166136261u;
			int32_t size = 0;

			for ( ; *at && *at != ' ' && *at != ',' && *at != '<' && *at != '>' && *at != '=' && *at != '!' && *at != '+'; at++, size++ ) {

				if ( *at == '-' && at [ 1 ] == '=' )
					break;

				hash ^= static_cast < uint8_t > ( *at );
				hash *= 16777619u;

			}

			out.key = size > 0 ? hash : 0;

			for ( ; *at && *at != ',' && *at != '-' && *at != '.' && !( *at >= '0' && *at <= '9' ); at++ )
				sign ( *at, out );

			if ( *at == '-' && at [ 1 ] == '=' ) {

				out.less = true;
				out.sign = '=';
				at += 2;

			}

			while ( *at == ' ' )
				at++;

			float turn = *at == '-' ? -1.0f : 1.0f;
			float part = 0.0f;

			at += *at == '-' ? 1 : 0;

			for ( ; *at && *at != ','; at++ ) {

				if ( *at == '.' ) {

					part = 1.0f;

				} else if ( *at >= '0' && *at <= '9' ) {

					part *= 0.1f;
					out.value = part > 0.0f ? out.value + part * static_cast < float > ( *at - '0' ) : out.value * 10.0f + static_cast < float > ( *at - '0' );

				}

			}

			out.value *= turn;

			return true;

		}

		void sign ( char letter, fact_word& out ) const {

			if ( letter == '=' ) {

				out.same = true;
				out.sign = out.sign ? out.sign : '=';

			} else if ( letter == '<' || letter == '>' ) {

				out.sign = letter;

			} else if ( letter == '!' ) {

				out.turned = true;
				out.sign = '=';

			} else if ( letter == '+' ) {

				out.more = true;

			}

		}

	};

	enum quest_state : uint32_t {

		QUEST_NONE = 0,
		QUEST_OPEN = 1,
		QUEST_READY = 2,
		QUEST_DONE = 3,
		QUEST_FAILED = 4

	};

	struct quest {

		uint32_t what = 0;
		uint32_t state = QUEST_NONE;
		float left = 0.0f;
		bool hands_in = false;
		bool spare [ 3 ] = { };
		uint32_t words [ LATHE_QUEST_GOALS ] = { };
		int32_t goals [ LATHE_QUEST_GOALS ] = { };
		int32_t counts [ LATHE_QUEST_GOALS ] = { };

		void aim ( const char* at ) {

			for ( int32_t i = 0; i < LATHE_QUEST_GOALS && at && *at; i++ ) {

				uint32_t hash = 2166136261u;
				int32_t size = 0;
				int32_t amount = 0;

				while ( *at == ' ' || *at == ',' )
					at++;

				for ( ; *at && *at != ' ' && *at != ','; at++, size++ ) {

					hash ^= static_cast < uint8_t > ( *at );
					hash *= 16777619u;

				}

				for ( ; *at && *at != ','; at++ )
					amount = *at >= '0' && *at <= '9' && amount < 100000000 ? amount * 10 + ( *at - '0' ) : amount;

				words [ i ] = size > 0 ? hash : 0;
				goals [ i ] = amount > 0 ? amount : 1;

			}

		}

		bool met ( ) const {

			for ( int32_t i = 0; i < LATHE_QUEST_GOALS; i++ )
				if ( words [ i ] != 0 && counts [ i ] < goals [ i ] )
					return false;

			return true;

		}

	};

	struct quests {

		bool own = false;
		bool spare [ 3 ] = { };
		uint32_t shown = 0;
		quest list [ LATHE_QUESTS ] = { };

		quest* find ( name_key what ) {

			for ( quest& one : list )
				if ( what.key != 0 && one.what == what.key )
					return &one;

			return nullptr;

		}

		const quest* find ( name_key what ) const {

			for ( const quest& one : list )
				if ( what.key != 0 && one.what == what.key )
					return &one;

			return nullptr;

		}

		uint32_t state ( name_key what ) const {

			const quest* one = find ( what );

			return one ? one->state : static_cast < uint32_t > ( QUEST_NONE );

		}

		bool open ( name_key what ) const {

			return state ( what ) == QUEST_OPEN || state ( what ) == QUEST_READY;

		}

		bool done ( name_key what ) const {

			return state ( what ) == QUEST_DONE;

		}

		template < typename row >
		bool take ( name_key what, const row& from ) {

			quest* one = find ( what );

			if ( what.key == 0 || ( one && one->state != QUEST_FAILED && one->state != QUEST_NONE ) )
				return false;

			for ( int32_t i = 0; i < LATHE_QUESTS && !one; i++ )
				one = list [ i ].what == 0 ? &list [ i ] : one;

			if ( !one )
				return false;

			*one = quest ( );
			one->what = what.key;
			one->state = QUEST_OPEN;
			one->left = from.limit;
			one->hands_in = from.hands_in;

			one->aim ( from.goals );

			shown = shown == 0 ? what.key : shown;

			return true;

		}

		void count ( name_key word, int32_t amount = 1 ) {

			for ( quest& one : list ) {

				for ( int32_t i = 0; one.state == QUEST_OPEN && i < LATHE_QUEST_GOALS; i++ ) {

					if ( word.key == 0 || one.words [ i ] != word.key )
						continue;

					int32_t next = one.counts [ i ] + amount;

					one.counts [ i ] = next < 0 ? 0 : next > one.goals [ i ] ? one.goals [ i ] : next;

				}

			}

		}

		bool hand_in ( name_key what ) {

			quest* one = find ( what );

			if ( !one || one->state != QUEST_READY )
				return false;

			one->hands_in = false;

			return true;

		}

		void fail ( name_key what ) {

			if ( quest* one = find ( what ) )
				one->state = one->state == QUEST_OPEN || one->state == QUEST_READY ? static_cast < uint32_t > ( QUEST_FAILED ) : one->state;

		}

		void forget ( name_key what ) {

			if ( quest* one = find ( what ) )
				*one = quest ( );

			shown = shown == what.key ? 0 : shown;

		}

	};

}