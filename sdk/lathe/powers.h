#pragma once

#include "basics.h"
#include "bags.h"

#define LATHE_STATS 8
#define LATHE_EFFECTS 16
#define LATHE_ABILITIES 8

namespace lathe {

	struct stat {

		uint32_t what = 0;
		float now = 0.0f;
		float most = 0.0f;
		float gain = 0.0f;
		float rest = 0.0f;
		float wait = 0.0f;

	};

	struct stats {

		stat list [ LATHE_STATS ] = { };

		stat* find ( name_key what ) {

			for ( stat& one : list )
				if ( what.key != 0 && one.what == what.key )
					return &one;

			return nullptr;

		}

		const stat* find ( name_key what ) const {

			for ( const stat& one : list )
				if ( what.key != 0 && one.what == what.key )
					return &one;

			return nullptr;

		}

		bool has ( name_key what ) const {

			return find ( what ) != nullptr;

		}

		bool set ( name_key what, float most, float gain = 0.0f, float rest = 0.0f ) {

			stat* one = find ( what );

			for ( int32_t i = 0; i < LATHE_STATS && !one; i++ )
				one = list [ i ].what == 0 ? &list [ i ] : one;

			if ( what.key == 0 || !one )
				return false;

			if ( one->what == 0 )
				*one = { what.key, most };

			one->most = most;
			one->gain = gain;
			one->rest = rest;
			one->now = one->now > most ? most : one->now;

			return true;

		}

		float get ( name_key what, float fallback = 0.0f ) const {

			const stat* one = find ( what );

			return one ? one->now : fallback;

		}

		float share ( name_key what ) const {

			const stat* one = find ( what );

			return one && one->most > 0.0f ? one->now / one->most : 0.0f;

		}

		float change ( name_key what, float amount ) {

			stat* one = find ( what );

			if ( !one )
				return 0.0f;

			float before = one->now;
			float after = before + amount;

			one->now = after < 0.0f ? 0.0f : after > one->most ? one->most : after;
			one->wait = amount < 0.0f ? one->rest : one->wait;

			return one->now - before;

		}

		bool spend ( name_key what, float amount ) {

			if ( !( amount > 0.0f ) )
				return true;

			if ( get ( what ) < amount || !has ( what ) )
				return false;

			change ( what, -amount );

			return true;

		}

	};

	enum effect_how : uint32_t {

		EFFECT_MARK = 0,
		EFFECT_ADD = 1,
		EFFECT_TIMES = 2,
		EFFECT_FLOW = 3

	};

	struct effect_rule {

		uint32_t name = 0;
		uint32_t what = 0;
		uint32_t how = EFFECT_MARK;
		float amount = 0.0f;
		float seconds = 0.0f;
		float every = 0.0f;
		int32_t most = 1;

	};

	struct effect {

		uint32_t name = 0;
		uint32_t what = 0;
		uint32_t how = EFFECT_MARK;
		float amount = 0.0f;
		float left = 0.0f;
		float every = 0.0f;
		float next = 0.0f;
		int32_t count = 0;

	};

	struct effects {

		effect list [ LATHE_EFFECTS ] = { };

		int32_t find ( name_key name ) const {

			for ( int32_t i = 0; i < LATHE_EFFECTS; i++ )
				if ( name.key != 0 && list [ i ].count > 0 && list [ i ].name == name.key )
					return i;

			return -1;

		}

		bool has ( name_key name ) const {

			return find ( name ) >= 0;

		}

		bool give ( const effect_rule& rule ) {

			int32_t at = -1;

			for ( int32_t i = 0; i < LATHE_EFFECTS && at < 0; i++ )
				if ( list [ i ].count > 0 && list [ i ].name == rule.name && list [ i ].what == rule.what && list [ i ].how == rule.how )
					at = i;

			for ( int32_t i = 0; i < LATHE_EFFECTS && at < 0; i++ )
				if ( list [ i ].count <= 0 )
					at = i;

			if ( at < 0 || rule.name == 0 )
				return false;

			effect& one = list [ at ];
			bool fresh = one.count <= 0;

			one.name = rule.name;
			one.what = rule.what;
			one.how = rule.how;
			one.amount = rule.amount;
			one.left = rule.seconds > 0.0f ? rule.seconds : -1.0f;
			one.next = fresh ? rule.every : one.next;
			one.every = rule.every;
			one.count = fresh ? 1 : one.count < rule.most ? one.count + 1 : one.count;

			return true;

		}

		void drop ( name_key name ) {

			for ( effect& one : list )
				if ( one.name == name.key )
					one = effect ( );

		}

		float changed ( name_key what, float value ) const {

			float times = 1.0f;

			for ( const effect& one : list ) {

				if ( one.count <= 0 || one.what != what.key )
					continue;

				value += one.how == EFFECT_ADD ? one.amount * static_cast < float > ( one.count ) : 0.0f;

				for ( int32_t i = 0; one.how == EFFECT_TIMES && i < one.count; i++ )
					times *= one.amount;

			}

			return value * times;

		}

	};

	enum ability_state : uint32_t {

		ABILITY_READY = 0,
		ABILITY_BEGINS = 1,
		ABILITY_CASTS = 2,
		ABILITY_STRIKES = 3,
		ABILITY_LASTS = 4

	};

	enum attack_shape : uint32_t {

		ATTACK_LINE = 0,
		ATTACK_BALL = 1,
		ATTACK_ARC = 2,
		ATTACK_BOX = 3

	};

	enum attack_order : uint32_t {

		ATTACK_NEAREST = 0,
		ATTACK_FARTHEST = 1,
		ATTACK_FRONT = 2,
		ATTACK_LEAST = 3,
		ATTACK_MOST = 4

	};

	struct attack_rule {

		uint32_t shape = ATTACK_ARC;
		float reach = 2.0f;
		float wide = 90.0f;
		float tall = 2.0f;
		float ahead = 0.0f;
		float lift = 1.0f;
		uint32_t order = ATTACK_NEAREST;
		int32_t most = 8;
		uint32_t layers = 0xFFFFFFFFu;
		uint32_t hides = 1;

	};

	struct ability_rule {

		float cast = 0.0f;
		float lasts = 0.0f;
		float rest = 0.0f;
		int32_t charges = 1;
		uint32_t cost_of = 0;
		float cost = 0.0f;
		uint32_t blocked = 0;

	};

	struct ability {

		uint32_t what = 0;
		uint32_t state = ABILITY_READY;
		float time = 0.0f;
		float cast = 0.0f;
		float lasts = 0.0f;
		float rest = 0.0f;
		float left = 0.0f;
		int32_t used = 0;

	};

	struct abilities {

		ability list [ LATHE_ABILITIES ] = { };

		ability* find ( name_key what ) {

			for ( ability& one : list )
				if ( what.key != 0 && one.what == what.key )
					return &one;

			return nullptr;

		}

		const ability* find ( name_key what ) const {

			for ( const ability& one : list )
				if ( what.key != 0 && one.what == what.key )
					return &one;

			return nullptr;

		}

		bool knows ( name_key what ) const {

			return find ( what ) != nullptr;

		}

		bool learn ( name_key what ) {

			if ( what.key == 0 || knows ( what ) )
				return what.key != 0;

			for ( ability& one : list ) {

				if ( one.what != 0 )
					continue;

				one = ability ( );
				one.what = what.key;

				return true;

			}

			return false;

		}

		void forget ( name_key what ) {

			if ( ability* one = find ( what ) )
				*one = ability ( );

		}

		bool busy ( ) const {

			for ( const ability& one : list )
				if ( one.state != ABILITY_READY )
					return true;

			return false;

		}

		bool ready ( name_key what, const ability_rule& rule, const stats* from = nullptr, const effects* on = nullptr ) const {

			const ability* one = find ( what );
			int32_t most = rule.charges < 1 ? 1 : rule.charges;

			if ( !one || one->state != ABILITY_READY || one->used >= most )
				return false;

			if ( on && rule.blocked != 0 && on->has ( rule.blocked ) )
				return false;

			return !( rule.cost > 0.0f ) || ( from && from->has ( rule.cost_of ) && from->get ( rule.cost_of ) >= rule.cost );

		}

		bool use ( name_key what, const ability_rule& rule, stats* from = nullptr, const effects* on = nullptr ) {

			ability* one = find ( what );

			if ( !ready ( what, rule, from, on ) )
				return false;

			if ( from )
				from->spend ( rule.cost_of, rule.cost );

			one->state = ABILITY_BEGINS;
			one->time = 0.0f;
			one->cast = rule.cast;
			one->lasts = rule.lasts;
			one->rest = rule.rest;
			one->left = one->used == 0 ? rule.rest : one->left;
			one->used++;

			return true;

		}

		void stop ( name_key what ) {

			ability* one = find ( what );

			if ( !one )
				return;

			one->state = ABILITY_READY;
			one->time = 0.0f;

		}

		bool casts ( name_key what ) const {

			const ability* one = find ( what );

			return one && ( one->state == ABILITY_CASTS || one->state == ABILITY_BEGINS );

		}

		bool strikes ( name_key what ) const {

			const ability* one = find ( what );

			return one && one->state == ABILITY_STRIKES;

		}

		bool lasts ( name_key what ) const {

			const ability* one = find ( what );

			return one && ( one->state == ABILITY_LASTS || one->state == ABILITY_STRIKES );

		}

		float share ( name_key what ) const {

			const ability* one = find ( what );

			return one && one->used > 0 && one->rest > 0.0f ? one->left / one->rest : 0.0f;

		}

	};

}