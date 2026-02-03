/*
**************************************************************************************
*                      CopyRight (C) Hisilicon Co., Ltd.
*
*    Description:  source file
*
*        Version:  1.0
*        Created:  2017-03-17 15:26:18
*         Author:
*
*       Revision:  initial draft;
**************************************************************************************/

#include <string>
#include <iostream>
#include "llt_mockcpp.h"
#include "llt_AutoStarUT.h"

//#include "mmpa_win.h"
#include "mmpa_api.h"
#include "mmpa_win_stubtest.h"


#ifdef __cplusplus
#if    __cplusplus
extern "C"{
#endif /* __cpluscplus */
#endif /* __cpluscplus */

mmCond   cond;
mmMutexFC  mtxfc;
int socketFlag = 0;
mmSem_t stSem;

INT32 pollFlag = 0;
int pipeFlag = 0;
#define BUFFER 255
#define PERM S_IREAD | S_IWRITE
char g_tmpStr[BUFFER + 1] = "hello msg queue!";
mmKey_t g_key = 0x12121212;
mmThreadKey g_thread_log_key;

struct msgtype
{
	long mtype;
	char buffer[BUFFER + 1];
};

VOID* UTtest_callback(VOID * pstArg)
{
    printf("Create timer OK.\r\n");
    return NULL;
}

VOID *tlsTestThread1(VOID *p)
{
	int ret = 0;
	char *ptrResult = NULL;
	mmThreadKey keyTmp = 121212;
	char thread_log_filename[20];
	sprintf(thread_log_filename, "tlsTestThread%d.log", 1);

	mmTlsSet(keyTmp, thread_log_filename);
	ptrResult = (char*)mmTlsGet(keyTmp);

	mmTlsSet(g_thread_log_key, thread_log_filename);

	ptrResult = (char*)mmTlsGet(g_thread_log_key);
	if (ptrResult)
	{
		printf("thread1 result is %s\n", ptrResult);
	}
	return NULL;
}
VOID *tlsTestThread2(VOID *p)
{
	char thread_log_filename[20];
	char *ptrResult = NULL;
	sprintf(thread_log_filename, "tlsTestThread%d.log", 2);

	mmTlsSet(g_thread_log_key, thread_log_filename);

	ptrResult = (char*)mmTlsGet(g_thread_log_key);
	if (ptrResult)
	{
		printf("thread2 result is %s\n", ptrResult);
	}
	return NULL;
}
void pollDataCallback(pmmPollData pPolledData)
{
	char szBuf[1024] = { 0 };
	if (pPolledData == NULL || pPolledData->buf == NULL || pPolledData->bufRes <= 0)
	{
		printf("pPolledData is NULL\n");
		return;
	}

	switch (pPolledData->bufType)
	{
	case pollTypeIoctl:
		printf("pPolledData->bufType is %d\n", pPolledData->bufType);
		break;
	case pollTypeRead:
		printf("pPolledData->bufType is %d\n", pPolledData->bufType);
		break;
	case pollTypeRecv:
		printf("pPolledData->bufType is %d\n", pPolledData->bufType);
		break;
	}
}

VOID* msgqueue_server(VOID* p)
{
	struct msgtype msg;

	mmKey_t key;
	mmMsgid msgid;
	printf("error8=%d\n", GetLastError);

	if ((msgid = mmMsgCreate(g_key, PERM | M_MSG_CREAT)) == (mmMsgid)EN_ERROR)
	{
		fprintf(stderr, "Creat Message Error??%s\a\n", strerror(errno));
		return NULL;
	}
	msg.mtype = 1;
	strncpy(msg.buffer, g_tmpStr, BUFFER);
	printf("server:start mmMsgSnd\n");
	mmMsgSnd(msgid, &msg, sizeof(struct msgtype), M_MSG_NOWAIT);//?????????????msgsnd??????
	printf("erro99r=%d\n",GetLastError);
    mmSleep(2000);
	mmMsgClose(msgid);
	return NULL;
}
VOID* msgqueue_client(VOID* p)
{
	struct msgtype msg;
	mmKey_t key = g_key;
	mmMsgid msgid;

	if ((msgid = mmMsgOpen(g_key, PERM | M_MSG_CREAT)) == (mmMsgid)EN_ERROR)
	{
		fprintf(stderr, "Creat Message Error??%s\a\n", strerror(errno));
		return NULL;
	}
	msg.mtype = 0;
	mmMsgRcv(msgid, &msg, sizeof(struct msgtype), 0);
	printf("client:recv msg:%s\n", msg.buffer);
	mmMsgClose(msgid);
	return NULL;
}

VOID* poll_server_socket(VOID* p)
{
	mmSockHandle listenfd, connfd;
	struct sockaddr_in serv_add;
	mmSocklen_t stAddrLen = sizeof(serv_add);
	CHAR recvMsg[50] = { 0 };
	INT32 recvResult = 0;

	listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
	memset(&serv_add, '0', sizeof(serv_add));

	serv_add.sin_family = AF_INET;
	serv_add.sin_addr.s_addr = 0;
	serv_add.sin_port = htons(50000);

	//mmSemWait(&stSem);

	mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
	mmListen(listenfd, 5);
	//mmSemPost(&stSem);
	socketFlag = 1;
	while (true)
	{
		connfd = mmAccept(listenfd, (mmSockAddr*)NULL, NULL);
		if (connfd >= 0)
		{
			mmPollfd fds[10];
			memset(fds, 0, sizeof(fds));
			fds[0].handle = (mmPollHandle)connfd;
			fds[0].pollType = pollTypeRecv;

			mmPollData polledData;
			memset(&polledData, 0, sizeof(mmPollData));
			char buf[1024] = { 0 };
			polledData.buf = buf;
			polledData.bufLen = 1024;
			INT32 bResult = 0;
			mmCompletionHandle handleIOCP = mmCreateCompletionPort();
			while (true)
			{
				INT32 bResult = mmPoll(fds, 1, 50000, handleIOCP, &polledData, pollDataCallback);
				if (bResult < 0)
				{
					printf("mmPoll return,fd is closed!\n");
					break;
				}
			}

			mmCloseCompletionPort(handleIOCP);
			mmSleep(1000);
			mmCloseSocket(connfd);
			break;
		}
	}
	mmCloseSocket(listenfd);
	return NULL;
}

VOID* poll_client_socket(VOID* p)
{
	mmSockHandle sockfd;
	struct sockaddr_in serv_add;
	CHAR sendMsg[50] = { "hello.mmpa!" };
	INT32 sendResult = 0;
	mmInAddr inp;
	mmInetAton("127.0.0.1", &inp);

	memset(&serv_add, '0', sizeof(serv_add));
	serv_add.sin_family = AF_INET;
	serv_add.sin_addr.s_addr = (ULONG)inp;
	//mmInetAton("127.0.0.1",(mmInAddr)&serv_add.sin_addr);
	serv_add.sin_port = htons(50000);
	INT32 ret;
	sockfd = mmSocket(AF_INET, SOCK_STREAM, 0);
	while (true)
	{
		if (0 != socketFlag)
		{
			//mmSemWait(&stSem);
			INT32 ret = mmConnect(sockfd, (mmSockAddr*)&serv_add, sizeof(serv_add));//connect socket failed,errno is 10061
			//mmSemPost(&stSem);														  //		 ASSERT_EQ(EN_OK, ret);
			sendResult = mmSocketSend(sockfd, (VOID*)sendMsg, 50, 0);
			printf("The send msg length is %d.\r\n", sendResult);
			break;
		}
		mmSleep(1000);
	}
	mmSleep(1000);
	ret = mmCloseSocket(sockfd);
	//ASSERT_EQ(EN_OK, ret);
	return NULL;
}
VOID* server_socket(VOID* p)
{
    mmSockHandle listenfd, connfd;
    struct sockaddr_in serv_add;
    INT32 ret = EN_OK;
    struct sockaddr_in  ClientAddr;
    int AddrLen = sizeof(ClientAddr);
    char recvMsg[50] = {0};
    INT32 recvResult = 0;

    mmSocklen_t stAddrLen = sizeof(serv_add);
    listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(listenfd >= 0);
    memset(&serv_add,  0,  sizeof(serv_add));

    serv_add.sin_family = AF_INET;
    serv_add.sin_addr.s_addr =inet_addr("127.0.0.1");
    serv_add.sin_port = htons(30001);

    ret = mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_OK, ret);
    ret = mmListen(listenfd, 5);
    ASSERT_EQ(EN_OK, ret);
    socketFlag = 1;
    while (true)
    {
        connfd = mmAccept(listenfd, (mmSockAddr*)&ClientAddr,  &AddrLen);
        if (connfd >= 0)
        {
            mmSleep(2000);

            recvResult = mmSocketRecv(connfd, (VOID*)recvMsg, 50, 0);
            printf("The recv msg length is %d; the msg is %s\r\n", recvResult, recvMsg);
            mmSleep(1000);

            ret = mmCloseSocket(connfd);
            if (EN_OK != ret)
            {
                 printf("Close socket failed, errno is %d.\r\n", WSAGetLastError());
            }
            ASSERT_EQ(EN_OK, ret);
            break;
        }
    }
    ret = mmCloseSocket(listenfd);
    ASSERT_EQ(EN_OK, ret);
    return NULL;
}

VOID* client_socket(VOID* p)
{
    mmSockHandle sockfd;
    struct sockaddr_in serv_add;
    INT32 ret = EN_OK;
    char sendMsg[50] = {"hello.mmpa!"};
    INT32 sendResult = 0;

    memset(&serv_add,  0, sizeof(serv_add));
    sockfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(sockfd >= 0);

    serv_add.sin_family = AF_INET;
    serv_add.sin_addr.s_addr = inet_addr("127.0.0.1");
    serv_add.sin_port = htons(30001);
    while (true)
    {
        if (0 != socketFlag)
        {
             ret = mmConnect(sockfd, (mmSockAddr*)&serv_add, sizeof(serv_add));
             ASSERT_EQ(EN_OK, ret);
             sendResult = mmSocketSend(sockfd, (VOID*)sendMsg, 50, 0);
             printf("The send msg length is %d.\r\n", sendResult);
             break;
        }
        mmSleep(1000);
    }
    mmSleep(1000);
    ret = mmCloseSocket(sockfd);
    ASSERT_EQ(EN_OK, ret);
    return NULL;
}

/*[thread_func]*/
static void cleanup_handler(void *arg)
{
    printf("Cleanup handler of second thread./n");
    free(arg);
    mmCondUnLock(&mtxfc);
    return;
}

VOID* thread_func(VOID *arg)
{
    INT32 ret = EN_OK;

    ret = mmCondLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondWait(&cond, &mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret =  mmCondUnLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    return NULL;
}

VOID* thread_func_time(VOID *arg)
{
    INT32  ret  =  EN_OK;

    ret  =  mmCondLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondTimedWait(&cond, &mtxfc, 5000);
    ASSERT_EQ(EN_OK, ret);
    ret  =  mmCondUnLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    return NULL;
}
VOID* server_socket2(VOID* p)
{
	mmSockHandle listenfd, connfd;
	struct sockaddr_in serv_add;
	INT32 ret = EN_OK;
	struct sockaddr_in  ClientAddr;
	int AddrLen = sizeof(ClientAddr);
	char recvMsg[50] = { 0 };
	INT32 recvResult = 0;

	mmSocklen_t stAddrLen = sizeof(serv_add);
	listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
//	EXPECT_TRUE(listenfd >= 0);
	memset(&serv_add, 0, sizeof(serv_add));

	serv_add.sin_family = AF_INET;
	serv_add.sin_addr.s_addr = inet_addr("127.0.0.1");
	serv_add.sin_port = htons(30001);

	ret = mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
//	ASSERT_EQ(EN_OK, ret);
	ret = mmListen(listenfd, 5);
	//ASSERT_EQ(EN_OK, ret);
	socketFlag = 1;
	while (true)
	{
		connfd = mmAccept(listenfd, (mmSockAddr*)&ClientAddr, &AddrLen);
		if (connfd >= 0)
		{
			mmSleep(2000);
			recvResult = mmSocketRecv(connfd, (VOID*)recvMsg, 50, 0);
			printf("The recv msg length is %d;   the msg is %s\r\n", recvResult, recvMsg);

			mmSleep(1000);

			ret = mmCloseSocket(connfd);
			if (EN_OK != ret)
			{
				printf("Close socket failed, errno is %d.\r\n", WSAGetLastError());
			}
			ASSERT_EQ(EN_OK, ret);
			break;
		}
	}
	ret = mmCloseSocket(listenfd);
	ASSERT_EQ(EN_OK, ret);
	return NULL;
}

VOID* client_socket2(VOID* p)
{
	mmSockHandle sockfd;
	struct sockaddr_in serv_add;
	INT32 ret = EN_OK;

	char str0[10];
	char str1[15];
	strcpy(str0, "hello \n");
	strcpy(str1, "mmpa!nihao\n");
	mmIovSegment iov[2];
	iov[0].sendBuf = str0;
	iov[0].sendLen = strlen(str0);
	iov[1].sendBuf = str1;
	iov[1].sendLen = strlen(str1);
	memset(&serv_add, 0, sizeof(serv_add));
	sockfd = mmSocket(AF_INET, SOCK_STREAM, 0);
	EXPECT_TRUE(sockfd >= 0);

	serv_add.sin_family = AF_INET;
	serv_add.sin_addr.s_addr = inet_addr("127.0.0.1");
	serv_add.sin_port = htons(30001);
	while (true)
	{
		if (0 != socketFlag)
		{
			ret = mmConnect(sockfd, (mmSockAddr*)&serv_add, sizeof(serv_add));
			ASSERT_EQ(EN_OK, ret);

			ret = mmWritev(sockfd, iov, 2);
			break;
		}
		mmSleep(1000);
	}
	mmSleep(1000);
	ret = mmCloseSocket(sockfd);
	ASSERT_EQ(EN_OK, ret);
	return NULL;
}
#ifdef __cplusplus
#if __cplusplus
}
#endif /* __cpluscplus */
#endif /* __cpluscplus */
