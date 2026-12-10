#include "queryguard.h"

/* An investigator may export only when an external approval covers the export. */
void workflow_safe_approved_export(PersonId requester_id,
                                   QueryFacts query,
                                   Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        query.action == ACTION_EXPORT_RESULTS &&
        tenant_allowed(user, query) &&
        role_allows_action(user.role, query.action) &&
        valid_external_approval(user, query, approval)) {
        execute_query(user, query, approval);
    }
}
