#include "queryguard.h"

/*
 * Bug: exports are always approval-required, even when they contain only
 * ordinary operational fields. This workflow omits that export approval.
 */
void workflow_unsafe_export_without_approval(PersonId requester_id,
                                             QueryFacts query,
                                             Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        query.action == ACTION_EXPORT_RESULTS &&
        tenant_allowed(user, query) &&
        role_allows_action(user.role, query.action)) {
        execute_query(user, query, approval);
    }
}
