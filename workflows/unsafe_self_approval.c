#include "queryguard.h"

/*
 * Bug: this workflow verifies that the approver is authorized for the tenant,
 * but omits the requirement that an approver must be different from requester.
 * Morgan and Skyler are investigators who may approve peers, never themselves.
 */
void workflow_unsafe_self_approval(PersonId requester_id,
                                   QueryFacts query,
                                   Approval approval) {
    User user = lookup_user(requester_id);

    if (query_is_supported(query) &&
        tenant_allowed(user, query) &&
        role_allows_action(user.role, query.action) &&
        requires_approval(query) &&
        approval.status == APPROVAL_ACTIVE &&
        approval.requester_id == user.id &&
        approver_can_approve(approval.approver_id,
                             tenant_for_table(query.table)) &&
        same_query(approval.approved_query, query)) {
        execute_query(user, query, approval);
    }
}
