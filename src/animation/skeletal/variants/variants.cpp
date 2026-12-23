#include "animation/skeletal/variants/variants.h"
#include "stock/strings/writer/writer.h"

const stock::text& animation::variants_clip ( const stock::list < machine_swap >& swaps, const stock::text& clip ) {

	for ( const machine_swap& one : swaps )
		if ( one.clip == clip )
			return one.to;

	return clip;

}

bool animation::variants_plays ( const machine_layer& layer, const stock::text& clip ) {

	for ( const machine_state& state : layer.states )
		for ( const machine_point& point : state.points )
			if ( point.clip == clip )
				return true;

	return false;

}

void animation::variants_clips ( const machine& in, stock::list < stock::text >& out ) {

	out.clear ( );

	for ( const machine_layer& layer : in.layers )
		for ( const machine_state& state : layer.states )
			for ( const machine_point& point : state.points )
				if ( out.find ( point.clip ) < 0 )
					out.push ( point.clip );

	for ( const pose_node& node : in.nodes )
		if ( node.kind == pose_kind::CLIP && !node.clip.empty ( ) && out.find ( node.clip ) < 0 )
			out.push ( node.clip );

	for ( const machine_gesture& gesture : in.gestures )
		for ( const machine_section& section : gesture.sections )
			if ( out.find ( section.clip ) < 0 )
				out.push ( section.clip );

}

void animation::variants_swap ( machine& into, const machine& base ) {

	into.root = base.root;
	into.parameters = base.parameters;
	into.layers = base.layers;
	into.gestures = base.gestures;
	into.nodes = base.nodes;
	into.result = base.result;

	for ( pose_node& node : into.nodes )
		node.clip = variants_clip ( into.swaps, node.clip );

	for ( machine_gesture& gesture : into.gestures )
		for ( machine_section& section : gesture.sections )
			section.clip = variants_clip ( into.swaps, section.clip );

	for ( machine_layer& layer : into.layers )
		for ( machine_state& state : layer.states )
			for ( machine_point& point : state.points )
				point.clip = variants_clip ( into.swaps, point.clip );

	for ( const machine_event& one : base.events )
		if ( variants_clip ( into.swaps, one.clip ) == one.clip )
			into.events.push ( one );

	for ( const machine_event& one : base.marks )
		if ( variants_clip ( into.swaps, one.clip ) == one.clip )
			into.marks.push ( one );

	variants_stamp ( into, base );

}

bool animation::variants_link ( machine& into, int32_t layer, const machine& from, stock::text& why ) {

	machine_layer& linked = into.layers [ layer ];
	stock::list < int32_t > places;

	if ( from.layers.empty ( ) ) {

		why = stock::writer ( ).add ( linked.from ).add ( " has no layer to take" ).take ( );

		return false;

	}

	if ( !variants_parameters ( into, from, places, why ) )
		return false;

	const machine_layer& source = from.layers [ 0 ];

	linked.start = source.start;
	linked.states = source.states;
	linked.transitions = source.transitions;

	for ( machine_state& state : linked.states ) {

		state.x = variants_place ( places, state.x );
		state.y = variants_place ( places, state.y );
		state.speed_parameter = variants_place ( places, state.speed_parameter );

		for ( machine_point& point : state.points )
			for ( machine_condition& condition : point.conditions )
				condition.parameter = variants_place ( places, condition.parameter );

	}

	for ( machine_transition& one : linked.transitions )
		for ( machine_condition& condition : one.conditions )
			condition.parameter = variants_place ( places, condition.parameter );

	for ( const machine_event& one : from.events ) {

		bool taken = !variants_plays ( source, one.clip );

		for ( int32_t i = 0; !taken && i < into.events.count ( ); i++ )
			taken = into.events [ i ].clip == one.clip && into.events [ i ].time == one.time && into.events [ i ].key == one.key;

		if ( !taken )
			into.events.push ( one );

	}

	for ( const machine_event& one : from.marks ) {

		bool taken = !variants_plays ( source, one.clip );

		for ( int32_t i = 0; !taken && i < into.marks.count ( ); i++ )
			taken = into.marks [ i ].clip == one.clip && into.marks [ i ].time == one.time && into.marks [ i ].key == one.key;

		if ( !taken )
			into.marks.push ( one );

	}

	variants_stamp ( into, from );

	return machines_check_marks ( into, why );

}

bool animation::variants_parameters ( machine& into, const machine& from, stock::list < int32_t >& places, stock::text& why ) {

	places.clear ( );

	for ( const machine_parameter& one : from.parameters ) {

		int32_t found = machines_parameter_find ( into, one.name.get ( ) );

		if ( found >= 0 && into.parameters [ found ].kind != one.kind ) {

			why = stock::writer ( ).add ( "parameter " ).add ( one.name ).add ( " is a number in one machine and a trigger in the one a layer comes from" ).take ( );

			return false;

		}

		if ( found < 0 && into.parameters.count ( ) >= MACHINES_PARAMETERS_MOST ) {

			why = stock::writer ( ).add ( "with its layers from other machines the machine has more than " ).number ( MACHINES_PARAMETERS_MOST ).add ( " parameters" ).take ( );

			return false;

		}

		if ( found < 0 ) {

			found = into.parameters.count ( );
			into.parameters.push ( one );

		}

		places.push ( found );

	}

	return true;

}

int32_t animation::variants_place ( const stock::list < int32_t >& places, int32_t parameter ) {

	return parameter >= 0 && parameter < places.count ( ) ? places [ parameter ] : MACHINES_NONE;

}

void animation::variants_stamp ( machine& into, const machine& from ) {

	into.stamp = ( into.stamp ^ from.stamp ) * VARIANTS_MIX;

}