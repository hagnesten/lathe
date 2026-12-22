#include "ship/meter/meter.h"
#include "code/live/screen/screen.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"

int32_t ship::meter_rows ( const match::meter_facts* online, const play::delay_watch& presses, meter_row* out ) {

	int32_t count = 0;

	if ( online ) {

		out [ count++ ] = { "Frames", online->frames, 0, " a second" };
		out [ count++ ] = { "Round trip", online->trip * 1000.0, 0, " ms" };
		out [ count++ ] = { "Lost", online->lost * 100.0, 1, "%" };
		out [ count++ ] = { "Uneven", online->uneven * 1000.0, 0, " ms" };
		out [ count++ ] = { "Others behind", online->behind * 1000.0, 0, " ms" };
		out [ count++ ] = { "Server", online->load * 100.0, 0, "% busy" };

	}

	if ( !presses.known )
		return count;

	const char* const names [ DELAYS_STAGES ] = { "Device", "Frame wait", "Drawing", "Tick wait", "Simulation", "Sending", "Server" };

	for ( int32_t i = 0; i < ( online ? DELAYS_STAGES : static_cast < int32_t > ( play::delay_stage::SENDING ) ); i++ ) {

		if ( i == 0 || i == DELAYS_PICTURE_STAGES )
			out [ count++ ] = { i == 0 ? "Press to picture" : "Press to answer", static_cast < double > ( play::delays_sum ( presses.last, i == 0 ) ) / 1.0e6, 1, " ms" };

		out [ count++ ] = { names [ i ], static_cast < double > ( presses.last [ i ] ) / 1.0e6, 1, " ms", true };

	}

	return count;

}

void ship::meter_say ( const match::meter_facts* online, bool seeking, const stock::text& trouble, stock::writer& out ) {

	if ( online )
		match::metering_say ( *online, out );
	else if ( seeking )
		out.add ( "Looking for a match" );
	else if ( trouble.empty ( ) )
		out.add ( "Not online" );
	else
		out.letter ( stock::upper ( trouble.get ( ) [ 0 ] ) ).add ( trouble.get ( ) + 1 );

}

void ship::meter_draw ( const match::meter_facts* online, bool seeking, const stock::text& trouble, const play::delay_watch& presses, const fonts::face& font, graphics::canvas& paint, float width, float height ) {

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
	meter_row rows [ METER_ROWS ];
	int32_t count = meter_rows ( online, presses, rows );
	stock::writer said;

	meter_say ( online, seeking, trouble, said );

	fonts::text_layout first;
	fonts::text_style style;
	bool good = online ? match::metering_cause ( *online ) == match::meter_cause::NONE : seeking || trouble.empty ( );

	style.size = METER_TEXT * scale;
	style.wrap = wide - padding * 2.0f;
	fonts::layout_text ( font, said.get ( ), said.size ( ), style, first );

	float under = top + padding + line * static_cast < float > ( first.lines );

	graphics::canvas_rounded ( paint, left, top, wide, under + line * static_cast < float > ( count ) + padding - top, 4.0f * scale, back );
	graphics::canvas_text ( paint, font, SCREEN_FACE, style.size, first, stock::round ( left + padding ), stock::round ( top + padding ), good ? bright : wrong );

	for ( int32_t i = 0; i < count; i++ ) {

		float y = under + line * static_cast < float > ( i );
		stock::writer value;

		value.fixed ( rows [ i ].value, rows [ i ].decimals ).add ( rows [ i ].unit );
		meter_words ( paint, font, METER_TEXT * scale, rows [ i ].name, left + padding * ( rows [ i ].part ? 2.0f : 1.0f ), y, false, dim );
		meter_words ( paint, font, METER_TEXT * scale, value.get ( ), left + wide - padding, y, true, rows [ i ].part ? dim : bright );

	}

}

void ship::meter_words ( graphics::canvas& paint, const fonts::face& font, float size, const char* words, float x, float y, bool from_right, const float* color ) {

	fonts::text_layout layout;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( font, words, stock::length ( words ), style, layout );
	graphics::canvas_text ( paint, font, SCREEN_FACE, size, layout, stock::round ( from_right ? x - layout.width : x ), stock::round ( y ), color );

}