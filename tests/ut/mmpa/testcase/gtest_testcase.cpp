// Demo.cpp : Defines the entry point for the console application.
//
#include <string>
#include <iostream>
#include "llt_mockcpp.h"
#include "llt_AutoStarUT.h"
//#include "mmpa_win.h"
#include "mmpa_api.h"
#include "mmpa_win_stubtest.h"

#define wszDrive "\\\\.\\PhysicalDrive1"
//#define wszDrive "/dev/sda"
//#define mmIoctlStruct unsigned long long
#define mmIoctlStruct DISK_GEOMETRY
#define MM_CMD_GET_DISKINFO IOCTL_DISK_GET_DRIVE_GEOMETRY
//#define MM_CMD_GET_DISKINFO BLKGETSIZE64
using namespace std;
//建议这样引用，避免下面用关键字时需要加前缀 testing::
using namespace testing;

//说明：经过改造后的gtest+，测试套和测试用例名字不允许为空或者中文
//      请避免用和gtest相同的关键字，避免不必要的麻烦
//      gtest提供 EXPECT 和 ASSERT 两套,具体含义可以看胶片，两套宏都是一一对应的，下面以EXPECT为例

//1、比对布尔类型 EXPECT_TRUE　EXPECT_FALSE/ASSERT_TRUE
//2、比较整形 EXPECT_EQ EXPECT_NE
//3、比较字符串 EXPECT_STREQ
//4、设置失败输出信息 ADD_FAILURE
//5、设置成功和失败 SUCCEED FAIL
//6、自定义格式 EXPECT_PRED_FORMAT3
//7、期望带入参数返回TRUE EXPECT_PRED1
//8、浮点型比较 EXPECT_FLOAT_EQ EXPECT_PRED_FORMAT2 ASSERT_PRED_FORMAT2
//9、类型检查 StaticAssertTypeEq
//10、设置3种测试级别事件
//11、获取测试用例名字 est_case_name()
//12、比较异常 EXPECT_THROW
//13、结构体类型比较ASSERT_SAME_DATA ASSERT_SAME_MEMORY
//14、DISABLED的使用
//15、参数化测试demo
//16、提供自定义类型的比较方法

class Utest_mmpa_win : public Test
{
protected:
    static void SetUpTestCase()
    {
        //cout << "TestSuite测试套事件：在第一个testcase之前执行" << endl;
    }
    static void TearDownTestCase()
    {
        //cout << "TestSuite测试套事件：在最后一个testcase之后执行" << endl;
    }

    //如果想在相同的测试套中设置两种事件，那么可以写在一起，运行就看到效果了
    virtual void SetUp()
    {
        //cout << "TestSuite测试用例事件：在每个testcase之前执行" << endl;
    }
    virtual void TearDown()
    {
        GlobalMockObject::verify();
        GlobalMockObject::reset();
        //cout << "TestSuite测试用例事件：在每个testcase之后执行" << endl;
    }
};


/******************
测试内容：
mmSockHandle mmSocket(INT32 sockFamily, INT32 type, INT32 protocol)
INT32 mmBind(mmSockHandle sockfd, mmSockAddr* addr, mmSocklen_t addrlen)
INT32 mmListen(mmSockHandle sockfd, INT32 backlog)
mmSockHandle mmAccept (mmSockHandle sockfd, mmSockAddr* addr, mmSocklen_t* addrlen)
INT32 mmConnect(mmSockHandle sockfd, mmSockAddr* addr, mmSocklen_t addrlen)
INT32 mmCloseSocket(mmSockHandle sockfd)

******************/
/*
测试函数：mmSocket入参不合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/


TEST_F(Utest_mmpa_win, Utest_mmSocket_01)
{
//  mmSockHandle listenfd, connfd,  sockfd;
    INT32 ret = EN_OK;

    mmThread stThreadHandleServer, stThreadHandleClient;
    mmUserBlock_t stFuncBlockServer, stFuncBlockClient;

    ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    stFuncBlockServer.procFunc = server_socket;
    stFuncBlockServer.pulArg = NULL;
    stFuncBlockClient.procFunc = client_socket;
    stFuncBlockClient.pulArg = NULL;

    ret = mmCreateTask(&stThreadHandleServer, &stFuncBlockServer);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCreateTask(&stThreadHandleClient, &stFuncBlockClient);
    ASSERT_EQ(EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleServer);
    ASSERT_EQ(EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleClient);
    ASSERT_EQ(EN_OK, ret);
    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_02)
{
//  mmSockHandle listenfd, connfd;
    mmSockHandle listenfd;
    struct sockaddr_in serv_add;
    mmSocklen_t stAddrLen = sizeof(serv_add);
    INT32  ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    MOCKER(socket)
                     .stubs()
                    .will(returnValue(INVALID_SOCKET_HANDLE));
    listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    ASSERT_EQ(INVALID_SOCKET_HANDLE, listenfd);
    GlobalMockObject::reset();

    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_03)
{
//  mmSockHandle listenfd, connfd;
    mmSockHandle listenfd;
    struct sockaddr_in serv_add;
    mmSocklen_t stAddrLen = sizeof(serv_add);
    INT32  ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(listenfd != INVALID_SOCKET_HANDLE);
    memset(&serv_add, 0, sizeof(serv_add));

    serv_add.sin_family = AF_INET;
    serv_add.sin_addr.s_addr = 0;
    serv_add.sin_port = htons(50000);

    ret = mmBind(INVALID_SOCKET_HANDLE, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    MOCKER(bind)
                     .stubs()
                     .will(returnValue(EN_ERROR));
    ret = mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    ret = mmCloseSocket(listenfd);
    ASSERT_EQ(EN_OK, ret);

    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_04)
{
//  mmSockHandle listenfd, connfd;
    mmSockHandle listenfd;
    struct sockaddr_in serv_add;
    mmSocklen_t stAddrLen = sizeof(serv_add);
    INT32  ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(listenfd != INVALID_SOCKET_HANDLE);
    memset(&serv_add, 0, sizeof(serv_add));

    serv_add.sin_family = AF_INET;
    serv_add.sin_addr.s_addr = 0;
    serv_add.sin_port = htons(50000);

    ret = mmBind(INVALID_SOCKET_HANDLE, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_OK, ret);

    ret = mmListen(INVALID_SOCKET_HANDLE, 5);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    MOCKER(listen)
          .stubs()
          .will(returnValue(EN_ERROR));
    ret = mmListen(listenfd, 5);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    ret = mmCloseSocket(listenfd);
    ASSERT_EQ(EN_OK, ret);

    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_05)
{
    mmSockHandle listenfd, connfd;
    struct sockaddr_in serv_add;
    mmSocklen_t stAddrLen = sizeof(serv_add);
    INT32  ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(listenfd != INVALID_SOCKET_HANDLE);
    memset(&serv_add, 0, sizeof(serv_add));

    serv_add.sin_family = AF_INET;
    serv_add.sin_addr.s_addr = 0;
    serv_add.sin_port = htons(50000);

    ret = mmBind(INVALID_SOCKET_HANDLE, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_OK, ret);

    ret = mmListen(INVALID_SOCKET_HANDLE, 5);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmListen(listenfd, 5);
    ASSERT_EQ(EN_OK, ret);

    connfd = mmAccept(INVALID_SOCKET_HANDLE, (mmSockAddr*)NULL, NULL);
    ASSERT_EQ(EN_INVALID_PARAM, connfd);

    MOCKER(accept)
          .stubs()
          .will(returnValue(EN_ERROR));
    connfd = mmAccept(listenfd, (mmSockAddr*)NULL, NULL);
    ASSERT_EQ(EN_ERROR, connfd);
    GlobalMockObject::reset();

    ret = mmCloseSocket(listenfd);
    ASSERT_EQ(EN_OK, ret);

    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_06)
{
    mmSockHandle listenfd, connfd;
    struct sockaddr_in serv_add;
    mmSocklen_t stAddrLen = sizeof(serv_add);
    INT32  ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    listenfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(listenfd != INVALID_SOCKET_HANDLE);
    memset(&serv_add, 0, sizeof(serv_add));

    serv_add.sin_family = AF_INET;
    serv_add.sin_addr.s_addr = 0;
    serv_add.sin_port = htons(50000);

    ret = mmBind(INVALID_SOCKET_HANDLE, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmBind(listenfd, (mmSockAddr*)&serv_add, stAddrLen);
    ASSERT_EQ(EN_OK, ret);

    ret = mmListen(INVALID_SOCKET_HANDLE, 5);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmListen(listenfd, 5);
    ASSERT_EQ(EN_OK, ret);

    connfd = mmAccept(INVALID_SOCKET_HANDLE, (mmSockAddr*)NULL, NULL);
    ASSERT_EQ(EN_INVALID_PARAM, connfd);

    ret = mmCloseSocket(INVALID_SOCKET_HANDLE);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    MOCKER(closesocket)
                    .stubs()
                    .will(returnValue(EN_ERROR));
    ret = mmCloseSocket(listenfd);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_07)
{
    mmSockHandle sockfd;
    struct sockaddr_in serv_add;
    memset(&serv_add,  0,  sizeof(serv_add));

    INT32  ret = mmSAStartup();
    ASSERT_EQ(EN_OK, ret);

    sockfd = mmSocket(AF_INET, SOCK_STREAM, 0);
    EXPECT_TRUE(sockfd != INVALID_SOCKET_HANDLE);

    serv_add.sin_family = AF_INET;
    serv_add.sin_port = htons(50000);

    ret = mmConnect(INVALID_SOCKET_HANDLE, (mmSockAddr*)&serv_add, sizeof(serv_add));
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    MOCKER(connect)
          .stubs()
          .will(returnValue(EN_ERROR));
    ret = mmConnect(sockfd, (mmSockAddr*)&serv_add, sizeof(serv_add));
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
    ret = mmCloseSocket(sockfd);
    ASSERT_EQ(EN_OK, ret);

    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmSocket_08)
{
    char msg[50] = {"hello.mmpa!"};
    INT32 result = 0;

    result =  mmSocketSend(-1, msg, 50, 0);
    ASSERT_EQ(EN_INVALID_PARAM, result);

    result =  mmSocketRecv(1, NULL, 50, 0);
    ASSERT_EQ(EN_INVALID_PARAM, result);

    MOCKER(send)
          .stubs()
          .will(returnValue(EN_ERROR));
    result =  mmSocketSend(1, msg, 50, 0);
    ASSERT_EQ(EN_ERROR, result);

    MOCKER(recv)
          .stubs()
          .will(returnValue(EN_ERROR));
    result =  mmSocketRecv(1, msg, 50, 0);
    ASSERT_EQ(EN_ERROR, result);

    GlobalMockObject::reset();

    MOCKER(recv)
          .stubs()
          .will(returnValue(0));
    result =  mmSocketRecv(1, msg, 50, 0);
    ASSERT_EQ(EN_ERROR, result);
    GlobalMockObject::reset();
}


/******************
测试内容：
VOID* mmDlopen(CHAR* fileName)
VOID* mmDlsym(VOID* handle, CHAR* fileName)
INT32 mmDlclose(VOID* handle)
******************/

/*
测试函数：mmDlopen入参不合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
int add(int a, int b)
{
    return (a + b);
}创建动态库libadd.so
*/

TEST_F(Utest_mmpa_win, Utest_mmDlopen_01)
{
    VOID* handle = NULL;
    VOID* funcPoint = NULL;
    CHAR* error =NULL;
    handle = mmDlopen((CHAR*)("D:\\guoyafeng\\add\\ADD\\Debug\\ADD.dll"),1);
    EXPECT_TRUE(NULL != handle);
    funcPoint = mmDlsym(handle, (CHAR*)("add"));
    EXPECT_TRUE(NULL != funcPoint);
    INT32 ret = mmDlclose(handle);
    ASSERT_EQ(EN_OK, ret);
    error = mmDlerror();
    EXPECT_TRUE(NULL == error);
}
/*
测试函数：mmDlopen入参不合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmDlopen_02)
{
    VOID* handle = NULL;
    VOID* funcPoint = NULL;
    handle = mmDlopen(NULL,1);
    EXPECT_TRUE(NULL != handle);
    funcPoint = mmDlsym(handle, (CHAR*)("add"));
    EXPECT_TRUE(NULL == funcPoint);
    INT32 ret = mmDlclose(handle);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmDlopen_03)
{
    VOID* handle = NULL;
    char* newPath = (char*)("D:\\guoyafeng\\add\\ADD\\Debug\\ADD.dll");
    VOID* expectValue = NULL;
    MOCKER(LoadLibrary)
          .stubs()
          .will(returnValue(expectValue));
    handle = mmDlopen(newPath,1);
    EXPECT_TRUE(NULL == handle);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmDlsym_01)
{
    VOID* handle;
    char* newPath = (char*)("D:\\guoyafeng\\add\\ADD\\Debug\\ADD.dll");
    VOID* expect_handle = NULL;
    MOCKER(GetProcAddress)
          .stubs()
          .will(returnValue(expect_handle));
    handle = mmDlopen(newPath,1);
    EXPECT_TRUE(NULL != handle);
    VOID* ret = mmDlsym(handle, (CHAR*)("add"));
    EXPECT_TRUE(ret == NULL);
    GlobalMockObject::reset();

    INT32 result = mmDlclose(handle);
    ASSERT_EQ(EN_OK, result);
}

TEST_F(Utest_mmpa_win, Utest_mmDlclose_01)
{
    VOID* handle;
    char* newPath = (char*)("D:\\guoyafeng\\add\\ADD\\Debug\\ADD.dll");

    MOCKER(FreeLibrary)
          .stubs()
          .will(returnValue(FALSE));
    handle = mmDlopen(newPath,1);
    EXPECT_TRUE(NULL != handle);
    INT32 ret = mmDlclose(handle);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

/*
测试函数：mmStatGet入参不合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmStatGet_01)
{
    mmStat_t buf;
    CHAR * path = (CHAR*)("D:\\guoyafeng\\test");
    CHAR * newPath = (CHAR*)("D:\\guoyafeng\\test");

    INT32 ret = mmMkdir(newPath, (mmMode_t)0755);
    ASSERT_EQ(EN_OK, ret);
    ret = mmStatGet(path, &buf);
    ASSERT_EQ(EN_OK, ret);
    BOOL  bRet = RemoveDirectory(newPath);
    EXPECT_TRUE(bRet != FALSE);
}

/*
测试函数：mmStatGet入参不合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmStatGet_02)
{
    INT32 ret = EN_OK;

    ret = mmMkdir(NULL, (mmMode_t) 0755);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmStatGet(NULL, NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmStatGet_03)
{
    CHAR * path = (CHAR*)("D:\\guoyafeng\\test");
    INT32 ret = mmStatGet(path, NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmStatGet_04)
{
    mmStat_t buf;
    char* path = (char*)("D:\\guoyafeng\\test");
    MOCKER(stat)
                     .stubs()
                      .will(returnValue(EN_ERROR));
    INT32 ret = mmStatGet(path,&buf);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmMkdir_01)
{
    CHAR newPath[256] =  "D:\\guoyafeng\\test";
    INT32 ret = mmMkdir(NULL, (mmMode_t)-2);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmMkdir_02)
{
    CHAR newPath[256] = "D:\\guoyafeng\\test";
    MOCKER(CreateDirectory)
          .stubs()
          .will(returnValue(FALSE));
    INT32 ret = mmMkdir(newPath,(mmMode_t) 0755);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmCreateAndSetTimer_01)
{
    mmTimer stTimerHandle;
    mmUserBlock_t stTimerBlock;

    stTimerBlock.procFunc = UTtest_callback;
    stTimerBlock.pulArg = NULL;

    INT32 ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 1000,1000);
    ASSERT_EQ(EN_OK, ret);
    mmSleep(2000);

    ret = mmDeleteTimer(stTimerHandle);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmCreateAndSetTimer_02)
{
    mmTimer stTimerHandle;

    mmUserBlock_t stTimerBlock;
    stTimerBlock.procFunc = UTtest_callback;
    stTimerBlock.pulArg = NULL;

    INT32 ret = mmCreateAndSetTimer(&stTimerHandle, NULL, 0,300);
    mmSleep(2000);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmCreateAndSetTimer_03)
 {
    mmUserBlock_t stTimerBlock;

    stTimerBlock.procFunc = UTtest_callback;
    stTimerBlock.pulArg = NULL;
    INT32 ret = mmCreateAndSetTimer(NULL, &stTimerBlock, 300,300);
    mmSleep(2000);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmCreateAndSetTimer_04)
{
    mmTimer stTimerHandle;
    mmUserBlock_t stTimerBlock;
    VOID *pstResult = NULL;

    stTimerBlock.procFunc = UTtest_callback;
    stTimerBlock.pulArg = NULL;

    MOCKER(CreateTimerQueue)
           .stubs()
           .will(returnValue(pstResult));
    INT32 ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 300,300);
    mmSleep(2000);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(CreateTimerQueueTimer)
           .stubs()
           .will(returnValue(FALSE));
    ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 300);
    mmSleep(2000);
    ASSERT_EQ(EN_ERROR, ret);

    MOCKER(DeleteTimerQueueTimer)
           .stubs()
           .will(returnValue(FALSE));
    ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 300);
    mmSleep(2000);
    ASSERT_EQ(EN_ERROR, ret);

    ret = mmDeleteTimer(stTimerHandle);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmCreateAndSetTimer_05)
{
    mmTimer stTimerHandle;
    mmUserBlock_t stTimerBlock;
    VOID *pstResult = NULL;

    stTimerBlock.procFunc = UTtest_callback;
    stTimerBlock.pulArg = NULL;

    MOCKER(CreateTimerQueueTimer)
           .stubs()
           .will(returnValue(FALSE));
    INT32 ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 300,300);
    mmSleep(2000);
    ASSERT_EQ(EN_ERROR, ret);

    MOCKER(DeleteTimerQueue)
           .stubs()
           .will(returnValue(FALSE));
    ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 300,300);
    ASSERT_EQ(EN_ERROR, ret);

    MOCKER(DeleteTimerQueueTimer)
                     .stubs()
                      .will(returnValue(TRUE));

    ret = mmDeleteTimer(stTimerHandle);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}
TEST_F(Utest_mmpa_win, Utest_mmDeleteTimer_01)
{
     mmTimer stTimerHandle;
     mmUserBlock_t stTimerBlock;
     INT32 ret = mmCreateAndSetTimer(&stTimerHandle, &stTimerBlock, 300,300);
    MOCKER(DeleteTimerQueue)
           .stubs()
           .will(returnValue(FALSE));
    ret = mmDeleteTimer(stTimerHandle);
    mmSleep(2000);
    ASSERT_EQ(EN_ERROR, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmCond_01)
{
    INT32 ret = EN_OK;
    mmThread stThreadHandleProducer;
    mmUserBlock_t stFuncBlockProducer;
    stFuncBlockProducer.procFunc = thread_func;
    stFuncBlockProducer.pulArg = NULL;

     ret = mmCondInit(&cond);
     ASSERT_EQ(EN_OK, ret);
     ret = mmCondLockInit(&mtxfc);
     ASSERT_EQ(EN_OK, ret);

     ret = mmCreateTask(&stThreadHandleProducer, &stFuncBlockProducer);
     ASSERT_EQ(EN_OK, ret);
     ret = mmSleep(1000);
     ASSERT_EQ(EN_OK, ret);
     ret = mmCondLock(&mtxfc);
     ASSERT_EQ(EN_OK, ret);
     ret = mmCondNotify(&cond);
     ASSERT_EQ(EN_OK, ret);
     ret = mmCondUnLock(&mtxfc);
     ASSERT_EQ(EN_OK, ret);
     ret = mmSleep(1000);
     ASSERT_EQ(EN_OK, ret);

    printf("thread1 wanna end the cancel thread2.\n");
    ret = mmJoinTask(&stThreadHandleProducer);
    ASSERT_EQ(EN_OK, ret);
    printf("All done--exiting\n");
    ret = mmCondLockDestroy(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondDestroy(&cond);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmCond_02)
{
    INT32 ret = EN_OK;
    mmThread stThreadHandleProducer1, stThreadHandleProducer2;
    mmUserBlock_t stFuncBlockProducer1, stFuncBlockProducer2;
    stFuncBlockProducer1.procFunc = thread_func;
    stFuncBlockProducer2.procFunc = thread_func_time;
    stFuncBlockProducer1.pulArg = NULL;
    stFuncBlockProducer2.pulArg = NULL;

    ret = mmCondInit(&cond);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondLockInit(&mtxfc);
    ASSERT_EQ(EN_OK, ret);

    ret = mmCreateTask(&stThreadHandleProducer1, &stFuncBlockProducer1);
    ASSERT_EQ(EN_OK, ret);
    ret =mmCreateTask(&stThreadHandleProducer2, &stFuncBlockProducer2);
    ASSERT_EQ(EN_OK, ret);

    ret = mmSleep(1000);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondNotifyAll(&cond);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondUnLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmSleep(1000);
    ASSERT_EQ(EN_OK, ret);

    printf("thread1 wanna end the cancel thread2.\n");
    ret = mmJoinTask(&stThreadHandleProducer1);
    ASSERT_EQ(EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleProducer2);
    ASSERT_EQ(EN_OK, ret);
    printf("All done--exiting\n");
    ret = mmCondLockDestroy(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondDestroy(&cond);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win,  Utest_mmCondTimedWait_01)
{
    INT32  ret  =  EN_OK;
    ret = mmCondInit(&cond);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondLockInit(&mtxfc);
    ASSERT_EQ(EN_OK, ret);

    ret  =  mmCondLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);

    MOCKER(SleepConditionVariableCS)
        .stubs()
        .will(returnValue(FALSE));
    ret = mmCondTimedWait(&cond, &mtxfc, 5000);
    ASSERT_EQ(EN_ERROR, ret);

    ret  =  mmCondUnLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);

    ret = mmCondLockDestroy(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondDestroy(&cond);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win,  Utest_mmCondWait_01)
{
    INT32  ret  =  EN_OK;
    ret = mmCondInit(&cond);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondLockInit(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret  =  mmCondLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);

    MOCKER(SleepConditionVariableCS)
        .stubs()
        .will(returnValue(FALSE));
    ret = mmCondWait(&cond, &mtxfc);
    ASSERT_EQ(EN_ERROR, ret);

    ret  =  mmCondUnLock(&mtxfc);
    ASSERT_EQ(EN_OK, ret);

    ret = mmCondLockDestroy(&mtxfc);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondDestroy(&cond);
    ASSERT_EQ(EN_OK, ret);
}

/****************************alice increace alice ***************************************/

TEST_F(Utest_mmpa_win, Utest_mmCreateTask_01)
{
        mmThread stThreadHandle;
        mmUserBlock_t stFuncBlock;
        stFuncBlock.procFunc = UTtest_callback;
        stFuncBlock.pulArg = NULL;
        INT32 ret = mmCreateTask(&stThreadHandle, &stFuncBlock);
        ASSERT_EQ(EN_OK, ret);
        ret = mmGetPid();
        EXPECT_TRUE( ret >=  0 );
        ret = mmGetTid();
        EXPECT_TRUE( ret >= 0 );

        mmSystemTime_t st;
        ret = mmGetLocalTime(&st);
        ASSERT_EQ(EN_OK, ret);
        ret = mmJoinTask(&stThreadHandle);
       ASSERT_EQ(EN_OK, ret);
}


/*
测试函数：mmCreateTask && mmJoinTask 空指针同步测试
测试场景：入参为空指针，创建线程失败
测试结果：Failed
*/


TEST_F(Utest_mmpa_win, Utest_mmCreateTask_02)
{
    mmUserBlock_t stFuncBlock;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTask(NULL, &stFuncBlock);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmGetLocalTime(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmJoinTask(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}


/*
测试函数：mmCreateTask
测试场景：入参为空指针，创建线程失败
测试结果：Failed
*/

TEST_F(Utest_mmpa_win, Utest_mmCreateTask_04)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    MOCKER(CreateThread)
        .stubs()
        .will(returnValue(NULL));
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTask(&stThreadHandle, &stFuncBlock);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}



/*
测试函数：mmJoinTask
测试场景：入参为空指针，创建线程失败
测试结果：Failed
*/

TEST_F(Utest_mmpa_win, Utest_mmJoinTask_01)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTask(&stThreadHandle, &stFuncBlock);
    ASSERT_EQ(EN_OK, ret);
    MOCKER(WaitForSingleObject)
          .stubs()
          .will(returnValue(WAIT_FAILED));
    ret = mmJoinTask(&stThreadHandle);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

        MOCKER(WaitForSingleObject)
          .stubs()
          .will(returnValue(WAIT_ABANDONED));
    ret = mmJoinTask(&stThreadHandle);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(WaitForSingleObject)
          .stubs()
          .will(returnValue(WAIT_TIMEOUT));
    ret = mmJoinTask(&stThreadHandle);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}


/*
测试函数：mmJoinTask
测试场景：创建线程
测试结果：Success
*/

TEST_F(Utest_mmpa_win, Utest_mmJoinTask_02)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTask(&stThreadHandle, &stFuncBlock);
    ASSERT_EQ(EN_OK, ret);

    ret = mmJoinTask(&stThreadHandle);
    ASSERT_EQ(EN_OK, ret);
}

/*
测试函数：mmMutexInit &&  mmMutexLock &&  mmMutexUnLock &&  mmMutexDestroy入参为空指针
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmMutex_01)
{
//  mmMutex_t mutex;
    INT32 ret = mmMutexInit(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmMutexLock(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmMutexUnLock(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmMutexDestroy(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}



/*
测试函数：mmMutexInit &&  mmMutexLock &&  mmMutexUnLock &&  mmMutexDestroy
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmMutex_02)
{
    mmMutex_t mutex;
    INT32 ret = mmMutexInit(&mutex);
    ASSERT_EQ(EN_OK, ret);
    ret = mmMutexLock(&mutex);
    ASSERT_EQ(EN_OK, ret);
    ret = mmMutexUnLock(&mutex);
    ASSERT_EQ(EN_OK, ret);
    ret = mmMutexDestroy(&mutex);
    ASSERT_EQ(EN_OK, ret);
}

/*
测试函数：mmMutexInit &&  mmMutexLock &&  mmMutexUnLock &&  mmMutexDestroy返回错误打桩
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmMutex_03)
{
    mmMutex_t mutex;
    MOCKER(CreateMutex)
          .stubs()
          .will(returnValue(NULL));
    INT32 ret = mmMutexInit(&mutex);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(WaitForSingleObject)
        .stubs()
        .will(returnValue(WAIT_FAILED));
    ret = mmMutexLock(&mutex);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(WaitForSingleObject)
        .stubs()
        .will(returnValue(WAIT_ABANDONED));
    ret = mmMutexLock(&mutex);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(ReleaseMutex)
        .stubs()
        .will(returnValue(FALSE));
    ret = mmMutexUnLock(&mutex);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(CloseHandle)
          .stubs()
          .will(returnValue(FALSE));
    ret = mmMutexDestroy(&mutex);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}


/*
测试函数：mmCondLockInit &&  mmCondLock &&  mmCondUnLock &&  mmCondLockDestroy入参为空指针
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmCondLock_01)
{
//  mmMutexFC  cs;
    INT32 ret = mmCondLockInit(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondLock(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondUnLock(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondLockDestroy(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

/*
测试函数：mmCondLockInit &&  mmCondLock &&  mmCondUnLock &&  mmCondLockDestroy
测试场景：
测试结果：EN_OK
*/
TEST_F(Utest_mmpa_win, Utest_mmCondLock_02)
{
    mmMutexFC  cs;
    INT32 ret = mmCondLockInit(&cs);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondLock(&cs);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondUnLock(&cs);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCondLockDestroy(&cs);
    ASSERT_EQ(EN_OK, ret);
}

/*
测试函数：mmCondInit  && mmMutexLock &&  mmMutexUnLock &&  mmCondDestroy入参合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_ERROR
*/


TEST_F(Utest_mmpa_win, Utest_mmCondInit_01)
{
    INT32 ret = mmCondInit(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondTimedWait(NULL,NULL, 3000);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondNotify(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondWait(NULL,NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondNotifyAll(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmCondDestroy(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}


/*
测试函数：mmCondInit  && mmMutexLock &&  mmMutexUnLock &&  mmCondDestroy入参合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_OK
*/

TEST_F(Utest_mmpa_win, Utest_mmCond_03)
{
    mmCond cv;
    mmMutexFC cs;
    mmCondInit(&cv);
    INT32 ret = mmCondDestroy(&cv);
    ASSERT_EQ(EN_OK, ret);
}


TEST_F(Utest_mmpa_win, Utest_mmOpen_01)
{
    MOCKER((int (*)(const char*, int))_open)
          .stubs()
          .will(returnValue(EN_ERROR));
    INT32 fd = mmOpen("./hulalaquan.txt",   _O_RDWR);
    ASSERT_EQ(EN_ERROR, fd);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmOpen2_01)
{
    char myString[40];
    UINT32 length;

    INT32 fd = mmOpen2((CHAR*)("./test.txt"), O_CREAT | O_RDWR, 0);
    ASSERT_EQ(EN_INVALID_PARAM, fd);

    fd = mmOpen2(NULL, O_CREAT | O_RDWR, 0);
    ASSERT_EQ(EN_INVALID_PARAM, fd);

    fd = mmOpen2((CHAR*)("./test.txt"), 8, M_IREAD | M_IWRITE);
    ASSERT_EQ(EN_INVALID_PARAM, fd);

    fd = mmOpen2((CHAR*)("./test.txt"), O_CREAT | O_RDWR,  M_IREAD | M_IWRITE);
    EXPECT_TRUE(fd >= 0);

    INT32 ret = mmClose(fd);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmOpen2_02)
{
    MOCKER((int (*)(const char*, int, int))_open)
          .stubs()
          .will(returnValue(EN_ERROR));
    INT32 fd = mmOpen2((CHAR*)("./test.txt"), O_RDWR, M_IREAD | M_IWRITE);
    ASSERT_EQ(EN_ERROR, fd);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmWrite_01)
{
    char myString[40];
    UINT32 length;

    INT32 fd = mmOpen("./src/hulalaquan.txt",    _O_RDWR);
    strcpy(myString, "hello, mmpa!\n");
    length = strlen(myString);

    MOCKER(_write)
          .stubs()
          .will(returnValue(EN_ERROR));
    INT32  ret = mmWrite(fd, myString, length);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    ret = mmClose(fd);
    ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmClose_01)
{
    INT32 fd = mmOpen("./src/hulalaquan.txt",    _O_RDWR);

   MOCKER(_close)
          .stubs()
          .will(returnValue(EN_ERROR));
    INT32 ret = mmClose(fd);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmRead_01)
{
    char myString[40];
    UINT32 length;

    INT32 fd = mmOpen("./src/hulalaquan.txt",    _O_RDWR);
    strcpy(myString, "hello, mmpa!\n");
    length = strlen(myString);

    INT32 ret = mmRead(HANDLE_INVALID_VALUE, myString, length);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

   MOCKER(_read)
          .stubs()
          .will(returnValue(EN_ERROR));
    ret = mmRead(fd, myString, length);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    ret = mmClose(fd);
    ASSERT_EQ(EN_OK, ret);
}


TEST_F(Utest_mmpa_win, Utest_mmOpen_02)
{
    char myString[40];
    UINT32 length;
    INT32 fd = mmOpen((CHAR*)("./src/hulalaquan.txt"),  _O_RDWR);
    EXPECT_TRUE(fd >= 0);

    strcpy(myString, "hello, windows xxxx for mmpa!\n");
    length = strlen(myString);

    INT32 ret = mmWrite(HANDLE_INVALID_VALUE, myString, length);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmWrite(fd, myString, length);
    EXPECT_TRUE(ret > 0);

    ret = mmClose(fd);
    ASSERT_EQ(EN_OK, ret);

     fd = mmOpen((CHAR*)("./src/hulalaquan.txt"),  _O_RDWR);
    EXPECT_TRUE(fd >= 0);

    ret = mmRead(fd, myString, length);
    EXPECT_TRUE(ret > 0);

    ret = mmClose(fd);
    ASSERT_EQ(EN_OK, ret);

   ret = mmSleep(3000);
   ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmOpen_04)
{

    INT32 fd = mmOpen(NULL, (INT32)_O_RDWR);
    ASSERT_EQ(EN_INVALID_PARAM, fd);
    INT ret = mmClose(fd);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmOpen_05)
{
    INT32 fd = mmOpen((CHAR*)("./src/hulalaquan.txt"), 8);
    ASSERT_EQ(EN_INVALID_PARAM, fd);
    INT ret = mmClose(fd);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}


TEST_F(Utest_mmpa_win, Utest_WSACleanUp_01)
{
    MOCKER(WSACleanup)
          .stubs()
          .will(returnValue(EN_ERROR));
    INT32 ret = mmSACleanup();
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_WSAStartUp_01)
{
    MOCKER(WSAStartup)
          .stubs()
          .will(returnValue(EN_ERROR));
    INT32 ret = mmSAStartup();
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}


/*
测试函数：mmSemInit执行不成功
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmSemInit_01)
{
    mmSem_t sem;
    MOCKER(CreateSemaphore)
           .stubs()
           .will(returnValue(NULL));
    INT32 ret = mmSemInit(&sem,1);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(WaitForSingleObject)
           .stubs()
           .will(returnValue(WAIT_FAILED));
    ret = mmSemWait(&sem);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

     MOCKER(WaitForSingleObject)
           .stubs()
           .will(returnValue(WAIT_ABANDONED));
    ret = mmSemWait(&sem);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(ReleaseSemaphore)
           .stubs()
           .will(returnValue(FALSE));
    ret = mmSemPost(&sem);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();

    MOCKER(CloseHandle)
           .stubs()
           .will(returnValue(FALSE));
    ret = mmSemDestroy(&sem);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}


/*
测试函数：mmSemInit执行不成功
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/


TEST_F(Utest_mmpa_win, Utest_mmSemInit_02)
{
    mmSem_t sem;
   INT32 ret = mmSemInit(&sem,1);
   ASSERT_EQ(EN_OK, ret);
   printf ("alice debug +++++: %ld ", &sem);

    ret = mmSemWait(&sem);
    ASSERT_EQ(EN_OK, ret);  // HOW to use ?!

    ret = mmSemPost(&sem);
    ASSERT_EQ(EN_OK, ret);

    ret = mmSemDestroy(&sem);
    ASSERT_EQ(EN_OK, ret);
}

/*
测试函数：mmSemInit, mmSemWait, mmSemPost, mmSemDestroy入参不合法
测试场景：入参为空指针，创建线程失败
测试结果：EN_error
*/

TEST_F(Utest_mmpa_win, Utest_mmSemInit_03)
{
  INT32 ret = mmSemInit(NULL, 1);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmSemWait(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmSemPost(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmSemDestroy(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmSleep(0);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmGetProcessPrio_01)
{
    INT32 ret;
    INT32 processprio= 0;
    mmProcess pid;
    mmGetPidHandle(&pid);
    ret = mmGetPidHandle(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmGetProcessPrio(pid);
    EXPECT_TRUE( ret !=0);
    ret = mmSetProcessPrio(pid, processprio );
    ASSERT_EQ(EN_OK, ret);
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(-5, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmGetProcessPrio_02)
{
    mmProcess pid;
    mmGetPidHandle(&pid);
    MOCKER(GetPriorityClass)
        .stubs()
        .will(returnValue(MMPA_ZERO));
    INT32 ret = mmGetProcessPrio(pid);
    ASSERT_EQ(MMPA_PROCESS_ERROR, ret);
    MOCKER(SetPriorityClass)
        .stubs()
        .will(returnValue(MMPA_ZERO));
    ret = mmSetProcessPrio(pid,10);
    ASSERT_EQ(EN_ERROR, ret);

    MOCKER(GetPriorityClass)
        .stubs()
        .will(returnValue(REALTIME_PRIORITY_CLASS));
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(-20, ret);

    MOCKER(GetPriorityClass)
        .stubs()
        .will(returnValue(HIGH_PRIORITY_CLASS));
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(-20, ret);

    MOCKER(GetPriorityClass)
        .stubs()
        .will(returnValue(IDLE_PRIORITY_CLASS));
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(19, ret);

    MOCKER(GetPriorityClass)
        .stubs()
        .will(returnValue(33));
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(MMPA_PROCESS_ERROR, ret);

    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_win, Utest_mmSetProcessPrio_01)
{
    INT32 ret;
    mmProcess pid;
    mmGetPidHandle(&pid);
    ret = mmSetProcessPrio(pid, -21 );
    ASSERT_EQ(EN_OK, ret);
    ret = mmSetProcessPrio( pid,20 );
    ASSERT_EQ(EN_OK, ret);

    ret = mmSetProcessPrio(pid, 6);
    ASSERT_EQ(EN_OK, ret);
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(19, ret);

    ret = mmSetProcessPrio( pid,0);
    ASSERT_EQ(EN_OK, ret);
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(-5, ret);

    ret = mmSetProcessPrio(pid, -10 );
    ASSERT_EQ(EN_OK, ret);
    ret = mmGetProcessPrio(pid);
    ASSERT_EQ(-20, ret);
    ret = mmSetProcessPrio( NULL, -10 );
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmGetProcessPrio(NULL);
    ASSERT_EQ(MMPA_PROCESS_ERROR, ret);
}


TEST_F(Utest_mmpa_win, Utest_mmSetThreadPrio_01)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTaskWithAttr(&stThreadHandle, &stFuncBlock);
    ASSERT_EQ(EN_OK, ret);

    ret = mmGetThreadPrio(&stThreadHandle);
    EXPECT_TRUE( ret >= 0 );
    ret = mmGetThreadPrio(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmSetThreadPrio(&stThreadHandle, 30);
    ASSERT_EQ(EN_OK, ret);
    ret =mmGetThreadPrio(&stThreadHandle);
     ASSERT_EQ(1, ret);

    ret = mmSetThreadPrio(&stThreadHandle, 67);
     ASSERT_EQ(EN_OK, ret);
    ret =mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(99, ret);

    ret = mmSetThreadPrio(&stThreadHandle, 34);
    ASSERT_EQ(EN_OK, ret);
   ret =mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(33, ret);

    ret = mmSetThreadPrio(&stThreadHandle, 100);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmSetThreadPrio(&stThreadHandle, 0);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmSetThreadPrio(NULL,0);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmJoinTask(&stThreadHandle);
}

TEST_F(Utest_mmpa_win, Utest_mmSetThreadPrio_02)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTaskWithAttr(&stThreadHandle, &stFuncBlock);

    MOCKER(GetThreadPriority)
        .stubs()
        .will(returnValue(THREAD_PRIORITY_ERROR_RETURN));
    ret = mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(EN_ERROR, ret);

     MOCKER(GetThreadPriority)
        .stubs()
        .will(returnValue(THREAD_PRIORITY_TIME_CRITICAL));
    ret = mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(99, ret);

    MOCKER(GetThreadPriority)
        .stubs()
        .will(returnValue(THREAD_PRIORITY_HIGHEST));
    ret = mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(99, ret);

    MOCKER(GetThreadPriority)
        .stubs()
        .will(returnValue(THREAD_PRIORITY_LOWEST));
    ret = mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(1, ret);

    MOCKER(GetThreadPriority)
        .stubs()
        .will(returnValue(THREAD_PRIORITY_IDLE));
    ret = mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(1, ret);

    MOCKER(SetThreadPriority)
        .stubs()
        .will(returnValue(MMPA_ZERO));
    ret = mmSetThreadPrio(&stThreadHandle,30);
    ASSERT_EQ(EN_ERROR, ret);

    MOCKER(GetThreadPriority)
        .stubs()
        .will(returnValue(33));
    ret = mmGetThreadPrio(&stThreadHandle);
    ASSERT_EQ(EN_ERROR, ret);
    ret = mmJoinTask(&stThreadHandle);

}
TEST_F(Utest_mmpa_win, Utest_mmCreateTaskWithAttr_01)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    mmSched setpio;
    setpio.sched_priority=30;
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTaskWithAttr(NULL, &stFuncBlock);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    MOCKER(CreateThread)
        .stubs()
        .will(returnValue(NULL));
    ret = mmCreateTaskWithAttr(&stThreadHandle,&stFuncBlock);
    ASSERT_EQ(EN_ERROR, ret);
}

TEST_F(Stest_mmpa_win, Stest_mmRmdir_01)
{
    CHAR * newPath = (CHAR *)("./newpath");
    CHAR * newPath1 = (CHAR *)("./newpath/path1");
    CHAR * newPath2 = (CHAR *)("./newpath/path2");

    ret = mmMkdir(newPath, (mmMode_t)0555);
    ASSERT_EQ(EN_OK, ret);
    ret = mmMkdir(newPath1, (mmMode_t)0555);
    ASSERT_EQ(EN_OK, ret);
    ret = mmMkdir(newPath2, (mmMode_t)0555);
    ASSERT_EQ(EN_OK, ret);
    ret = mmAccess(newPath);
    ASSERT_EQ(EN_OK, ret);
    ret = mmRmdir(newPath);
    ASSERT_EQ(EN_OK, ret);
    ret = mmAccess(newPath)
    ASSERT_EQ(EN_ERROR, ret);
}
TEST_F(Stest_mmpa_win, Stest_mmCreateTaskWithDetach_01)
{
    mmThread stThreadHandle;
    mmUserBlock_t stFuncBlock;
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    INT32 ret = mmCreateTaskWithDetach(&stThreadHandle, &stFuncBlock);
    ASSERT_EQ(EN_OK, ret);
    ret = mmCreateTaskWithDetach(NULL, &stFuncBlock);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    MOCKER(CreateThread)
        .stubs()
        .will(returnValue(NULL));
    stFuncBlock.procFunc = UTtest_callback;
    stFuncBlock.pulArg = NULL;
    ret = mmCreateTask(&stThreadHandle, &stFuncBlock);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}
TEST_F(Utest_mmpa_win, Utest_mmPoll_01)
{
    mmSockHandle listenfd, connfd, sockfd;
    INT32 ret = EN_OK;

    mmThread stThreadHandleServer, stThreadHandleClient;
    mmUserBlock_t stFuncBlockServer, stFuncBlockClient;

    ret = mmSAStartup();
    //ASSERT_EQ(EN_OK, ret);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    stFuncBlockServer.procFunc = poll_server_socket;
    stFuncBlockServer.pulArg = NULL;
    stFuncBlockClient.procFunc = poll_client_socket;
    stFuncBlockClient.pulArg = NULL;

    ret = mmCreateTask(&stThreadHandleServer, &stFuncBlockServer);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmCreateTask(&stThreadHandleClient, &stFuncBlockClient);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleServer);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleClient);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmSACleanup();
    ASSERT_EQ(EN_OK, ret);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
}
TEST_F(Stest_mmpa_win, Stest_mmIoctl_01)
{
    mmCreateFlag fileFlag;
    fileFlag.createFlag = M_CREAT;
    fileFlag.oaFlag = 0;
    mmProcess fd = 0;
    mmIoctlStruct iostrt;
    int ret = 0;
    CHAR newPath[256] = wszDrive;

    mmIoctlBuf bufStr;
    memset(&bufStr,0,sizeof(bufStr));
    bufStr.inbuf = &iostrt;
    bufStr.inbufLen = sizeof(iostrt);
    bufStr.outbuf = &iostrt;
    bufStr.outbufLen = sizeof(iostrt);
    fd = mmOpenFile(newPath, M_RDONLY,fileFlag);
    EXPECT_TRUE(fd >= 0);

    MOCKER(DeviceIoControl)
           .stubs()
           .will(returnValue(EN_OK));
    ret = mmIoctl(fd,MM_CMD_GET_DISKINFO,&bufStr);
    EXPECT_TRUE(ret >= 0);
    GlobalMockObject::reset();

    ret = mmIoctl((mmProcess)-1,MM_CMD_GET_DISKINFO,&bufStr);
    ASSERT_EQ(EN_INVALID_PARAM,ret);

    ret = mmIoctl(fd,0,&bufStr);
    ASSERT_EQ(EN_ERROR, ret);

    ret = mmGetErrorCode();

    ret = mmIoctl(fd,0,NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    bufStr.inbuf = NULL;
    ret = mmIoctl(fd,0,&bufStr);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

}

TEST_F(Stest_mmpa_win,Stest_mmSemInit_03)
{
     mmSem_t sem;
    INT32 ts;
    ts = 5000;
    INT32 ret = mmSemInit(&sem, 1);
    ASSERT_EQ(EN_OK, ret);
    ret = mmSemTimedWait(&sem, ts);
    ASSERT_EQ(EN_OK, ret);
}
TEST_F(Stest_mmpa_win, Stest_mmWritev_01)
{
    INT32 ret = EN_OK;

    mmThread stThreadHandleServer, stThreadHandleClient;
    mmUserBlock_t stFuncBlockServer, stFuncBlockClient;
    ret = mmSAStartup();
    stFuncBlockServer.procFunc = server_socket2;
    stFuncBlockServer.pulArg = NULL;
    stFuncBlockClient.procFunc = client_socket2;
    stFuncBlockClient.pulArg = NULL;

    ret = mmCreateTask(&stThreadHandleServer, &stFuncBlockServer);
    EXPECT_EQ(fileret, EN_OK);
    printf("EN_0K=%d,ret=%d\n",EN_OK,ret);
    ret = mmCreateTask(&stThreadHandleClient, &stFuncBlockClient);
    EXPECT_EQ(fileret, EN_OK);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleServer);
    EXPECT_EQ(fileret, EN_OK);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleClient);
    EXPECT_EQ(fileret, EN_OK);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    ret = mmSACleanup();
    EXPECT_EQ(fileret, EN_OK);
    printf("EN_0K=%d,ret=%d\n", EN_OK, ret);
    Sleep(50000);
}
TEST_F(Stest_mmpa_win, Stest_mmInetAton_01)
{
    mmMb();
    char str[]="255.255.255.254";
    char str2[]="255.255.255.2552";
    mmInAddr inp;
    INT32 ret=mmInetAton(str,&inp);
    ASSERT_EQ(EN_OK, ret);
    ret=mmInetAton(NULL,&inp);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret=mmInetAton(str2,&inp);
    ASSERT_EQ(EN_ERROR, ret);
    MOCKER(inet_aton)
          .stubs()
          .will(returnValue(-1));
    ret=mmInetAton(str,&inp);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}

TEST_F(Stest_mmpa_win, Stest_mmSetData_01)
{
    mmAtomicType sum =0;
    INT32 ret= mmSetData(&sum,4);
    ASSERT_EQ(0, ret);
    ret=  mmValueInc(&sum,1);
    ASSERT_EQ(5, ret);
    printf("ret=%d,sum=%d\n", ret, sum);
    ret = mmValueSub(&sum,5);
    ASSERT_EQ(0, ret);
    ret= mmSetData(NULL,4);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret= mmValueInc(NULL,4);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret= mmValueSub(NULL,4);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}
TEST_F(Utest_mmpa_win, Utest_mmGetTimeOfDay_01)
{
    mmTimeval tv;
    mmTimezone tz;
    INT32 ret=mmGetTimeOfDay(&tv,&tz);
    ASSERT_EQ(EN_OK, ret);
    mmSystemTime_t st;

    printf("ret=%d\n",ret);
    printf("mmGetTimeOfDay tv_sec:%ld\n",tv.tv_sec);
    printf("mmGetTimeOfDay tv_usec:%d\n",tv.tv_usec);
    mmGetLocalTime(&st);
    printf("%d-%d-%d %d-%d-%d\n ", st.wYear, st.wMonth,st.wDay, st.wHour, st.wMinute,st.wSecond);

    ret=mmGetTimeOfDay(NULL,&tz);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    MOCKER(gettimeofday)
          .stubs()
          .will(returnValue(-1));
    ret=mmGetTimeOfDay(&tv,&tz);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
    mmTimespec rts=mmGetTickCount();
    EXPECT_TRUE(rts.tv_nsec != 0);
}
TEST_F(Utest_mmpa_win, Utest_mmGetRealPath_01)
{
    char buffer_1[260] = {0};
    char *lpStr1 = buffer_1;
    char buffer_2[] = "./llt/abl/mmpa/../../../abl/mmpa/";
    char *lpStr2 = buffer_2;
    INT32 ret=mmGetRealPath(lpStr2,lpStr1);
    ASSERT_EQ(EN_OK, ret);
    ret=mmGetRealPath(NULL,lpStr1);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
	MOCKER(realpath)
          .stubs()
          .will(returnValue((char *)NULL));
    ret = mmGetRealPath(lpStr2,lpStr1);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}
TEST_F(Utest_mmpa_win, Utest_mmRealPath_01)
{
    char buffer_1[MMPA_MAX_PATH] = {0};
    char buffer_2[] = "./llt/abl/mmpa/../../../abl/mmpa/";
    INT32 ret=mmRealPath(buffer_2,buffer_1,MMPA_MAX_PATH);
    ASSERT_EQ(EN_OK, ret);
    ret=mmRealPath(NULL,buffer_1,MMPA_MAX_PATH);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
	MOCKER(realpath)
          .stubs()
          .will(returnValue((char *)NULL));
    ret = mmRealPath(buffer_2,buffer_1,MMPA_MAX_PATH);
    ASSERT_EQ(EN_ERROR, ret);
    GlobalMockObject::reset();
}
TEST_F(Utest_mmpa_win, Utest_mmlseek_01)
{
    INT32 fd = -1;
    INT32 length = 0;
    INT32 ret=EN_OK;
    char myString[20]={0};

    ret=mmLseek(-1,3,SEEK_SET);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    fd = mmOpen((CHAR*)("./llt/abl/mmpa/ut/src/test.txt"), O_CREAT | O_RDWR);
	printf("fd=%d\n",fd);
    EXPECT_TRUE(fd >= 0);

    strcpy(myString, "hello, mmpa!\n");
    length = strlen(myString);

    ret = mmWrite(fd, myString, length);
    ASSERT_EQ(strlen( "hello, mmpa!\n"), ret);

    ret = mmLseek(fd,3,SEEK_SET);
    ASSERT_EQ(3, ret);

    mmClose(fd);
}

TEST_F(Utest_mmpa_win, Utest_mmFtruncate_01)
{
    INT32 length = 0;
    INT32 ret=EN_OK;
    CHAR myString[20]={0};

	mmCreateFlag fileFlag;
    fileFlag.createFlag = M_CREAT;
	fileFlag.oaFlag = 0;
	mmProcess pfd = 0;
	ret=mmFtruncate(NULL,3);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    pfd = mmOpenFile((CHAR*)("./llt/abl/mmpa/ut/src/test.txt"), M_RDWR, fileFlag);
    EXPECT_TRUE(pfd >= 0);

    strcpy(myString, "hello, mmpa!\n");
    length = strlen(myString);

    ret = mmWriteFile(pfd, myString, length);
    ASSERT_EQ(strlen( "hello, mmpa!\n"), ret);

    ret = mmFtruncate(pfd,10);
    ASSERT_EQ(EN_OK, ret);

    mmCloseFile(pfd);
    GlobalMockObject::reset();
}

TEST_F(Utest_mmpa_WIN, Utest_mmDup2_01)
{
    INT32 fd = mmOpen((CHAR*)("./llt/abl/mmpa/ut/src/test.txt"), O_RDWR);
    INT32 ret = mmDup2(fd,2);
    printf("ret=%d \n",ret);
    ret = mmDup2(-2,2);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    mmClose(fd);
}
TEST_F(Utest_mmpa_win, Utest_mmFileno_01)
{
    FILE *fp = fopen("./llt/abl/mmpa/ut/src/test.txt", "r");
    INT32 fd = mmFileno(fp);
	EXPECT_TRUE(fd > 0);

    fd = mmFileno(NULL);
    ASSERT_EQ(EN_INVALID_PARAM, fd);
    fclose(fp);
}
TEST_F(Utest_mmpa_win, Utest_mmUnlink)
{
    CHAR *lpStr1 = NULL;
    INT32 ret = mmUnlink(lpStr1);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

	CHAR * newPath = (CHAR*)("./llt/abl/mmpa/ut/src/test/unlink");
    INT32 fd = mmOpen((CHAR*)newPath, O_CREAT | O_RDWR);
	EXPECT_TRUE(fd >= 0);

	ret = mmClose(fd);
	ASSERT_EQ(EN_OK, ret);
	ret = mmUnlink(newPath);
	ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmChmod)
{
    CHAR *lpStr1 = NULL;
    char lpStr2[] = "./test";
    INT32 mode = M_IWUSR;
    INT32 ret = mmChmod(lpStr1, mode);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    CHAR * newPath = (CHAR*)("./llt/abl/mmpa/ut/src/test/chmod");
    INT32 fd = mmOpen((CHAR*)newPath, O_CREAT | O_RDWR);

	ret = mmChmod(newPath, mode);
	ASSERT_EQ(EN_OK, ret);
	ret = mmClose(fd);
	ASSERT_EQ(EN_OK, ret);
	ret = mmUnlink(newPath);
	ASSERT_EQ(EN_OK, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmLocalTimeR)
{
    time_t time_seconds = time(0);

    struct tm now_time;
    INT32 ret = mmLocalTimeR(&time_seconds, &now_time);
    ASSERT_EQ(EN_OK, ret);

    printf("%d-%d-%d %d:%d:%d\n", now_time.tm_year, now_time.tm_mon,
        now_time.tm_mday, now_time.tm_hour, now_time.tm_min,now_time.tm_sec);

    ret =  mmLocalTimeR(NULL, &now_time);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_linux, Utest_mmScandir)
{
    mmDirent **entryList;
    int count;
    int i;
    char testDir[64] = "./llt/abl/mmpa/ut/src/";

    count = mmScandir(NULL,&entryList,utFilter,alphasort);
    ASSERT_EQ(EN_INVALID_PARAM, count);
    count = mmScandir(testDir, &entryList, NULL, NULL);
    EXPECT_TRUE(count >= 0);

    printf("count is %d\n",count);
    for (i = 0; i < count; i++)
    {
        printf("%s\n", entryList[i]->d_name);
    }
    mmScandirFree(entryList,count);
}
TEST_F(Utest_mmpa_win, Utest_mmGetopt)
{
    INT32 ret;
	int argc = 2;
    char *argv[30] = { (char*)"-x -y -x",(char*)"-a -b -v" };
    char opt[] = "xyavb:o";
    INT32 ret = mmGetOpt(argc,argv,opt);
 	printf("ret =%d\n",ret);
	EXPECT_TRUE(ret > 0);
}


TEST_F(Utest_mmpa_linux, Utest_mmGetOsType)
{
    int ret = 0;
    ret = mmGetOsType();
    ASSERT_EQ(LINUX, ret);
}
TEST_F(Utest_mmpa_linux, Utest_mmTls_01)
{
    INT32 ret = EN_OK;
    char *ptrResult= NULL;
    int value = 1;
    mmThreadKey keyTest = 1111;

    ret = mmTlsSet(g_thread_log_key,NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);


    ret = mmTlsCreate(NULL, NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmTlsCreate(&g_thread_log_key, NULL);
    ASSERT_EQ(EN_OK, ret);

    ret = mmTlsDelete(keyTest);
    ASSERT_EQ(EN_ERROR, ret);

    ret = mmTlsDelete(g_thread_log_key);
    ASSERT_EQ(EN_OK, ret);
}
TEST_F(Utest_mmpa_linux, Utest_mmTls_02)
{
    INT32 ret = EN_OK;
    mmTlsCreate(&g_thread_log_key, NULL);
    ASSERT_EQ(EN_OK, ret);

    mmThread stThreadHandle[2];
    mmUserBlock_t stFuncBlock1, stFuncBlock2;

    stFuncBlock1.procFunc = tlsTestThread1;
    stFuncBlock1.pulArg = NULL;

    stFuncBlock2.procFunc = tlsTestThread2;
    stFuncBlock2.pulArg = NULL;

    ret = mmCreateTask(&stThreadHandle[0], &stFuncBlock1);
    ASSERT_EQ(EN_OK, ret);

    ret = mmCreateTask(&stThreadHandle[1], &stFuncBlock2);
    ASSERT_EQ(EN_OK, ret);

    ret = mmJoinTask(&stThreadHandle[0]);
    ASSERT_EQ(EN_OK, ret);
    ret = mmJoinTask(&stThreadHandle[1]);
    ASSERT_EQ(EN_OK, ret);

    ret = mmTlsDelete(g_thread_log_key);
    ASSERT_EQ(EN_OK, ret);
}
TEST_F(Utest_mmpa_linux, Utest_mmMsgQueue_02)
{
    INT32 ret = EN_OK;

    mmThread stThreadHandleServer, stThreadHandleClient;
    mmUserBlock_t stFuncBlockServer, stFuncBlockClient;

    stFuncBlockServer.procFunc = msgqueue_server;
    stFuncBlockServer.pulArg = NULL;
    stFuncBlockClient.procFunc = msgqueue_client;
    stFuncBlockClient.pulArg = NULL;

    ret = mmCreateTask(&stThreadHandleServer, &stFuncBlockServer);
    ASSERT_EQ(EN_OK, ret);

    ret = mmCreateTask(&stThreadHandleClient, &stFuncBlockClient);
    ASSERT_EQ(EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleServer);
    ASSERT_EQ(EN_OK, ret);
    ret = mmJoinTask(&stThreadHandleClient);
    ASSERT_EQ(EN_OK, ret);
}
TEST_F(Utest_mmpa_linux, Utest_mmFsync)
{
    INT32 ret = mmFsync((NULL);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
    ret = mmFsync((mmProcess)-1);
    ASSERT_EQ(EN_ERROR, ret);

    INT32 length = 0;
	ret = EN_OK;
	char myString[20] = { 0 };

	mmCreateFlag fileFlag;
	fileFlag.createFlag = M_CREAT;
	fileFlag.oaFlag = 0;
	mmProcess pfd = 0;

	pfd = mmOpenFile((CHAR*)("./llt/abl/mmpa/ut/src/stub/test_fsync.txt"), M_RDWR, fileFlag);

	strcpy(myString, "hello, mmpa!\n");
	length = strlen(myString);
	ret = mmWriteFile(pfd, myString, length);
    ASSERT_EQ(strlen("hello, mmpa!\n"), ret);

    ret = mmFsync(pfd);
    mmCloseFile(pfd);
    ASSERT_EQ(EN_OK, ret);
	mmUnlink((CHAR*)("./llt/abl/mmpa/ut/src/stub/test_fsync.txt"));
}
TEST_F(Utest_mmpa_linux, Utest_mmUmask)
{
    INT32 lpStr1 = 0;
    INT32 ret = mmUmask(lpStr1);
    EXPECT_TRUE(ret >= 0);
}
TEST_F(Utest_mmpa_linux, Utest_mmGetEnv)
{
    char test_name_1[] = "SET_UT_TEST";
    char test_name_2[] = "ERR_UT_TEST";
    char test_value[10] = {0};

    char set_value_1[] = "test";
    char set_value_2[] = "test1234567890";

    INT32 ret = mmGetEnv(NULL, test_value, 10);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmGetEnv(test_name_1, NULL, 10);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmGetEnv(test_name_1, test_value,0);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    mmSetEnv(test_name_1, set_value_1, 5);
    ret = mmGetEnv(test_name_1, test_value, 10);
    ASSERT_EQ(EN_OK, ret);

    mmSetEnv(test_name_1, set_value_2, 15);
    ret = mmGetEnv(test_name_1, test_value, 10);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmGetEnv(test_name_2, test_value, 10);
    ASSERT_EQ(EN_ERROR, ret);
}
TEST_F(Utest_mmpa_linux, Utest_mmSetEnv)
{
    char test_name[] = "MY_UT_TEST";
    char test_value[] = "test";

    INT32 ret = mmSetEnv(NULL, test_value, 1);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmSetEnv(test_name, NULL, 1);
    ASSERT_EQ(EN_INVALID_PARAM, ret);

    ret = mmSetEnv(test_name, test_value, 1);
    ASSERT_EQ(EN_OK, ret);
}
TEST_F(Utest_mmpa_linux, Utest_mmStrTokR)
{
    char pSrc[] = "this/is/jason;/i/am/doing/ut'st/test";
    char* pToken = NULL;
    char* pSave = NULL;
    const char* pDelimiter = "/";

    pToken = mmStrTokR(NULL, pDelimiter, &pSave);
    EXPECT_TRUE(pToken == NULL);

    pToken = mmStrTokR(pSrc, pDelimiter, &pSave);
    EXPECT_TRUE(pToken!=NULL);

    printf("Begin:\n");
    while(pToken){
        printf("pToken[%s]; pSave[%s]\n",pToken,pSave);
        pToken = mmStrTokR(NULL, pDelimiter, &pSave);
    }
}
TEST_F(Utest_mmpa_linux, Utest_mmGetCwd)
{
    INT32 ret = 0;
    char bufff[260];
    //_getcwd(bufff, sizeof(bufff));
    ret = mmGetCwd(bufff, sizeof(bufff));
    ASSERT_EQ(EN_OK, ret);
    printf("current working directory : %s\n", bufff);

    ret = mmGetCwd(NULL, 0);
    ASSERT_EQ(EN_INVALID_PARAM, ret);
}

TEST_F(Utest_mmpa_win, Utest_mmDirName)
{
    const char *t="./llt/abl/mmpa/ut/src/test";
    size_t size = strlen(t);
    char *str=(char *)malloc(size);
    if(NULL ==str)
    {
        printf("str == null\n");
        return;
    }
    memcpy_s(str,size,t,size);
    char *dir=mmDirName(str);
    printf("dir=%s,dirname\n",dir);
    EXPECT_TRUE(NULL != dir);

    memcpy_s(str,size,t,size);
    char *base=mmBaseName(str);
    printf("base=%s,basename\n",base);
    EXPECT_TRUE(NULL != base);

    dir=mmDirName(NULL);
    EXPECT_TRUE(NULL == dir);
    dir=mmBaseName(NULL);
    EXPECT_TRUE(NULL == dir);
    free(str);
    str=NULL;
}

TEST_F(Utest_mmpa_win, Utest_mmGetOsName)
{
    char computername[MMPA_MAX_COMPUTERNAME] = {};
    //GetComputerName(computername,&nameLength);
    INT32 fileret = mmGetOsName(computername, MMPA_MAX_COMPUTERNAME);
    EXPECT_EQ(fileret, EN_OK);
    if (fileret == EN_OK)
        printf("computername is %s \n", computername);

}
TEST_F(Utest_mmpa_win, Utest_mmGetFileSize)
{
    CHAR pathname[MAX_PATH] = "D:\\test\\dddd";
    ULONGLONG  fileLength = 0;
    INT32 fileret = mmGetFileSize(pathname,&fileLength);
    EXPECT_EQ(fileret, EN_OK);
    if(fileret == EN_OK)
        printf("fileLength is %d\n", fileLength);
}
TEST_F(Utest_mmpa_win, Utest_mmIsDir)
{
    CHAR pathname[MAX_PATH] = "D:\\test\\dddd";
    INT32 fileret = mmIsDir(pathname);
    EXPECT_EQ(fileret, EN_OK);
    if (fileret == EN_OK)
        printf("file is directory \n");
}
TEST_F(Utest_mmpa_win, Utest_mmGetOsVersion)
{
    char versionBuf[1024] = {};
    INT32 ret = mmGetOsVersion(versionBuf,1024);
    EXPECT_EQ(ret, EN_OK);
    if(ret == EN_OK)
        printf("versionBuf is %s\n", versionBuf);
}
TEST_F(Utest_mmpa_win, Utest_mmGetMac)
{
    INT32 macCount = 0;

    mmMacInfo *macInfo = NULL;
    INT32 macRet = mmGetMac(&macInfo,&macCount);
    EXPECT_EQ(ret, EN_OK);
    if (macRet == EN_OK && macCount != 0) {
        for(i=0;i<macCount;i++)
            printf("list[i].addr %s\n", (macInfo)[i].addr);
        mmGetMacFree(macInfo, macCount);
    }
}
TEST_F(Utest_mmpa_win, Utest_mmGetCpuInfo)
{
    mmCpuDesc cpuInfo = {};
    INT32 ret = mmGetCpuInfo(&cpuInfo);
	EXPECT_EQ(ret, EN_OK);
}
TEST_F(Utest_mmpa_win, Utest_mmCreateProcess)
{
    CHAR pathname[MAX_PATH] = "D:\\test\\dddd";
    mmProcess pid = NULL;
    INT32 status;
    char *argv[] = { (char *)"ping",(char *)"8.8.8.8",(char *)"/home",NULL };
    char *envp[] = { (char *)"PATH=/bin",NULL };
    char *filename = (char *)"D:\\工程\\mmpa-test\\x64\\Debug\\print.exe";
    //char *filename = (char *)"D:\\工程\\mmpa-test\\x64\\Debug\\print.exe";
    mmArgvEnv env;
    env.argv = argv;
    env.argvCount = 2;
    env.envp = envp;
    env.envpCount = 0;

    //执行可执行程序 test
    INT32 ret = mmCreateProcess(filename, NULL, NULL, &pid);
    EXPECT_EQ(ret, EN_OK);
    if (ret == EN_OK) {
        mmWaitPid(pid, &status, 0);
    }
    CloseHandle(pid);

    // redirect file test

    ret = mmCreateProcess(filename, &env, pathname,&pid);
    EXPECT_EQ(ret, EN_OK);
    if (ret == EN_OK) {
        mmWaitPid(pid, &status, 0);
    }
    CloseHandle(pid);

    //command line exec test
    ret = mmCreateProcess(filename, &env, NULL, &pid);
    EXPECT_EQ(ret, EN_OK);
    if (ret == EN_OK) {
        mmWaitPid(pid, &status, 0);
    }
    CloseHandle(pid);
}
