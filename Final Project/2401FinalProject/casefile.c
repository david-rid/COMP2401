// casefile.c
// implements helper functions for working with "evidence"
// and a shared CaseFile that all hunters use to store collected evidence.

#include <stdlib.h>
#include "defs.h"
#include "helpers.h"

// ------ BITMASK HELPER FUNCTIONS ------

// set evidence
// turn ON one bit in the mask
void evidence_set(EvidenceByte* mask, enum EvidenceType type) {
    if (!mask) { return; }
    // bitwise OR |= sets the bit corresponding to type
    *mask |= (EvidenceByte)type;
}

// clear evidence
// turn OFF one evidence bit in the mask
void evidence_clear(EvidenceByte* mask, enum EvidenceType type) {
    if (!mask) { return; }
    // ~type flips all bits so and-ing with it clears just that one bit
    *mask &= (EvidenceByte)(~type);
}

// check if a mask currently contains a specific evidence type
// returns true if the bit for "type" is set.
bool evidence_has(EvidenceByte mask, enum EvidenceType type) {
    // bitwise AND: if the bit is set, result is non-zero
    return (mask & (EvidenceByte)type) != 0;
}

// ------ CASEFILE FUNCTIONS ------

// initialize a CaseFile to "empty and unsolved"
void casefile_init(struct CaseFile* case_file) {
    if (!case_file) { return; }

    // no evidence collected yet, so mask = 0
    case_file->collected = 0;

    // at start we obviously dont know the ghost yet
    case_file->solved = false;

    //initialize the semaphore for mutual exclusion
    // 2nd arg (0) = shared between threads in the same process
    // 3rd arg = initial value of the semaphore (1 = unlocked)
    sem_init(&case_file->mutex, 0, 1);
}

/*
 * Add a single piece of evidence:
 *  - Update the bitmask
 *  - If we now have 3+ unique bits AND the mask matches a defined ghost type,
 *    mark the case file as solved.
 */
void casefile_add_evidence(struct CaseFile* case_file, enum EvidenceType type) {
    if (!case_file) { return; }

    // lock the CaseFile so hunters dont stomp over each other's writes
    sem_wait(&case_file->mutex);

    // store the old mask so we can detect whether the new evidence actually changed anything
    EvidenceByte before = case_file->collected;

    // turn on the bit corresponding to this evidence type
    evidence_set(&case_file->collected, type);

    // if the mask changed, it means this was a new type of evidence
    if (case_file->collected != before) {
        // check if this pattern matches one of the valid ghost types
        // evidence_is_valid_ghost checks if the mask exactly matches a ghost type
        // which implicitly requires 3 bits (since all ghost types have exactly 3)
        if (evidence_is_valid_ghost(case_file->collected)) {
            // we've successfully identified the ghost type
            case_file->solved = true;
        }
    }

    // release the lock so other threads can use the CaseFile
    sem_post(&case_file->mutex);
}