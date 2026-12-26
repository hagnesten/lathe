#pragma once

#include "basics.h"
#include "sketch.h"
#include "report.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct sketch {

		context* at = nullptr;
		sketch_shape pen;

		sketch named ( const char* name ) const {

			sketch made = *this;

			made.pen.name = name;

			return made;

		}

		sketch of ( entity who ) const {

			sketch made = *this;

			made.pen.who = who;

			return made;

		}

		sketch lasting ( float seconds ) const {

			sketch made = *this;

			made.pen.seconds = seconds;

			return made;

		}

		sketch colored ( const vector4& color ) const {

			sketch made = *this;

			made.pen.color = color;

			return made;

		}

		sketch over ( ) const {

			sketch made = *this;

			made.pen.over = true;

			return made;

		}

		bool on ( ) const {

			return at->calls->sketch_on && at->calls->sketch_on ( at, pen.name );

		}

		void line ( const sketch_point& from, const sketch_point& to ) const {

			between ( sketch_kind::LINE, from, to );

		}

		void arrow ( const sketch_point& from, const sketch_point& to ) const {

			between ( sketch_kind::ARROW, from, to );

		}

		void box ( const sketch_point& middle, const vector3& size, const quaternion& turn = quaternion ( ) ) const {

			sketch_shape made = pen;

			made.kind = sketch_kind::BOX;
			made.flat = middle.flat;
			made.from = middle.value;
			made.to = { size.x, size.y, size.z };
			made.turn = turn;
			add ( made, nullptr, 0 );

		}

		void box ( const sketch_point& middle, const vector2& size, float angle = 0.0f ) const {

			sketch_shape made = pen;

			made.kind = sketch_kind::BOX;
			made.flat = true;
			made.from = middle.value;
			made.to = { size.x, size.y, 0.0 };
			made.turn = { 0.0f, 0.0f, sin ( angle * 0.5f ), cos ( angle * 0.5f ) };
			add ( made, nullptr, 0 );

		}

		void sphere ( const sketch_point& middle, float radius ) const {

			sketch_shape made = pen;

			made.kind = sketch_kind::SPHERE;
			made.flat = middle.flat;
			made.from = middle.value;
			made.to = { radius, radius, radius };
			add ( made, nullptr, 0 );

		}

		template < typename... kinds >
		void text ( const sketch_point& where, const char* words, const kinds&... given ) const {

			if ( !on ( ) )
				return;

			const report_value values [ sizeof... ( kinds ) + 1 ] = { report_value ( given )..., report_value ( ) };
			sketch_shape made = pen;

			made.kind = sketch_kind::WORDS;
			made.flat = where.flat;
			made.from = where.value;
			made.words = words;
			add ( made, values, static_cast < int32_t > ( sizeof... ( kinds ) ) );

		}

		void graph ( const sketch_point& where, const float* values, int32_t count, float least = 0.0f, float most = 0.0f ) const {

			sketch_shape made = pen;

			made.kind = sketch_kind::GRAPH;
			made.flat = where.flat;
			made.from = where.value;
			made.values = values;
			made.count = count;
			made.least = least;
			made.most = most;
			add ( made, nullptr, 0 );

		}

		void between ( sketch_kind kind, const sketch_point& from, const sketch_point& to ) const {

			sketch_shape made = pen;

			made.kind = kind;
			made.flat = from.flat && to.flat;
			made.from = from.value;
			made.to = to.value;
			add ( made, nullptr, 0 );

		}

		void add ( const sketch_shape& made, const report_value* given, int32_t count ) const {

			if ( at->calls->sketch_add )
				at->calls->sketch_add ( at, &made, given, count );

		}

	};

}