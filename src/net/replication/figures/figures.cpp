#include "net/replication/figures/figures.h"
#include "play/passing/passing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

bool net::figures_same ( const figure& a, const figure& b ) {

	return a.tick == b.tick && a.bytes.count ( ) == b.bytes.count ( ) && stock::bytes_equal ( a.bytes.data ( ), b.bytes.data ( ), a.bytes.count ( ) );

}

void net::figures_write ( const figure& now, const figure* base, stock::pack_writer& out ) {

	int64_t before = base ? base->tick : -1;
	bool changed = base ? !figures_same ( now, *base ) : now.tick >= 0;

	out.flag ( changed );

	if ( !changed )
		return;

	out.signed_varint ( now.tick - before );
	out.varint ( static_cast < uint64_t > ( now.bytes.count ( ) ) );
	out.raw ( now.bytes.data ( ), now.bytes.count ( ) );

}

bool net::figures_read ( stock::pack_reader& in, const figure* base, figure& out ) {

	out = base ? *base : figure ( );

	if ( !in.flag ( ) )
		return !in.failed;

	out.tick = static_cast < int64_t > ( static_cast < uint64_t > ( out.tick ) + static_cast < uint64_t > ( in.signed_varint ( ) ) );

	uint64_t size = in.varint ( );

	if ( in.failed || size > FIGURES_BYTES_MOST || out.tick < -1 ) {

		in.failed = true;

		return false;

	}

	out.bytes.resize ( static_cast < int32_t > ( size ) );

	return in.raw ( out.bytes.data ( ), out.bytes.count ( ) );

}

bool net::figures_start ( const world::world& in, world::entity one, const figure& from, figure_run& out ) {

	stock::pack_reader reader ( from.bytes.data ( ), from.bytes.count ( ) );

	out = figure_run ( );

	if ( from.tick < 0 || !play::characters_work_read ( in, one, out.work ) || !play::characters_work_take ( out.work, reader ) )
		return false;

	out.from = from.tick;
	out.at = from.tick;

	return true;

}

bool net::figures_again ( const world::world& in, world::entity one, figure_run& of ) {

	play::character_work now;

	if ( of.at < 0 || !play::characters_work_read ( in, one, now ) || now.model != of.work.model || now.made != of.work.made )
		return false;

	return !now.made || animation::animators_fits ( *now.made, of.work.run );

}

void net::figures_advance ( figure_run& of, int64_t to, double step ) {

	if ( to - of.at > FIGURES_TICKS_MOST )
		of.at = to - FIGURES_TICKS_MOST;

	for ( ; of.at < to; of.at++ )
		play::characters_work_run ( of.work, static_cast < float > ( step ) );

}

bool net::figures_at ( const world::world& in, world::entity one, const figure& from, double when, double step, figure_run& kept, play::character_work& out ) {

	int64_t tick = static_cast < int64_t > ( when );

	if ( ( kept.from != from.tick || kept.at > tick || !figures_again ( in, one, kept ) ) && !figures_start ( in, one, from, kept ) )
		return false;

	figures_advance ( kept, tick, step );
	out = kept.work;

	if ( when > static_cast < double > ( kept.at ) )
		play::characters_work_run ( out, static_cast < float > ( ( when - static_cast < double > ( kept.at ) ) * step ) );

	return true;

}

bool net::figures_near ( float a, float b, float apart ) {

	return a == b || stock::abs ( a - b ) <= apart;

}

bool net::figures_close ( const play::character_work& a, const play::character_work& b ) {

	const animation::animator_input& x = a.input;
	const animation::animator_input& y = b.input;

	if ( a.model != b.model || a.made != b.made || x.playing != y.playing || x.root_motion != y.root_motion || x.speed != y.speed )
		return false;

	if ( !a.made )
		return x.loop == y.loop && x.clip == y.clip && x.next == y.next && x.fade == y.fade && figures_near ( x.time, y.time, FIGURES_FADE_CLOSE ) && figures_near ( x.next_time, y.next_time, FIGURES_FADE_CLOSE ) && figures_near ( x.faded, y.faded, FIGURES_FADE_CLOSE );

	for ( int32_t p = 0; p < a.made->parameters.count ( ); p++ )
		if ( !figures_near ( animation::animators_value ( x, *a.made, p ), animation::animators_value ( y, *a.made, p ), FIGURES_VALUE_CLOSE ) )
			return false;

	if ( a.run.layers.count ( ) != b.run.layers.count ( ) )
		return false;

	for ( int32_t l = 0; l < a.run.layers.count ( ); l++ ) {

		const animation::animator_layer& one = a.run.layers [ l ];
		const animation::animator_layer& other = b.run.layers [ l ];
		float apart = stock::abs ( one.phase - other.phase );
		float fading = stock::abs ( one.previous_phase - other.previous_phase );

		if ( one.state != other.state || one.choice != other.choice || one.previous != other.previous || stock::min ( apart, 1.0f - apart ) > FIGURES_PHASE_CLOSE )
			return false;

		if ( one.previous >= 0 && ( stock::min ( fading, 1.0f - fading ) > FIGURES_PHASE_CLOSE || one.blend != other.blend || !figures_near ( one.faded, other.faded, FIGURES_FADE_CLOSE ) ) )
			return false;

	}

	return play::passing_close ( a.gesture, b.gesture, FIGURES_FADE_CLOSE, FIGURES_FADE_CLOSE );

}

void net::figures_capture ( const world::world& in, world::entity one, int64_t tick, double step, figure_run& kept, figure& out ) {

	play::character_work now;
	stock::pack_writer packed;

	if ( !play::characters_work_read ( in, one, now ) || !play::characters_work_write ( now, packed ) ) {

		kept = figure_run ( );
		out = figure ( );

		return;

	}

	if ( kept.at >= 0 && kept.at <= tick && static_cast < double > ( tick - kept.from ) * step < FIGURES_SECONDS_MOST && figures_again ( in, one, kept ) ) {

		figures_advance ( kept, tick, step );

		if ( figures_close ( kept.work, now ) )
			return;

	}

	packed.finish ( );
	out.tick = tick;
	out.bytes = stock::move ( packed.bytes );

	if ( out.bytes.count ( ) > FIGURES_BYTES_MOST || !figures_start ( in, one, out, kept ) ) {

		kept = figure_run ( );
		out = figure ( );

	}

}