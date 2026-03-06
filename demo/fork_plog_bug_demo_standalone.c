/**
 * fork_plog_bug_demo_standalone.c
 *
 * 独立可运行的 demo，直接模拟 plog 核心逻辑，无需编译整个 slog 库。
 *
 * 编译运行：
 *   cc -o /tmp/fork_plog_demo fork_plog_bug_demo_standalone.c && /tmp/fork_plog_demo
 *
 * 或直接用 demo/run_standalone.sh 运行。
 *
 * ─── 模拟的核心数据结构 ─────────────────────────────────────────────────
 *
 *  PlogFileList {
 *      uint32_t pid;
 *      char aucFileHead[64];   // "plog-<PID>_"
 *      char aucFilePath[256];  // "<root>/run/plog"
 *      int  fileNum;
 *      int  currIndex;
 *  }
 *
 *  全局 g_plogFileList->hostLogList[3]  (debug / security / run)
 *
 * ─── Bug 复现 ────────────────────────────────────────────────────────────
 *
 *  Step A: PlogFileMgrInit()
 *      list->pid       = getpid();
 *      list->aucFileHead = "plog-<PARENT_PID>_"  ← 父进程 PID 写死进来
 *
 *  Step B: fork() → 子进程继承所有全局状态（CoW）
 *      子进程 getpid() = CHILD_PID  ≠ 父进程 pid
 *      但 aucFileHead 里仍是 PARENT_PID
 *
 *  Step C（修复前）: PlogForkCallback() 只清缓冲区
 *      子进程名字依然是 "plog-<PARENT_PID>_*.log"
 *      → Bug 1: 文件名带父进程 PID
 *      → Bug 2: 父子进程写同一个文件
 *
 *  Step C（修复后）: PlogForkCallback() → PlogReinitFileList()
 *      list->pid       = getpid();          // 子进程 PID
 *      list->aucFileHead = "plog-<CHILD_PID>_"
 *      list->currIndex = 0; list->fileNum = 0;
 *      → 子进程写独立的 "plog-<CHILD_PID>_*.log"
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

/* ══════════════════════════════════════════════════════════
 * 模拟 plog 内部结构体
 * ══════════════════════════════════════════════════════════ */
#define LOG_TYPE_NUM 3   /* DEBUG=0, SECURITY=1, RUN=2 */

typedef struct {
    uint32_t pid;
    char     aucFileHead[64];
    char     aucFilePath[256];
    int      fileNum;
    int      currIndex;
} PlogFileList;

typedef struct {
    char         rootPath[256];
    PlogFileList hostLogList[LOG_TYPE_NUM];
} PlogFileMgrInfo;

static PlogFileMgrInfo *g_plogFileList = NULL;

static const char *SORT_DIR[] = {"debug", "security", "run"};

/* ══════════════════════════════════════════════════════════
 * 模拟 PlogInitHostLogFileHead
 * ══════════════════════════════════════════════════════════ */
static void PlogInitHostLogFileHead(char *fileHead, size_t len, uint32_t pid)
{
    snprintf(fileHead, len, "plog-%u_", pid);
}

/* ══════════════════════════════════════════════════════════
 * 模拟 PlogFileMgrInit — 进程启动时调用一次
 * ══════════════════════════════════════════════════════════ */
static void PlogFileMgrInit(const char *rootPath)
{
    g_plogFileList = calloc(1, sizeof(PlogFileMgrInfo));
    snprintf(g_plogFileList->rootPath, sizeof(g_plogFileList->rootPath),
             "%s", rootPath);

    for (int i = 0; i < LOG_TYPE_NUM; i++) {
        PlogFileList *list = &g_plogFileList->hostLogList[i];
        list->pid       = (uint32_t)getpid();  /* ← 父进程 PID 写死进来 */
        list->fileNum   = 0;
        list->currIndex = 0;
        PlogInitHostLogFileHead(list->aucFileHead, sizeof(list->aucFileHead),
                                list->pid);
        snprintf(list->aucFilePath, sizeof(list->aucFilePath),
                 "%s/%s/plog", rootPath, SORT_DIR[i]);
    }
    printf("  [PlogFileMgrInit] pid=%u, aucFileHead=\"%s\"\n",
           (unsigned)getpid(),
           g_plogFileList->hostLogList[2].aucFileHead);  /* show RUN slot */
}

/* ══════════════════════════════════════════════════════════
 * 模拟 PlogReinitFileList — Fix: fork 后子进程调用
 * ══════════════════════════════════════════════════════════ */
static void PlogReinitFileList(void)
{
    if (!g_plogFileList) return;
    uint32_t newPid = (uint32_t)getpid();
    for (int i = 0; i < LOG_TYPE_NUM; i++) {
        PlogFileList *list = &g_plogFileList->hostLogList[i];
        list->pid       = newPid;
        list->fileNum   = 0;
        list->currIndex = 0;
        PlogInitHostLogFileHead(list->aucFileHead, sizeof(list->aucFileHead),
                                newPid);
    }
    printf("  [PlogReinitFileList] pid=%u, aucFileHead now=\"%s\"\n",
           (unsigned)getpid(),
           g_plogFileList->hostLogList[2].aucFileHead);
}

/* ══════════════════════════════════════════════════════════
 * 模拟 PlogForkCallback（由 CheckPid 在子进程第一次写日志时调用）
 * enable_fix=1: 调用 PlogReinitFileList（修复后行为）
 * enable_fix=0: 不调用（原始 bug 行为）
 * ══════════════════════════════════════════════════════════ */
static void PlogForkCallback(int enable_fix)
{
    /* 原有逻辑：清空 buffer（这里省略），重置 flush 线程 */
    /* ... */
    if (enable_fix) {
        PlogReinitFileList();   /* ← 新增的 fix */
    }
}

/* ══════════════════════════════════════════════════════════
 * 模拟 CheckPid — 每次写日志前调用
 * ══════════════════════════════════════════════════════════ */
static int g_recordedPid = 0;
static void CheckPid(int enable_fix)
{
    if (g_recordedPid != (int)getpid()) {
        PlogForkCallback(enable_fix);
        g_recordedPid = (int)getpid();
    }
}

/* ══════════════════════════════════════════════════════════
 * 模拟 WriteLog — 构造文件名并写一行
 *   plog-<PID>_<timestamp>.log  (只用 RUN slot)
 * ══════════════════════════════════════════════════════════ */
static void WriteLog(const char *msg, int enable_fix)
{
    CheckPid(enable_fix);

    if (!g_plogFileList) return;
    PlogFileList *slot = &g_plogFileList->hostLogList[2]; /* RUN */

    /* 构造目录 */
    mkdir(g_plogFileList->rootPath, 0755);
    char sortdir[320];
    snprintf(sortdir, sizeof(sortdir), "%s/run", g_plogFileList->rootPath);
    mkdir(sortdir, 0755);
    char plogdir[384];
    snprintf(plogdir, sizeof(plogdir), "%s/plog", sortdir);
    mkdir(plogdir, 0755);

    /* 构造文件名：<aucFileHead><timestamp_ms>.log */
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    char filename[512];
    snprintf(filename, sizeof(filename), "%s/%s%ld%03ld.log",
             plogdir,
             slot->aucFileHead,
             (long)ts.tv_sec,
             (long)(ts.tv_nsec / 1000000L));

    /* 只用一个旋转文件（简化） */
    /* 实际 plog 会做文件滚动；demo 直接 append 即可 */
    FILE *f = fopen(filename, "a");
    if (!f) {
        perror("fopen");
        return;
    }
    fprintf(f, "[pid=%d] %s\n", (int)getpid(), msg);
    fclose(f);
}

/* ══════════════════════════════════════════════════════════
 * helpers
 * ══════════════════════════════════════════════════════════ */
static void separator(const char *title)
{
    printf("\n══════════════════════════════════════════════════\n");
    printf("  %s\n", title);
    printf("══════════════════════════════════════════════════\n");
}

/* Scan file; *hp / *hc: found [PARENT] / [CHILD] marker */
static void scan_file(const char *path,
                      pid_t ppid, pid_t cpid,
                      int *hp, int *hc)
{
    *hp = 0; *hc = 0;
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[256];
    char pm[32], cm[32];
    snprintf(pm, sizeof(pm), "[pid=%d]", (int)ppid);
    snprintf(cm, sizeof(cm), "[pid=%d]", (int)cpid);
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, pm)) *hp = 1;
        if (strstr(line, cm)) *hc = 1;
    }
    fclose(f);
}

/* list *.log files in dir */
static int list_log_files(const char *dir,
                          char out[][512], int max)
{
    /* Use ls to keep portable; no opendir needed */
    char cmd[640];
    snprintf(cmd, sizeof(cmd),
             "ls '%s'/*.log 2>/dev/null | sed 's|.*/||'", dir);
    FILE *p = popen(cmd, "r");
    if (!p) return 0;
    int n = 0;
    while (n < max && fgets(out[n], 512, p)) {
        out[n][strcspn(out[n], "\n")] = '\0'; /* strip newline */
        if (out[n][0]) {
            printf("  %s\n", out[n]);
            n++;
        }
    }
    pclose(p);
    return n;
}

/* ══════════════════════════════════════════════════════════
 * run_scenario — one full fork scenario
 *   enable_fix=1 → PlogReinitFileList invoked in child (fixed)
 *   enable_fix=0 → original bug
 * ══════════════════════════════════════════════════════════ */
static void run_scenario(const char *root, int enable_fix)
{
    /* clean slate */
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s' && mkdir -p '%s'", root, root);
    system(cmd);

    /* init — simulates process startup */
    free(g_plogFileList);
    g_plogFileList = NULL;
    PlogFileMgrInit(root);
    g_recordedPid = (int)getpid();  /* CheckPid baseline */

    /* pre-fork write (parent) */
    WriteLog("PARENT: pre-fork message", enable_fix);

    pid_t parent_pid = getpid();
    pid_t child_pid  = fork();

    if (child_pid < 0) { perror("fork"); exit(1); }

    if (child_pid == 0) {
        /* ── CHILD ───────────────────────────────────────── */
        /* First write → CheckPid detects mismatch → PlogForkCallback */
        for (int i = 0; i < 10; i++) {
            char msg[64];
            snprintf(msg, sizeof(msg), "CHILD: message #%02d", i);
            WriteLog(msg, enable_fix);
        }
        _exit(0);

    } else {
        /* ── PARENT ──────────────────────────────────────── */
        for (int i = 0; i < 10; i++) {
            char msg[64];
            snprintf(msg, sizeof(msg), "PARENT: post-fork message #%02d", i);
            WriteLog(msg, enable_fix);
        }
        waitpid(child_pid, NULL, 0);

        /* ── inspect results ─────────────────────────────── */
        char plogdir[512];
        snprintf(plogdir, sizeof(plogdir), "%s/run/plog", root);

        separator("Files in run/plog/");
        printf("  dir: %s\n\n", plogdir);

        char names[32][512];
        int nfiles = list_log_files(plogdir, names, 32);

        separator("Content per file");
        char ppid_s[32], cpid_s[32];
        snprintf(ppid_s, sizeof(ppid_s), "-%d_", (int)parent_pid);
        snprintf(cpid_s, sizeof(cpid_s), "-%d_", (int)child_pid);

        int parent_file_ok = 0, child_file_ok = 0, mixed = 0;

        for (int i = 0; i < nfiles; i++) {
            char filepath[640];
            snprintf(filepath, sizeof(filepath), "%s/%s", plogdir, names[i]);
            int hp = 0, hc = 0;
            scan_file(filepath, parent_pid, child_pid, &hp, &hc);

            printf("\n  %-50s\n", names[i]);
            printf("    [PARENT pid=%d] lines: %s\n", (int)parent_pid,
                   hp ? "YES" : "no");
            printf("    [CHILD  pid=%d] lines: %s\n", (int)child_pid,
                   hc ? "YES" : "no");

            int is_parent = (strstr(names[i], ppid_s) != NULL);
            int is_child  = (strstr(names[i], cpid_s) != NULL);

            if (is_parent && hp && !hc) parent_file_ok = 1;
            if (is_child  && hc && !hp) child_file_ok  = 1;
            if (hp && hc)               mixed          = 1;
        }

        separator("Verdict");
        printf("  Parent PID : %d\n", (int)parent_pid);
        printf("  Child  PID : %d\n", (int)child_pid);
        printf("  Fix enabled: %s\n\n", enable_fix ? "YES" : "NO");

        int child_file_exists = 0;
        for (int i = 0; i < nfiles; i++)
            if (strstr(names[i], cpid_s)) { child_file_exists = 1; break; }

        if (!enable_fix) {
            /* expecting the bug */
            if (!child_file_exists && mixed) {
                printf("  [BUG CONFIRMED]  Child wrote into the parent's file.\n");
                printf("    - Only plog-%d_*.log was created.\n", (int)parent_pid);
                printf("    - It contains both [PARENT] and [CHILD] lines.\n");
            } else {
                printf("  [UNEXPECTED]  Could not reproduce bug (check timing/flush).\n");
            }
        } else {
            /* expecting the fix to work */
            if (child_file_exists && parent_file_ok && child_file_ok && !mixed) {
                printf("  [PASS]  Fix works correctly.\n");
                printf("    - plog-%d_*.log has ONLY [PARENT] lines.\n", (int)parent_pid);
                printf("    - plog-%d_*.log has ONLY [CHILD]  lines.\n", (int)child_pid);
            } else if (child_file_exists) {
                printf("  [PARTIAL]  Separate files exist but attribution may be mixed.\n");
                printf("    parent_file_ok=%d  child_file_ok=%d  mixed=%d\n",
                       parent_file_ok, child_file_ok, mixed);
            } else {
                printf("  [FAIL]  Child's file not found — fix may not have applied.\n");
            }
        }
    }
}

/* ══════════════════════════════════════════════════════════
 *  main
 * ══════════════════════════════════════════════════════════ */
int main(void)
{
    char root_bug[256], root_fix[256];
    const char *tmp = getenv("TMPDIR");
    if (!tmp) tmp = "/tmp";
    snprintf(root_bug, sizeof(root_bug), "%s/plog_demo_BUG", tmp);
    snprintf(root_fix, sizeof(root_fix), "%s/plog_demo_FIX", tmp);

    /* ── Scenario 1: reproduce the bug ──────────────────── */
    printf("\n");
    separator("Scenario 1 — BUG (PlogForkCallback does NOT call PlogReinitFileList)");
    run_scenario(root_bug, /*enable_fix=*/0);

    /* ── Scenario 2: verify the fix ─────────────────────── */
    printf("\n\n");
    separator("Scenario 2 — FIX (PlogForkCallback calls PlogReinitFileList)");
    run_scenario(root_fix, /*enable_fix=*/1);

    printf("\n\nDone.\n");
    return 0;
}
