#include "workshop/committing/committing.h"
#include "workshop/browsing/browsing.h"
#include "stock/strings/writer/writer.h"

void workshop::committing_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > path;
	stock::list < action_argument > commit;
	action_definition made;

	path.push ( actions_argument ( "path", argument_kind::TEXT, "A file or folder in the repository, named from its top; . for everything", true, nullptr ) );
	commit.push ( actions_argument ( "message", argument_kind::TEXT, "The commit's message", true, nullptr ) );
	commit.push ( actions_argument ( "all", argument_kind::TRUTH, "true stages every change first, as Commit All does", false, "false" ) );
	made.journaled = false;
	made.needs = ACTION_NEEDS_PROJECT;

	made.name = stock::text ( "git_status" );
	made.title = stock::text ( "Git status" );
	made.description = stock::text ( "Lists the game's Git changes, one per line as two status letters, staged then not, and the path, after the branch line." );
	made.keywords = stock::text ( "git changes status modified version control source" );
	made.run = committing_status;
	actions_register ( registry, made, why );

	made.name = stock::text ( "git_stage" );
	made.title = stock::text ( "Stage" );
	made.description = stock::text ( "Stages a changed file, or everything with path=., for the next commit." );
	made.keywords = stock::text ( "git add stage index" );
	made.arguments = path;
	made.run = committing_stage;
	actions_register ( registry, made, why );

	made.name = stock::text ( "git_unstage" );
	made.title = stock::text ( "Unstage" );
	made.description = stock::text ( "Takes a file, or everything with path=., out of the next commit and keeps its changes." );
	made.keywords = stock::text ( "git reset restore unstage index" );
	made.run = committing_unstage;
	actions_register ( registry, made, why );

	made.name = stock::text ( "git_commit" );
	made.title = stock::text ( "Commit" );
	made.description = stock::text ( "Commits the staged changes with a message, or every change with all=true." );
	made.menu = stock::text ( "Git/Commit" );
	made.keywords = stock::text ( "git commit save version snapshot" );
	made.arguments = commit;
	made.run = committing_commit;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "git_fetch" );
	made.title = stock::text ( "Fetch" );
	made.description = stock::text ( "Fetches the remote's commits without changing the game's files." );
	made.menu = stock::text ( "Git/Fetch" );
	made.keywords = stock::text ( "git fetch remote download" );
	made.run = committing_fetch;
	actions_register ( registry, made, why );

	made.name = stock::text ( "git_pull" );
	made.title = stock::text ( "Pull" );
	made.description = stock::text ( "Brings the remote's commits into this branch when it can move forward without merging." );
	made.menu = stock::text ( "Git/Pull" );
	made.keywords = stock::text ( "git pull remote update sync" );
	made.run = committing_pull;
	actions_register ( registry, made, why );

	made.name = stock::text ( "git_push" );
	made.title = stock::text ( "Push" );
	made.description = stock::text ( "Sends this branch's commits to its remote, setting the remote branch the first time." );
	made.menu = stock::text ( "Git/Push" );
	made.keywords = stock::text ( "git push remote upload publish sync" );
	made.run = committing_push;
	actions_register ( registry, made, why );

	made.name = stock::text ( "git_init" );
	made.title = stock::text ( "Create Git Repository" );
	made.description = stock::text ( "Makes the game's folder a Git repository." );
	made.menu = stock::text ( "Git/Create Git Repository" );
	made.keywords = stock::text ( "git init repository create version control" );
	made.run = committing_init;
	actions_register ( registry, made, why );

}

workshop::changes_state* workshop::committing_state ( action_context& at, changes_state& local, action_result& out ) {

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
	local.repository = versioning_run ( local, top, said, why );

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

	at.changes = nullptr;

	bool found = committing_state ( at, local, out ) != nullptr;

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

	if ( !versioning_run ( local, status, said, why ) ) {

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
	out.message = stock::text ( stock::writer ( ).number ( local.files.count ( ) ).add ( local.files.count ( ) == 1 ? " change on " : " changes on " ).add ( local.branch ).get ( ) );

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

	return committing_steps ( at, steps, "Staging", stock::text ( stock::writer ( ).add ( "staged " ).add ( path ).get ( ) ).get ( ), out );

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
		born = versioning_run ( *state, head, said, why );

	}

	if ( born )
		versioning_words ( back, "restore", "--staged", "--" );
	else
		versioning_words ( back, "rm", "-r", "-q", "--cached" );

	if ( !born )
		back.push ( stock::text ( "--" ) );

	back.push ( path );
	steps.push ( back );

	return committing_steps ( at, steps, "Unstaging", stock::text ( stock::writer ( ).add ( "unstaged " ).add ( path ).get ( ) ).get ( ), out );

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