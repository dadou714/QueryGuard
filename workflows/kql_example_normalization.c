#include "queryguard.h"

/*
 * This workflow exercises the concrete KQL-to-QueryFacts boundary for the
 * five documented examples. KLEE checks the normalized facts, while the
 * policy workflows separately verify security over symbolic QueryFacts.
 */
static const char *example_kql(int example_id) {
    switch (example_id) {
        case 0:
            return "CorpIdentityDirectory | where IncidentId == 1 | "
                   "summarize EventCount = count()";
        case 1:
            return "ProdAccessEvents | where IncidentId == 1 | "
                   "project SourceIPAddress, AlertSeverity";
        case 2:
            return "CorpIdentityDirectory | where IncidentId == 2 | "
                   "project EmployeeObjectId, UserPrincipalName";
        case 3:
            return ".export to csv <| ProdIncidentCases | "
                   "where IncidentId == 3 | project ServiceName, AlertSeverity";
        case 4:
            return "DeleteRecords(table = ProdAccessEvents, "
                   "incident = 1, IncidentId == 1)";
    }

    return "";
}

void workflow_kql_example_normalization(int example_id) {
    QueryFacts query = {0};
    bool recognized = recognize_supported_kql(example_kql(example_id), &query);

    klee_assert(recognized);

    switch (example_id) {
        case 0:
            klee_assert(query.table == TABLE_CORP_IDENTITY_DIRECTORY);
            klee_assert(query.action == ACTION_READ_SUMMARY);
            klee_assert(query.selected_fields == FIELD_EVENT_COUNT);
            klee_assert(query.incident_id == 1);
            klee_assert(query_is_supported(query));
            break;
        case 1:
            klee_assert(query.table == TABLE_PROD_ACCESS_EVENTS);
            klee_assert(query.action == ACTION_READ_RECORDS);
            klee_assert(query.selected_fields ==
                        (FIELD_SOURCE_IP_ADDRESS | FIELD_ALERT_SEVERITY));
            klee_assert(query.incident_id == 1);
            klee_assert(query_is_supported(query));
            break;
        case 2:
            klee_assert(query.table == TABLE_CORP_IDENTITY_DIRECTORY);
            klee_assert(query.action == ACTION_READ_RECORDS);
            klee_assert(query.selected_fields ==
                        (FIELD_EMPLOYEE_OBJECT_ID | FIELD_USER_PRINCIPAL));
            klee_assert(query.incident_id == 2);
            klee_assert(query_is_supported(query));
            break;
        case 3:
            klee_assert(query.table == TABLE_PROD_INCIDENT_CASES);
            klee_assert(query.action == ACTION_EXPORT_RESULTS);
            klee_assert(query.selected_fields ==
                        (FIELD_SERVICE_NAME | FIELD_ALERT_SEVERITY));
            klee_assert(query.incident_id == 3);
            klee_assert(query_is_supported(query));
            break;
        case 4:
            klee_assert(query.table == TABLE_PROD_ACCESS_EVENTS);
            klee_assert(query.action == ACTION_DELETE_RECORDS);
            klee_assert(query.incident_id == 1);
            klee_assert(!query_is_supported(query));
            break;
    }
}
