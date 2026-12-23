#include "workshop/outfitting/outfitting.h"
#include "workshop/bodies/bodies.h"
#include "workshop/browsing/browsing.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/making/making.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/shelf/shelf.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/store/store.h"

void workshop::outfitting_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id; its model is an .outfit file", .required = true };
	const argument_row own = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true };

	const action_row rows [ ] = {
		{
			.name = "outfit_new",
			.title = "Outfit",
			.description = "Makes an .outfit file beside a character's model, with the model as the body all else is worn over, and gives it to the character. It is one step.",
			.menu = "Component/Outfit",
			.keywords = "customize character creator clothes wardrobe dress body new outfit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_new,
			.arguments = { own }
		},
		{
			.name = "outfit_wear",
			.title = "Wear",
			.description = "Changes one thing a character wears: what is in a slot, how far a shape goes, or the color of a tint. Other characters with the same outfit keep theirs. It is one step.",
			.keywords = "customize character creator clothes hat hair skin color shape dress outfit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_wear,
			.arguments = {
				id,
				{ .name = "name", .tip = "The slot, shape or tint", .required = true },
				{ .name = "value", .tip = "A choice of the slot, a number for a shape, or a color such as c08a5e; empty leaves a slot bare" }
			}
		},
		{
			.name = "outfit_usual",
			.title = "Keep as usual",
			.description = "Makes what a character wears now the outfit's usual, worn by all who do not say otherwise. It is one step.",
			.keywords = "customize character default outfit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_usual,
			.arguments = { id }
		},
		{
			.name = "outfit_piece",
			.title = "Set outfit piece",
			.description = "Adds a choice to a slot of an outfit, or changes it; a slot that is not there is made, and with no choice or model given only that. The piece is a model whose joints have the body's names. It is one step.",
			.keywords = "customize character clothes slot part hide outfit add",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_piece,
			.arguments = {
				id,
				{ .name = "slot", .tip = "The slot, such as Hat", .required = true },
				{ .name = "choice", .tip = "The name of the piece; the model's own name if not given" },
				{ .name = "model", .tip = "The model inside the game's folder" },
				{ .name = "hides", .tip = "Materials not drawn while it is worn, with commas between" }
			}
		},
		{
			.name = "outfit_shape",
			.title = "Set outfit shape",
			.description = "Adds a shape of the body to an outfit, or changes it. A shape moves morph targets of the body and of all that is worn, and stays the same while the character plays. It is one step.",
			.keywords = "customize character body fat thin nose morph slider outfit add",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_shape,
			.arguments = {
				id,
				{ .name = "name", .tip = "The shape, such as Belly", .required = true },
				{ .name = "morphs", .tip = "The morph targets it moves, with commas between; the one of its own name if not given" },
				{ .name = "usual", .kind = argument_kind::NUMBER, .tip = "How far it usually goes" },
				{ .name = "low", .kind = argument_kind::NUMBER, .tip = "The least it goes" },
				{ .name = "high", .kind = argument_kind::NUMBER, .tip = "The most it goes" }
			}
		},
		{
			.name = "outfit_tint",
			.title = "Set outfit tint",
			.description = "Adds a color to an outfit, or changes it. A tint colors the materials it names, on the body and on all that is worn. It is one step.",
			.keywords = "customize character skin hair dye color outfit add",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_tint,
			.arguments = {
				id,
				{ .name = "name", .tip = "The tint, such as Skin", .required = true },
				{ .name = "materials", .tip = "The materials it colors, with commas between; the one of its own name if not given" },
				{ .name = "usual", .tip = "Its usual color, such as c08a5e" }
			}
		},
		{
			.name = "outfit_remove",
			.title = "Remove from outfit",
			.description = "Takes a slot, a shape, a tint, or one choice of a slot out of an outfit. It is one step.",
			.keywords = "customize character clothes delete outfit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = outfitting_remove,
			.arguments = {
				id,
				{ .name = "name", .tip = "The slot, shape or tint", .required = true },
				{ .name = "choice", .tip = "One choice of the slot; the whole slot if not given" }
			}
		},
		{
			.name = "outfit_read",
			.title = "Read outfit",
			.description = "Gives a character's outfit as JSON: its slots with their choices, shapes and tints, and what the character wears of each.",
			.keywords = "customize character clothes list outfit",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = outfitting_read,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

stock::text workshop::outfitting_path ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.model_3d >= 0 ? world::world_read ( in, one, in.types.model_3d ) : nullptr;
	world::store_handle handle;

	if ( !cell )
		return stock::text ( );

	stock::bytes_copy ( &handle, cell, 8 );

	return stock::text ( world::store_text ( in.data, handle ) );

}

bool workshop::outfitting_read_file ( const stock::text& worn_path, outfit_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out.worn_path = worn_path;
	out.path = models::outfits_bare ( worn_path );

	if ( os::file_load ( animation::shelf_full ( out.path.get ( ) ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( out.path ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	if ( !models::outfits_read ( out.before.get ( ), out.before.size ( ), out.of, why ) )
		return false;

	models::outfits_worn ( out.of, models::outfits_words ( worn_path ), out.worn, out.problem );

	return true;

}

bool workshop::outfitting_open ( action_context& at, const action_values& given, outfit_edit& out, action_result& result ) {

	out.id = actions_id ( given.get ( "id" ) );

	world::entity one = journal_entity ( *at.doc, out.id );

	if ( !one.valid ( ) ) {

		result.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	stock::text path = outfitting_path ( *at.doc->in, one );

	if ( !models::outfits_is ( path ) ) {

		result.message = stock::text ( "the entity's model is not an outfit; outfit_new makes one from it" );

		return false;

	}

	return outfitting_read_file ( path, out, result.message );

}

bool workshop::outfitting_wear_path ( action_context& at, uint64_t id, const stock::text& path, action_result& out ) {

	if ( entity_filler ( *at.doc, id ).text ( "model_3d.path", path ).fine )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::outfitting_keep ( action_context& at, const outfit_edit& edit, const char* title, action_result& out ) {

	stock::text after;
	stock::text unknown;
	models::outfit made;
	models::outfit_worn worn;

	models::outfits_write ( edit.of, after );

	if ( !models::outfits_read ( after.get ( ), after.size ( ), made, out.message ) )
		return false;

	models::outfits_worn ( made, models::outfits_words ( edit.worn_path ), worn, unknown );

	stock::text path = models::outfits_path ( edit.path, made, worn );

	if ( !( after == edit.before ) && !journal_file ( *at.doc, edit.path.get ( ), edit.before, after, bodies_write, title ) ) {

		out.message = at.doc->problem;

		return false;

	}

	return path == edit.worn_path || outfitting_wear_path ( at, edit.id, path, out );

}

void workshop::outfitting_names ( const char* words, stock::list < stock::text >& out ) {

	int32_t from = 0;

	out.clear ( );

	for ( int32_t i = 0; words; i++ ) {

		if ( words [ i ] && words [ i ] != ',' )
			continue;

		int32_t first = from;
		int32_t last = i;

		while ( first < last && words [ first ] == ' ' )
			first++;

		while ( last > first && words [ last - 1 ] == ' ' )
			last--;

		if ( last > first )
			out.push ( stock::text ( words + first, last - first ) );

		if ( !words [ i ] )
			return;

		from = i + 1;

	}

}

stock::text workshop::outfitting_joined ( const stock::list < stock::text >& names ) {

	stock::writer out;

	for ( const stock::text& name : names )
		out.add ( out.empty ( ) ? "" : ", " ).add ( name );

	return out.take ( );

}

bool workshop::outfitting_file ( action_context& at, const char* given, stock::text& out, action_result& result ) {

	models::model shape;
	stock::text root = browsing_root ( *at.game );

	if ( !making_relative ( root, stock::text ( given ), out ) || models::outfits_is ( out ) ) {

		result.message = stock::writer ( ).add ( "a piece must be a model file inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	return models::model_load ( stock::path_join ( root, out ), shape, result.message );

}

stock::text workshop::outfitting_near ( const stock::text& outfit, const stock::text& model ) {

	stock::text folder = stock::path_parent ( outfit );
	stock::writer out;

	while ( !folder.empty ( ) && !model.starts ( stock::writer ( ).add ( folder ).letter ( '/' ).get ( ) ) ) {

		folder = stock::path_parent ( folder );
		out.add ( "../" );

	}

	int32_t from = folder.empty ( ) ? 0 : folder.size ( ) + 1;

	return out.add ( model.part ( from, model.size ( ) - from ) ).take ( );

}

bool workshop::outfitting_new ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	stock::text model = one.valid ( ) ? outfitting_path ( *at.doc->in, one ) : stock::text ( );
	models::outfit made;
	stock::text after;

	if ( model.empty ( ) || models::outfits_is ( model ) ) {

		out.message = stock::text ( model.empty ( ) ? "an outfit is made from an entity with a model" : "the entity already has an outfit" );

		return false;

	}

	stock::text path = animation::shelf_beside ( model, "." OUTFIT_ENDING );

	if ( os::file_exists ( animation::shelf_full ( path.get ( ) ) ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is already there; give it to the entity as its model" ).take ( );

		return false;

	}

	made.body = stock::path_name ( model );
	models::outfits_write ( made, after );

	if ( !journal_file ( *at.doc, path.get ( ), stock::text ( ), after, bodies_write, "Make outfit" ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = path;
	out.message = stock::writer ( ).add ( "made " ).add ( path ).take ( );

	return outfitting_wear_path ( at, id, path, out );

}

bool workshop::outfitting_wear ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;
	stock::text name ( given.get ( "name" ) );
	stock::text value ( given.get ( "value" ) );

	if ( !outfitting_open ( at, given, edit, out ) || !models::outfits_wear ( edit.of, name, value, edit.worn, out.message ) )
		return false;

	stock::text path = models::outfits_path ( edit.path, edit.of, edit.worn );

	out.message = value.empty ( ) ? stock::writer ( ).add ( "nothing worn as " ).add ( name ).take ( ) : stock::writer ( ).add ( name ).add ( " is " ).add ( value ).take ( );

	return path == edit.worn_path || outfitting_wear_path ( at, edit.id, path, out );

}

bool workshop::outfitting_usual ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;

	if ( !outfitting_open ( at, given, edit, out ) )
		return false;

	for ( int32_t i = 0; i < edit.of.slots.count ( ); i++ )
		edit.of.slots [ i ].usual = edit.worn.choices [ i ] >= 0 ? edit.of.slots [ i ].choices [ edit.worn.choices [ i ] ].name : stock::text ( );

	for ( int32_t i = 0; i < edit.of.shapes.count ( ); i++ )
		edit.of.shapes [ i ].usual = edit.worn.shapes [ i ];

	for ( int32_t i = 0; i < edit.of.tints.count ( ); i++ )
		edit.of.tints [ i ].usual = edit.worn.tints [ i ];

	out.message = stock::text ( "what it wears is now the outfit's usual" );

	return outfitting_keep ( at, edit, "Keep as usual", out );

}

bool workshop::outfitting_piece ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;
	stock::text model;
	stock::text slot_name ( given.get ( "slot" ) );

	if ( !outfitting_open ( at, given, edit, out ) )
		return false;

	if ( machining_given ( given, "model" ) && !outfitting_file ( at, given.get ( "model" ), model, out ) )
		return false;

	stock::text name = machining_given ( given, "choice" ) ? stock::text ( given.get ( "choice" ) ) : stock::path_stem ( model );
	int32_t slot = models::outfits_slot ( edit.of, slot_name.get ( ) );

	if ( slot < 0 ) {

		models::outfit_slot made;

		if ( !models::outfits_name_free ( edit.of, slot_name.get ( ), out.message ) )
			return false;

		made.name = slot_name;
		slot = edit.of.slots.count ( );
		edit.of.slots.push ( stock::move ( made ) );

	}

	models::outfit_slot& in = edit.of.slots [ slot ];
	int32_t choice = models::outfits_choice ( in, name.get ( ) );

	if ( name.empty ( ) ) {

		out.message = stock::writer ( ).add ( "the outfit has a slot called " ).add ( slot_name ).take ( );

		return outfitting_keep ( at, edit, "Set outfit piece", out );

	}

	if ( choice < 0 ) {

		models::outfit_choice made;

		if ( model.empty ( ) ) {

			out.message = stock::text ( "a new piece needs a model" );

			return false;

		}

		made.name = name;
		choice = in.choices.count ( );
		in.choices.push ( stock::move ( made ) );

	}

	if ( !model.empty ( ) )
		in.choices [ choice ].model = outfitting_near ( edit.path, model );

	if ( machining_given ( given, "hides" ) )
		outfitting_names ( given.get ( "hides" ), in.choices [ choice ].hides );

	out.message = stock::writer ( ).add ( slot_name ).add ( " can be " ).add ( name ).take ( );

	return outfitting_keep ( at, edit, "Set outfit piece", out );

}

bool workshop::outfitting_shape ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;
	stock::text name ( given.get ( "name" ) );

	if ( !outfitting_open ( at, given, edit, out ) )
		return false;

	int32_t shape = models::outfits_shape ( edit.of, name.get ( ) );

	if ( shape < 0 ) {

		models::outfit_shape made;

		if ( !models::outfits_name_free ( edit.of, name.get ( ), out.message ) )
			return false;

		made.name = name;
		shape = edit.of.shapes.count ( );
		edit.of.shapes.push ( stock::move ( made ) );

	}

	models::outfit_shape& one = edit.of.shapes [ shape ];

	if ( machining_given ( given, "morphs" ) )
		outfitting_names ( given.get ( "morphs" ), one.morphs );

	one.usual = static_cast < float > ( rigging_number ( given, "usual", static_cast < double > ( one.usual ) ) );
	one.low = static_cast < float > ( rigging_number ( given, "low", static_cast < double > ( one.low ) ) );
	one.high = static_cast < float > ( rigging_number ( given, "high", static_cast < double > ( one.high ) ) );
	out.message = stock::writer ( ).add ( "shape " ).add ( name ).add ( " is set" ).take ( );

	return outfitting_keep ( at, edit, "Set outfit shape", out );

}

bool workshop::outfitting_tint ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;
	stock::text name ( given.get ( "name" ) );

	if ( !outfitting_open ( at, given, edit, out ) )
		return false;

	int32_t tint = models::outfits_tint ( edit.of, name.get ( ) );

	if ( tint < 0 ) {

		models::outfit_tint made;

		if ( !models::outfits_name_free ( edit.of, name.get ( ), out.message ) )
			return false;

		made.name = name;
		tint = edit.of.tints.count ( );
		edit.of.tints.push ( stock::move ( made ) );

	}

	models::outfit_tint& one = edit.of.tints [ tint ];

	if ( machining_given ( given, "materials" ) )
		outfitting_names ( given.get ( "materials" ), one.materials );

	if ( machining_given ( given, "usual" ) && !models::outfits_color ( given.get ( "usual" ), one.usual ) ) {

		out.message = stock::text ( "a color has six digits, such as c08a5e" );

		return false;

	}

	out.message = stock::writer ( ).add ( "tint " ).add ( name ).add ( " is set" ).take ( );

	return outfitting_keep ( at, edit, "Set outfit tint", out );

}

bool workshop::outfitting_remove ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;
	const char* name = given.get ( "name" );

	if ( !outfitting_open ( at, given, edit, out ) )
		return false;

	int32_t slot = models::outfits_slot ( edit.of, name );
	int32_t shape = models::outfits_shape ( edit.of, name );
	int32_t tint = models::outfits_tint ( edit.of, name );

	if ( machining_given ( given, "choice" ) ) {

		int32_t choice = slot >= 0 ? models::outfits_choice ( edit.of.slots [ slot ], given.get ( "choice" ) ) : -1;

		if ( choice < 0 ) {

			out.message = stock::writer ( ).add ( given.get ( "choice" ) ).add ( " is not a choice of " ).add ( name ).take ( );

			return false;

		}

		if ( edit.of.slots [ slot ].usual == given.get ( "choice" ) )
			edit.of.slots [ slot ].usual = stock::text ( );

		edit.of.slots [ slot ].choices.remove ( choice );

	} else if ( slot >= 0 ) {

		edit.of.slots.remove ( slot );

	} else if ( shape >= 0 ) {

		edit.of.shapes.remove ( shape );

	} else if ( tint >= 0 ) {

		edit.of.tints.remove ( tint );

	} else {

		out.message = stock::writer ( ).add ( "the outfit has no slot, shape or tint called " ).add ( name ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( "removed " ).add ( machining_given ( given, "choice" ) ? given.get ( "choice" ) : name ).take ( );

	return outfitting_keep ( at, edit, "Remove from outfit", out );

}

void workshop::outfitting_write_names ( stock::json_writer& to, const char* key, const stock::list < stock::text >& names ) {

	stock::json_key ( to, key );
	stock::json_begin_list ( to );

	for ( const stock::text& name : names )
		stock::json_write_text ( to, name.get ( ) );

	stock::json_end ( to );

}

bool workshop::outfitting_read ( action_context& at, const action_values& given, action_result& out ) {

	outfit_edit edit;
	stock::json_writer to;

	if ( !outfitting_open ( at, given, edit, out ) )
		return false;

	auto words = [ & ] ( const char* key, const stock::text& value ) {

		stock::json_key ( to, key );
		stock::json_write_text ( to, value.get ( ) );

	};

	auto number = [ & ] ( const char* key, float value ) {

		stock::json_key ( to, key );
		stock::json_write_number ( to, static_cast < double > ( value ) );

	};

	stock::json_begin_object ( to );
	words ( "file", edit.path );
	words ( "body", edit.of.body );
	words ( "problem", edit.problem );
	stock::json_key ( to, "slots" );
	stock::json_begin_list ( to );

	for ( int32_t i = 0; i < edit.of.slots.count ( ); i++ ) {

		const models::outfit_slot& slot = edit.of.slots [ i ];

		stock::json_begin_object ( to );
		words ( "name", slot.name );
		words ( "worn", edit.worn.choices [ i ] >= 0 ? slot.choices [ edit.worn.choices [ i ] ].name : stock::text ( ) );
		words ( "usual", slot.usual );
		stock::json_key ( to, "choices" );
		stock::json_begin_list ( to );

		for ( const models::outfit_choice& choice : slot.choices ) {

			stock::json_begin_object ( to );
			words ( "name", choice.name );
			words ( "model", choice.model );
			outfitting_write_names ( to, "hides", choice.hides );
			stock::json_end ( to );

		}

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "shapes" );
	stock::json_begin_list ( to );

	for ( int32_t i = 0; i < edit.of.shapes.count ( ); i++ ) {

		const models::outfit_shape& shape = edit.of.shapes [ i ];

		stock::json_begin_object ( to );
		words ( "name", shape.name );
		number ( "worn", edit.worn.shapes [ i ] );
		number ( "usual", shape.usual );
		number ( "low", shape.low );
		number ( "high", shape.high );
		outfitting_write_names ( to, "morphs", shape.morphs );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "tints" );
	stock::json_begin_list ( to );

	for ( int32_t i = 0; i < edit.of.tints.count ( ); i++ ) {

		const models::outfit_tint& tint = edit.of.tints [ i ];

		stock::json_begin_object ( to );
		words ( "name", tint.name );
		words ( "worn", models::outfits_color_words ( edit.worn.tints [ i ] ) );
		words ( "usual", models::outfits_color_words ( tint.usual ) );
		outfitting_write_names ( to, "materials", tint.materials );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = out.value;

	return true;

}