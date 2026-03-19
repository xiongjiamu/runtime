# Runtime编程模型<a name="ZH-CN_TOPIC_0000002472572620"></a>

## 主机、设备编程模式<a name="section1367155135315"></a>

**主机（或称Host）**：指X86服务器CPU、ARM服务器CPU，通过总线与一个或多个设备互联，利用设备提供的NN（Neural-Network）等计算能力完成业务。

**设备（或称Device、NPU**）：指安装了AI处理器的硬件，通过总线（例如PCIe、HCCS等）与主机相连，提供NN等计算能力。HCCS是Huawei Cache Coherence System，表示华为缓存一致性系统。

主机与设备的关系如下图所示：

![](figures/主机设备关系图.png)

总结如下：

1.  **主机和设备各自拥有独立的内存空间。**Runtime提供了主机侧和设备侧的内存申请接口，以及主机与设备之间的内存复制接口。在编程时，需要区分主机和设备的内存申请，并显式调用内存复制接口，将数据从主机侧复制到设备侧，以使设备硬件加速器在访问本地内存时达到最佳性能。
2.  **主机与设备之间采用异步并行的执行方式。**

    主机将任务（或称Task）下发到设备后，**不会等待设备任务执行完成**就立即返回；设备随即开始调度并执行下发的任务；主机侧的CPU可以与设备侧的加速器并行工作。异步任务下发的接口通常会带有Stream参数，表示将任务下发到对应的Stream中执行。

    当主机需要获取设备的计算结果时，必须发起显式的同步API调用，同步API会阻塞主机CPU，直到设备侧任务执行完成才返回。

    通过这种异步并行执行机制，可以有效隐藏主机处理时间或主机与设备间的数据传输延迟，提高吞吐量，缩短端到端的执行时间。

3.  **异步任务下发到Stream中任务的执行方式**

    Stream中的任务保序执行，Stream间的任务并行执行。例如下图中主机侧顺序启动Kernel1、Kernel2和Kernel3任务，具体执行顺序如下：

    -   Kernel1和Kernel3位于同一个Stream中，因此Kernel3需要等待Kernel1执行完毕才能开始执行。
    -   Kernel2与Kernel1、Kernel3不在同一个Stream中，因此Kernel2可以与Kernel1、Kernel3并行执行。

    ![](figures/Stream中的异步任务执行.png)

## 典型执行流程<a name="section13831211396"></a>

基于Runtime编程的典型执行流程图如下所示：

![](figures/典型执行流程图.png)

<a name="table18707333794"></a>
<table><thead align="left"><tr id="row1576393318912"><th class="cellrowborder" valign="top" width="36.919999999999995%" id="mcps1.1.3.1.1"><p id="p27641331791"><a name="p27641331791"></a><a name="p27641331791"></a><strong id="b8764143317920"><a name="b8764143317920"></a><a name="b8764143317920"></a>接口调用</strong></p>
</th>
<th class="cellrowborder" valign="top" width="63.080000000000005%" id="mcps1.1.3.1.2"><p id="p1076453320914"><a name="p1076453320914"></a><a name="p1076453320914"></a><strong id="b57641933096"><a name="b57641933096"></a><a name="b57641933096"></a>处理</strong></p>
</th>
</tr>
</thead>
<tbody><tr id="row976418330919"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p329541134717"><a name="p329541134717"></a><a name="p329541134717"></a>int32_t devId=0;</p>
<p id="p176473313918"><a name="p176473313918"></a><a name="p176473313918"></a><strong id="b2181122511543"><a name="b2181122511543"></a><a name="b2181122511543"></a>aclrtSetDevice</strong>(devId);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p15764133894"><a name="p15764133894"></a><a name="p15764133894"></a>Device 0初始化，主要包括以下操作：</p>
<p id="p1276414338918"><a name="p1276414338918"></a><a name="p1276414338918"></a>1. 创建并初始化Device对象</p>
<p id="p3764103314910"><a name="p3764103314910"></a><a name="p3764103314910"></a>2. 为Device创建默认Context;</p>
<p id="p177641433895"><a name="p177641433895"></a><a name="p177641433895"></a>3. 为默认Context创建默认流;</p>
<p id="p187645331499"><a name="p187645331499"></a><a name="p187645331499"></a>4. 启动Device侧的CPU执行器进程。</p>
</td>
</tr>
<tr id="row1976423313910"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p1124152824315"><a name="p1124152824315"></a><a name="p1124152824315"></a>aclrtStream stream1;</p>
<p id="p157642336911"><a name="p157642336911"></a><a name="p157642336911"></a><strong id="b4362322185412"><a name="b4362322185412"></a><a name="b4362322185412"></a>aclrtCreateStream</strong>(&amp;stream1);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p976420335911"><a name="p976420335911"></a><a name="p976420335911"></a>在当前Context下创建Stream：</p>
<p id="p1176415331793"><a name="p1176415331793"></a><a name="p1176415331793"></a>1. 调用驱动创建任务队列;</p>
<p id="p17641033092"><a name="p17641033092"></a><a name="p17641033092"></a>2. Runtime侧创建Stream对象，Stream与任务队列关联。</p>
<p id="p197642331490"><a name="p197642331490"></a><a name="p197642331490"></a>3. 将Stream纳入到当前Context中管理。</p>
</td>
</tr>
<tr id="row55649484452"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p14638330184811"><a name="p14638330184811"></a><a name="p14638330184811"></a>uint64_t size=1024;</p>
<p id="p10564848184510"><a name="p10564848184510"></a><a name="p10564848184510"></a>void *hostPtr=nullptr;</p>
<p id="p844514597459"><a name="p844514597459"></a><a name="p844514597459"></a><strong id="b8584191885418"><a name="b8584191885418"></a><a name="b8584191885418"></a>aclrtMallocHost</strong>(&amp;hostPtr, size);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p1156518480458"><a name="p1156518480458"></a><a name="p1156518480458"></a>申请主机内存。</p>
</td>
</tr>
<tr id="row1176412331494"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p270965174418"><a name="p270965174418"></a><a name="p270965174418"></a>void *devPtr=nullptr;</p>
<p id="p1976412331195"><a name="p1976412331195"></a><a name="p1976412331195"></a><strong id="b14599122918544"><a name="b14599122918544"></a><a name="b14599122918544"></a>aclrtMalloc</strong>(&amp;devPtr, size);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p5764333693"><a name="p5764333693"></a><a name="p5764333693"></a>申请设备内存。</p>
</td>
</tr>
<tr id="row117646331920"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p976419330913"><a name="p976419330913"></a><a name="p976419330913"></a><strong id="b79579655518"><a name="b79579655518"></a><a name="b79579655518"></a>aclrtMemcpy</strong>(devPtr, size, hostPtr, size, ACL_MEMCPY_HOST_TO_DEVICE)</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p137647336915"><a name="p137647336915"></a><a name="p137647336915"></a>Host到Device的内存同步拷贝，主要包括以下操作：</p>
<p id="p67649331691"><a name="p67649331691"></a><a name="p67649331691"></a>1. 根据源、目的地址构造DMA（Direct Memory Access）描述符后下发DMA任务。</p>
<p id="p1476419331799"><a name="p1476419331799"></a><a name="p1476419331799"></a>2. 等待DMA任务完成，接口返回。</p>
</td>
</tr>
<tr id="row107647331293"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p12764233299"><a name="p12764233299"></a><a name="p12764233299"></a><strong id="b9538141225513"><a name="b9538141225513"></a><a name="b9538141225513"></a>myKernel&lt;&lt;&lt;numBlocks,  nullptr, stream1&gt;&gt;&gt;(devPtr)</strong>;</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><a name="ol20445855132615"></a><a name="ol20445855132615"></a><ol id="ol20445855132615"><li>向stream1下发myKernel计算任务，numBlocks用于指定计算任务的block数量，详细操作如下：<a name="ol618006152715"></a><a name="ol618006152715"></a><ol type="a" id="ol618006152715"><li>myKernel的二进制代码注册并加载至Device （仅首次）。</li><li>将myKernel的执行参数拷贝至Device。</li><li>分配任务管理资源，并创建任务描述符。</li><li>下发任务到此流对应的任务队列。</li><li>下发完任务即接口异步返回。</li></ol>
</li><li>任务调度器开始调度，详细操作如下：<a name="ol915135011274"></a><a name="ol915135011274"></a><ol type="a" id="ol915135011274"><li>调度器按任务队列的优先级采用绝对优先级（SP）方式调度。</li><li>解析任务队列中下发的任务描述符。</li><li>根据任务类型判断对应加速单元是否有空闲。</li><li>有空闲且满足任务的核数量要求，则将任务调度给对应加速单元（例如，CPU算子会调度给CPU执行器）。</li><li>加速单元执行任务。</li><li>调度器等待加速单元执行完成，刷新任务状态和加速单元忙闲状态。当任务执行异常，调度器会处理异常。</li><li>继续调度其他任务。</li></ol>
</li></ol>
</td>
</tr>
<tr id="row16764163316917"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p77641335919"><a name="p77641335919"></a><a name="p77641335919"></a><strong id="b43687176556"><a name="b43687176556"></a><a name="b43687176556"></a>aclrtSynchronizeStream(stream1);</strong></p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p147644331191"><a name="p147644331191"></a><a name="p147644331191"></a>Stream同步，详细操作如下：</p>
<p id="p137649331095"><a name="p137649331095"></a><a name="p137649331095"></a>1. 接口会阻塞当前CPU线程。</p>
<p id="p576417331396"><a name="p576417331396"></a><a name="p576417331396"></a>2. 通过轮循+中断机制同步流对应的任务队列执行状态。</p>
<p id="p0764173313911"><a name="p0764173313911"></a><a name="p0764173313911"></a>3. 流上任务全部完成，此接口返回。</p>
</td>
</tr>
<tr id="row37641333392"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p14765533990"><a name="p14765533990"></a><a name="p14765533990"></a><strong id="b206154016562"><a name="b206154016562"></a><a name="b206154016562"></a>aclrtMemcpy</strong>(hostPtr, size, devPtr, size, ACL_MEMCPY_DEVICE_TO_HOST);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p187656331896"><a name="p187656331896"></a><a name="p187656331896"></a>Device到Host的内存同步拷贝，将结果复制回Host：</p>
<p id="p714565415396"><a name="p714565415396"></a><a name="p714565415396"></a>1. 根据源、目的地址构造DMA描述符后下发DMA任务。</p>
<p id="p514685410394"><a name="p514685410394"></a><a name="p514685410394"></a>2. 等待DMA任务完成，接口返回。</p>
</td>
</tr>
<tr id="row82217618540"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p122218618549"><a name="p122218618549"></a><a name="p122218618549"></a><strong id="b16843184105619"><a name="b16843184105619"></a><a name="b16843184105619"></a>aclrtFree</strong>(devPtr);</p>
<p id="p18187433135511"><a name="p18187433135511"></a><a name="p18187433135511"></a><strong id="b14799144316566"><a name="b14799144316566"></a><a name="b14799144316566"></a>aclrtFreeHost</strong>(hostPtr);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p8224665416"><a name="p8224665416"></a><a name="p8224665416"></a>释放设备内存。</p>
<p id="p1064215153565"><a name="p1064215153565"></a><a name="p1064215153565"></a>释放主机内存。</p>
</td>
</tr>
<tr id="row1920312314541"><td class="cellrowborder" valign="top" width="36.919999999999995%" headers="mcps1.1.3.1.1 "><p id="p72048385411"><a name="p72048385411"></a><a name="p72048385411"></a><strong id="b2460124512569"><a name="b2460124512569"></a><a name="b2460124512569"></a>aclrtResetDeviceForce</strong>(devId);</p>
</td>
<td class="cellrowborder" valign="top" width="63.080000000000005%" headers="mcps1.1.3.1.2 "><p id="p1320483105414"><a name="p1320483105414"></a><a name="p1320483105414"></a>释放Device。</p>
</td>
</tr>
</tbody>
</table>

## Runtime主要编程概念<a name="section232017449302"></a>

-   **Host**, 是Runime对主机的抽象。
-   **Device**，是对AI处理器所属设备的抽象，通常Host与Device关系为1：N。用户APP可以调用acl接口，例如aclrtSetDevice，指定当前用于运算的硬件设备。
-   **Context**，是Device的逻辑运行环境，Context与Device的关系为N：1，即每个Context必定隶属于一个唯一的Device。Context负责管理运行资源对象（包括Stream、Event和Notify，但不包括内存）的生命周期；不同Context中的对象是完全隔离的，例如，不同Context的Stream和Event是完全隔离的，无法建立同步等待关系；运行出错同样按Context隔离。
-   **Stream**，是Device提供的逻辑任务执行队列，可以异步地向Stream中添加任务，在同一个Stream中的任务会严格按FIFO方式执行。Stream与Context的关系是N：1，某条Stream一定属于唯一的Context。
-   **Task**，可被添加到Stream中的执行任务，可以分计算类任务、内存拷贝、事件同步类任务。Task与Stream的关系是N：1，某个Task会被加入到唯一的Stream。

Device、Context、Stream之间的关系如下图所示：

![](figures/Device_Context_Stream关系.png)

## 线程关联Context<a name="section18842152142613"></a>

Runtime的大多数API接口没有device id参数，因为这些API接口所作用的Device是从调用线程关联的Context中获取的。因此，当主机线程调用Runtime API时，要遵循如下要求：

-   线程（主机侧的CPU线程）要关联Context后，才能正确调用Runtime API。
-   线程同一时刻只能关联一个Context。
-   应用程序可以显式创建Context来达成运行资源隔离的业务诉求。此场景中，同一进程内Context可被所有线程可见，线程可以通过aclrtGetCurrentContext，aclrtSetCurrentContext进行切换Context。

以下示例说明了线程在调用Context相关接口时，线程与Context之间的关联和切换过程，仅供参考，不可以直接拷贝编译运行。

```
// 初始时，线程未关联任何Context
aclInit(nullptr);
aclrtSetDevice(0);  // aclrtSetDevice会创建默认Context，同时将线程关联默认Context
// 线程关联的Context: 默认context

aclrtContext ctx1, ctx2, current_ctx;
aclrtCreateContext(&ctx1, 0); // Device 0显式创建ctx1, 会将线程关联ctx1
// 线程关联的Context: ctx1
aclrtGetCurrentContext(&current_ctx); // 获取当前线程关联的Context, 此时返回的current_ctx==ctx1
// 线程关联的Context: ctx1

aclrtCreateContext(&ctx2, 0); // Device 0又显式创建ctx2, 会将线程关联ctx2
// 线程关联的Context: ctx2

aclrtSetCurrentContext(current_ctx); // 切换Context，由于current_ctx=ctx1，线程关联ctx1
// 线程关联的context: ctx1

aclrtSetCurrentContext(ctx2); // 切换Context
// 线程关联的context: ctx2
.....

aclrtDestroyContext(ctx2);  // 当前线程正关联ctx2，销毁ctx2时会同时将线程也ctx2去关联
// 线程关联的context: NA

// ctx2已销毁，应该切换到其他ctx(如ctx1)
aclrtSetCurrentContext(ctx1);
// 线程关联的context: ctx1
.....

aclrtDestroyContext(ctx1);  // 当前线程正关联ctx1，销毁ctx1时会同时将线程也ctx1去关联
// 线程关联的context: NA
aclrtResetDeviceForce(0);
```

## 默认Context和默认Stream的使用场景<a name="section472932714262"></a>

-   Device上执行操作下发前，必须有Context和Stream，这个Context、Stream可以显式创建，也可以隐式创建。**隐式创建**的Context、Stream就是默认Context、默认Stream。

    默认Stream作为接口入参时，直接传NULL。

-   **默认Context**不允许用户执行aclrtGetCurrentContext或aclrtSetCurrentContext操作，也不允许执行aclrtDestroyContext操作。
-   **默认Context、默认Stream**一般适用于简单应用，用户仅需要一个Device的计算场景下。多线程应用程序建议使用显式创建的Context和Stream。

示例代码如下，仅供参考，不可以直接拷贝编译运行：

```
// ......
uint32_t numBlocks = 32;
uint64_t size = 1024;
void *devPtr = nullptr;
aclInit(nullptr);
aclrtSetDevice(0); 
/* 已经创建了一个默认Context，在默认Context中创建了一个默认Stream，并且在当前线程可用 */

......
aclrtMalloc(&devPtr, size );
myKernel<<<numBlocks, nullptr, nullptr>>>(devPtr);  // <<< >>>中第三参数nullptr表示在默认Stream上执行
aclrtSynchronizeStream(nullptr); 

/* 等待计算任务全部完成，用户根据需要获取计算任务的输出结果 */
......
aclrtResetDeviceForce(0);  // 释放Device 0，对应的默认Context及默认Stream生命周期也终止
```

## 编写高性能应用程序的建议<a name="section1676210288263"></a>

遵循如下基本原则：

1.  主机侧与Device侧执行异步执行。主机侧要能及时下发足够任务至Device，确保加速硬件始终处于计算状态。
2.  采用多Stream方式充分利用Device上不同种类硬件加速器实现并发执行。 如下图所示，CANN Runtime可以协同调度多种硬件加速器，不同代AI处理器支持的硬件加速器不同，需以实际硬件用户手册中的说明为准。

    ![](figures/多种硬件加速器.png)

推荐如下方式：

-   单线程中创建并使用多个Stream。如果单线程的性能足以满足向多个Stream下发任务，以充分利用Device的算力，建议采用单线程模式。
-   当单线程性能不足时，可以采用多线程模式来提升主机侧任务下发的性能。推荐每个线程创建并使用各自的Stream下发任务；不推荐多个线程并发向同一个Stream下发任务，这将引入锁操作，且多个线程间下发的任务是乱序的。
-   Stream上下发的单个任务占不满AI Core时，可以使用多Stream下发可并行执行的任务来充分利用AI Core资源。
-   AI处理器中包含多种硬件加速器，例如AI Core、AI CPU、DVPP（Digital Vision Pre-Processing）、Random（随机数生成器）等，这些硬件加速器对应不同类型的任务，建议多Stream的创建按照算子执行硬件划分。

