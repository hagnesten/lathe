#include "films/vp9/heading/heading.h"
#include "films/vp9/tables/tables.h"
#include "stock/essentials/basics/basics.h"

bool films::vp9_head_read ( vp9_decoder& of, const uint8_t* bytes, int64_t size, int64_t& used, stock::text& why ) {

	vp9_flat from;
	vp9_head& head = of.head;

	from.bytes = bytes;
	from.size = size;
	head = vp9_head { };

	if ( vp9_flat_take ( from, 2 ) != VP9_MARK ) {

		why = stock::text ( "a frame does not start as VP9" );
		return false;

	}

	head.profile = static_cast < int32_t > ( vp9_flat_take ( from, 1 ) );
	head.profile |= static_cast < int32_t > ( vp9_flat_take ( from, 1 ) << 1 );

	if ( head.profile == 3 && vp9_flat_take ( from, 1 ) ) {

		why = stock::text ( "a frame uses a VP9 profile that does not exist" );
		return false;

	}

	head.repeat = vp9_flat_take ( from, 1 ) != 0;

	if ( head.repeat ) {

		head.repeated = static_cast < int32_t > ( vp9_flat_take ( from, 3 ) );
		return !from.over;

	}

	head.key = vp9_flat_take ( from, 1 ) == 0;
	head.show = vp9_flat_take ( from, 1 ) != 0;
	head.safe = vp9_flat_take ( from, 1 ) != 0;

	if ( !head.key ) {

		head.intra_only = !head.show && vp9_flat_take ( from, 1 );
		head.reset = head.safe ? 0 : static_cast < int32_t > ( vp9_flat_take ( from, 2 ) );

	}

	head.intra = head.key || head.intra_only;

	if ( head.intra ) {

		if ( vp9_flat_take ( from, 24 ) != VP9_SYNC ) {

			why = stock::text ( "a VP9 key frame has no start code" );
			return false;

		}

		if ( head.key || head.profile > 0 ) {

			if ( !vp9_head_colors ( of, from, why ) )
				return false;

		} else {

			of.kept.depth = 8;
			of.kept.across = 1;
			of.kept.down = 1;
			of.kept.space = 1;
			of.kept.full = false;

		}

		head.refresh = head.key ? 255u : vp9_flat_take ( from, 8 );
		vp9_head_size ( of, from );
		vp9_head_shown_size ( from );

	} else {

		head.refresh = vp9_flat_take ( from, 8 );

		for ( int32_t i = 0; i < 3; i++ ) {

			head.refs [ i ] = static_cast < int32_t > ( vp9_flat_take ( from, 3 ) );
			head.bias [ i + 1 ] = vp9_flat_take ( from, 1 ) != 0;

			if ( of.slots [ head.refs [ i ] ] < 0 ) {

				why = stock::text ( "a VP9 frame builds on a frame that is missing" );
				return false;

			}

		}

		bool found = false;

		for ( int32_t i = 0; i < 3 && !found; i++ ) {

			found = vp9_flat_take ( from, 1 ) != 0;

			if ( found ) {

				const vp9_picture& like = of.pictures [ of.slots [ head.refs [ i ] ] ];

				head.width = like.width;
				head.height = like.height;

			}

		}

		if ( !found )
			vp9_head_size ( of, from );

		vp9_head_shown_size ( from );

		const uint8_t kinds [ 4 ] = { 1, 0, 2, 3 };

		head.fine_moves = vp9_flat_take ( from, 1 ) != 0;
		head.filter = vp9_flat_take ( from, 1 ) ? VP9_FILTER_PICKED : kinds [ vp9_flat_take ( from, 2 ) ];

	}

	if ( head.width > VP9_SIDE_MOST || head.height > VP9_SIDE_MOST ) {

		why = stock::text ( "a VP9 film may be 16384 pixels wide and high at most" );
		return false;

	}

	head.keep = !head.safe && vp9_flat_take ( from, 1 );
	head.still = head.safe || vp9_flat_take ( from, 1 );
	head.context = static_cast < int32_t > ( vp9_flat_take ( from, 2 ) );

	if ( head.intra || head.safe ) {

		vp9_head_fresh ( of );

		for ( int32_t i = 0; i < 4; i++ )
			if ( head.key || head.safe || head.reset == 3 || ( head.reset == 2 && head.context == i ) )
				of.saved [ i ] = of.chances;

		of.ready = of.ready || head.key || head.safe || head.reset == 3;
		head.context = 0;

	}

	of.chances = of.saved [ head.context ];

	vp9_head_smooth ( of, from );
	vp9_head_quant ( of, from );
	vp9_head_segments ( of, from );
	vp9_head_tiles ( of, from );
	head.head_size = static_cast < int32_t > ( vp9_flat_take ( from, 16 ) );
	used = ( from.at + 7 ) >> 3;

	if ( from.over || head.head_size == 0 || used + head.head_size > size ) {

		why = stock::text ( "a VP9 frame ends inside its head" );
		return false;

	}

	if ( !of.ready || ( of.broken && !head.intra ) ) {

		why = stock::text ( of.ready ? "a VP9 frame builds on a damaged frame" : "a VP9 film starts with a frame that builds on others" );
		return false;

	}

	return true;

}

bool films::vp9_head_colors ( vp9_decoder& of, vp9_flat& from, stock::text& why ) {

	vp9_kept& kept = of.kept;
	bool free = ( of.head.profile & 1 ) != 0;

	kept.depth = of.head.profile < 2 ? 8 : vp9_flat_take ( from, 1 ) ? 12 : 10;
	kept.space = static_cast < int32_t > ( vp9_flat_take ( from, 3 ) );
	kept.across = 1;
	kept.down = 1;

	if ( kept.space != VP9_SPACE_RGB ) {

		kept.full = vp9_flat_take ( from, 1 ) != 0;

		if ( free ) {

			kept.across = static_cast < int32_t > ( vp9_flat_take ( from, 1 ) );
			kept.down = static_cast < int32_t > ( vp9_flat_take ( from, 1 ) );

		}

	} else {

		kept.full = true;
		kept.across = 0;
		kept.down = 0;

	}

	bool fine = free ? !vp9_flat_take ( from, 1 ) && !( kept.across && kept.down ) : kept.space != VP9_SPACE_RGB;

	if ( !fine )
		why = stock::text ( "a VP9 frame has colors its profile does not allow" );

	return fine;

}

void films::vp9_head_size ( vp9_decoder& of, vp9_flat& from ) {

	of.head.width = static_cast < int32_t > ( vp9_flat_take ( from, 16 ) ) + 1;
	of.head.height = static_cast < int32_t > ( vp9_flat_take ( from, 16 ) ) + 1;

}

void films::vp9_head_shown_size ( vp9_flat& from ) {

	if ( vp9_flat_take ( from, 1 ) )
		vp9_flat_take ( from, 32 );

}

void films::vp9_head_fresh ( vp9_decoder& of ) {

	for ( int32_t s = 0; s < VP9_SEGMENTS; s++ )
		for ( int32_t f = 0; f < 4; f++ ) {

			of.kept.features [ s ] [ f ] = false;
			of.kept.values [ s ] [ f ] = 0;

		}

	for ( uint8_t& one : of.segments_before )
		one = 0;

	for ( bool& one : of.head.bias )
		one = false;

	of.kept.absolute = false;
	of.kept.ref_shifts [ 0 ] = 1;
	of.kept.ref_shifts [ 1 ] = 0;
	of.kept.ref_shifts [ 2 ] = -1;
	of.kept.ref_shifts [ 3 ] = -1;
	of.kept.mode_shifts [ 0 ] = 0;
	of.kept.mode_shifts [ 1 ] = 0;
	of.chances = vp9_first_chances;

}

void films::vp9_head_smooth ( vp9_decoder& of, vp9_flat& from ) {

	of.head.smooth = static_cast < int32_t > ( vp9_flat_take ( from, 6 ) );
	of.head.sharp = static_cast < int32_t > ( vp9_flat_take ( from, 3 ) );
	of.head.shifted = vp9_flat_take ( from, 1 ) != 0;

	if ( !of.head.shifted || !vp9_flat_take ( from, 1 ) )
		return;

	for ( int32_t& shift : of.kept.ref_shifts )
		if ( vp9_flat_take ( from, 1 ) )
			shift = vp9_flat_signed ( from, 6 );

	for ( int32_t& shift : of.kept.mode_shifts )
		if ( vp9_flat_take ( from, 1 ) )
			shift = vp9_flat_signed ( from, 6 );

}

void films::vp9_head_quant ( vp9_decoder& of, vp9_flat& from ) {

	vp9_head& head = of.head;

	head.quant = static_cast < int32_t > ( vp9_flat_take ( from, 8 ) );
	head.quant_y_dc = vp9_flat_take ( from, 1 ) ? vp9_flat_signed ( from, 4 ) : 0;
	head.quant_uv_dc = vp9_flat_take ( from, 1 ) ? vp9_flat_signed ( from, 4 ) : 0;
	head.quant_uv_ac = vp9_flat_take ( from, 1 ) ? vp9_flat_signed ( from, 4 ) : 0;
	head.lossless = !head.quant && !head.quant_y_dc && !head.quant_uv_dc && !head.quant_uv_ac;

}

void films::vp9_head_segments ( vp9_decoder& of, vp9_flat& from ) {

	const int32_t bits [ 4 ] = { 8, 6, 2, 0 };
	vp9_head& head = of.head;

	head.segments = vp9_flat_take ( from, 1 ) != 0;

	if ( !head.segments )
		return;

	head.segment_map = vp9_flat_take ( from, 1 ) != 0;

	if ( head.segment_map ) {

		for ( uint8_t& chance : head.segment_tree )
			chance = static_cast < uint8_t > ( vp9_flat_take ( from, 1 ) ? vp9_flat_take ( from, 8 ) : 255 );

		head.segment_guess = vp9_flat_take ( from, 1 ) != 0;

		for ( uint8_t& chance : head.segment_same )
			chance = static_cast < uint8_t > ( head.segment_guess && vp9_flat_take ( from, 1 ) ? vp9_flat_take ( from, 8 ) : 255 );

	}

	if ( !vp9_flat_take ( from, 1 ) )
		return;

	of.kept.absolute = vp9_flat_take ( from, 1 ) != 0;

	for ( int32_t s = 0; s < VP9_SEGMENTS; s++ )
		for ( int32_t f = 0; f < 4; f++ ) {

			bool on = vp9_flat_take ( from, 1 ) != 0;
			int32_t value = on ? static_cast < int32_t > ( vp9_flat_take ( from, bits [ f ] ) ) : 0;

			if ( on && f < 2 && vp9_flat_take ( from, 1 ) )
				value = -value;

			of.kept.features [ s ] [ f ] = on;
			of.kept.values [ s ] [ f ] = value;

		}

}

void films::vp9_head_tiles ( vp9_decoder& of, vp9_flat& from ) {

	int32_t across = ( of.head.width + 63 ) >> 6;
	int32_t most = 1;

	while ( ( VP9_COLUMNS_MOST << of.head.columns ) < across )
		of.head.columns++;

	while ( ( across >> most ) >= 4 )
		most++;

	while ( of.head.columns < most - 1 && vp9_flat_take ( from, 1 ) )
		of.head.columns++;

	of.head.rows = static_cast < int32_t > ( vp9_flat_take ( from, 1 ) );

	if ( of.head.rows )
		of.head.rows += static_cast < int32_t > ( vp9_flat_take ( from, 1 ) );

}

bool films::vp9_changes_read ( vp9_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why ) {

	vp9_bits from;
	vp9_head& head = of.head;
	vp9_chances& chances = of.chances;

	if ( !vp9_bits_open ( from, bytes, size ) ) {

		why = stock::text ( "the second head of a VP9 frame is damaged" );
		return false;

	}

	if ( !head.lossless ) {

		head.tx = static_cast < int32_t > ( vp9_take_number ( from, 2 ) );

		if ( head.tx == 3 )
			head.tx += static_cast < int32_t > ( vp9_take_number ( from, 1 ) );

	}

	if ( head.tx == VP9_SIZE_PICKED ) {

		vp9_change_list ( from, chances.tx_8 [ 0 ], 2 );
		vp9_change_list ( from, chances.tx_16 [ 0 ], 4 );
		vp9_change_list ( from, chances.tx_32 [ 0 ], 6 );

	}

	for ( int32_t t = 0; t <= vp9_tx_of_mode [ head.tx ]; t++ ) {

		if ( !vp9_take_number ( from, 1 ) )
			continue;

		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t k = 0; k < 6; k++ )
				vp9_change_list ( from, chances.coefs [ t ] [ i >> 1 ] [ i & 1 ] [ k ] [ 0 ], k == 0 ? 9 : 18 );

	}

	vp9_change_list ( from, chances.skip, 3 );

	if ( !head.intra ) {

		vp9_change_list ( from, chances.inter_mode [ 0 ], 21 );

		if ( head.filter == VP9_FILTER_PICKED )
			vp9_change_list ( from, chances.filter [ 0 ], 8 );

		vp9_change_list ( from, chances.is_inter, 4 );
		vp9_changes_references ( of, from );
		vp9_change_list ( from, chances.y_mode [ 0 ], 36 );
		vp9_change_list ( from, chances.partition [ 0 ], 48 );
		vp9_change_moves ( from, chances.mv_joint, 3 );

		for ( int32_t i = 0; i < 2; i++ ) {

			vp9_change_moves ( from, &chances.mv_sign [ i ], 1 );
			vp9_change_moves ( from, chances.mv_class [ i ], 10 );
			vp9_change_moves ( from, &chances.mv_class0 [ i ], 1 );
			vp9_change_moves ( from, chances.mv_bits [ i ], 10 );

		}

		for ( int32_t i = 0; i < 2; i++ ) {

			vp9_change_moves ( from, chances.mv_class0_fr [ i ] [ 0 ], 6 );
			vp9_change_moves ( from, chances.mv_fr [ i ], 3 );

		}

		for ( int32_t i = 0; head.fine_moves && i < 2; i++ ) {

			vp9_change_moves ( from, &chances.mv_class0_hp [ i ], 1 );
			vp9_change_moves ( from, &chances.mv_hp [ i ], 1 );

		}

	}

	if ( from.over )
		why = stock::text ( "a VP9 frame ends inside its second head" );

	return !from.over;

}

void films::vp9_change ( vp9_bits& from, uint8_t& chance ) {

	if ( !vp9_take ( from, VP9_CHANGED ) )
		return;

	uint32_t step = 0;

	if ( !vp9_take_number ( from, 1 ) )
		step = vp9_take_number ( from, 4 );
	else if ( !vp9_take_number ( from, 1 ) )
		step = vp9_take_number ( from, 4 ) + 16;
	else if ( !vp9_take_number ( from, 1 ) )
		step = vp9_take_number ( from, 5 ) + 32;
	else {

		step = vp9_take_number ( from, 7 );
		step = step < 65 ? step + 64 : ( step << 1 ) - 1 + vp9_take_number ( from, 1 );

	}

	int32_t far = vp9_remap [ stock::min < uint32_t > ( step, 254 ) ];
	int32_t from_edge = chance - 1;
	bool low = from_edge * 2 <= 255;
	int32_t middle = low ? from_edge : 254 - from_edge;
	int32_t place = far > 2 * middle ? far : far & 1 ? middle - ( ( far + 1 ) >> 1 ) : middle + ( far >> 1 );

	chance = static_cast < uint8_t > ( stock::clamp ( low ? 1 + place : 255 - place, 1, 255 ) );

}

void films::vp9_change_list ( vp9_bits& from, uint8_t* chances, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		vp9_change ( from, chances [ i ] );

}

void films::vp9_change_moves ( vp9_bits& from, uint8_t* chances, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( vp9_take ( from, VP9_CHANGED ) )
			chances [ i ] = static_cast < uint8_t > ( ( vp9_take_number ( from, 7 ) << 1 ) | 1u );

}

void films::vp9_changes_references ( vp9_decoder& of, vp9_bits& from ) {

	vp9_head& head = of.head;
	vp9_chances& chances = of.chances;
	const bool* bias = head.bias;

	if ( bias [ 2 ] != bias [ 1 ] || bias [ 3 ] != bias [ 1 ] ) {

		if ( vp9_take_number ( from, 1 ) )
			head.references = vp9_take_number ( from, 1 ) ? vp9_references::PICKED : vp9_references::TWO;

		head.fixed = bias [ 1 ] == bias [ 2 ] ? 3 : bias [ 1 ] == bias [ 3 ] ? 2 : 1;
		head.varied [ 0 ] = head.fixed == 1 ? 2 : 1;
		head.varied [ 1 ] = head.fixed == 3 ? 2 : 3;

	}

	if ( head.references == vp9_references::PICKED )
		vp9_change_list ( from, chances.comp_mode, 5 );

	if ( head.references != vp9_references::TWO )
		vp9_change_list ( from, chances.single_ref [ 0 ], 10 );

	if ( head.references != vp9_references::ONE )
		vp9_change_list ( from, chances.comp_ref, 5 );

}