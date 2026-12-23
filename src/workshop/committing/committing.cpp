#include "workshop/committing/committing.h"
#include "workshop/browsing/browsing.h"
#include "stock/strings/writer/writer.h"

void workshop::committing_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "A file or folder in the repository, named from its top; . for everything", .required = true };
	const action_row rows [ ] = {
		{
			.name = "git_status",
			.title = "Git status",
			.description = "Lists the game's Git changes, one per line as two status letters, staged then not, and the path, after the branch line.",
			.keywords = "git changes status modified version control source",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_status
		},
		{
			.name = "git_stage",
			.title = "Stage",
			.description = "Stages a changed file, or everything with path=., for the next commit.",
			.keywords = "git add stage index",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_stage,
			.arguments = { path }
		},
		{
			.name = "git_unstage",
			.title = "Unstage",
			.description = "Takes a file, or everything with path=., out of the next commit and keeps its changes.",
			.keywords = "git reset restore unstage index",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_unstage,
			.arguments = { path }
		},
		{
			.name = "git_commit",
			.title = "Commit",
			.description = "Commits the staged changes with a message, or every change with all=true.",
			.menu = "Git/Commit",
			.keywords = "git commit save version snapshot",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_commit,
			.arguments = {
				{ .name = "message", .tip = "The commit's message", .required = true },
				{ .name = "all", .kind = argument_kind::TRUTH, .tip = "true stages every change first, as Commit All does", .fallback = "false" }
			}
		},
		{
			.name = "git_fetch",
			.title = "Fetch",
			.description = "Fetches the remote's commits without changing the game's files.",
			.menu = "Git/Fetch",
			.keywords = "git fetch remote download",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_fetch
		},
		{
			.name = "git_pull",
			.title = "Pull",
			.description = "Brings the remote's commits into this branch when it can move forward without merging.",
			.menu = "Git/Pull",
			.keywords = "git pull remote update sync",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_pull
		},
		{
			.name = "git_push",
			.title = "Push",
			.description = "Sends this branch's commits to its remote, setting the remote branch the first time.",
			.menu = "Git/Push",
			.keywords = "git push remote upload publish sync",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_push
		},
		{
			.name = "git_init",
			.title = "Create Git Repository",
			.description = "Makes the game's folder a Git repository.",
			.menu = "Git/Create Git Repository",
			.keywords = "git init repository create version control",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = committing_init
		}
	};

	actions_rows ( registry, rows );

}

workshop::changes_state* workshop::committing_state ( action_context& at, changes_state& local, action_result& out, int64_t wait ) {

	if ( !at.game ) {

		out.message = stock::text ( "this needs an open project" );

		return nullptr;

	}

	stock::text root = browsing_root ( *at.game );

	if ( at.changes ) {

		versioning_open ( *at.changes, root );

		if ( !at.changes->found ) {

			out.message = at.changes->problem;

			return nullptr;

		}

		return at.changes;

	}

	stock::list < stock::text > top;
	stock::text said;
	stock::text why;

	local.folder = root;
	local.looked = true;
	local.found = versioning_find_git ( local.git );

	if ( !local.found ) {

		out.message = stock::text ( "Git was not found; install Git or put git on the PATH" );

		return nullptr;

	}

	versioning_words ( top, "rev-parse", "--show-toplevel" );

	git_end ended = versioning_ask ( local, top, said, why, wait );

	if ( ended == git_end::LATE || ended == git_end::UNSTARTED ) {

		out.message = why;

		return nullptr;

	}

	local.repository = ended == git_end::FINE;

	if ( local.repository ) {

		int32_t end = said.size ( );

		while ( end > 0 && ( said [ end - 1 ] == '\n' || said [ end - 1 ] == '\r' ) )
			end--;

		local.top = said.part ( 0, end );

	}

	return &local;

}

bool workshop::committing_steps ( action_context& at, const stock::list < stock::list < stock::text > >& steps, const char* doing, const char* done, action_result& out ) {

	changes_state local;
	changes_state* state = committing_state ( at, local, out );
	bool init = !steps.empty ( ) && !steps [ 0 ].empty ( ) && steps [ 0 ] [ 0 ] == "init";

	if ( !state )
		return false;

	if ( state == at.changes ) {

		for ( const stock::list < stock::text >& step : steps )
			versioning_queue ( *state, VERSIONING_JOB_COMMAND, step, doing );

		if ( init ) {

			stock::list < stock::text > top;

			versioning_words ( top, "rev-parse", "--show-toplevel" );
			versioning_queue ( *state, VERSIONING_JOB_TOP, top, doing );

		}

		out.message = stock::text ( doing );

		return true;

	}

	if ( !state->repository && !init ) {

		out.message = stock::text ( "the game's folder is not in a Git repository" );

		return false;

	}

	stock::text said;
	stock::text why;

	for ( const stock::list < stock::text >& step : steps ) {

		if ( versioning_run ( *state, step, said, why, VERSIONING_WAIT ) )
			continue;

		int32_t end = 0;

		while ( end < why.size ( ) && why [ end ] != '\n' )
			end++;

		out.message = end > 0 ? why.part ( 0, end ) : stock::text ( "Git refused" );

		return false;

	}

	out.value = said;
	out.message = stock::text ( done );

	return true;

}

bool workshop::committing_status ( action_context& at, const action_values& given, action_result& out ) {

	changes_state local;
	stock::list < stock::text > status;
	stock::text said;
	stock::text why;
	stock::writer lines;
	changes_state* shown = at.changes;

	int64_t wait = shown ? VERSIONING_QUICK : VERSIONING_WAIT;

	at.changes = nullptr;

	bool found = committing_state ( at, local, out, wait ) != nullptr;

	at.changes = shown;

	if ( !found )
		return false;

	if ( !local.repository ) {

		out.message = stock::text ( "the game's folder is not in a Git repository" );

		return false;

	}

	status.push ( stock::text ( "status" ) );
	status.push ( stock::text ( "--porcelain=v1" ) );
	status.push ( stock::text ( "--branch" ) );
	status.push ( stock::text ( "-z" ) );
	status.push ( stock::text ( "--untracked-files=all" ) );

	if ( !versioning_run ( local, status, said, why, wait ) ) {

		out.message = why;

		return false;

	}

	versioning_parse_status ( said, local );
	lines.add ( "## " ).add ( local.branch );

	if ( !local.upstream.empty ( ) )
		lines.add ( "..." ).add ( local.upstream ).add ( " ahead " ).number ( local.ahead ).add ( " behind " ).number ( local.behind );

	lines.letter ( '\n' );

	for ( const change_file& one : local.files )
		lines.letter ( one.staged ).letter ( one.worked ).letter ( ' ' ).add ( one.path ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( local.files.count ( ) ).add ( local.files.count ( ) == 1 ? " change on " : " changes on " ).add ( local.branch ).take ( );

	if ( at.changes )
		versioning_refresh ( *at.changes );

	return true;

}

bool workshop::committing_stage ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > add;
	stock::text path ( given.get ( "path" ) );

	versioning_words ( add, "add", "-A", "--" );
	add.push ( path );
	steps.push ( add );

	return committing_steps ( at, steps, "Staging", stock::writer ( ).add ( "staged " ).add ( path ).take ( ).get ( ), out );

}

bool workshop::committing_unstage ( action_context& at, const action_values& given, action_result& out ) {

	changes_state local;
	changes_state* state = committing_state ( at, local, out );
	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > back;
	stock::text path ( given.get ( "path" ) );
	bool born = true;

	if ( !state )
		return false;

	if ( state == at.changes ) {

		born = state->born;

	} else {

		stock::list < stock::text > head;
		stock::text said;
		stock::text why;

		versioning_words ( head, "rev-parse", "--verify", "-q", "HEAD" );

		git_end ended = versioning_ask ( *state, head, said, why );

		if ( ended == git_end::LATE || ended == git_end::UNSTARTED ) {

			out.message = why;

			return false;

		}

		born = ended == git_end::FINE;

	}

	if ( born )
		versioning_words ( back, "restore", "--staged", "--" );
	else
		versioning_words ( back, "rm", "-r", "-q", "--cached" );

	if ( !born )
		back.push ( stock::text ( "--" ) );

	back.push ( path );
	steps.push ( back );

	return committing_steps ( at, steps, "Unstaging", stock::writer ( ).add ( "unstaged " ).add ( path ).take ( ).get ( ), out );

}

bool workshop::committing_commit ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > add;
	stock::list < stock::text > commit;
	const char* all = given.get ( "all" );
	stock::text message ( given.get ( "message" ) );

	if ( message.empty ( ) ) {

		out.message = stock::text ( "a commit needs a message" );

		return false;

	}

	if ( all && stock::text ( all ) == "true" ) {

		versioning_words ( add, "add", "-A" );
		steps.push ( add );

	}

	versioning_words ( commit, "commit", "-q", "-m" );
	commit.push ( message );
	steps.push ( commit );

	if ( at.changes )
		at.changes->message = stock::text ( );

	return committing_steps ( at, steps, "Committing", "committed", out );

}

bool workshop::committing_push ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > push;

	if ( at.changes && at.changes->upstream.empty ( ) )
		versioning_words ( push, "push", "-u", "origin", "HEAD" );
	else
		versioning_words ( push, "push" );

	steps.push ( push );

	return committing_steps ( at, steps, "Pushing", "pushed", out );

}

bool workshop::committing_pull ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > pull;

	versioning_words ( pull, "pull", "--ff-only" );
	steps.push ( pull );

	return committing_steps ( at, steps, "Pulling", "pulled", out );

}

bool workshop::committing_fetch ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > fetch;

	versioning_words ( fetch, "fetch", "--prune" );
	steps.push ( fetch );

	return committing_steps ( at, steps, "Fetching", "fetched", out );

}

bool workshop::committing_init ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::list < stock::text > > steps;
	stock::list < stock::text > init;

	versioning_words ( init, "init", "-q" );
	steps.push ( init );

	return committing_steps ( at, steps, "Creating the repository", "made a Git repository", out );

}