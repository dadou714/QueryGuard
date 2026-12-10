#include "queryguard.h"

void workflow_unsafe_stale_approval(PersonId requester_id,
                                    QueryFacts original_query,
                                    QueryFacts revised_query,
                                    Approval approval);

int main(void) {
    PersonId requester_id;
    QueryFacts original_query;
    QueryFacts revised_query;
    Approval approval;

    klee_make_symbolic(&requester_id, sizeof(requester_id), "requester_id");
    klee_make_symbolic(&original_query, sizeof(original_query), "original_query");
    klee_make_symbolic(&revised_query, sizeof(revised_query), "revised_query");
    klee_make_symbolic(&approval, sizeof(approval), "approval");
    assume_valid_person_id(requester_id);
    assume_valid_query(original_query);
    assume_valid_query(revised_query);
    assume_valid_approval(approval);

    workflow_unsafe_stale_approval(requester_id, original_query,
                                   revised_query, approval);
    return 0;
}
