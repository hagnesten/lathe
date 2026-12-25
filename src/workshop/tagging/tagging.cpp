#include "workshop/tagging/tagging.h"
#include "workshop/configuring/configuring.h"
#include "workshop/journal/journal.h"
#include "workshop/layering/layering.h"
#include "workshop/project/project.h"
#include "workshop/selecting/selecting.h"
#include "stock/strings/writer/writer.h"
#include "world/tags/tags.h"

void workshop::tagging_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "tag_make",
			.title = "New tag",
			.description = "Adds a tag to the open project, which entities can then have and the game's code can ask for by name.",
			.keywords = "tag layer label group new add create",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = tagging_make,
			.arguments = { { .name = "name", .tip = "The tag's name: small letters, digits and _, starting with a letter", .required = true } }
		},
		{
			.name = "tag_drop",
			.title = "Remove tag from project",
			.description = "Takes a tag off the open project's list. Refused while an entity of the open scene has it.",
			.keywords = "tag layer label remove delete",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = tagging_drop,
			.arguments = { { .name = "name", .tip = "The tag's name", .required = true } }
		},
		{
			.name = "entity_tag",
			.title = "Tag entities",
			.description = "Gives entities a tag of the project or of the game's code, or takes it from them.",
			.keywords = "tag layer label group entity give assign",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = tagging_give,
			.arguments = {
				{ .name = "name", .tip = "The tag's name", .required = true },
				{ .name = "ids", .tip = "The entities, as @id split by spaces or commas; the selection when left out" },
				{ .name = "on", .kind = argument_kind::CHOICE, .tip = "toggle gives the tag unless all have it already", .fallback = "toggle", .choices = "toggle true false" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::tagging_make ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text name ( given.get ( "name" ) );

	if ( !project_open ( at.game->file, changed, out.message ) || !world::tags_join ( changed.tags, name, out.message ) || !configuring_store ( *at.game, changed, out.message ) )
		return false;

	if ( world::tags_add ( at.doc->in->types, name, out.message ) == TYPES_NONE )
		return false;

	out.message = stock::writer ( ).add ( "The project has the tag " ).add ( name ).take ( );

	return true;

}

bool workshop::tagging_drop ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text name ( given.get ( "name" ) );
	int32_t type = world::tags_find ( at.doc->in->types, name );
	int32_t used = type == TYPES_NONE ? 0 : layering_count ( *at.doc->in, journal_span ( *at.doc ), type );

	if ( used > 0 ) {

		out.message = stock::writer ( ).number ( used ).add ( used == 1 ? " entity has" : " entities have" ).add ( " the tag " ).add ( name ).add ( "; take it from them first" ).take ( );

		return false;

	}

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	int32_t place = changed.tags.find ( name );

	if ( place < 0 ) {

		out.message = stock::writer ( ).add ( "the project has no tag named " ).add ( name ).take ( );

		return false;

	}

	changed.tags.remove ( place );

	if ( !configuring_store ( *at.game, changed, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "Took the tag " ).add ( name ).add ( " off the project's list" ).take ( );

	return true;

}

bool workshop::tagging_give ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < uint64_t > ids;
	stock::text name ( given.get ( "name" ) );
	stock::text wanted ( given.get ( "on" ) );

	if ( !selecting_ids ( at, given, ids, out ) )
		return false;

	const world::world& in = *at.doc->in;
	int32_t type = world::tags_find ( in.types, name );

	if ( type == TYPES_NONE )
		type = layering_lookup ( in, name );

	if ( type == TYPES_NONE || in.types.types [ type ].role != world::type_role::TAG ) {

		out.message = stock::writer ( ).add ( "there is no tag named " ).add ( name ).add ( "; tag_make adds one to the project" ).take ( );

		return false;

	}

	stock::text full = in.types.types [ type ].name;
	bool all = true;
	int32_t changed = 0;

	for ( uint64_t id : ids )
		all = all && world::world_has ( in, journal_entity ( *at.doc, id ), type );

	bool on = wanted == "true" || ( !( wanted == "false" ) && !all );

	for ( uint64_t id : ids ) {

		if ( world::world_has ( in, journal_entity ( *at.doc, id ), type ) == on )
			continue;

		if ( !( on ? journal_add ( *at.doc, id, full.get ( ) ) : journal_remove ( *at.doc, id, full.get ( ) ) ) ) {

			out.message = at.doc->problem;

			return false;

		}

		changed++;

	}

	out.message = stock::writer ( ).add ( on ? "Tagged " : "Took the tag from " ).number ( changed ).add ( changed == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::tagging_shown ( const project* game, const world::world& in, uint32_t scene, int32_t type ) {

	const stock::text& name = in.types.types [ type ].name;

	if ( !world::tags_own ( name ) || layering_count ( in, scene, type ) > 0 )
		return true;

	for ( int32_t i = 0; game && i < game->tags.count ( ); i++ )
		if ( world::tags_type ( game->tags [ i ] ) == name )
			return true;

	return false;

}