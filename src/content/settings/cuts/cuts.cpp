#include "content/settings/cuts/cuts.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

const char* const content::cuts_names [ CUTS_FIELDS ] = { "start", "end", "fade_in", "fade_out", "gain", "loop_start", "loop_end" };

double& content::cuts_field ( sound_cut& in, int32_t field ) {

	double* fields [ CUTS_FIELDS ] = { &in.start, &in.end, &in.fade_in, &in.fade_out, &in.gain, &in.loop_start, &in.loop_end };

	return *fields [ field ];

}

bool content::cuts_fits ( int32_t field, double value ) {

	bool gain = stock::equal ( cuts_names [ field ], "gain" );

	return value >= ( gain ? CUTS_GAIN_LEAST : 0.0 ) && value <= ( gain ? CUTS_GAIN_MOST : CUTS_SECONDS_MOST );

}

void content::cuts_read ( const sidecar& from, sound_cut& out ) {

	out = sound_cut ( );

	for ( int32_t i = 0; i < CUTS_FIELDS; i++ ) {

		stock::text given ( sidecars_setting ( from, cuts_names [ i ], "" ) );
		double value = 0.0;

		if ( stock::scan_real ( given.get ( ), given.size ( ), value ).fine && cuts_fits ( i, value ) )
			cuts_field ( out, i ) = value;

	}

}

void content::cuts_put ( sidecar& into, const sound_cut& from ) {

	sound_cut now = from;

	for ( int32_t i = 0; i < CUTS_FIELDS; i++ ) {

		double value = stock::round ( cuts_field ( now, i ) * 1000000.0 ) / 1000000.0;

		sidecars_set ( into, cuts_names [ i ], value == 0.0 ? "" : stock::writer ( ).real ( value ).take ( ).get ( ) );

	}

}

stock::text content::cuts_words ( const sound_cut& from ) {

	sound_cut now = from;
	stock::writer out;

	for ( int32_t i = 0; i < CUTS_FIELDS; i++ )
		if ( cuts_field ( now, i ) != 0.0 )
			out.add ( cuts_names [ i ] ).letter ( '=' ).real ( cuts_field ( now, i ) ).letter ( ';' );

	return out.take ( );

}

void content::cuts_load ( const stock::text& source, sound_cut& out ) {

	sidecar side;
	stock::text why;

	out = sound_cut ( );

	if ( sidecars_load ( source, side, why ) )
		cuts_read ( side, out );

}