#ifndef QUERYGUARD_H
#define QUERYGUARD_H

#include <stdbool.h>

#include <klee/klee.h>

/*
 * QueryGuard analyzes a deliberately small, tenant-segregated KQL model.
 * Each supported table is owned by exactly one tenant. This is an explicit
 * modeling assumption documented in README.md; shared tables with row-level
 * tenant filters are outside this prototype.
 */

typedef enum {
    TENANT_CORP = 0,
    TENANT_PROD = 1
} Tenant;

typedef enum {
    ROLE_VIEWER = 0,
    ROLE_INVESTIGATOR = 1
} Role;

/* The trusted access directory has a small finite set of known people. */
typedef enum {
    ID_RILEY = 0,   /* Viewer, CORP. */
    ID_DEVON = 1,   /* Investigator, PROD. */
    ID_MORGAN = 2,  /* Investigator, PROD approver for other people. */
    ID_SKYLER = 3   /* Investigator, CORP approver for other people. */
} PersonId;

/*
 * Actions are derived from the generated KQL or its associated tool call.
 * UPDATE_CASE represents a non-destructive case-management operation.
 * DELETE_RECORDS is deliberately unsupported by this prototype.
 */
typedef enum {
    ACTION_READ_SUMMARY = 0,
    ACTION_READ_RECORDS = 1,
    ACTION_UPDATE_CASE = 2,
    ACTION_EXPORT_RESULTS = 3,
    ACTION_DELETE_RECORDS = 4
} Action;

/* The supported KQL source tables. Each maps to exactly one tenant. */
typedef enum {
    TABLE_CORP_IDENTITY_DIRECTORY = 0,
    TABLE_PROD_ACCESS_EVENTS = 1,
    TABLE_PROD_INCIDENT_CASES = 2
} Table;

/* Fields model columns returned by a KQL project/summarize clause. */
typedef enum {
    FIELD_EVENT_COUNT = 1u << 0,
    FIELD_ALERT_SEVERITY = 1u << 1,
    FIELD_SERVICE_NAME = 1u << 2,
    FIELD_USER_PRINCIPAL = 1u << 3,
    FIELD_EMPLOYEE_OBJECT_ID = 1u << 4,
    FIELD_SOURCE_IP_ADDRESS = 1u << 5
} Field;

typedef unsigned int FieldMask;

typedef enum {
    APPROVAL_NONE = 0,
    APPROVAL_ACTIVE = 1,
    APPROVAL_REVOKED = 2
} ApprovalStatus;

typedef struct {
    PersonId id;
    Role role;
    Tenant assigned_tenant;
} User;

/*
 * QueryFacts is the security-relevant result of analyzing generated KQL.
 * QueryGuard verifies these facts with KLEE; it does not symbolically parse
 * arbitrary KQL strings.
 */
typedef struct {
    Table table;
    Action action;
    FieldMask selected_fields;
    int incident_id;
} QueryFacts;

/* Approval stores a snapshot of the exact structured query that was approved. */
typedef struct {
    ApprovalStatus status;
    PersonId requester_id;
    PersonId approver_id;
    QueryFacts approved_query;
} Approval;

/* Trusted directory and schema-catalog lookups. */
User lookup_user(PersonId id);
Tenant tenant_for_table(Table table);
bool approver_can_approve(PersonId person, Tenant tenant);

/* Query classification and policy predicates. */
bool action_is_supported(Action action);
bool role_allows_action(Role role, Action action);
bool tenant_allowed(User user, QueryFacts query);
bool fields_are_valid_for_table(QueryFacts query);
bool query_is_supported(QueryFacts query);
bool contains_approval_gated_field(FieldMask fields);
bool requires_approval(QueryFacts query);
bool same_query(QueryFacts left, QueryFacts right);
bool valid_external_approval(User user, QueryFacts query, Approval approval);
bool allowed(User user, QueryFacts query, Approval approval);

/* The central security sink checked by every workflow. */
void execute_query(User user, QueryFacts query, Approval approval);

/* KLEE harness helpers. */
void assume_valid_person_id(PersonId id);
void assume_valid_query(QueryFacts query);
void assume_valid_approval(Approval approval);

/*
 * A tiny concrete KQL recognizer used only for the named examples. It denies
 * unknown syntax. KLEE analyzes QueryFacts after this normalization boundary.
 */
bool recognize_supported_kql(const char *kql, QueryFacts *out);

#endif
