/**
 * fork_plog_demo.c
 *
 * Reproduces two bugs in the plog logging system when a process forks:
 *
 *  Bug 1 — wrong filename
 *    The child's log files are named  plog-<PARENT_PID>_*.log  instead of
 *    plog-<CHILD_PID>_*.log.  Root cause:  PlogFileMgrInit() bakes getpid()
 *    into PlogFileList.aucFileHead at startup.  After fork() the child
 *    inherits this struct.  PlogForkCallback() (triggered on the first
 *    DlogRecord call in the child via CheckPid()) only flushed / cleared
 *    the ping-pong buffers; it did NOT refresh aucFileHead.
 *
 *  Bug 2 — shared file
 *    Because parent and child share the same aucFileHead prefix, both
 *    processes compute identical log-file names and append to the same
 *    physical file in  run/plog/.
 *
 * Fix (implemented in plog_host_log.c / plog_file_mgr.c):
 *    PlogForkCallback() now calls PlogReinitFileList() which:
 *      - captures the child's getpid()
 *      - regenerates aucFileHead → "plog-<CHILD_PID>_"
 *      - resets currIndex / fileNum so the child starts fresh file rotation
 *
 * Expected output AFTER the fix
 *    run/plog/plog-<PARENT_PID>_*.log  → written ONLY by the parent
 *    run/plog/plog-<CHILD_PID>_*.log   → written ONLY by the child
 *
 * Expected output BEFORE the fix (to reproduce: comment out the
 *    PlogReinitFileList() call in PlogForkCallback and rebuild)
 *    run/plog/plog-<PARENT_PID>_*.log  → interleaved parent + child lines
 *    (no child-specific file is created)
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dirent.h>
#include <errno.h>

/* Public dlog API — triggers the full plog path when
 * ASCEND_PROCESS_LOG_PATH points to a local directory. */
#include "dlog_pub.h"
#include "log_types.h"

/* ─────────────────────── tunables ──────────────────────── */
#define DEMO_MODULE  RUNTIME   /* any module id from log_types.h */
#define LOG_COUNT    30        /* log lines written per process   */
/* ─────────────────────────────────────────────────────────── */

/* ────────────────── small helpers ──────────────────────── */

static void ensure_dir(const char *path)
{
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "mkdir -p '%s'", path);
    (void)system(cmd);
}

static void remove_dir(const char *path)
{
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", path);
    (void)system(cmd);
}

static void separator(const char *title)
{
    printf("\n══════════════════════════════════════════════════\n");
    printf("  %s\n", title);
    printf("══════════════════════════════════════════════════\n");
}

/* List *.log files in dir, store names in out[], return count */
static int list_log_files(const char *dir, char out[][512], int max)
{
    DIR *d = opendir(dir);
    if (!d) {
        printf("  (opendir '%s' failed: %s)\n", dir, strerror(errno));
        return 0;
    }
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && n < max) {
        if (e->d_name[0] == '.') continue;
        /* only .log files */
        const char *dot = strrchr(e->d_name, '.');
        if (!dot || strcmp(dot, ".log") != 0) continue;
        strncpy(out[n], e->d_name, 511);
        out[n][511] = '\0';
        printf("  %s\n", out[n]);
        n++;
    }
    closedir(d);
    return n;
}

/* Scan a log file; set *has_parent / *has_child if the respective
 * marker strings are found in at least one line. */
static void scan_file(const char *filepath,
                      const char *parent_marker, const char *child_marker,
                      int *has_parent, int *has_child)
{
    *has_parent = 0;
    *has_child  = 0;
    FILE *f = fopen(filepath, "r");
    if (!f) return;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, parent_marker)) *has_parent = 1;
        if (strstr(line, child_marker))  *has_child  = 1;
        if (*has_parent && *has_child) break;
    }
    fclose(f);
}

/* ──────────────────────────── main ─────────────────────── */

int main(void)
{
    /* ---- set up log output directory ---- */
    const char *cwd = getenv("PWD");
    if (!cwd) cwd = "/tmp";

    char log_root[512], run_plog_dir[512];
    snprintf(log_root,     sizeof(log_root),     "%s/plog_demo_output", cwd);
    snprintf(run_plog_dir, sizeof(run_plog_dir),  "%s/run/plog",        log_root);

    /* Clean start */
    remove_dir(log_root);
    ensure_dir(run_plog_dir);

    /* Route plog file output to our local directory */
    setenv("ASCEND_PROCESS_LOG_PATH", log_root, 1);

    /* ---- print banner ---- */
    separator("fork_plog_demo — PID-in-filename / shared-file bug");
    printf("  Log root   : %s\n", log_root);
    printf("  Parent PID : %d\n", (int)getpid());

    /* ---- set log level so DLOG_ERROR messages pass the filter ---- */
    dlog_setlevel(DEMO_MODULE, DLOG_ERROR, 0);

    /* ---- pre-fork: trigger plog initialisation ---- */
    /* This causes PlogFileMgrInit() to run and bake getpid() into
     * aucFileHead as "plog-<PARENT_PID>_".  CheckPid() will record the
     * parent PID as the baseline.                                        */
    DlogRecord(DEMO_MODULE, DLOG_ERROR,
               "[PARENT pid=%d] pre-fork init log — aucFileHead is now \"plog-%d_\"",
               (int)getpid(), (int)getpid());
    DlogFlush();

    /* ════════════════════════ fork ════════════════════════ */
    pid_t child_pid = fork();
    if (child_pid < 0) {
        perror("fork");
        return 1;
    }

    /* ════════ CHILD ════════════════════════════════════════ */
    if (child_pid == 0) {
        printf("  Child  PID : %d\n", (int)getpid());

        /* First DlogRecord call:
         *   CheckPid() detects pid mismatch → calls PlogForkCallback()
         *   → (with the fix) PlogReinitFileList() updates aucFileHead
         *     to "plog-<CHILD_PID>_", so the child gets its own file. */
        for (int i = 0; i < LOG_COUNT; i++) {
            DlogRecord(DEMO_MODULE, DLOG_ERROR,
                       "[CHILD  pid=%d] message #%02d", (int)getpid(), i);
        }
        DlogFlush();
        usleep(400000); /* 400 ms: allow flush thread to drain */
        _exit(0);

    /* ════════ PARENT ═══════════════════════════════════════ */
    } else {
        for (int i = 0; i < LOG_COUNT; i++) {
            DlogRecord(DEMO_MODULE, DLOG_ERROR,
                       "[PARENT pid=%d] post-fork message #%02d", (int)getpid(), i);
        }
        DlogFlush();

        /* Wait for child and let the final flush settle */
        waitpid(child_pid, NULL, 0);
        usleep(400000);

        /* ---- inspect results ---- */
        separator("Files in run/plog/");
        printf("  dir: %s\n\n", run_plog_dir);

        char names[32][512];
        int nfiles = list_log_files(run_plog_dir, names, 32);

        if (nfiles == 0) {
            printf("  (no .log files found — plog may not have flushed yet)\n");
        }

        /* markers embedded in every log line by DlogRecord */
        char parent_marker[64], child_marker[64];
        snprintf(parent_marker, sizeof(parent_marker), "[PARENT pid=%d]", (int)getpid());
        snprintf(child_marker,  sizeof(child_marker),  "[CHILD  pid=%d]", (int)child_pid);

        separator("Content attribution per file");
        int parent_file_ok = 0; /* parent's file has NO child lines  */
        int child_file_ok  = 0; /* child has its OWN file             */

        char parent_pid_s[32], child_pid_s[32];
        snprintf(parent_pid_s, sizeof(parent_pid_s), "-%d_", (int)getpid());
        snprintf(child_pid_s,  sizeof(child_pid_s),  "-%d_", (int)child_pid);

        for (int i = 0; i < nfiles; i++) {
            char filepath[1024];
            snprintf(filepath, sizeof(filepath), "%s/%s", run_plog_dir, names[i]);

            int hp = 0, hc = 0;
            scan_file(filepath, parent_marker, child_marker, &hp, &hc);

            printf("\n  %-60s\n", names[i]);
            printf("    [PARENT] lines : %s\n", hp ? "YES" : "no");
            printf("    [CHILD]  lines : %s\n", hc ? "YES" : "no");

            int is_parent_file = (strstr(names[i], parent_pid_s) != NULL);
            int is_child_file  = (strstr(names[i], child_pid_s)  != NULL);

            if (is_parent_file && hp && !hc) parent_file_ok = 1;
            if (is_child_file  && hc && !hp) child_file_ok  = 1;
        }

        /* ---- verdict ---- */
        separator("Verdict");
        printf("  Parent PID : %d\n", (int)getpid());
        printf("  Child  PID : %d\n", (int)child_pid);
        printf("\n");

        /* Determine overall result */
        int child_file_exists = 0;
        for (int i = 0; i < nfiles; i++) {
            if (strstr(names[i], child_pid_s)) { child_file_exists = 1; break; }
        }

        if (child_file_exists) {
            if (parent_file_ok && child_file_ok) {
                printf("  [PASS]  Fix is working correctly.\n");
                printf("          plog-%d_*.log  contains ONLY [PARENT] lines.\n", (int)getpid());
                printf("          plog-%d_*.log  contains ONLY [CHILD]  lines.\n", (int)child_pid);
            } else {
                printf("  [WARN]  Separate files exist but content attribution is mixed.\n");
                printf("          parent_file_ok=%d  child_file_ok=%d\n",
                       parent_file_ok, child_file_ok);
            }
        } else {
            printf("  [FAIL]  Bug is present: child wrote into the parent's file.\n");
            printf("          Only plog-%d_*.log was created (parent PID in name).\n", (int)getpid());
            printf("          plog_file_mgr.c aucFileHead was NOT refreshed after fork.\n");
            printf("\n  To apply the fix, ensure PlogForkCallback() calls\n");
            printf("  PlogReinitFileList() in plog_host_log.c and rebuild.\n");
        }
        printf("\n");
    }

    return 0;
}
