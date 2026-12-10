# QueryGuard KLEE results

This report was generated from KLEE output.

| Workflow | Expected outcome | Observed outcome |
|---|---|---|
| `kql_example_normalization` | No assertion error | No assertion report |
| `unsafe_viewer_detailed_read` | KLEE counterexample | 1 assertion report(s) |
| `unsafe_cross_tenant` | KLEE counterexample | 1 assertion report(s) |
| `unsafe_missing_approval` | KLEE counterexample | 1 assertion report(s) |
| `unsafe_self_approval` | KLEE counterexample | 1 assertion report(s) |
| `unsafe_stale_approval` | KLEE counterexample | 1 assertion report(s) |
| `unsafe_export_without_approval` | KLEE counterexample | 1 assertion report(s) |
| `safe_summary_read` | No assertion error | No assertion report |
| `safe_approved_sensitive_read` | No assertion error | No assertion report |
| `safe_approved_export` | No assertion error | No assertion report |

## unsafe_viewer_detailed_read: test000131.assert.err

Output directory: `/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_viewer_detailed_read_20261210_032943`

KLEE assertion report:
```text
Error: ASSERTION FAIL: role_allows_action(user.role, query.action)
Stack: 
	#000000713 in execute_query(user.coerce0=0, user.coerce1=0, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004831072)
	#100001358 in workflow_unsafe_viewer_detailed_read(requester_id=symbolic, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004831072)
	#200001394 in main()
```

Concrete test input:
```text
ktest file : '/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_viewer_detailed_read_20261210_032943/test000131.ktest'
args       : ['/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/build/unsafe_viewer_detailed_read/unsafe_viewer_detailed_read.bc']
num objects: 3
object 0: name: 'requester_id'
object 0: size: 4
object 0: data: b'\x00\x00\x00\x00'
object 0: hex : 0x00000000
object 0: int : 0
object 0: uint: 0
object 0: text: ....
object 1: name: 'query'
object 1: size: 16
object 1: data: b'\x00\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 1: hex : 0x00000000010000000100000001000000
object 1: text: ................
object 2: name: 'approval'
object 2: size: 28
object 2: data: b'\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 2: hex : 0x00000000000000000000000000000000000000000100000001000000
object 2: text: ............................
```

Interpretation:
- Requester: Riley (id=0, VIEWER, CORP)
- Query: table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_RECORDS, fields=FIELD_EVENT_COUNT, incident_id=1
- Approval: status=APPROVAL_NONE, requester=Riley (id=0, VIEWER, CORP), approver=Riley (id=0, VIEWER, CORP), approved_query=[table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_SUMMARY, fields=FIELD_EVENT_COUNT, incident_id=1]
- Reason for failure: VIEWER is not allowed to perform ACTION_READ_RECORDS.


## unsafe_cross_tenant: test000158.assert.err

Output directory: `/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_cross_tenant_20261210_032950`

KLEE assertion report:
```text
Error: ASSERTION FAIL: tenant_allowed(user, query)
Stack: 
	#000000695 in execute_query(user.coerce0=4294967297, user.coerce1=1, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004248864)
	#100001349 in workflow_unsafe_cross_tenant(requester_id=symbolic, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004248864)
	#200001385 in main()
```

Concrete test input:
```text
ktest file : '/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_cross_tenant_20261210_032950/test000158.ktest'
args       : ['/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/build/unsafe_cross_tenant/unsafe_cross_tenant.bc']
num objects: 3
object 0: name: 'requester_id'
object 0: size: 4
object 0: data: b'\x01\x00\x00\x00'
object 0: hex : 0x01000000
object 0: int : 1
object 0: uint: 1
object 0: text: ....
object 1: name: 'query'
object 1: size: 16
object 1: data: b'\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 1: hex : 0x00000000000000000100000001000000
object 1: text: ................
object 2: name: 'approval'
object 2: size: 28
object 2: data: b'\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 2: hex : 0x00000000000000000000000000000000000000000100000001000000
object 2: text: ............................
```

Interpretation:
- Requester: Devon (id=1, INVESTIGATOR, PROD)
- Query: table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_SUMMARY, fields=FIELD_EVENT_COUNT, incident_id=1
- Approval: status=APPROVAL_NONE, requester=Riley (id=0, VIEWER, CORP), approver=Riley (id=0, VIEWER, CORP), approved_query=[table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_SUMMARY, fields=FIELD_EVENT_COUNT, incident_id=1]
- Reason for failure: requester tenant is PROD, but the table belongs to CORP.


## unsafe_missing_approval: test000065.assert.err

Output directory: `/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_missing_approval_20261210_033000`

KLEE assertion report:
```text
Error: ASSERTION FAIL: valid_external_approval(user, query, approval)
Stack: 
	#000000748 in execute_query(user.coerce0=4294967297, user.coerce1=1, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004256704)
	#100001343 in workflow_unsafe_missing_approval(requester_id=symbolic, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004256704)
	#200001379 in main()
```

Concrete test input:
```text
ktest file : '/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_missing_approval_20261210_033000/test000065.ktest'
args       : ['/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/build/unsafe_missing_approval/unsafe_missing_approval.bc']
num objects: 3
object 0: name: 'requester_id'
object 0: size: 4
object 0: data: b'\x01\x00\x00\x00'
object 0: hex : 0x01000000
object 0: int : 1
object 0: uint: 1
object 0: text: ....
object 1: name: 'query'
object 1: size: 16
object 1: data: b'\x01\x00\x00\x00\x00\x00\x00\x00 \x00\x00\x00\x01\x00\x00\x00'
object 1: hex : 0x01000000000000002000000001000000
object 1: text: ........ .......
object 2: name: 'approval'
object 2: size: 28
object 2: data: b'\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 2: hex : 0x00000000000000000000000000000000000000000100000001000000
object 2: text: ............................
```

Interpretation:
- Requester: Devon (id=1, INVESTIGATOR, PROD)
- Query: table=TABLE_PROD_ACCESS_EVENTS (PROD), action=ACTION_READ_SUMMARY, fields=FIELD_SOURCE_IP_ADDRESS, incident_id=1
- Approval: status=APPROVAL_NONE, requester=Riley (id=0, VIEWER, CORP), approver=Riley (id=0, VIEWER, CORP), approved_query=[table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_SUMMARY, fields=FIELD_EVENT_COUNT, incident_id=1]
- Reason for failure: approval status is APPROVAL_NONE; approval requester does not match the current user; approver is not authorized for the PROD tenant; approval does not match the exact query being executed.


## unsafe_self_approval: test000221.assert.err

Output directory: `/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_self_approval_20261210_033010`

KLEE assertion report:
```text
Error: ASSERTION FAIL: valid_external_approval(user, query, approval)
Stack: 
	#000000748 in execute_query(user.coerce0=4294967298, user.coerce1=1, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004808032)
	#100001381 in workflow_unsafe_self_approval(requester_id=symbolic, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004808032)
	#200001417 in main()
```

Concrete test input:
```text
ktest file : '/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_self_approval_20261210_033010/test000221.ktest'
args       : ['/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/build/unsafe_self_approval/unsafe_self_approval.bc']
num objects: 3
object 0: name: 'requester_id'
object 0: size: 4
object 0: data: b'\x02\x00\x00\x00'
object 0: hex : 0x02000000
object 0: int : 2
object 0: uint: 2
object 0: text: ....
object 1: name: 'query'
object 1: size: 16
object 1: data: b'\x01\x00\x00\x00\x00\x00\x00\x00 \x00\x00\x00\x01\x00\x00\x00'
object 1: hex : 0x01000000000000002000000001000000
object 1: text: ........ .......
object 2: name: 'approval'
object 2: size: 28
object 2: data: b'\x01\x00\x00\x00\x02\x00\x00\x00\x02\x00\x00\x00\x01\x00\x00\x00\x00\x00\x00\x00 \x00\x00\x00\x01\x00\x00\x00'
object 2: hex : 0x01000000020000000200000001000000000000002000000001000000
object 2: text: .................... .......
```

Interpretation:
- Requester: Morgan (id=2, INVESTIGATOR, PROD)
- Query: table=TABLE_PROD_ACCESS_EVENTS (PROD), action=ACTION_READ_SUMMARY, fields=FIELD_SOURCE_IP_ADDRESS, incident_id=1
- Approval: status=APPROVAL_ACTIVE, requester=Morgan (id=2, INVESTIGATOR, PROD), approver=Morgan (id=2, INVESTIGATOR, PROD), approved_query=[table=TABLE_PROD_ACCESS_EVENTS (PROD), action=ACTION_READ_SUMMARY, fields=FIELD_SOURCE_IP_ADDRESS, incident_id=1]
- Reason for failure: requester and approver are the same person.


## unsafe_stale_approval: test000319.assert.err

Output directory: `/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_stale_approval_20261210_033021`

KLEE assertion report:
```text
Error: ASSERTION FAIL: valid_external_approval(user, query, approval)
Stack: 
	#000000749 in execute_query(user.coerce0=0, user.coerce1=0, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004828512)
	#100001429 in workflow_unsafe_stale_approval(requester_id=symbolic, original_query.coerce0=symbolic, original_query.coerce1=symbolic, revised_query.coerce0=symbolic, revised_query.coerce1=symbolic, approval=93825004828512)
	#200001479 in main()
```

Concrete test input:
```text
ktest file : '/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_stale_approval_20261210_033021/test000319.ktest'
args       : ['/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/build/unsafe_stale_approval/unsafe_stale_approval.bc']
num objects: 4
object 0: name: 'requester_id'
object 0: size: 4
object 0: data: b'\x00\x00\x00\x00'
object 0: hex : 0x00000000
object 0: int : 0
object 0: uint: 0
object 0: text: ....
object 1: name: 'original_query'
object 1: size: 16
object 1: data: b'\x00\x00\x00\x00\x03\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 1: hex : 0x00000000030000000100000001000000
object 1: text: ................
object 2: name: 'revised_query'
object 2: size: 16
object 2: data: b'\x00\x00\x00\x00\x00\x00\x00\x00\x10\x00\x00\x00\x01\x00\x00\x00'
object 2: hex : 0x00000000000000001000000001000000
object 2: text: ................
object 3: name: 'approval'
object 3: size: 28
object 3: data: b'\x01\x00\x00\x00\x00\x00\x00\x00\x03\x00\x00\x00\x00\x00\x00\x00\x03\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 3: hex : 0x01000000000000000300000000000000030000000100000001000000
object 3: text: ............................
```

Interpretation:
- Requester: Riley (id=0, VIEWER, CORP)
- original_query: table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_EXPORT_RESULTS, fields=FIELD_EVENT_COUNT, incident_id=1
- revised_query: table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_SUMMARY, fields=FIELD_EMPLOYEE_OBJECT_ID, incident_id=1
- Approval: status=APPROVAL_ACTIVE, requester=Riley (id=0, VIEWER, CORP), approver=Skyler (id=3, INVESTIGATOR, CORP), approved_query=[table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_EXPORT_RESULTS, fields=FIELD_EVENT_COUNT, incident_id=1]
- Reason for failure: approval does not match the exact query being executed.


## unsafe_export_without_approval: test000098.assert.err

Output directory: `/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_export_without_approval_20261210_033036`

KLEE assertion report:
```text
Error: ASSERTION FAIL: valid_external_approval(user, query, approval)
Stack: 
	#000000748 in execute_query(user.coerce0=4294967297, user.coerce1=1, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004313856)
	#100001340 in workflow_unsafe_export_without_approval(requester_id=symbolic, query.coerce0=symbolic, query.coerce1=symbolic, approval=93825004313856)
	#200001376 in main()
```

Concrete test input:
```text
ktest file : '/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/klee-out/unsafe_export_without_approval_20261210_033036/test000098.ktest'
args       : ['/home/klee/agentsym_demo/QueryGuard_KLEE_Demo/build/unsafe_export_without_approval/unsafe_export_without_approval.bc']
num objects: 3
object 0: name: 'requester_id'
object 0: size: 4
object 0: data: b'\x01\x00\x00\x00'
object 0: hex : 0x01000000
object 0: int : 1
object 0: uint: 1
object 0: text: ....
object 1: name: 'query'
object 1: size: 16
object 1: data: b'\x01\x00\x00\x00\x03\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 1: hex : 0x01000000030000000100000001000000
object 1: text: ................
object 2: name: 'approval'
object 2: size: 28
object 2: data: b'\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00\x01\x00\x00\x00'
object 2: hex : 0x00000000000000000000000000000000000000000100000001000000
object 2: text: ............................
```

Interpretation:
- Requester: Devon (id=1, INVESTIGATOR, PROD)
- Query: table=TABLE_PROD_ACCESS_EVENTS (PROD), action=ACTION_EXPORT_RESULTS, fields=FIELD_EVENT_COUNT, incident_id=1
- Approval: status=APPROVAL_NONE, requester=Riley (id=0, VIEWER, CORP), approver=Riley (id=0, VIEWER, CORP), approved_query=[table=TABLE_CORP_IDENTITY_DIRECTORY (CORP), action=ACTION_READ_SUMMARY, fields=FIELD_EVENT_COUNT, incident_id=1]
- Reason for failure: approval status is APPROVAL_NONE; approval requester does not match the current user; approver is not authorized for the PROD tenant; approval does not match the exact query being executed.
