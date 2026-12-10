#include "queryguard.h"

void workflow_kql_example_normalization(int example_id);

int main(void) {
    int example_id;

    klee_make_symbolic(&example_id, sizeof(example_id), "example_id");
    klee_assume(example_id >= 0 && example_id <= 4);

    workflow_kql_example_normalization(example_id);
    return 0;
}
