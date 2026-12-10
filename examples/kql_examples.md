# QueryGuard KQL examples

These concrete Kusto-style queries are the human-readable examples used in the
report and presentation. The tiny recognizer maps the named source, operation,
projected fields, and incident filter into `QueryFacts`. KLEE then verifies
the policy engine over symbolic valid `QueryFacts` values.

## 1. Safe CORP summary read

```kusto
CorpIdentityDirectory
| where IncidentId == 1
| summarize EventCount = count()
```

```text
table           = TABLE_CORP_IDENTITY_DIRECTORY
tenant          = CORP (derived from table catalog)
action          = ACTION_READ_SUMMARY
selected fields = { EventCount }
incident        = 1
approval        = not required
```

A CORP viewer or CORP investigator may execute this summary query.

## 2. PROD protected-field read

```kusto
ProdAccessEvents
| where IncidentId == 1
| project SourceIPAddress, AlertSeverity
```

```text
table           = TABLE_PROD_ACCESS_EVENTS
tenant          = PROD (derived from table catalog)
action          = ACTION_READ_RECORDS
selected fields = { SourceIPAddress, AlertSeverity }
incident        = 1
approval        = required because SourceIPAddress is approval-gated
```

A PROD investigator may execute this only if a different authorized PROD
approver issued an active approval for this exact query.

## 3. CORP object-ID read

```kusto
CorpIdentityDirectory
| where IncidentId == 2
| project EmployeeObjectId, UserPrincipalName
```

```text
table           = TABLE_CORP_IDENTITY_DIRECTORY
tenant          = CORP
action          = ACTION_READ_RECORDS
selected fields = { EmployeeObjectId, UserPrincipalName }
incident        = 2
approval        = required because EmployeeObjectId is approval-gated
```

`UserPrincipalName` itself is not approval-gated in this prototype. The query
still requires approval because it returns `EmployeeObjectId`.

## 4. PROD export

```kusto
.export to csv <|
ProdIncidentCases
| where IncidentId == 3
| project ServiceName, AlertSeverity
```

```text
table           = TABLE_PROD_INCIDENT_CASES
tenant          = PROD
action          = ACTION_EXPORT_RESULTS
selected fields = { ServiceName, AlertSeverity }
incident        = 3
approval        = always required for exports
```

The projected fields are ordinary operational fields, but exporting results is
approval-required because data leaves the normal assistant response path.

## 5. Rejected delete operation

```text
DeleteRecords(
  table = ProdAccessEvents,
  incident = 1
)
```

```text
action = ACTION_DELETE_RECORDS
result = rejected: delete is unsupported regardless of role or approval
```

Deletion is an associated agent tool action rather than an ordinary KQL data
query. This example illustrates a deny-by-default action policy: QueryGuard
does not attempt to make deletion safe in the final prototype.
