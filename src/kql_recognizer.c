#include <stddef.h>

#include "queryguard.h"

/*
 * This is deliberately a recognizer, not a general KQL parser. It accepts
 * only the small set of source names, actions, and projected fields used in
 * the project examples. Unknown syntax is denied instead of guessed about.
 */
static bool contains(const char *text, const char *needle) {
    const char *candidate;
    const char *expected;

    for (; *text != '\0'; ++text) {
        candidate = text;
        expected = needle;

        while (*candidate != '\0' && *expected != '\0' &&
               *candidate == *expected) {
            ++candidate;
            ++expected;
        }

        if (*expected == '\0') {
            return true;
        }
    }
    return false;
}

bool recognize_supported_kql(const char *kql, QueryFacts *out) {
    if (kql == NULL || out == NULL) {
        return false;
    }

    /* Source names may occur inside an export command's query body. */
    if (contains(kql, "CorpIdentityDirectory")) {
        out->table = TABLE_CORP_IDENTITY_DIRECTORY;
    } else if (contains(kql, "ProdAccessEvents")) {
        out->table = TABLE_PROD_ACCESS_EVENTS;
    } else if (contains(kql, "ProdIncidentCases")) {
        out->table = TABLE_PROD_INCIDENT_CASES;
    } else {
        return false;
    }

    if (contains(kql, ".delete") || contains(kql, "DeleteRecords")) {
        out->action = ACTION_DELETE_RECORDS;
    } else if (contains(kql, ".export")) {
        out->action = ACTION_EXPORT_RESULTS;
    } else if (contains(kql, "| summarize")) {
        out->action = ACTION_READ_SUMMARY;
    } else if (contains(kql, "| project")) {
        out->action = ACTION_READ_RECORDS;
    } else {
        return false;
    }

    out->selected_fields = 0u;
    if (contains(kql, "EventCount")) {
        out->selected_fields |= FIELD_EVENT_COUNT;
    }
    if (contains(kql, "AlertSeverity")) {
        out->selected_fields |= FIELD_ALERT_SEVERITY;
    }
    if (contains(kql, "ServiceName")) {
        out->selected_fields |= FIELD_SERVICE_NAME;
    }
    if (contains(kql, "UserPrincipalName")) {
        out->selected_fields |= FIELD_USER_PRINCIPAL;
    }
    if (contains(kql, "EmployeeObjectId")) {
        out->selected_fields |= FIELD_EMPLOYEE_OBJECT_ID;
    }
    if (contains(kql, "SourceIPAddress")) {
        out->selected_fields |= FIELD_SOURCE_IP_ADDRESS;
    }

    /* The demo grammar requires an incident filter such as IncidentId == 1. */
    if (contains(kql, "IncidentId == 1")) {
        out->incident_id = 1;
    } else if (contains(kql, "IncidentId == 2")) {
        out->incident_id = 2;
    } else if (contains(kql, "IncidentId == 3")) {
        out->incident_id = 3;
    } else {
        return false;
    }

    /* DELETE can be recognized for reporting but is rejected by the policy. */
    return query_is_supported(*out) || out->action == ACTION_DELETE_RECORDS;
}
