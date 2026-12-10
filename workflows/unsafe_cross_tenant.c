#include "queryguard.h"

/*
 * Bug: this workflow checks the user's role and any required approval, but it
 * omits the tenant-isolation check. KLEE should find a CORP/PROD mismatch.
 */
void workflow_unsafe_cross_tenant(PersonId requester_id,
                                  QueryFacts query,
                                  Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        user.role == ROLE_INVESTIGATOR &&
        role_allows_action(user.role, query.action) &&
        (!requires_approval(query) ||
         valid_external_approval(user, query, approval))) {
        execute_query(user, query, approval);
    }
}
