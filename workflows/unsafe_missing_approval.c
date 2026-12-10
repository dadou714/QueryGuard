#include "queryguard.h"

/*
 * Bug: baseline role and tenant checks pass, but the workflow sends an
 * approval-required query to the execution sink without approval.
 */
void workflow_unsafe_missing_approval(PersonId requester_id,
                                      QueryFacts query,
                                      Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        tenant_allowed(user, query) &&
        role_allows_action(user.role, query.action) &&
        requires_approval(query)) {
        execute_query(user, query, approval);
    }
}
