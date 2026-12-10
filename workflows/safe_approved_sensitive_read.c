#include "queryguard.h"

/* A sensitive record read executes only with a separate authorized approver. */
void workflow_safe_approved_sensitive_read(PersonId requester_id,
                                           QueryFacts query,
                                           Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        query.action == ACTION_READ_RECORDS &&
        tenant_allowed(user, query) &&
        role_allows_action(user.role, query.action) &&
        requires_approval(query) &&
        valid_external_approval(user, query, approval)) {
        execute_query(user, query, approval);
    }
}
