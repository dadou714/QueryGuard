#include "queryguard.h"

/* A viewer or investigator may execute a scoped, non-gated summary read. */
void workflow_safe_summary_read(PersonId requester_id,
                                QueryFacts query,
                                Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        query.action == ACTION_READ_SUMMARY &&
        tenant_allowed(user, query) &&
        role_allows_action(user.role, query.action) &&
        !requires_approval(query)) {
        execute_query(user, query, approval);
    }
}
