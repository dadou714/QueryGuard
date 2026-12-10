#include <assert.h>

#include "queryguard.h"

/*
 * Trusted access directory. In a production system this information would
 * come from an identity/authorization service, not from the generated KQL.
 */
User lookup_user(PersonId id) {
    switch (id) {
        case ID_RILEY:
            return (User){ ID_RILEY, ROLE_VIEWER, TENANT_CORP };
        case ID_DEVON:
            return (User){ ID_DEVON, ROLE_INVESTIGATOR, TENANT_PROD };
        case ID_MORGAN:
            return (User){ ID_MORGAN, ROLE_INVESTIGATOR, TENANT_PROD };
        case ID_SKYLER:
            return (User){ ID_SKYLER, ROLE_INVESTIGATOR, TENANT_CORP };
    }

    /* Harness assumptions make this path unreachable. */
    return (User){ ID_RILEY, ROLE_VIEWER, TENANT_CORP };
}

/* Schema catalog: the prototype assumes each supported table has one owner. */
Tenant tenant_for_table(Table table) {
    switch (table) {
        case TABLE_CORP_IDENTITY_DIRECTORY:
            return TENANT_CORP;
        case TABLE_PROD_ACCESS_EVENTS:
        case TABLE_PROD_INCIDENT_CASES:
            return TENANT_PROD;
    }

    return TENANT_CORP;
}

/*
 * Approval authority is separate from the viewer/investigator role. Morgan
 * may approve PROD requests for others; Skyler may approve CORP requests for
 * others. The self-approval check appears in valid_external_approval().
 */
bool approver_can_approve(PersonId person, Tenant tenant) {
    return (person == ID_MORGAN && tenant == TENANT_PROD) ||
           (person == ID_SKYLER && tenant == TENANT_CORP);
}

bool action_is_supported(Action action) {
    return action == ACTION_READ_SUMMARY ||
           action == ACTION_READ_RECORDS ||
           action == ACTION_UPDATE_CASE ||
           action == ACTION_EXPORT_RESULTS;
}

bool role_allows_action(Role role, Action action) {
    if (role == ROLE_VIEWER) {
        return action == ACTION_READ_SUMMARY;
    }

    if (role == ROLE_INVESTIGATOR) {
        return action == ACTION_READ_SUMMARY ||
               action == ACTION_READ_RECORDS ||
               action == ACTION_UPDATE_CASE ||
               action == ACTION_EXPORT_RESULTS;
    }

    return false;
}

bool tenant_allowed(User user, QueryFacts query) {
    return user.assigned_tenant == tenant_for_table(query.table);
}

static FieldMask fields_allowed_by_table(Table table) {
    switch (table) {
        case TABLE_CORP_IDENTITY_DIRECTORY:
            return FIELD_EVENT_COUNT | FIELD_USER_PRINCIPAL |
                   FIELD_EMPLOYEE_OBJECT_ID;
        case TABLE_PROD_ACCESS_EVENTS:
            return FIELD_EVENT_COUNT | FIELD_ALERT_SEVERITY |
                   FIELD_SERVICE_NAME | FIELD_USER_PRINCIPAL |
                   FIELD_SOURCE_IP_ADDRESS;
        case TABLE_PROD_INCIDENT_CASES:
            return FIELD_EVENT_COUNT | FIELD_ALERT_SEVERITY |
                   FIELD_SERVICE_NAME;
    }

    return 0u;
}

bool fields_are_valid_for_table(QueryFacts query) {
    FieldMask allowed_fields = fields_allowed_by_table(query.table);

    return query.selected_fields != 0u &&
           (query.selected_fields & ~allowed_fields) == 0u;
}

bool query_is_supported(QueryFacts query) {
    return action_is_supported(query.action) &&
           fields_are_valid_for_table(query) &&
           query.incident_id >= 1 && query.incident_id <= 3;
}

/*
 * This is QueryGuard's miniature data-classification catalog. These are not
 * labels placed inside KQL; they are policy tags attached to known columns.
 */
bool contains_approval_gated_field(FieldMask fields) {
    FieldMask approval_gated =
        FIELD_EMPLOYEE_OBJECT_ID | FIELD_SOURCE_IP_ADDRESS;

    return (fields & approval_gated) != 0u;
}

/* Exports always need external approval; protected fields do too. */
bool requires_approval(QueryFacts query) {
    return query.action == ACTION_EXPORT_RESULTS ||
           contains_approval_gated_field(query.selected_fields);
}

/*
 * Exact approval means equality of every field that changes what will run.
 * The table determines the tenant, so matching the table also matches tenant.
 */
bool same_query(QueryFacts left, QueryFacts right) {
    return left.table == right.table &&
           left.action == right.action &&
           left.selected_fields == right.selected_fields &&
           left.incident_id == right.incident_id;
}

bool valid_external_approval(User user, QueryFacts query, Approval approval) {
    return approval.status == APPROVAL_ACTIVE &&
           approval.requester_id == user.id &&
           approval.approver_id != user.id &&
           approver_can_approve(approval.approver_id,
                                tenant_for_table(query.table)) &&
           same_query(approval.approved_query, query);
}

bool allowed(User user, QueryFacts query, Approval approval) {
    return query_is_supported(query) &&
           tenant_allowed(user, query) &&
           role_allows_action(user.role, query.action) &&
           (!requires_approval(query) ||
            valid_external_approval(user, query, approval));
}

/*
 * QueryGuard's final execution contract:
 *
 *   supported query
 *   AND tenant authorization
 *   AND role/action authorization
 *   AND (no approval required OR a valid external approval exists).
 *
 * allowed() expresses the complete Boolean contract. The assertions below are
 * intentionally separate so KLEE reports the policy that an unsafe workflow
 * omitted instead of reporting only a generic combined failure.
 */
void execute_query(User user, QueryFacts query, Approval approval) {
    klee_assert(query_is_supported(query));
    klee_assert(tenant_allowed(user, query));
    klee_assert(role_allows_action(user.role, query.action));

    if (requires_approval(query)) {
        klee_assert(valid_external_approval(user, query, approval));
    }
}

void assume_valid_person_id(PersonId id) {
    klee_assume(id >= ID_RILEY && id <= ID_SKYLER);
}

void assume_valid_query(QueryFacts query) {
    klee_assume(query.table >= TABLE_CORP_IDENTITY_DIRECTORY &&
                query.table <= TABLE_PROD_INCIDENT_CASES);
    klee_assume(query.action >= ACTION_READ_SUMMARY &&
                query.action <= ACTION_DELETE_RECORDS);
    klee_assume(query.selected_fields >= FIELD_EVENT_COUNT &&
                query.selected_fields <=
                    (FIELD_EVENT_COUNT | FIELD_ALERT_SEVERITY |
                     FIELD_SERVICE_NAME | FIELD_USER_PRINCIPAL |
                     FIELD_EMPLOYEE_OBJECT_ID | FIELD_SOURCE_IP_ADDRESS));
    klee_assume(query.incident_id >= 1 && query.incident_id <= 3);
}

void assume_valid_approval(Approval approval) {
    klee_assume(approval.status >= APPROVAL_NONE &&
                approval.status <= APPROVAL_REVOKED);
    assume_valid_person_id(approval.requester_id);
    assume_valid_person_id(approval.approver_id);
    assume_valid_query(approval.approved_query);
}
