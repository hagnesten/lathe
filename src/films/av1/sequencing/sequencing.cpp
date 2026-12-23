#include "films/av1/sequencing/sequencing.h"

bool films::av1_sequence_read ( flat_bits& from, av1_sequence& out, stock::text& why ) {

	out = av1_sequence { };
	out.profile = flat_number ( from, 3 );
	out.still = flat_flag ( from );
	out.short_head = flat_flag ( from );

	if ( out.profile > 2 ) {

		why = stock::text ( "the film uses an AV1 profile that does not exist" );
		return false;

	}

	if ( out.short_head )
		flat_take ( from, 5 );
	else
		av1_sequence_layers ( from, out );

	out.width_bits = flat_number ( from, 4 ) + 1;
	out.height_bits = flat_number ( from, 4 ) + 1;
	out.width = flat_number ( from, out.width_bits ) + 1;
	out.height = flat_number ( from, out.height_bits ) + 1;
	out.numbered = !out.short_head && flat_flag ( from );

	if ( out.numbered ) {

		out.number_step_bits = flat_number ( from, 4 ) + 2;
		out.number_bits = flat_number ( from, 3 ) + out.number_step_bits + 1;

	}

	out.large = flat_flag ( from );
	out.filled = flat_flag ( from );
	out.edges = flat_flag ( from );
	av1_sequence_tools ( from, out );
	out.grows = flat_flag ( from );
	out.derings = flat_flag ( from );
	out.mends = flat_flag ( from );
	av1_sequence_colors ( from, out );
	out.grainy = flat_flag ( from );

	if ( from.over ) {

		why = stock::text ( "the AV1 description of the film ends too early" );
		return false;

	}

	if ( out.width > AV1_SIDE_MOST || out.height > AV1_SIDE_MOST ) {

		why = stock::text ( "an AV1 film may be 16384 pixels wide and high at most" );
		return false;

	}

	return true;

}

void films::av1_sequence_layers ( flat_bits& from, av1_sequence& out ) {

	int32_t wait_bits = 0;

	out.timed = flat_flag ( from );

	if ( out.timed ) {

		flat_take ( from, 32 );
		flat_take ( from, 32 );
		out.even_time = flat_flag ( from );

		if ( out.even_time )
			flat_long ( from );

		out.modeled = flat_flag ( from );

		if ( out.modeled ) {

			wait_bits = flat_number ( from, 5 ) + 1;
			flat_take ( from, 32 );
			out.removal_bits = flat_number ( from, 5 ) + 1;
			out.show_bits = flat_number ( from, 5 ) + 1;

		}

	}

	bool waits = flat_flag ( from );

	out.layer_count = flat_number ( from, 5 ) + 1;

	for ( int32_t i = 0; i < out.layer_count; i++ ) {

		av1_layer& one = out.layers [ i ];

		one.covers = flat_take ( from, 12 );

		if ( flat_take ( from, 5 ) > 7 )
			flat_take ( from, 1 );

		if ( out.modeled ) {

			one.timed = flat_flag ( from );

			if ( one.timed ) {

				flat_take ( from, wait_bits );
				flat_take ( from, wait_bits );
				flat_take ( from, 1 );

			}

		}

		if ( waits && flat_flag ( from ) )
			flat_take ( from, 4 );

	}

}

void films::av1_sequence_tools ( flat_bits& from, av1_sequence& out ) {

	out.screen = AV1_PICKED;
	out.whole_moves = AV1_PICKED;

	if ( out.short_head )
		return;

	out.blends = flat_flag ( from );
	out.masks = flat_flag ( from );
	out.warps = flat_flag ( from );
	out.two_filters = flat_flag ( from );

	bool ordered = flat_flag ( from );

	if ( ordered ) {

		out.distances = flat_flag ( from );
		out.fields = flat_flag ( from );

	}

	if ( !flat_flag ( from ) )
		out.screen = flat_number ( from, 1 );

	if ( out.screen > 0 && !flat_flag ( from ) )
		out.whole_moves = flat_number ( from, 1 );

	if ( ordered )
		out.order_bits = flat_number ( from, 3 ) + 1;

}

void films::av1_sequence_colors ( flat_bits& from, av1_sequence& out ) {

	int32_t primaries = AV1_SPACE_UNTOLD;
	int32_t curve = AV1_SPACE_UNTOLD;
	bool deep = flat_flag ( from );

	out.space = AV1_SPACE_UNTOLD;
	out.depth = deep ? 10 : 8;

	if ( out.profile == 2 && deep && flat_flag ( from ) )
		out.depth = 12;

	out.gray = out.profile != 1 && flat_flag ( from );

	if ( flat_flag ( from ) ) {

		primaries = flat_number ( from, 8 );
		curve = flat_number ( from, 8 );
		out.space = flat_number ( from, 8 );

	}

	if ( out.gray ) {

		out.full = flat_flag ( from );
		return;

	}

	if ( primaries == AV1_PRIMARIES_709 && curve == AV1_CURVE_SRGB && out.space == AV1_SPACE_RGB ) {

		out.full = true;
		out.across = 0;
		out.down = 0;

	} else {

		out.full = flat_flag ( from );

		if ( out.profile == 1 ) {

			out.across = 0;
			out.down = 0;

		} else if ( out.profile == 2 ) {

			out.across = out.depth < 12 || flat_flag ( from ) ? 1 : 0;
			out.down = out.depth == 12 && out.across && flat_flag ( from ) ? 1 : 0;

		}

		if ( out.across && out.down )
			flat_take ( from, 2 );

	}

	out.apart_quants = flat_flag ( from );

}