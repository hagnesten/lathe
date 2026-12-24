#pragma once

#include "basics.h"
#include "graphics.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct draw {

		context* at = nullptr;

		void shape ( const lathe::shape& one ) const {

			at->calls->draw_shape ( at, &one );

		}

		void rectangle ( float x, float y, float width, float height, const float* color, float radius = 0.0f ) const {

			lathe::shape made;

			made.center [ 0 ] = x + width * 0.5f;
			made.center [ 1 ] = y + height * 0.5f;
			made.size [ 0 ] = width;
			made.size [ 1 ] = height;
			made.radius = radius;

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = color [ i ];

			shape ( made );

		}

		void frame ( float x, float y, float width, float height, float radius, float thickness, const float* color ) const {

			lathe::shape made;

			made.center [ 0 ] = x + width * 0.5f;
			made.center [ 1 ] = y + height * 0.5f;
			made.size [ 0 ] = width;
			made.size [ 1 ] = height;
			made.radius = radius;
			made.outline = thickness;

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = color [ i ];

			shape ( made );

		}

		void circle ( float x, float y, float radius, const float* color ) const {

			lathe::shape made;

			made.kind = shape_kind::ELLIPSE;
			made.center [ 0 ] = x;
			made.center [ 1 ] = y;
			made.size [ 0 ] = radius * 2.0f;
			made.size [ 1 ] = radius * 2.0f;

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = color [ i ];

			shape ( made );

		}

		void glow ( float x, float y, float radius, const float* inner, const float* outer ) const {

			lathe::shape made;

			made.kind = shape_kind::ELLIPSE;
			made.center [ 0 ] = x;
			made.center [ 1 ] = y;
			made.size [ 0 ] = radius * 2.0f;
			made.size [ 1 ] = radius * 2.0f;
			made.fill = shape_fill::RADIAL;
			made.gradient [ 2 ] = radius;

			for ( int32_t i = 0; i < 4; i++ ) {

				made.color [ i ] = inner [ i ];
				made.second [ i ] = outer [ i ];

			}

			shape ( made );

		}

		void line ( float x0, float y0, float x1, float y1, float width, const float* color ) const {

			at->calls->draw_line ( at, x0, y0, x1, y1, width, color );

		}

		float text ( const char* words, float size, float x, float y, align how, const float* color ) const {

			return at->calls->draw_text ( at, words, size, x, y, how, color );

		}

		void push ( const float* affine ) const {

			at->calls->draw_push ( at, affine );

		}

		void pop ( ) const {

			at->calls->draw_pop ( at );

		}

	};

}