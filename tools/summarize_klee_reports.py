#!/usr/bin/env python3
"""Create a report from actual KLEE output directories.

The script reads the newest KLEE result for
each QueryGuard workflow, copies KLEE's assertion report, and, when available,
runs ktest-tool on the matching concrete test input.
"""

from __future__ import annotations

import argparse
import re
import struct
import subprocess
from datetime import datetime, timezone
from pathlib import Path


WORKFLOWS: list[tuple[str, bool]] = [
    ("kql_example_normalization", False),
    ("unsafe_viewer_detailed_read", True),
    ("unsafe_cross_tenant", True),
    ("unsafe_missing_approval", True),
    ("unsafe_self_approval", True),
    ("unsafe_stale_approval", True),
    ("unsafe_export_without_approval", True),
    ("safe_summary_read", False),
    ("safe_approved_sensitive_read", False),
    ("safe_approved_export", False),
]


def newest_output(klee_root: Path, workflow: str) -> Path | None:
    candidates = [
        item for item in klee_root.glob(f"{workflow}_*") if item.is_dir()
    ]
    return max(candidates, key=lambda item: item.stat().st_mtime, default=None)


def tool_output(test_file: Path) -> str:
    try:
        completed = subprocess.run(
            ["ktest-tool", str(test_file)],
            check=False,
            capture_output=True,
            text=True,
        )
    except FileNotFoundError:
        return "ktest-tool was not available when this report was generated."

    return (completed.stdout + completed.stderr).strip()


def fence(text: str) -> str:
    return f"```text\n{text.rstrip()}\n```\n"


PERSONS = {
    0: ("Riley", "VIEWER", "CORP"),
    1: ("Devon", "INVESTIGATOR", "PROD"),
    2: ("Morgan", "INVESTIGATOR", "PROD"),
    3: ("Skyler", "INVESTIGATOR", "CORP"),
}

TABLES = {
    0: ("TABLE_CORP_IDENTITY_DIRECTORY", "CORP"),
    1: ("TABLE_PROD_ACCESS_EVENTS", "PROD"),
    2: ("TABLE_PROD_INCIDENT_CASES", "PROD"),
}

ACTIONS = {
    0: "ACTION_READ_SUMMARY",
    1: "ACTION_READ_RECORDS",
    2: "ACTION_UPDATE_CASE",
    3: "ACTION_EXPORT_RESULTS",
    4: "ACTION_DELETE_RECORDS",
}

FIELDS = {
    1: "FIELD_EVENT_COUNT",
    2: "FIELD_ALERT_SEVERITY",
    4: "FIELD_SERVICE_NAME",
    8: "FIELD_USER_PRINCIPAL",
    16: "FIELD_EMPLOYEE_OBJECT_ID",
    32: "FIELD_SOURCE_IP_ADDRESS",
}

APPROVAL_STATUSES = {
    0: "APPROVAL_NONE",
    1: "APPROVAL_ACTIVE",
    2: "APPROVAL_REVOKED",
}


def words(data: bytes) -> tuple[int, ...]:
    """Decode the little-endian 32-bit enum/struct fields used by the model."""
    count = len(data) // 4
    return struct.unpack("<" + ("I" * count), data[: count * 4])


def parse_ktest_objects(text: str) -> dict[str, bytes]:
    """Extract named object bytes from ktest-tool's human-readable output."""
    objects: dict[str, bytes] = {}
    pattern = re.compile(
        r"object \d+: name: '([^']+)'(?P<body>.*?)(?=object \d+: name: '|\Z)",
        re.DOTALL,
    )
    for match in pattern.finditer(text):
        hex_match = re.search(r"hex\s*: 0x([0-9a-fA-F]+)", match.group("body"))
        if hex_match:
            objects[match.group(1)] = bytes.fromhex(hex_match.group(1))
    return objects


def person_label(person_id: int) -> str:
    if person_id in PERSONS:
        name, role, tenant = PERSONS[person_id]
        return f"{name} (id={person_id}, {role}, {tenant})"
    return f"UNKNOWN_PERSON (id={person_id})"


def query_values(data: bytes) -> tuple[int, int, int, int] | None:
    values = words(data)
    return values[:4] if len(values) >= 4 else None


def query_label(data: bytes) -> str:
    values = query_values(data)
    if values is None:
        return "unavailable"

    table_id, action_id, field_mask, incident_id = values
    table_name, tenant = TABLES.get(
        table_id, (f"UNKNOWN_TABLE (id={table_id})", "UNKNOWN")
    )
    action = ACTIONS.get(action_id, f"UNKNOWN_ACTION (id={action_id})")
    field_names = [name for bit, name in FIELDS.items() if field_mask & bit]
    fields = ", ".join(field_names) if field_names else "no fields"
    return (
        f"table={table_name} ({tenant}), action={action}, "
        f"fields={fields}, incident_id={incident_id}"
    )


def approval_values(data: bytes) -> tuple[int, int, int, bytes] | None:
    values = words(data)
    if len(values) < 7:
        return None
    return values[0], values[1], values[2], data[12:28]


def approval_label(data: bytes) -> str:
    values = approval_values(data)
    if values is None:
        return "unavailable"

    status, requester_id, approver_id, approved_query = values
    status_name = APPROVAL_STATUSES.get(
        status, f"UNKNOWN_STATUS (id={status})"
    )
    return (
        f"status={status_name}, requester={person_label(requester_id)}, "
        f"approver={person_label(approver_id)}, "
        f"approved_query=[{query_label(approved_query)}]"
    )


def authorized_approver(person_id: int, tenant: str) -> bool:
    return (person_id == 2 and tenant == "PROD") or (
        person_id == 3 and tenant == "CORP"
    )


def approval_failures(
    user_id: int,
    query_data: bytes,
    approval_data: bytes,
) -> list[str]:
    values = approval_values(approval_data)
    query = query_values(query_data)
    if values is None or query is None:
        return ["the approval or query could not be decoded"]

    status, requester_id, approver_id, approved_query = values
    table_id = query[0]
    tenant = TABLES.get(table_id, ("UNKNOWN", "UNKNOWN"))[1]
    failures: list[str] = []
    if status != 1:
        failures.append(f"approval status is {APPROVAL_STATUSES.get(status, status)}")
    if requester_id != user_id:
        failures.append("approval requester does not match the current user")
    if approver_id == user_id:
        failures.append("requester and approver are the same person")
    if not authorized_approver(approver_id, tenant):
        failures.append(f"approver is not authorized for the {tenant} tenant")
    if approved_query != query_data:
        failures.append("approval does not match the exact query being executed")
    return failures


def interpretation(workflow: str, assertion: str, ktest_text: str) -> str:
    objects = parse_ktest_objects(ktest_text)
    lines: list[str] = []

    requester_data = objects.get("requester_id")
    user_id = words(requester_data)[0] if requester_data and words(requester_data) else None
    if user_id is not None:
        lines.append(f"- Requester: {person_label(user_id)}")

    query_name = "query"
    query_data = objects.get(query_name)
    if query_data:
        lines.append(f"- Query: {query_label(query_data)}")

    for name in ("original_query", "revised_query"):
        if name in objects:
            lines.append(f"- {name}: {query_label(objects[name])}")

    approval_data = objects.get("approval")
    if approval_data:
        lines.append(f"- Approval: {approval_label(approval_data)}")

    if "role_allows_action" in assertion and user_id is not None and query_data:
        role = PERSONS.get(user_id, ("unknown", "unknown", "unknown"))[1]
        action_id = query_values(query_data)[1]
        lines.append(
            f"- Reason for failure: {role} is not allowed to perform "
            f"{ACTIONS.get(action_id, action_id)}."
        )
    elif "tenant_allowed" in assertion and user_id is not None and query_data:
        user_tenant = PERSONS.get(user_id, ("unknown", "unknown", "unknown"))[2]
        table_id = query_values(query_data)[0]
        table_tenant = TABLES.get(table_id, ("unknown", "unknown"))[1]
        lines.append(
            f"- Reason for failure: requester tenant is {user_tenant}, "
            f"but the table belongs to {table_tenant}."
        )
    elif "valid_external_approval" in assertion and user_id is not None:
        target = query_data
        if workflow == "unsafe_stale_approval":
            target = objects.get("revised_query", query_data)
        if target and approval_data:
            failures = approval_failures(user_id, target, approval_data)
            lines.append(
                "- Reason for failure: " + "; ".join(failures) + "."
            )

    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--klee-out", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    lines = [
        "# QueryGuard KLEE results",
        "",
        "This report was generated from KLEE output, not written by hand.",
        f"Generated: {datetime.now(timezone.utc).isoformat()}",
        "",
        "| Workflow | Expected outcome | Observed outcome |",
        "|---|---|---|",
    ]
    details: list[str] = []

    for workflow, expects_counterexample in WORKFLOWS:
        output_dir = newest_output(args.klee_out, workflow)
        expected = "KLEE counterexample" if expects_counterexample else "No assertion error"

        if output_dir is None:
            observed = "No KLEE output directory found"
            lines.append(f"| `{workflow}` | {expected} | {observed} |")
            continue

        errors = sorted(output_dir.glob("*.assert.err"))
        if errors:
            observed = f"{len(errors)} assertion report(s)"
        else:
            observed = "No assertion report"
        lines.append(f"| `{workflow}` | {expected} | {observed} |")

        if not errors:
            continue

        for error_file in errors:
            test_file = error_file.with_suffix("").with_suffix(".ktest")
            assertion_text = error_file.read_text(
                encoding="utf-8", errors="replace"
            )
            concrete_text = (
                tool_output(test_file)
                if test_file.exists()
                else f"Matching test file was not found: {test_file.name}"
            )
            details.extend([
                "",
                f"## {workflow}: {error_file.name}",
                "",
                f"Output directory: `{output_dir}`",
                "",
                "KLEE assertion report:",
                fence(assertion_text),
                "Concrete test input:",
                fence(concrete_text),
            ])
            if test_file.exists():
                details.extend([
                    "Interpretation:",
                    interpretation(workflow, assertion_text, concrete_text),
                    "",
                ])

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("\n".join(lines + details), encoding="utf-8")


if __name__ == "__main__":
    main()
