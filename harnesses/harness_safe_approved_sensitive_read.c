#include "queryguard.h"

void workflow_safe_approved_sensitive_read(PersonId requester_id,
                                           QueryFacts query,
                                           Approval approval);

int main(void) {
    PersonId requester_id;
    QueryFacts query;
    Approval approval;

    klee_make_symbolic(&requester_id, sizeof(requester_id), "requester_id");
    klee_make_symbolic(&query, sizeof(query), "query");
    klee_make_symbolic(&approval, sizeof(approval), "approval");
    assume_valid_person_id(requester_id);
    assume_valid_query(query);
    assume_valid_approval(approval);

    workflow_safe_approved_sensitive_read(requester_id, query, approval);
    return 0;
}
