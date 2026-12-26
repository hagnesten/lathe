#include "workshop/molding/molding.h"
#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/resting/resting.h"
#include "workshop/rigging/rigging.h"
#include "animation/skins/skins.h"
#include "world/cells/cells.h"
#include "stock/math/roots/roots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::molding_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row sprite = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the sprite_2d, as @id", .required = true };
	const argument_row mode = { .name = "mode", .kind = argument_kind::CHOICE, .tip = "pull moves the points under the brush along, smooth evens them with their neighbors, reset brings them back to where they rest", .fallback = "pull", .choices = "pull smooth reset" };
	const action_row rows [ ] = {
		{
			.name = "morph_add",
			.title = "Add sprite shape",
			.description = "Gives a sprite a new shape: its points as they rest, to be pulled elsewhere and mixed in by a weight, with no bones. Adds a skin_2d and a morph_2d when the sprite has none. It is one step.",
			.menu = "Component/Sprite shape",
			.keywords = "shape morph blend sprite points deform squash face",
			.needs = editing,
			.run = molding_add,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the sprite_2d, as @id; the selected one when left out" },
				{ .name = "name", .tip = "What the shape is called; Shape and a number when left out" },
				{ .name = "columns", .kind = argument_kind::WHOLE, .tip = "Cells across, for a sprite whose points are not set yet", .fallback = "8", .least = 1.0, .most = 64.0 },
				{ .name = "rows", .kind = argument_kind::WHOLE, .tip = "Cells up, for a sprite whose points are not set yet", .fallback = "8", .least = 1.0, .most = 64.0 }
			}
		},
		{
			.name = "morph_rename",
			.title = "Rename shape",
			.description = "Gives one of a sprite's shapes another name and keeps its weight. Clips find shapes by name, so keys for the old name no longer move it. It is one step.",
			.keywords = "shape morph name sprite",
			.needs = editing,
			.run = molding_rename,
			.arguments = {
				sprite,
				{ .name = "name", .tip = "The shape", .required = true },
				{ .name = "to", .tip = "Its new name", .required = true }
			}
		},
		{
			.name = "morph_drop",
			.title = "Remove shape",
			.description = "Takes one of a sprite's shapes away, and its weight with it. It is one step.",
			.keywords = "shape morph delete remove sprite",
			.needs = editing,
			.run = molding_drop,
			.arguments = {
				sprite,
				{ .name = "name", .tip = "The shape", .required = true }
			}
		},
		{
			.name = "morph_brush",
			.title = "Shape brush",
			.description = "Takes up the brush that pulls a sprite's points in the 2D scene view, or puts it down when it is held in that mode for that shape. A shape whose weight is 0 is set to 1, so that what the brush does can be seen.",
			.menu = "Edit/Brushes/Shape brush",
			.keywords = "shape morph brush pull smooth points sprite sculpt",
			.needs = ACTION_NEEDS_WINDOW | editing,
			.run = molding_brush,
			.arguments = {
				mode,
				{ .name = "name", .tip = "The shape it changes; the last one, or the sprite's first, when left out" },
				{ .name = "radius", .kind = argument_kind::NUMBER, .tip = "The brush's reach, in units; one and a half of the sprite's cells when it is first taken up for a sprite", .least = 0.001, .most = 1000.0 },
				{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How much smooth and reset do in one frame, 0 to 1", .least = 0.0, .most = 1.0 }
			}
		},
		{
			.name = "morph_pull",
			.title = "Pull shape",
			.description = "Uses the shape brush once where the sprite is drawn now: the points within the radius move by across and up, or are smoothed or brought back, most at the middle. The shape's weight may not be 0. It is one step.",
			.keywords = "shape morph pull move points dab sprite",
			.needs = editing,
			.run = molding_pull,
			.arguments = {
				sprite,
				{ .name = "name", .tip = "The shape", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across in the world, in units", .required = true },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up in the world, in units", .required = true },
				{ .name = "across", .kind = argument_kind::NUMBER, .tip = "How far the points move across, in units", .fallback = "0" },
				{ .name = "up", .kind = argument_kind::NUMBER, .tip = "How far the points move up, in units", .fallback = "0" },
				{ .name = "radius", .kind = argument_kind::NUMBER, .tip = "The brush's reach, in units", .fallback = "0.5", .least = 0.001, .most = 1000.0 },
				{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How much smooth and reset do, 0 to 1", .fallback = "1", .least = 0.0, .most = 1.0 },
				mode
			}
		}
	};

	actions_rows ( registry, rows );

}

const char* workshop::molding_mode_name ( int32_t mode ) {

	const char* names [ MOLDING_MODES ] = { "pull", "smooth", "reset" };

	return mode >= 0 && mode < MOLDING_MODES ? names [ mode ] : "";

}

int32_t workshop::molding_mode ( const char* name ) {

	for ( int32_t i = 0; name && i < MOLDING_MODES; i++ )
		if ( stock::equal ( name, molding_mode_name ( i ) ) )
			return i;

	return BRUSHES_MOLD_PULL;

}

stock::text workshop::molding_name ( const animation::mold_data& data ) {

	for ( int32_t i = data.shapes.count ( ) + 1; ; i++ ) {

		stock::text name = stock::writer ( ).add ( "Shape " ).number ( i ).take ( );

		if ( animation::molds_find ( data, name.get ( ) ) < 0 )
			return name;

	}

}

bool workshop::molding_named ( const animation::mold_data& data, const stock::text& name, stock::text& why ) {

	if ( name.empty ( ) || name.size ( ) > MOLDS_NAME_MOST || name.find ( "\n" ) >= 0 )
		why = stock::text ( "a shape's name is one line of up to 64 letters" );
	else if ( animation::molds_find ( data, name.get ( ) ) >= 0 )
		why = stock::text ( "the sprite already has a shape of that name" );
	else
		return true;

	return false;

}
bool workshop::molding_find ( action_context& at, const action_values& given, uint64_t& id, world::entity& one, animation::mold_data& data, action_result& out ) {

	const char* name = given.get ( "name" );

	one = rigging_entity ( at, given, "id", id, out );

	if ( !one.valid ( ) )
		return false;

	if ( !animation::molds_read ( *at.doc->in, one, data, out.message ) )
		return false;

	if ( animation::molds_find ( data, name ) >= 0 )
		return true;

	out.message = stock::writer ( ).add ( naming_title ( *at.doc->in, one ) ).add ( " has no shape named " ).add ( name ? name : "" ).take ( );

	return false;

}

bool workshop::molding_keep ( action_context& at, uint64_t id, const animation::mold_data& data, const char* title, action_result& out ) {

	world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	stock::text before = journal_capture ( in, one, in.types.morph_2d );

	if ( !animation::molds_write ( in, one, data ) ) {

		out.message = stock::text ( "the shapes could not be stored" );

		return false;

	}

	journal_record ( *at.doc, id, in.types.morph_2d, before, title );

	return true;

}

bool workshop::molding_weigh ( action_context& at, uint64_t id, const char* name, float value, action_result& out ) {

	lathe::morph_2d kept;

	world::cells_read ( *at.doc->in, journal_entity ( *at.doc, id ), at.doc->in->types.morph_2d, kept );

	if ( !kept.set ( name, value ) ) {

		out.message = stock::text ( "the sprite already weighs 64 shapes, the most it can" );

		return false;

	}

	if ( figures_keys_set ( *at.doc, id, "morph_2d", kept.keys, kept.values, MOLDS_MOST ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

int32_t workshop::molding_dab ( world::world& in, world::entity one, const molding_touch& touch, stock::text& why ) {

	animation::skin_data skin;
	animation::skin_mesh mesh;
	animation::mold_data data;
	animation::mold_grab grab;

	if ( !animation::skins_read ( in, one, skin, why ) || !animation::molds_read ( in, one, data, why ) )
		return -1;

	int32_t which = animation::molds_find ( data, touch.shape.get ( ) );

	if ( which < 0 ) {

		why = stock::writer ( ).add ( "the sprite has no shape named " ).add ( touch.shape ).take ( );

		return -1;

	}

	float weight = animation::molds_weight ( in, one, touch.shape.get ( ) );

	if ( touch.mode == BRUSHES_MOLD_PULL && stock::abs ( weight ) < MOLDS_FAINT ) {

		why = stock::writer ( ).add ( touch.shape ).add ( " weighs nothing now, so pulling it would show nothing; set it with morph_set first" ).take ( );

		return -1;

	}

	if ( !touch.grab ) {

		if ( !animation::skins_mesh ( in, one, mesh ) || !animation::molds_reach ( mesh.points, touch.x, touch.y, static_cast < double > ( touch.radius ), grab ) )
			return 0;

	}

	const animation::mold_grab& held = touch.grab ? *touch.grab : grab;

	animation::molds_fit ( data, skin );

	if ( touch.mode == BRUSHES_MOLD_PULL )
		animation::molds_pull ( in, one, skin, data.shapes [ which ], held, weight, touch.across, touch.up );
	else
		animation::molds_ease ( data, skin, which, held, touch.strength, touch.mode == BRUSHES_MOLD_SMOOTH );

	if ( animation::molds_write ( in, one, data ) )
		return 1;

	why = stock::text ( "the shapes could not be stored" );

	return -1;

}

bool workshop::molding_add ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	const char* named = given.get ( "id" );
	const char* wanted = given.get ( "name" );
	uint64_t id = named && named [ 0 ] ? actions_id ( named ) : at.selection.empty ( ) ? 0 : at.selection [ 0 ];
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	animation::mold_data data;
	animation::skin_data skin;

	if ( !one.valid ( ) || in.types.sprite_2d < 0 || !world::world_has ( in, one, in.types.sprite_2d ) ) {

		out.message = stock::text ( "pick an entity with a sprite_2d" );

		return false;

	}

	bool fresh = !animation::skins_is ( in, one );

	if ( ( fresh && !journal_add ( *at.doc, id, "skin_2d" ) ) || ( !animation::molds_is ( in, one ) && !journal_add ( *at.doc, id, "morph_2d" ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	if ( !animation::skins_read ( in, one, skin, out.message ) || !animation::molds_read ( in, one, data, out.message ) )
		return false;

	if ( fresh || ( !skin.own && !skin.weighted && skin.columns == 1 && skin.rows == 1 ) ) {

		skin.columns = static_cast < uint32_t > ( rigging_number ( given, "columns", MOLDING_GRID ) );
		skin.rows = static_cast < uint32_t > ( rigging_number ( given, "rows", MOLDING_GRID ) );

		if ( !journal_set ( *at.doc, id, "skin_2d.columns", stock::writer ( ).natural ( skin.columns ).get ( ) ) || !journal_set ( *at.doc, id, "skin_2d.rows", stock::writer ( ).natural ( skin.rows ).get ( ) ) ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	animation::mold_shape made;

	made.name = wanted && wanted [ 0 ] ? stock::text ( wanted ) : molding_name ( data );

	if ( !molding_named ( data, made.name, out.message ) )
		return false;

	if ( data.shapes.count ( ) >= MOLDS_MOST ) {

		out.message = stock::text ( "the sprite already has 64 shapes, the most it can" );

		return false;

	}


	animation::molds_fit ( data, skin );
	made.moves.fill ( animation::skins_count ( skin ) * 2, 0.0f );
	out.value = made.name;
	data.shapes.push ( stock::move ( made ) );

	if ( !molding_keep ( at, id, data, "Add shape", out ) )
		return false;

	if ( skin.own )
		out.message = stock::writer ( ).add ( "added " ).add ( out.value ).add ( " to " ).add ( naming_title ( in, one ) ).add ( " with " ).number ( animation::skins_count ( skin ) ).add ( " points" ).take ( );
	else
		out.message = stock::writer ( ).add ( "added " ).add ( out.value ).add ( " to " ).add ( naming_title ( in, one ) ).add ( " with " ).natural ( skin.columns ).add ( " by " ).natural ( skin.rows ).add ( " cells" ).take ( );

	return true;

}

bool workshop::molding_rename ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	animation::mold_data data;
	const char* name = given.get ( "name" );
	const char* to = given.get ( "to" );

	if ( !molding_find ( at, given, id, one, data, out ) )
		return false;

	if ( !molding_named ( data, stock::text ( to ), out.message ) )
		return false;


	lathe::morph_2d kept;

	world::cells_read ( *at.doc->in, one, at.doc->in->types.morph_2d, kept );

	int32_t slot = kept.find ( lathe::event_key ( name ) );

	data.shapes [ animation::molds_find ( data, name ) ].name = stock::text ( to );

	if ( !molding_keep ( at, id, data, "Rename shape", out ) )
		return false;

	if ( slot >= 0 ) {

		kept.keys [ slot ] = lathe::event_key ( to );

		if ( !figures_keys_set ( *at.doc, id, "morph_2d", kept.keys, kept.values, MOLDS_MOST ) ) {

			out.message = at.doc->problem;

			return false;

		}

	}

	if ( at.molds && at.molds->shape == name )
		at.molds->shape = stock::text ( to );

	out.message = stock::writer ( ).add ( name ).add ( " is now " ).add ( to ).take ( );

	return true;

}

bool workshop::molding_drop ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	animation::mold_data data;
	lathe::morph_2d kept;
	const char* name = given.get ( "name" );

	if ( !molding_find ( at, given, id, one, data, out ) )
		return false;

	data.shapes.remove ( animation::molds_find ( data, name ) );

	if ( !molding_keep ( at, id, data, "Remove shape", out ) )
		return false;

	world::cells_read ( *at.doc->in, one, at.doc->in->types.morph_2d, kept );
	kept.clear ( name );

	if ( !figures_keys_set ( *at.doc, id, "morph_2d", kept.keys, kept.values, MOLDS_MOST ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( "removed " ).add ( name ).take ( );

	return true;

}

bool workshop::molding_set ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	animation::mold_data data;
	const char* name = given.get ( "name" );
	const char* typed = given.get ( "value" );

	if ( !molding_find ( at, given, id, one, data, out ) )
		return false;

	float value = static_cast < float > ( rigging_number ( given, "value", 0.0 ) );

	if ( typed && typed [ 0 ] && resting_recording ( at, id ) ) {

		stock::list < part_value > parts;
		part_value part;

		part.field = stock::writer ( ).add ( "morph_2d." ).add ( name ).take ( );
		part.value = value;
		parts.push ( part );

		if ( !resting_key ( at, id, parts, out.message ) )
			return false;

		out.message = stock::writer ( ).add ( "keyed " ).add ( name ).take ( );

		return true;

	}

	if ( !molding_weigh ( at, id, name, value, out ) )
		return false;

	out.message = stock::writer ( ).add ( name ).add ( " is at " ).real ( value ).take ( );

	return true;

}

float workshop::molding_reach ( const world::world& in, world::entity one ) {

	animation::skin_mesh mesh;

	if ( !animation::skins_mesh ( in, one, mesh ) )
		return BRUSHES_MOLD_RADIUS;

	int32_t above = ( static_cast < int32_t > ( mesh.columns ) + 1 ) * 2;
	double across = 0.0;
	double up = 0.0;

	for ( int32_t i = 0; mesh.own && i < mesh.triangles.count ( ); i++ ) {

		int32_t from = mesh.triangles [ i ] * 2;
		int32_t to = mesh.triangles [ i / 3 * 3 + ( i + 1 ) % 3 ] * 2;

		across += stock::hypot ( mesh.points [ to ] - mesh.points [ from ], mesh.points [ to + 1 ] - mesh.points [ from + 1 ] ) / static_cast < double > ( mesh.triangles.count ( ) );

	}

	if ( !mesh.own ) {

		across = stock::hypot ( mesh.points [ 2 ] - mesh.points [ 0 ], mesh.points [ 3 ] - mesh.points [ 1 ] );
		up = stock::hypot ( mesh.points [ above ] - mesh.points [ 0 ], mesh.points [ above + 1 ] - mesh.points [ 1 ] );

	}

	return stock::clamp ( static_cast < float > ( stock::round ( stock::max ( across, up ) * MOLDING_CELLS * 100.0 ) / 100.0 ), MOLDING_REACH_LEAST, MOLDING_REACH_MOST );

}

bool workshop::molding_brush ( action_context& at, const action_values& given, action_result& out ) {

	mold_brush& brush = *at.molds;
	const char* name = given.get ( "name" );
	const char* radius = given.get ( "radius" );
	const char* strength = given.get ( "strength" );
	int32_t mode = molding_mode ( given.get ( "mode" ) );
	uint64_t id = at.selection.empty ( ) ? 0 : at.selection [ 0 ];
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	animation::mold_data data;
	stock::text shape = name && name [ 0 ] ? stock::text ( name ) : brush.shape;
	bool same = brush.held && brush.mode == mode && shape == brush.shape && !( radius && radius [ 0 ] ) && !( strength && strength [ 0 ] );

	if ( same ) {

		brush.held = false;
		out.message = stock::text ( "back to selecting and moving" );

		return true;

	}

	if ( !one.valid ( ) || !animation::molds_read ( *at.doc->in, one, data, out.message ) || data.shapes.empty ( ) ) {

		out.message = stock::text ( "select a sprite with a shape first; morph_add makes one" );

		return false;

	}

	if ( animation::molds_find ( data, shape.get ( ) ) < 0 ) {

		if ( name && name [ 0 ] ) {

			out.message = stock::writer ( ).add ( naming_title ( *at.doc->in, one ) ).add ( " has no shape named " ).add ( name ).take ( );

			return false;

		}

		shape = data.shapes [ 0 ].name;

	}

	if ( stock::abs ( animation::molds_weight ( *at.doc->in, one, shape.get ( ) ) ) < MOLDS_FAINT && !molding_weigh ( at, id, shape.get ( ), 1.0f, out ) )
		return false;

	brush.held = true;
	brush.mode = mode;
	brush.shape = shape;

	if ( radius && radius [ 0 ] )
		brush.radius = static_cast < float > ( rigging_number ( given, "radius", brush.radius ) );
	else if ( brush.sized != id )
		brush.radius = molding_reach ( *at.doc->in, one );

	brush.sized = id;

	if ( strength && strength [ 0 ] )
		brush.strength = static_cast < float > ( rigging_number ( given, "strength", brush.strength ) );

	if ( at.brush )
		at.brush->tool = BRUSHES_NONE;

	if ( at.weights )
		at.weights->held = false;

	if ( at.webs )
		at.webs->held = false;

	out.message = stock::writer ( ).add ( "holding the brush to " ).add ( molding_mode_name ( mode ) ).letter ( ' ' ).add ( shape ).take ( );

	return true;

}

bool workshop::molding_pull ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	animation::mold_data data;
	molding_touch touch;
	stock::text why;

	if ( !molding_find ( at, given, id, one, data, out ) )
		return false;

	world::world& in = *at.doc->in;
	stock::text before = journal_capture ( in, one, in.types.morph_2d );

	touch.shape = stock::text ( given.get ( "name" ) );
	touch.mode = molding_mode ( given.get ( "mode" ) );
	touch.x = rigging_number ( given, "x", 0.0 );
	touch.y = rigging_number ( given, "y", 0.0 );
	touch.across = rigging_number ( given, "across", 0.0 );
	touch.up = rigging_number ( given, "up", 0.0 );
	touch.radius = static_cast < float > ( rigging_number ( given, "radius", 0.5 ) );
	touch.strength = static_cast < float > ( rigging_number ( given, "strength", 1.0 ) );

	int32_t done = molding_dab ( in, one, touch, why );

	if ( done <= 0 ) {

		out.message = done < 0 ? why : stock::text ( "no point of the sprite is under the brush" );

		return false;

	}

	journal_record ( *at.doc, id, in.types.morph_2d, before, "Pull shape" );
	out.message = stock::writer ( ).add ( "changed " ).add ( touch.shape ).take ( );

	return true;

}