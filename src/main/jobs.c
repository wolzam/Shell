#include <jobs.h>

job_t jobs[MAX_JOBS];

// gets first available job id for a new job
int get_new_jid() {

    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].jid == 0) {
            return i + 1;
        }
    }

    return -1;
}

// resets job so that the slot can be reused
void reset_job(int jid) {
    int idx = jid - 1;
    jobs[idx].pid = 0;
    jobs[idx].jid = 0;
    jobs[idx].state = UNDEF;
    jobs[idx].cmdline[0] = '\0';
}

// gets job id from input process id
int get_jid(int pid) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].pid == pid) {
            return jobs[i].jid;
        }
    }
    return -1;
}