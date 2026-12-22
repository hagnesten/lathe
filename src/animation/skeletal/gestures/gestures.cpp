#include "animation/skeletal/gestures/gestures.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool animation::gestures_read ( const stock::json_document& json, machine& out, stock::text& why ) {

	int32_t gestures = stock::json_member ( json, 0, "gestures" );

	for ( int32_t g = 0; stock::json_item ( json, gestures, g ) >= 0; g++ ) {

		int32_t node = stock::json_item ( json, gestures, g );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
		int32_t mask = stock::json_member ( json, node, "mask" );
		int32_t sections = stock::json_member ( json, node, "sections" );
		machine_gesture made;

		if ( !name || !name [ 0 ] || out.gestures.count ( ) >= GESTURES_MOST ) {

			why = stock::writer ( ).add ( "gesture " ).number ( g ).add ( !name || !name [ 0 ] ? " has no name" : " is past the most a machine takes" ).take ( );

			return false;

		}

		made.layer.name = stock::text ( name );
		made.key = machines_key ( name );
		made.layer.additive = stock::json_truth_of ( json, stock::json_member ( json, node, "additive" ), false );
		made.in = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "blend_in" ), static_cast < double > ( made.in ) ) );
		made.out = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "blend_out" ), static_cast < double > ( made.out ) ) );
		made.between = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "blend" ), static_cast < double > ( made.between ) ) );
		made.root_motion = stock::json_truth_of ( json, stock::json_member ( json, node, "root_motion" ), false );

		for ( int32_t m = 0; stock::json_item ( json, mask, m ) >= 0; m++ ) {

			const char* joint = stock::json_text_of ( json, stock::json_item ( json, mask, m ) );

			if ( joint )
				made.layer.mask.push ( stock::text ( joint ) );

		}

		for ( int32_t s = 0; stock::json_item ( json, sections, s ) >= 0; s++ )
			if ( !gestures_read_section ( json, stock::json_item ( json, sections, s ), made, why ) )
				return false;

		if ( !gestures_link ( made, why ) )
			return false;

		out.gestures.push ( stock::move ( made ) );

	}

	return true;

}

bool animation::gestures_read_section ( const stock::json_document& json, int32_t node, machine_gesture& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* clip = stock::json_text_of ( json, stock::json_member ( json, node, "clip" ) );
	const char* next = stock::json_text_of ( json, stock::json_member ( json, node, "next" ) );
	machine_section made;

	if ( !name || !name [ 0 ] || !clip || !clip [ 0 ] || into.sections.count ( ) >= GESTURES_SECTIONS_MOST ) {

		why = stock::writer ( ).add ( "section " ).number ( into.sections.count ( ) ).add ( " of gesture " ).add ( into.layer.name ).add ( into.sections.count ( ) >= GESTURES_SECTIONS_MOST ? " is past the 32 a gesture takes" : " needs a name and a clip" ).take ( );

		return false;

	}

	gestures_section_name ( made, name );
	made.clip = stock::text ( clip );
	made.leads = stock::text ( next ? next : "" );
	made.from = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "from" ), 0.0 ) );
	made.to = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "to" ), 0.0 ) );
	made.speed = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "speed" ), 1.0 ) );
	made.arrive_from = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, stock::json_member ( json, node, "arrive" ), 0 ), 0.0 ) );
	made.arrive_to = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, stock::json_member ( json, node, "arrive" ), 1 ), 0.0 ) );
	into.sections.push ( stock::move ( made ) );

	return true;

}

bool animation::gestures_link ( machine_gesture& in, stock::text& why ) {

	for ( machine_section& one : in.sections ) {

		one.next = one.leads.empty ( ) ? MACHINES_NONE : gestures_section_find ( in, machines_key ( one.leads.get ( ) ) );

		if ( one.leads.empty ( ) || one.next >= 0 )
			continue;

		why = stock::writer ( ).add ( "section " ).add ( one.name ).add ( " of gesture " ).add ( in.layer.name ).add ( " goes on to " ).add ( one.leads ).add ( ", which is not one of its sections" ).take ( );

		return false;

	}

	return true;

}

bool animation::gestures_check ( const machine& made, stock::text& why ) {

	for ( int32_t g = 0; g < made.gestures.count ( ); g++ ) {

		const machine_gesture& one = made.gestures [ g ];

		if ( gestures_find ( made, one.key ) != g ) {

			why = stock::writer ( ).add ( "two gestures are named " ).add ( one.layer.name ).take ( );

			return false;

		}

		if ( one.sections.empty ( ) || !stock::is_finite ( one.in ) || !stock::is_finite ( one.out ) || !stock::is_finite ( one.between ) || one.in < 0.0f || one.out < 0.0f || one.between < 0.0f ) {

			why = stock::writer ( ).add ( "gesture " ).add ( one.layer.name ).add ( one.sections.empty ( ) ? " has no sections" : " has a blend below zero or not a number" ).take ( );

			return false;

		}

		for ( int32_t s = 0; s < one.sections.count ( ); s++ ) {

			const machine_section& section = one.sections [ s ];
			bool twice = gestures_section_find ( one, section.key ) != s;
			bool timed = stock::is_finite ( section.from ) && stock::is_finite ( section.to ) && section.from >= 0.0f && ( section.to == 0.0f || section.to > section.from );
			bool runs = stock::is_finite ( section.speed ) && section.speed > 0.0f;

			bool arrives = section.arrive_to == 0.0f && section.arrive_from == 0.0f;

			if ( stock::is_finite ( section.arrive_from ) && stock::is_finite ( section.arrive_to ) && section.arrive_from >= section.from && section.arrive_to > section.arrive_from && ( section.to == 0.0f || section.arrive_to <= section.to ) )
				arrives = true;

			if ( !twice && timed && runs && arrives )
				continue;

			why = stock::writer ( ).add ( "section " ).add ( section.name ).add ( " of gesture " ).add ( one.layer.name ).add ( twice ? " is there twice" : !timed ? " ends before it starts" : !runs ? " has a speed that is not above zero" : " has an arrival that is not a stretch of it" ).take ( );

			return false;

		}

	}

	return true;

}

void animation::gestures_write ( stock::json_writer& to, const machine& from ) {

	if ( from.gestures.empty ( ) )
		return;

	stock::json_key ( to, "gestures" );
	stock::json_begin_list ( to );

	for ( const machine_gesture& one : from.gestures ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.layer.name.get ( ) );

		if ( !one.layer.mask.empty ( ) ) {

			stock::json_key ( to, "mask" );
			stock::json_begin_list ( to );

			for ( const stock::text& joint : one.layer.mask )
				stock::json_write_text ( to, joint.get ( ) );

			stock::json_end ( to );

		}

		if ( one.layer.additive ) {

			stock::json_key ( to, "additive" );
			stock::json_write_truth ( to, true );

		}

		stock::json_key ( to, "blend_in" );
		stock::json_write_number ( to, one.in );
		stock::json_key ( to, "blend_out" );
		stock::json_write_number ( to, one.out );
		stock::json_key ( to, "blend" );
		stock::json_write_number ( to, one.between );

		if ( one.root_motion ) {

			stock::json_key ( to, "root_motion" );
			stock::json_write_truth ( to, true );

		}

		stock::json_key ( to, "sections" );
		stock::json_begin_list ( to );

		for ( const machine_section& section : one.sections )
			gestures_write_section ( to, one, section );

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );

}

void animation::gestures_write_section ( stock::json_writer& to, const machine_gesture& of, const machine_section& section ) {

	stock::json_begin_object ( to );
	stock::json_key ( to, "name" );
	stock::json_write_text ( to, section.name.get ( ) );
	stock::json_key ( to, "clip" );
	stock::json_write_text ( to, section.clip.get ( ) );

	if ( section.from != 0.0f ) {

		stock::json_key ( to, "from" );
		stock::json_write_number ( to, section.from );

	}

	if ( section.to != 0.0f ) {

		stock::json_key ( to, "to" );
		stock::json_write_number ( to, section.to );

	}

	if ( section.speed != 1.0f ) {

		stock::json_key ( to, "speed" );
		stock::json_write_number ( to, section.speed );

	}

	if ( section.arrive_to > 0.0f ) {

		stock::json_key ( to, "arrive" );
		stock::json_begin_list ( to );
		stock::json_write_number ( to, section.arrive_from );
		stock::json_write_number ( to, section.arrive_to );
		stock::json_end ( to );

	}

	if ( section.next >= 0 ) {

		stock::json_key ( to, "next" );
		stock::json_write_text ( to, of.sections [ section.next ].name.get ( ) );

	}

	stock::json_end ( to );

}

int32_t animation::gestures_find ( const machine& in, uint32_t key ) {

	for ( int32_t i = 0; key != 0 && i < in.gestures.count ( ); i++ )
		if ( in.gestures [ i ].key == key )
			return i;

	return MACHINES_NONE;

}

int32_t animation::gestures_section_find ( const machine_gesture& in, uint32_t key ) {

	for ( int32_t i = 0; key != 0 && i < in.sections.count ( ); i++ )
		if ( in.sections [ i ].key == key )
			return i;

	return MACHINES_NONE;

}

void animation::gestures_section_name ( machine_section& into, const char* name ) {

	into.name = stock::text ( name );
	into.key = machines_key ( name );

}