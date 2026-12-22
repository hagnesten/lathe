#pragma once

#include "content/vaulting/vaulting.h"
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void vaults_register ( action_registry& registry );

	bool vaults_put ( action_context& at, const action_values& given, action_result& out );

	bool vaults_get ( action_context& at, const action_values& given, action_result& out );

	bool vaults_status ( action_context& at, const action_values& given, action_result& out );

	bool vaults_stop ( action_context& at, const action_values& given, action_result& out );

	bool vaults_files ( const action_context& at, const action_values& given, stock::list < stock::text >& out, stock::text& why );

	bool vaults_begin ( action_context& at, content::vault_verb verb, const action_values& given, action_result& out );

	void vaults_lines ( const content::vault_run& run, stock::writer& out );

	bool vaults_said ( const content::vault_run& run, stock::text& out );

	stock::text vaults_progress ( const content::vault_run& run );

}