# QueryGuard

QueryGuard is a KLEE-backed verifier for simplified natural-language-to-KQL
(Kusto Query Language) agent workflows. The question being verified is:

> Can a generated query reach the execution point while violating the user’s
> role permissions, tenant boundaries, or approval requirements?

The prototype verifies the agent's workflow, not an LLM’s natural-language
reasoning. In order to extract the specifics of the generated KQL, it is normalized into a small `QueryFacts` structure
containing its source table, action (data read, summarization, export, etc), projected columns, and incidents by ID.
KLEE symbolically explores `QueryFacts` and emits a concrete
counterexample if an unsafe workflow can reach `execute_query`.

## Problem statement

AI agents increasingly allow users to retrieve database information through
natural-language requests. Instead of manually writing a query, a user can
describe the desired data and an LLM can generate a query in a language such as
KQL. This improves usability, but it also creates a security problem: a query
can be syntactically valid and still violate authorization policy.

For example, a valid query could access another tenant's data, return protected
fields, export results without approval, or perform a destructive operation.
An attacker who compromises a legitimate user's identity could use the agent to
explore tables and generate many queries quickly, taking advantage of
incomplete or misconfigured policies.

Database controls such as row-level security remain important, but they may be
misconfigured, unavailable for every data source, or bypassed by privileged
service accounts. A database may accept a valid query even when the AI agent
should not be allowed to perform that action. 

## Solution
QueryGuard provides an independent application policy layer before a query
reaches execution. It checks the requester's role, tenant, requested action,
selected fields, and approval status. It can also impose stricter
agent-specific rules, such as rejecting every delete operation even if the
database account could technically perform it.

The project's contribution is a formally tested defense-in-depth layer. KLEE
explores bounded combinations of users, queries, and approvals to find
authorization bugs before deployment. QueryGuard does not replace database
security; it verifies that the application's own policy logic does not send an
unsafe request toward execution within the modeled system.

## Implementation approach

The implementation uses C policy code, symbolic KLEE harnesses, and a small
KQL normalization boundary. The bounded workspace contains CORP and PROD
tenants, VIEWER and INVESTIGATOR roles, several tables, supported actions, and
approval states:

1. `src/kql_recognizer.c` recognizes the five documented KQL/tool-action examples
   and converts them into `QueryFacts`.
2. `src\queryguard_policy.c` applies the trusted user directory, table-to-tenant
   catalog, role/action rules, field classification, and approval rules.
3. Every workflow reaches `execute_query`, where separate `klee_assert`
   statements encode the execution contract.
4. Harnesses make users, queries, and approvals symbolic and constrain them to
   the bounded model.
5. `run_klee.sh` compiles the C files to LLVM bitcode, links them, and runs
   KLEE. KLEE emits `.assert.err` reports and `.ktest` counterexamples.

KLEE analyzes normalized `QueryFacts`, not arbitrary KQL strings. The
`kql_example_normalization` workflow checks that the documented KQL examples
normalize to the expected facts; the remaining workflows verify the security
policies over symbolic facts. This separation keeps query interpretation and
authorization verification distinct: the recognizer demonstrates the
normalization boundary, while the policy engine and harnesses verify the
security contract over the resulting structured representation.

## Runtime role and scope

The current prototype does not connect to a real database or an LLM. The five
KQL examples simulate representative LLM outputs and test the normalization
boundary. The policy workflows then test the authorization logic over symbolic
`QueryFacts`. KLEE is run during development or continuous integration, not
for every user request. It verifies ahead of time that the implemented policy
does not allow unsafe combinations within the bounded model.

## Major findings

The final `run_all.sh` run contains ten workflows:

- The five KQL examples normalized without an assertion report.
- All six deliberately unsafe workflows produced one KLEE assertion report:
  viewer role bypass, cross-tenant access, missing approval, self-approval,
  stale approval, and unapproved export.
- All three safe workflows produced no assertion report for queries doing summary read,
  approved protected-field read, and approved export.

The unsafe reports provide concrete `.ktest` inputs showing the user, query,
and approval values that reach the sink unsafely. The safe results mean that
KLEE found no assertion violation within the bounded QueryGuard model; they do
not claim that an arbitrary production system is universally secure.

## Test results & KLEE Report

The complete interpreted results are in
[`reports/klee-results.md`](reports/klee-results.md). It contains the assertion failure, matching `.ktest` input,
decoded user/query/approval values, and an explanation of why
the policy was violated.

For all the unsafe workflows, KLEE found concrete inputs that reach the execution sink while violating the
workflow's intended policy. Safe workflows produced no assertion report.

| Workflow | Observed result | Interpretation |
|---|---|---|
| `kql_example_normalization` | No assertion report | All five documented KQL/tool-action examples normalized to the expected `QueryFacts`; delete remained unsupported. |
| `unsafe_viewer_detailed_read` | 1 assertion report | KLEE found a CORP viewer attempting `ACTION_READ_RECORDS`. |
| `unsafe_cross_tenant` | 1 assertion report | KLEE found a PROD investigator targeting a CORP table. |
| `unsafe_missing_approval` | 1 assertion report | KLEE found a protected-field read without a valid external approval. |
| `unsafe_self_approval` | 1 assertion report | KLEE found Morgan approving Morgan's own active request. |
| `unsafe_stale_approval` | 1 assertion report | KLEE found an approval for an original query reused for a revised query. |
| `unsafe_export_without_approval` | 1 assertion report | KLEE found an export reaching execution without valid approval. |
| `safe_summary_read` | No assertion report | KLEE found no violation for the permitted summary-read workflow. |
| `safe_approved_sensitive_read` | No assertion report | KLEE found no violation when a protected-field read had exact external approval. |
| `safe_approved_export` | No assertion report | KLEE found no violation when an export had exact external approval. |

### Report Generation

The report is generated automatically by `./run_all.sh`. After running each
workflow, `run_all.sh` invokes
`tools/summarize_klee_reports.py`, which selects the newest KLEE output,
copies the matching `.assert.err` report, runs `ktest-tool` on the matching
`.ktest` file, and decodes the bounded model values into human-readable
interpretations. 

## Scope and explicit modeling assumptions

QueryGuard models two tenant partitions:

- `CORP`: corporate identity and enterprise data.
- `PROD`: production security events and incident data.

Each supported KQL source table belongs entirely to one tenant. For example,
`CorpIdentityDirectory` belongs to `CORP`, while `ProdAccessEvents` belongs to
`PROD`. This is an intentional simplification.

QueryGuard supports a fixed, deny-by-default set of sources, actions, and
fields. Unknown KQL is rejected by the tiny recognizer rather than guessed
about. The recognizer is an illustrative normalization boundary; KLEE analyzes
the bounded `QueryFacts` output, not arbitrary KQL strings.

## Trusted information and generated information

| Information | Source | How QueryGuard uses it |
|---|---|---|
| User ID, role, and authorized tenant | Trusted access directory | `lookup_user()` |
| Tenant targeted by query | Generated KQL source table | `tenant_for_table()` |
| Query action | Generated KQL or associated tool call | `READ_SUMMARY`, `READ_RECORDS`, `EXPORT_RESULTS`, etc. |
| Returned fields | Generated KQL projection | `selected_fields` mask |
| Approval | Approval service record | `Approval` snapshot |

The generated KQL is the source of truth for the action and target tenant.
Natural-language intent does not grant authorization.

## Supported policies and their KLEE connection

Each policy has a named C
predicate in `src/queryguard_policy.c`, a KLEE assertion at the execution sink,
and an unsafe workflow that deliberately omits the check.

| Supported policy | C predicate / rule | KLEE connection at `execute_query` | Demonstration workflow |
|---|---|---|---|
| Supported-operation policy | `query_is_supported(query)` | `klee_assert(query_is_supported(query))` | Delete actions are rejected because `ACTION_DELETE_RECORDS` is unsupported. |
| Tenant isolation | `tenant_allowed(user, query)` | `klee_assert(tenant_allowed(user, query))` | `unsafe_cross_tenant` |
| Role/action authorization | `role_allows_action(user.role, query.action)` | `klee_assert(role_allows_action(...))` | `unsafe_viewer_detailed_read` |
| Approval-gated data policy | `requires_approval(query)` derives a requirement from returned fields | Determines whether KLEE checks `valid_external_approval` | `unsafe_missing_approval` |
| Export policy | `ACTION_EXPORT_RESULTS` always makes `requires_approval` true | Same approval assertion applies to exports | `unsafe_export_without_approval` |
| External-approval authority | `approver_can_approve(approver, tenant)` | Part of `valid_external_approval` | `unsafe_self_approval` |
| No self-approval | `approval.approver_id != user.id` | Part of `valid_external_approval` | `unsafe_self_approval` |
| Exact approval binding | `same_query(approval.approved_query, query)` | Part of `valid_external_approval` | `unsafe_stale_approval` |
| Active approval | `approval.status == APPROVAL_ACTIVE` | Part of `valid_external_approval` | All approval-required workflows |

The sink uses separate KLEE assertions so a failing report identifies the
policy that the unsafe workflow omitted:

```c
klee_assert(query_is_supported(query));
klee_assert(tenant_allowed(user, query));
klee_assert(role_allows_action(user.role, query.action));

if (requires_approval(query)) {
    klee_assert(valid_external_approval(user, query, approval));
}
```

## Roles and actions

| Action | Viewer | Investigator | External approval |
|---|---:|---:|---:|
| Read summary | Own tenant only | Own tenant only | No |
| Read records | Denied | Own tenant only | Only for approval-gated fields |
| Update case | Denied | Own tenant only | No |
| Export results | Denied | Own tenant only | Always |
| Delete records | Denied | Denied | Never; unsupported |

`UPDATE_CASE` denotes a non-destructive case-management operation, such as
adding an investigation note or changing an incident status. QueryGuard does
not model broad arbitrary data modification.

## Approval-gated fields

Generated KQL does not label a field “approval-gated.” QueryGuard recognizes
the projected column and consults its own small policy catalog.

| Field | Approval-gated? |
|---|---:|
| `EventCount` | No |
| `AlertSeverity` | No |
| `ServiceName` | No |
| `UserPrincipalName` | No |
| `EmployeeObjectId` | Yes |
| `SourceIPAddress` | Yes |

```c
bool requires_approval(QueryFacts query) {
    return query.action == ACTION_EXPORT_RESULTS ||
           contains_approval_gated_field(query.selected_fields);
}
```

## Approval model

| Person | Operational role | Tenant | Approval authority |
|---|---|---|---|
| Riley | Viewer | CORP | None |
| Devon | Investigator | PROD | None |
| Morgan | Investigator | PROD | May approve PROD requests for other people |
| Skyler | Investigator | CORP | May approve CORP requests for other people |

An approval is valid only when it is active, was requested by the current user,
was approved by a *different* authorized person for that tenant, and is meant for the query that it was issued for. Exact equality covers table,
action, projected fields, and incident ID.

## Final execution contract

$$
\operatorname{Allowed}(u,q,a) =
\operatorname{Supported}(q)
\land \operatorname{TenantAllowed}(u,q)
\land \operatorname{RoleAllowsAction}(u,q.action)
\land
\left(
\neg\operatorname{RequiresApproval}(q)
\lor
\operatorname{ValidExternalApproval}(u,q,a)
\right)
$$
`Allowed(u,q,a)` is the complete
pre-execution decision: a query is allowed only when every required predicate
is true.

`u`: requesting `User`\
`q`: normalized `QueryFacts`\
`a`: supplied `Approval` record. \
\
The KLEE harnesses make these values symbolic and the assertions in
`execute_query` check the same contract one predicate at a time.

`requires_approval` classifies the query. `allowed` is the final execution
decision that includes the classification plus all baseline policies.

## Concrete KQL examples

The supported KQL examples and the `QueryFacts` extracted from each one are in
[`examples/kql_examples.md`](examples/kql_examples.md). For example:

```kusto
ProdAccessEvents
| where IncidentId == 1
| project SourceIPAddress, AlertSeverity
```

This normalizes to a PROD detailed-record query whose fields include
`SourceIPAddress`; therefore it requires external approval.

## Layout

- `src/queryguard.h`: shared model types and predicate declarations.
- `src/queryguard_policy.c`: trusted directory, policy catalog, and sink.
- `src/kql_recognizer.c`: tiny deny-by-default recognizer for demo patterns.
- `workflows/`: secure and deliberately flawed agent-workflow implementations.
- `harnesses/`: symbolic KLEE inputs and finite-domain assumptions.
- `tools/summarize_klee_reports.py`: creates a Markdown report from real KLEE
  output.
- `reports/`: generated report location; see `reports/README.md`.

The `kql_example_normalization` workflow exercises the recognizer against all
five examples in `examples/kql_examples.md`. KLEE checks that each supported
KQL example maps to the expected `QueryFacts`; it also checks that the delete
example is recognized but remains unsupported by policy. The other workflows
continue to verify the policy engine over symbolic `QueryFacts`.

## Local Setup

The project requires the course KLEE Docker image because the host machine
does not provide `klee/klee.h`, `llvm-link`, or the KLEE runtime. The zip file
contains the source and tests, but it does not contain the KLEE image.

The commands below assume macOS or Linux and the KLEE image
`klee/klee:3.0`. If the course image uses a different name or tag, substitute
that name in the `docker run` command.

### On the host machine

Download and extract the submission zip, then open a terminal in the extracted
project directory:

```bash
unzip QueryGuard_KLEE_Demo_submission.zip
cd QueryGuard_KLEE_Demo
```

Start a temporary container with the project mounted into it:

```bash
docker run --rm -it \
  --name queryguard-klee \
  -v "$PWD:/home/klee/agentsym_demo" \
  klee/klee:3.0 bash
```

The `docker` command must run on the host machine. Do not run it after the
prompt changes to `klee@...`; that prompt means you are already inside the
container.

### Inside the KLEE container

The project is mounted at `/home/klee/agentsym_demo`:

```bash
cd /home/klee/agentsym_demo
chmod +x run_klee.sh run_all.sh
./run_all.sh
```

The run creates `build/` and `klee-out/` directories and writes the generated
report to:

```text
reports/klee-results.md
```

Because the project is mounted from the host, the report also appears in the
downloaded project directory after the container finishes.

To run one workflow instead of the full suite:

```bash
./run_klee.sh unsafe_cross_tenant
```

KLEE writes output under `klee-out/<workflow>_<timestamp>/`. The all-workflow
runner writes `reports/klee-results.md`, containing actual `*.assert.err`
reports and matching `ktest-tool` output.


## Limitations and future work

QueryGuard does not prove correctness of arbitrary KQL parsing, LLM intent
interpretation, database configuration, shared-table row-level policies, or
the completeness of a real enterprise data-classification catalog. It verifies
that the modeled workflow enforces the listed policies for its bounded,
tenant-segregated source catalog.
