#include "animation/skeletal/marks/marks.h"
#include "stock/math/scalar/scalar.h"

void animation::marks_line ( const machine& made, const machine_point& point, float length, mark_line& out ) {

	out.count = 0;

	for ( const machine_event& one : made.marks ) {

		if ( !( one.clip == point.clip ) || one.time > length || out.count >= MACHINES_MARKS_MOST )
			continue;

		float share = one.time / stock::max ( length, MARKS_SHORTEST );
		int32_t at = out.count;

		for ( ; at > 0 && out.at [ at - 1 ] > share; at-- ) {

			out.at [ at ] = out.at [ at - 1 ];
			out.keys [ at ] = out.keys [ at - 1 ];

		}

		out.at [ at ] = share;
		out.keys [ at ] = point.mirror ? one.across : one.key;
		out.count++;

	}

}

bool animation::marks_wanted ( const machine& made, const machine_state& state ) {

	return !made.marks.empty ( ) && state.points.count ( ) > 1;

}

void animation::marks_table ( const shelf_model& model, const machine& made, const machine_state& state, mark_table& out ) {

	out.count = state.points.count ( );
	out.lead = -1;
	out.loop = state.loop;

	for ( int32_t i = 0; i < out.count; i++ ) {

		const machine_point& point = state.points [ i ];
		mark_follower& one = out.points [ i ];
		int32_t clip = shelf_clip_find ( model, point.clip.get ( ) );
		float length = clip >= 0 ? model.clips [ clip ].length : 0.0f;

		one.seconds = length / stock::max ( stock::abs ( point.speed ), MARKS_SHORTEST );
		one.own.count = 0;

		if ( clip >= 0 )
			marks_line ( made, point, length, one.own );

		if ( one.own.count > 0 && ( out.lead < 0 || one.own.count > out.points [ out.lead ].own.count ) )
			out.lead = i;

	}

	for ( int32_t i = 0; i < out.count && out.lead >= 0; i++ )
		marks_fit ( out.points [ out.lead ].own, out.loop, out.points [ i ] );

}

void animation::marks_fit ( const mark_line& lead, bool loop, mark_follower& into ) {

	int32_t count = into.own.count;

	into.fits = false;
	into.first = 0;
	into.loops = 1;

	if ( count == 0 || lead.count % count != 0 || ( !loop && lead.count != count ) )
		return;

	for ( int32_t first = 0; first < ( loop ? count : 1 ) && !into.fits; first++ ) {

		bool same = true;

		for ( int32_t i = 0; i < lead.count && same; i++ )
			same = lead.keys [ i ] == into.own.keys [ ( first + i ) % count ];

		if ( !same )
			continue;

		into.fits = true;
		into.first = first;
		into.loops = lead.count / count;

	}

}

float animation::marks_at ( const mark_line& line, int32_t index, bool loop ) {

	if ( !loop )
		return index < 0 ? 0.0f : index >= line.count ? 1.0f : line.at [ index ];

	int32_t turns = index < 0 ? -1 : index / line.count;

	return line.at [ index - turns * line.count ] + static_cast < float > ( turns );

}

int32_t animation::marks_segment ( const mark_line& line, float phase ) {

	int32_t found = -1;

	while ( found + 1 < line.count && line.at [ found + 1 ] <= phase )
		found++;

	return found;

}

float animation::marks_turns ( const mark_table& table, int32_t point, float phase ) {

	const mark_follower& one = table.points [ point ];

	if ( table.lead < 0 || !one.fits )
		return phase;

	const mark_line& lead = table.points [ table.lead ].own;
	int32_t segment = marks_segment ( lead, phase );
	float start = marks_at ( lead, segment, table.loop );
	float end = marks_at ( lead, segment + 1, table.loop );
	float from = marks_at ( one.own, one.first + segment, table.loop );
	float to = marks_at ( one.own, one.first + segment + 1, table.loop );

	return end - start > MARKS_SHORTEST ? from + ( to - from ) * ( phase - start ) / ( end - start ) : from;

}

float animation::marks_share ( const mark_table& table, int32_t point, float phase ) {

	float turns = marks_turns ( table, point, phase );

	return table.loop ? stock::wrap ( turns, 0.0f, 1.0f ) : stock::clamp ( turns, 0.0f, 1.0f );

}

void animation::marks_shares ( const shelf_model& model, const machine& made, const machine_state& state, float phase, float* out ) {

	bool marked = marks_wanted ( made, state );

	for ( int32_t i = 0; i < state.points.count ( ) && !marked; i++ )
		out [ i ] = phase;

	if ( !marked )
		return;

	mark_table table;

	marks_table ( model, made, state, table );

	for ( int32_t i = 0; i < table.count; i++ )
		out [ i ] = marks_share ( table, i, phase );

}

void animation::marks_spans ( const shelf_model& model, const machine& made, const machine_state& state, const mark_span& moved, mark_span* out ) {

	bool marked = marks_wanted ( made, state );

	for ( int32_t i = 0; i < state.points.count ( ) && !marked; i++ )
		out [ i ] = moved;

	if ( !marked )
		return;

	mark_table table;

	marks_table ( model, made, state, table );

	for ( int32_t i = 0; i < table.count; i++ )
		out [ i ] = marks_span ( table, i, moved.from, moved.to, moved.wrapped );

}

animation::mark_span animation::marks_span ( const mark_table& table, int32_t point, float from, float to, bool wrapped ) {

	mark_span out;

	out.from = from;
	out.to = to;
	out.wrapped = wrapped;

	if ( table.lead < 0 || !table.points [ point ].fits )
		return out;

	out.from = marks_turns ( table, point, from );
	out.to = marks_turns ( table, point, to );

	if ( !table.loop )
		return out;

	if ( wrapped )
		out.to += static_cast < float > ( to < from ? table.points [ point ].loops : -table.points [ point ].loops );

	out.wrapped = stock::floor ( out.from ) != stock::floor ( out.to );
	out.from -= stock::floor ( out.from );
	out.to -= stock::floor ( out.to );

	return out;

}

float animation::marks_seconds ( const mark_table& table, const float* weights, float phase ) {

	float total = 0.0f;
	float held = 0.0f;

	for ( int32_t i = 0; i < table.count; i++ ) {

		if ( weights [ i ] <= 0.0f || table.points [ i ].seconds <= 0.0f )
			continue;

		total += weights [ i ] * table.points [ i ].seconds * ( marks_turns ( table, i, phase ) - marks_turns ( table, i, 0.0f ) );
		held += weights [ i ];

	}

	return held > 0.0f ? total / held : 0.0f;

}

float animation::marks_phase ( const mark_table& table, const float* weights, float seconds ) {

	const mark_line* lead = table.lead >= 0 ? &table.points [ table.lead ].own : nullptr;
	int32_t count = lead ? lead->count : 0;
	float phase = 0.0f;
	float reached = 0.0f;

	for ( int32_t i = 0; i <= count; i++ ) {

		float next = i < count ? lead->at [ i ] : 1.0f;
		float at = marks_seconds ( table, weights, next );

		if ( seconds < at )
			return phase + ( next - phase ) * stock::clamp ( ( seconds - reached ) / ( at - reached ), 0.0f, 1.0f );

		phase = next;
		reached = at;

	}

	return 1.0f;

}

void animation::marks_phases ( const mark_table& table, int32_t point, float share, stock::list < float >& out ) {

	const mark_follower& one = table.points [ point ];

	if ( table.lead < 0 || !one.fits ) {

		out.push ( share );

		return;

	}

	const mark_line& lead = table.points [ table.lead ].own;

	for ( int32_t i = -1; i < lead.count; i++ ) {

		float start = marks_at ( lead, i, table.loop );
		float end = marks_at ( lead, i + 1, table.loop );
		float from = marks_at ( one.own, one.first + i, table.loop );
		float to = marks_at ( one.own, one.first + i + 1, table.loop );
		float turned = table.loop ? share + stock::ceil ( from - share ) : share;

		if ( turned < from || turned > to )
			continue;

		float phase = to - from > MARKS_SHORTEST ? start + ( end - start ) * ( turned - from ) / ( to - from ) : start;

		if ( phase >= 0.0f && phase <= 1.0f && ( out.empty ( ) || stock::abs ( out.back ( ) - phase ) > MARKS_SHORTEST ) )
			out.push ( phase );

	}

}

float animation::marks_carry ( const mark_table& from, float phase, const mark_table& to ) {

	if ( from.lead < 0 || to.lead < 0 || !from.loop || !to.loop )
		return phase;

	const mark_line& old = from.points [ from.lead ].own;
	const mark_line& lead = to.points [ to.lead ].own;
	int32_t segment = marks_segment ( old, phase );
	float start = marks_at ( old, segment, true );
	float end = marks_at ( old, segment + 1, true );
	float share = end - start > MARKS_SHORTEST ? ( phase - start ) / ( end - start ) : 0.0f;
	uint32_t left = old.keys [ ( segment + old.count ) % old.count ];
	uint32_t ahead = old.keys [ ( segment + 1 ) % old.count ];
	float found = phase;
	float nearest = 2.0f;

	for ( int32_t i = 0; i < lead.count; i++ ) {

		if ( lead.keys [ i ] != left || lead.keys [ ( i + 1 ) % lead.count ] != ahead )
			continue;

		float at = marks_at ( lead, i, true );
		float carried = stock::wrap ( at + share * ( marks_at ( lead, i + 1, true ) - at ), 0.0f, 1.0f );
		float gap = stock::abs ( carried - phase );

		if ( stock::min ( gap, 1.0f - gap ) >= nearest )
			continue;

		nearest = stock::min ( gap, 1.0f - gap );
		found = carried;

	}

	return found;

}