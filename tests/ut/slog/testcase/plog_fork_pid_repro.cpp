/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * @file   plog_fork_pid_repro.cpp
 * @brief  plog fork PID 命名 bug 复现用例（独立编译，无需完整构建系统）
 *
 * 问题根因：
 *   父进程调用 PlogFileMgrInit() 时，在 PlogInitHostLogList() 内通过
 *   ToolGetPid() 获取父进程 PID，并将其格式化写入 list->aucFileHead
 *   （形如 "plog-<parent_pid>_"）。
 *   fork() 之后，子进程完整继承全局 g_plogFileList，ATFORK_CHILD 回调
 *   (PlogChildUnlock) 只做了 mutex 解锁，没有用子进程自己的 PID 重新
 *   初始化 aucFileHead，导致子进程生成的日志文件名仍带父进程 PID。
 *   在 run/ 目录下，多个子进程的日志会写入同一个（父进程 PID 命名的）
 *   文件，内容相互混叠。
 *
 * 编译和运行：
 *   g++ -std=c++11 -o plog_fork_pid_repro plog_fork_pid_repro.cpp && \
 *       ./plog_fork_pid_repro
 */

#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <unistd.h>

#include <fstream>
#include <string>
#include <vector>

// ── 与 plog_file_mgr.c 对齐的常量 ─────────────────────────────────────────
static const char PROC_HEAD[]       = "plog";
static const char LOG_FILE_SUFFIX[] = ".log";
static const int  MAX_NAME_HEAD_LEN = 64;
static const int  MAX_FILENAME_LEN  = 128;

// ── 精简版 PlogFileList（只保留命名相关字段）──────────────────────────────
struct PlogFileList {
    uint32_t pid;                             // 记录 PID
    char     aucFileHead[MAX_NAME_HEAD_LEN];  // "plog-<pid>_"
    char     currFileName[MAX_FILENAME_LEN];  // 最终文件名
};

// ── 全局状态，fork() 后子进程完整继承 ─────────────────────────────────────
static PlogFileList g_hostLogList; // 对应 g_plogFileList->hostLogList

// ── 对应 PlogInitHostLogFileHead() ────────────────────────────────────────
static void InitHostLogFileHead(PlogFileList *list, uint32_t pid)
{
    list->pid = pid;
    snprintf(list->aucFileHead, MAX_NAME_HEAD_LEN, "%s-%u_", PROC_HEAD, pid);
}

// ── 对应 PlogCreateNewFileName()（用时间戳拼文件名）─────────────────────
static void CreateNewFileName(PlogFileList *list)
{
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    struct tm tm_info;
    localtime_r(&tv.tv_sec, &tm_info);
    long ms = tv.tv_usec / 1000;

    char timeStr[32] = {};
    snprintf(timeStr, sizeof(timeStr), "%04d%02d%02d%02d%02d%02d%03ld",
             tm_info.tm_year + 1900, tm_info.tm_mon + 1, tm_info.tm_mday,
             tm_info.tm_hour, tm_info.tm_min, tm_info.tm_sec, ms);

    snprintf(list->currFileName, MAX_FILENAME_LEN, "%s%s%s",
             list->aucFileHead, timeStr, LOG_FILE_SUFFIX);
}

// ── 写一行日志到指定目录/文件名 ──────────────────────────────────────────
static void WriteLogLine(const std::string &dir, const std::string &fileName,
                         const std::string &msg)
{
    std::string path = dir + "/" + fileName;
    FILE *fp = fopen(path.c_str(), "a");
    if (fp) {
        fprintf(fp, "%s\n", msg.c_str());
        fclose(fp);
    }
}

// ── 检查字符串中是否含有某个 pid 的字符串表示 ────────────────────────────
static bool ContainsPid(const std::string &s, pid_t pid)
{
    return s.find(std::to_string(pid)) != std::string::npos;
}

// ── 对应修复后的 PlogReinitFileHeadsForChild() ────────────────────────────
// 子进程在 ATFORK_CHILD / fork callback 中调用此函数，用自己的 PID 重新
// 初始化 aucFileHead，从而生成带子进程 PID 的文件名。
static void ReinitFileHeadsForChild(PlogFileList *list)
{
    pid_t myPid = getpid();
    list->pid = (uint32_t)myPid;
    // 清空当前文件名缓存，确保下次写入时生成新文件
    memset(list->currFileName, 0, MAX_FILENAME_LEN);
    // 用子进程 PID 重新生成 aucFileHead（对应 PlogInitHostLogFileHead）
    snprintf(list->aucFileHead, MAX_NAME_HEAD_LEN, "%s-%u_", PROC_HEAD, (uint32_t)myPid);
}

// ─────────────────────────────────────────────────────────────────────────
int main()
{
    const std::string logDir = "/tmp/plog_fork_pid_test";
    mkdir(logDir.c_str(), 0755);

    // ── Step 1：模拟父进程 PlogFileMgrInit ───────────────────────────────
    pid_t parentPid = getpid();
    InitHostLogFileHead(&g_hostLogList, (uint32_t)parentPid);

    printf("[parent pid=%d] init: aucFileHead = \"%s\"\n",
           parentPid, g_hostLogList.aucFileHead);

    // 父进程写一条日志
    CreateNewFileName(&g_hostLogList);
    std::string parentFile = g_hostLogList.currFileName;
    WriteLogLine(logDir, parentFile, std::string("[parent pid=") +
                 std::to_string(parentPid) + "] log entry");
    printf("[parent pid=%d] wrote: %s\n", parentPid, parentFile.c_str());

    usleep(2000); // 确保时间戳毫秒不同

    // ── Step 2：fork ──────────────────────────────────────────────────────
    pid_t childPid = fork();
    assert(childPid >= 0 && "fork() failed");

    if (childPid == 0) {
        // ══ 子进程 ════════════════════════════════════════════════════════
        pid_t myPid = getpid();

        // 此处对应真实代码中 ATFORK_CHILD → PlogChildUnlock()
        // 真实代码里只做了 mutex 解锁，没有更新 aucFileHead
        // 因此 g_hostLogList 里 pid 和 aucFileHead 仍是父进程的

        bool bug = (g_hostLogList.pid == (uint32_t)parentPid) &&
                   ((uint32_t)myPid != (uint32_t)parentPid);

        printf("[child  pid=%d] inherited aucFileHead = \"%s\"\n",
               myPid, g_hostLogList.aucFileHead);
        printf("[child  pid=%d] stored pid=%u, my real pid=%d → %s\n",
               myPid, g_hostLogList.pid, myPid,
               bug ? "[BUG] aucFileHead contains PARENT pid, not child pid!"
                   : "[OK]  aucFileHead contains child pid");

        CreateNewFileName(&g_hostLogList);
        std::string childFile = g_hostLogList.currFileName;
        WriteLogLine(logDir, childFile,
                     std::string("[child pid=") + std::to_string(myPid) + "] log entry");

        printf("[child  pid=%d] wrote: %s\n", myPid, childFile.c_str());

        bool fileNameBug = ContainsPid(childFile, parentPid) &&
                           !ContainsPid(childFile, myPid);
        printf("[child  pid=%d] filename has parent pid (not child pid): %s\n",
               myPid, fileNameBug ? "YES → BUG!" : "NO → OK");

        // exit(1) = bug confirmed, exit(0) = bug not present / already fixed
        _exit(bug ? 1 : 0);
    }

    // ── 父进程等待子进程结束 ──────────────────────────────────────────────
    int wstatus = 0;
    waitpid(childPid, &wstatus, 0);
    int childRet = WEXITSTATUS(wstatus);

    // ── 列出所有写入的文件及内容，展示是否发生了文件名碰撞 ───────────────
    printf("\n[parent pid=%d] === ➀ BUG 复现：写入文件一览 ===\n", parentPid);
    {
        std::string cmd = "ls " + logDir + "/*.log 2>/dev/null";
        FILE *p = popen(cmd.c_str(), "r");
        if (p) {
            char line[512];
            while (fgets(line, sizeof(line), p)) {
                line[strcspn(line, "\n")] = '\0';
                printf("  file: %s\n", line);
                std::ifstream f(line);
                std::string ln;
                while (std::getline(f, ln)) {
                    printf("    >> %s\n", ln.c_str());
                }
            }
            pclose(p);
        }
    }

    printf("\n[RESULT] %s\n",
           childRet == 1
               ? "BUG REPRODUCED: 子进程的日志文件名仍包含父进程 PID\n"
                 "                run/ 目录下父子进程日志混写到同一文件"
               : "Bug not reproduced (unexpected)");

    // ── ➁ 演示修复后的效果：fork 时先调用 ReinitFileHeadsForChild ─────────
    system(("rm -f " + logDir + "/*.log").c_str());
    printf("\n[parent pid=%d] === ➁ 修复后对比 ===\n", parentPid);

    usleep(2000);
    CreateNewFileName(&g_hostLogList);
    WriteLogLine(logDir, g_hostLogList.currFileName,
                 std::string("[parent pid=") + std::to_string(parentPid) + "] log entry (fixed run)");
    printf("[parent pid=%d] wrote: %s\n", parentPid, g_hostLogList.currFileName);

    usleep(2000);
    pid_t childPid2 = fork();
    assert(childPid2 >= 0);
    if (childPid2 == 0) {
        pid_t myPid = getpid();
        // ★ 模拟修复：在 ATFORK_CHILD 回调里调用 PlogReinitFileHeadsForChild
        ReinitFileHeadsForChild(&g_hostLogList);

        bool fixed = (g_hostLogList.pid == (uint32_t)myPid);
        printf("[child2 pid=%d] after fix: aucFileHead = \"%s\" → %s\n",
               myPid, g_hostLogList.aucFileHead,
               fixed ? "[OK] contains child pid" : "[STILL BUG]");

        CreateNewFileName(&g_hostLogList);
        WriteLogLine(logDir, g_hostLogList.currFileName,
                     std::string("[child2 pid=") + std::to_string(myPid) + "] log entry (fixed run)");
        printf("[child2 pid=%d] wrote: %s\n", myPid, g_hostLogList.currFileName);

        _exit(fixed ? 0 : 1);
    }
    int wstatus2 = 0;
    waitpid(childPid2, &wstatus2, 0);

    printf("\n[parent pid=%d] === ➁ 修复后写入文件一览 ===\n", parentPid);
    {
        std::string cmd = "ls " + logDir + "/*.log 2>/dev/null";
        FILE *p = popen(cmd.c_str(), "r");
        if (p) {
            char line[512];
            while (fgets(line, sizeof(line), p)) {
                line[strcspn(line, "\n")] = '\0';
                printf("  file: %s\n", line);
                std::ifstream f(line);
                std::string ln;
                while (std::getline(f, ln)) {
                    printf("    >> %s\n", ln.c_str());
                }
            }
            pclose(p);
        }
    }
    printf("\n[RESULT] %s\n",
           WEXITSTATUS(wstatus2) == 0
               ? "FIXED: 子进程正确使用了自己的 PID 命名日志文件，父子进程日志互相隔离"
               : "Fix verification failed (unexpected)");

    // 清理
    system(("rm -rf " + logDir).c_str());

    // 0 = bug 成功复现 + 修复验证通过
    return (childRet == 1 && WEXITSTATUS(wstatus2) == 0) ? 0 : 1;
}
