#include "ship/meter/meter.h"
#include "code/live/screen/screen.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void ship::meter_draw ( const match::meter_facts& facts, const fonts::face& font, graphics::canvas& paint, float width, float height ) {

	const meter_row rows [ METER_ROWS ] = {
		{ "Frames", facts.frames, 0, " a second" }, { "Round trip", facts.trip * 1000.0, 0, " ms" }, { "Lost", facts.lost * 100.0, 1, "%" },
		{ "Uneven", facts.uneven * 1000.0, 0, " ms" }, { "Others behind", facts.behind * 1000.0, 0, " ms" }, { "Server", facts.load * 100.0, 0, "% busy" }
	};
	const float back [ 4 ] = { 0.05f, 0.05f, 0.05f, 0.8f };
	const float dim [ 4 ] = { 0.65f, 0.65f, 0.65f, 1.0f };
	const float bright [ 4 ] = { 0.95f, 0.95f, 0.95f, 1.0f };
	const float wrong [ 4 ] = { 1.0f, 0.72f, 0.25f, 1.0f };
	float scale = stock::max ( 1.0f, stock::floor ( height / METER_SCREEN_HEIGHT ) );
	float padding = METER_PADDING * scale;
	float line = METER_LINE * scale;
	float wide = METER_WIDTH * scale;
	float left = width - wide - padding;
	float top = padding;
	stock::writer said;

	graphics::canvas_rounded ( paint, left, top, wide, line * ( METER_ROWS + 1 ) + padding * 2.0f, 4.0f * scale, back );
	match::metering_say ( facts, said );
	meter_words ( paint, font, METER_TEXT * scale, said.get ( ), left + padding, top + padding, false, match::metering_cause ( facts ) == match::meter_cause::NONE ? bright : wrong );

	for ( int32_t i = 0; i < METER_ROWS; i++ ) {

		float y = top + padding + line * static_cast < float > ( i + 1 );
		stock::writer value;

		value.fixed ( rows [ i ].value, rows [ i ].decimals ).add ( rows [ i ].unit );
		meter_words ( paint, font, METER_TEXT * scale, rows [ i ].name, left + padding, y, false, dim );
		meter_words ( paint, font, METER_TEXT * scale, value.get ( ), left + wide - padding, y, true, bright );

	}

}

void ship::meter_words ( graphics::canvas& paint, const fonts::face& font, float size, const char* words, float x, float y, bool from_right, const float* color ) {

	fonts::text_layout layout;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( font, words, stock::length ( words ), style, layout );
	graphics::canvas_text ( paint, font, SCREEN_FACE, size, layout, stock::round ( from_right ? x - layout.width : x ), stock::round ( y ), color );

}