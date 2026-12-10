#include "queryguard.h"

/*
 * Bug: an approval for original_query is reused to execute revised_query. The
 * workflow establishes all other approval facts but not exact-query equality.
 */
void workflow_unsafe_stale_approval(PersonId requester_id,
                                    QueryFacts original_query,
                                    QueryFacts revised_query,
                                    Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(revised_query) &&
        tenant_allowed(user, revised_query) &&
        role_allows_action(user.role, revised_query.action) &&
        requires_approval(revised_query) &&
        requires_approval(original_query) &&
        approval.status == APPROVAL_ACTIVE &&
        approval.requester_id == user.id &&
        approval.approver_id != user.id &&
        approver_can_approve(approval.approver_id,
                             tenant_for_table(revised_query.table)) &&
        same_query(approval.approved_query, original_query) &&
        tenant_for_table(original_query.table) ==
            tenant_for_table(revised_query.table) &&
        !same_query(original_query, revised_query)) {
        execute_query(user, revised_query, approval);
    }
}
