#include "queryguard.h"

/*
 * Bug: this workflow checks query support, tenant, and approval when needed,
 * but forgets to verify that the caller's role permits the requested action.
 * KLEE should find a viewer reaching a detailed-record execution.
 */
void workflow_unsafe_viewer_detailed_read(PersonId requester_id,
                                          QueryFacts query,
                                          Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        query.action == ACTION_READ_RECORDS &&
        tenant_allowed(user, query) &&
        (!requires_approval(query) ||
         valid_external_approval(user, query, approval))) {
        execute_query(user, query, approval);
    }
}
