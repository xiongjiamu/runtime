# 26. C++ API Routines

鏈珷鑺傛弿杩?`acl_rt_api.h` 澶存枃浠朵腑鎻愪緵鐨?C++ 鎵╁睍鎺ュ彛銆傝繖浜涙帴鍙ｅ湪 C++ 缂栬瘧鐜涓嬫彁渚涚被鍨嬪畨鍏ㄧ殑鍐呭瓨鎿嶄綔鍜岀畝鍖栫殑鎸囬拡绠＄悊鍔熻兘銆?
## 姒傝堪

`acl_rt_api.h` 鏄?CANN Runtime 鐨?C++ 鎵╁睍澶存枃浠讹紝鍖呭惈 `acl_rt.h` 澶存枃浠讹紙`#include "acl_rt_api.h"` 浼氳嚜鍔ㄥ寘鍚?`acl_rt.h`锛夈€傝澶存枃浠舵彁渚涗互涓嬩袱绫绘墿灞曪細

1. **鍑芥暟閲嶈浇**锛氫负鍘熸湁 C 鎺ュ彛鎻愪緵甯﹂澶栧弬鏁扮殑閲嶈浇鐗堟湰锛岀畝鍖栬皟鐢ㄦ祦绋嬨€?2. **妯℃澘灏佽**锛氶€氳繃妯℃澘鍙傛暟瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣滐紝閬垮厤鎵嬪姩绫诲瀷杞崲銆?
## 浣跨敤鍦烘櫙

C++ API 鐨勪富瑕佷娇鐢ㄥ満鏅寘鎷細

- **绫诲瀷瀹夊叏鐨勫唴瀛樻搷浣?*锛氶€氳繃妯℃澘鍙傛暟閬垮厤 `void**` 鐨勬墜鍔ㄧ被鍨嬭浆鎹紝缂栬瘧鍣ㄨ嚜鍔ㄦ帹瀵兼寚閽堢被鍨嬨€?- **绠€鍖栨寚閽堢鐞?*锛氭ā鏉垮皝瑁呰嚜鍔ㄥ鐞嗘寚閽堢被鍨嬭浆鎹紝鍑忓皯浠ｇ爜鍐椾綑銆?- **鎻愰珮寮€鍙戞晥鐜?*锛氬嚱鏁伴噸杞界畝鍖栨帴鍙ｈ皟鐢紝鏃犻渶鏄惧紡璋冪敤甯﹂澶栧弬鏁扮殑鐗堟湰銆?- **C++ 椤圭洰闆嗘垚**锛氶€傚悎 C++ 寮€鍙戠幆澧冿紝涓庣幇浠?C++ 缂栫▼椋庢牸鏇村鍚堛€?
## 鎺ュ彛鍒楄〃

鏈珷鑺傚寘鍚?23 涓帴鍙ｏ紝鍒嗕负鍑芥暟閲嶈浇鍜屾ā鏉垮皝瑁呬袱绫汇€?
### 鍑芥暟閲嶈浇鎺ュ彛

| 鎺ュ彛鍚?| 鍔熻兘璇存槑 | 瀵瑰簲鍩虹鎺ュ彛 |
| --- | --- | --- |
| [`aclrtSynchronizeDevice(int32_t timeout)`](#aclrtSynchronizeDevice-cpp) | 闃诲褰撳墠绾跨▼鐩村埌 Device 涓婃墍鏈変换鍔″畬鎴?| aclrtSynchronizeDeviceWithTimeout |
| [`aclrtSynchronizeStream(aclrtStream stream, int32_t timeout)`](#aclrtSynchronizeStream-cpp) | 闃诲褰撳墠绾跨▼鐩村埌鎸囧畾 Stream 涓墍鏈変换鍔″畬鎴?| aclrtSynchronizeStreamWithTimeout |
| [`aclrtSynchronizeEvent(aclrtEvent event, int32_t timeout)`](#aclrtSynchronizeEvent-cpp) | 闃诲褰撳墠绾跨▼鐩村埌鎸囧畾 Event 瀹屾垚 | aclrtSynchronizeEventWithTimeout |
| [`aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event, int32_t timeout)`](#aclrtStreamWaitEvent-cpp) | 鎸囧畾 Stream 绛夊緟 Event 瀹屾垚 | aclrtStreamWaitEventWithTimeout |
| [`aclrtCreateStream(aclrtStream *stream, uint32_t priority, uint32_t flag)`](#aclrtCreateStream-cpp) | 鍒涘缓甯︿紭鍏堢骇鍜屾爣蹇楃殑 Stream | aclrtCreateStreamWithConfig |
| [`aclrtCreateEvent(aclrtEvent *event, uint32_t flag)`](#aclrtCreateEvent-cpp) | 鍒涘缓甯︽爣蹇楃殑 Event | aclrtCreateEventExWithFlag |
| [`aclrtSetOpExecuteTimeOut(uint64_t timeout, uint64_t *actualTimeout)`](#aclrtSetOpExecuteTimeOut-cpp) | 璁剧疆绠楀瓙鎵ц瓒呮椂鏃堕棿 | aclrtSetOpExecuteTimeOutV2 |

### 妯℃澘灏佽鎺ュ彛

| 鎺ュ彛鍚?| 鍔熻兘璇存槑 | 妯℃澘鍙傛暟 |
| --- | --- | --- |
| [`aclrtMalloc(T **devPtr, size_t size, aclrtMallocConfig *cfg)`](#aclrtMalloc-cpp-1) | 鍦?Device 涓婂垎閰嶅唴瀛?| T锛氭寚閽堢被鍨?|
| [`aclrtMalloc(T **devPtr, size_t size, aclrtMemMallocPolicy policy, aclrtMallocConfig *cfg)`](#aclrtMalloc-cpp-2) | 鍦?Device 涓婂垎閰嶅唴瀛橈紙鎸囧畾绛栫暐锛?| T锛氭寚閽堢被鍨?|
| [`aclrtMallocHost(T **hostPtr, size_t size, aclrtMallocConfig *cfg)`](#aclrtMallocHost-cpp) | 鍦?Host 涓婂垎閰嶉攣椤靛唴瀛?| T锛氭寚閽堢被鍨?|
| [`aclrtMemcpy(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind)`](#aclrtMemcpy-cpp) | 瀹炵幇鍚屾鍐呭瓨澶嶅埗 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyAsync(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind, aclrtStream stream)`](#aclrtMemcpyAsync-cpp) | 瀹炵幇寮傛鍐呭瓨澶嶅埗 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpy2d(T *dst, size_t dpitch, const U *src, size_t spitch, size_t width, size_t height, aclrtMemcpyKind kind)`](#aclrtMemcpy2d-cpp) | 瀹炵幇 2D 鍚屾鍐呭瓨澶嶅埗 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpy2dAsync(T *dst, size_t dpitch, const U *src, size_t spitch, size_t width, size_t height, aclrtMemcpyKind kind, aclrtStream stream)`](#aclrtMemcpy2dAsync-cpp) | 瀹炵幇 2D 寮傛鍐呭瓨澶嶅埗 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex)`](#aclrtMemcpyBatch-cpp-1) | 瀹炵幇鎵归噺鍚屾鍐呭瓨澶嶅埗锛堝崟灞炴€э級 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr *attrs, size_t *attrsIndexes, size_t numAttrs, size_t *failIndex)`](#aclrtMemcpyBatch-cpp-2) | 瀹炵幇鎵归噺鍚屾鍐呭瓨澶嶅埗锛堝灞炴€э級 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-1) | 瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛堝崟灞炴€э級 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr *attrs, size_t *attrsIndexes, size_t numAttrs, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-2) | 瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛堝灞炴€э級 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-3) | 瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛堝甫澶辫触绱㈠紩锛?| T銆乁锛氭寚閽堢被鍨?|
| [`aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes, size_t numBatches, aclrtMemcpyBatchAttr *attrs, size_t *attrsIndexes, size_t numAttrs, size_t *failIndex, aclrtStream stream)`](#aclrtMemcpyBatchAsync-cpp-4) | 瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛堝畬鏁村弬鏁帮級 | T銆乁锛氭寚閽堢被鍨?|
| [`aclrtPointerGetAttributes(const T *ptr, aclrtPtrAttributes *attributes)`](#aclrtPointerGetAttributes-cpp) | 鑾峰彇鎸囬拡灞炴€?| T锛氭寚閽堢被鍨?|
| [`aclrtHostRegister(T *ptr, uint64_t size, aclrtHostRegisterType type, T **devPtr)`](#aclrtHostRegister-cpp-1) | 娉ㄥ唽 Host 鍐呭瓨骞惰幏鍙?Device 鎸囬拡 | T锛氭寚閽堢被鍨?|
| [`aclrtHostRegister(T *ptr, uint64_t size, uint32_t flag)`](#aclrtHostRegister-cpp-2) | 娉ㄥ唽 Host 鍐呭瓨 | T锛氭寚閽堢被鍨?|
| [`aclrtHostGetDevicePointer(T *pHost, T **pDevice, uint32_t flag)`](#aclrtHostGetDevicePointer-cpp) | 鑾峰彇 Host 鍐呭瓨瀵瑰簲鐨?Device 鎸囬拡 | T锛氭寚閽堢被鍨?|
| [`aclrtHostUnregister(T *ptr)`](#aclrtHostUnregister-cpp) | 鍙栨秷娉ㄥ唽 Host 鍐呭瓨 | T锛氭寚閽堢被鍨?|
| [`aclrtMemAllocManaged(T **devPtr, size_t size, uint32_t flags)`](#aclrtMemAllocManaged-cpp) | 鍒嗛厤缁熶竴鍐呭瓨 | T锛氭寚閽堢被鍨?|
| [`aclrtMemManagedPrefetchAsync(const T *ptr, size_t size, aclrtMemManagedLocation location, uint32_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync-cpp-1) | 棰勫彇缁熶竴鍐呭瓨鍒版寚瀹氫綅缃?| T锛氭寚閽堢被鍨?|
| [`aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count, aclrtMemManagedLocation prefetchLoc, uint64_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync-cpp-2) | 鎵归噺棰勫彇缁熶竴鍐呭瓨鍒版寚瀹氫綅缃?| T锛氭寚閽堢被鍨?|
| [`aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count, aclrtMemManagedLocation *prefetchLocs, size_t *prefetchLocIdxs, size_t numPrefetchLocs, uint64_t flags, aclrtStream stream)`](#aclrtMemManagedPrefetchAsync-cpp-3) | 鎵归噺棰勫彇缁熶竴鍐呭瓨鍒板涓綅缃?| T锛氭寚閽堢被鍨?|

---

## 鍑芥暟閲嶈浇鎺ュ彛璇︾粏璇存槑

<a id="aclrtSynchronizeDevice-cpp"></a>

### aclrtSynchronizeDevice锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtSynchronizeDevice(int32_t timeout)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

闃诲 Host 渚у綋鍓嶇嚎绋嬶紝鐩村埌 Device 涓婃墍鏈?Stream 涓殑浠诲姟閮藉畬鎴愶紝鏀寔璁剧疆瓒呮椂鏃堕棿銆?
鏈帴鍙ｆ槸 [`aclrtSynchronizeDeviceWithTimeout`](04_Device绠＄悊.md#aclrtSynchronizeDeviceWithTimeout) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰锛岀畝鍖栦簡鎺ュ彛璋冪敤銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| timeout | 杈撳叆 | 瓒呮椂鏃堕棿锛屽崟浣嶆绉掋€?br>鑻?timeout 鍙栧€煎ぇ浜?0锛屽綋绛夊緟鏃堕棿瓒呰繃 timeout 鏃讹紝鎺ュ彛浼氳繑鍥炶秴鏃堕敊璇爜锛涜嫢 timeout 鍙栧€煎皬浜庢垨绛変簬 0锛岃〃绀烘棤闄愮瓑寰咃紝鐩村埌 Device 涓婃墍鏈変换鍔″畬鎴愩€?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

- 鏈帴鍙ｅ彧鑳藉湪 Host 绔皟鐢ㄣ€?- 浠呮敮鎸佸湪鍗曡繘绋嬪満鏅笅浣跨敤銆?- 蹇洪』鍏堣皟鐢?[`aclrtSetDevice`](04_Device绠＄悊.md#aclrtSetDevice) 鎺ュ彛鎸囧畾鐢ㄤ簬璁＄畻鐨?Device銆?
<br>
<br>
<br>

<a id="aclrtSynchronizeStream-cpp"></a>

### aclrtSynchronizeStream锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtSynchronizeStream(aclrtStream stream, int32_t timeout)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

闃诲 Host 渚у綋鍓嶇嚎绋嬶紝鐩村埌鎸囧畾 Stream 涓殑鎵€鏈変换鍔￠兘瀹屾垚锛屾敮鎸佽缃秴鏃舵椂闂淬€?
鏈帴鍙ｆ槸 [`aclrtSynchronizeStreamWithTimeout`](06_Stream绠＄悊.md#aclrtSynchronizeStreamWithTimeout) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰锛岀畝鍖栦簡鎺ュ彛璋冪敤銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| stream | 杈撳叆 | Stream 鐨勬寚閽堛€傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|
| timeout | 杈撳叆 | 瓒呮椂鏃堕棿锛屽崟浣嶆绉掋€?br>鑻?timeout 鍙栧€煎ぇ浜?0锛屽綋绛夊緟鏃堕棿瓒呰繃 timeout 鏃讹紝鎺ュ彛浼氳繑鍥炶秴鏃堕敊璇爜锛涜嫢 timeout 鍙栧€煎皬浜庢垨绛変簬 0锛岃〃绀烘棤闄愮瓑寰咃紝鐩村埌 Stream 涓墍鏈変换鍔″畬鎴愩€?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtSynchronizeEvent-cpp"></a>

### aclrtSynchronizeEvent锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtSynchronizeEvent(aclrtEvent event, int32_t timeout)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

闃诲 Host 渚у綋鍓嶇嚎绋嬶紝鐩村埌鎸囧畾 Event 瀹屾垚锛屾敮鎸佽缃秴鏃舵椂闂淬€?
鏈帴鍙ｆ槸 [`aclrtSynchronizeEventWithTimeout`](07_Event绠＄悊.md#aclrtSynchronizeEventWithTimeout) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰锛岀畝鍖栦簡鎺ュ彛璋冪敤銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| event | 杈撳叆 | Event 鐨勬寚閽堛€傜被鍨嬪畾涔夎鍙傝 [`aclrtEvent`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtEvent)銆?|
| timeout | 杈撳叆 | 瓒呮椂鏃堕棿锛屽崟浣嶆绉掋€?br>鑻?timeout 鍙栧€煎ぇ浜?0锛屽綋绛夊緟鏃堕棿瓒呰繃 timeout 鏃讹紝鎺ュ彛浼氳繑鍥炶秴鏃堕敊璇爜锛涜嫢 timeout 鍙栧€煎皬浜庢垨绛変簬 0锛岃〃绀烘棤闄愮瓑寰咃紝鐩村埌 Event 瀹屾垚銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtStreamWaitEvent-cpp"></a>

### aclrtStreamWaitEvent锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event, int32_t timeout)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鎸囧畾 Stream 绛夊緟 Event 瀹屾垚锛屾敮鎸佽缃秴鏃舵椂闂淬€?
鏈帴鍙ｆ槸 [`aclrtStreamWaitEventWithTimeout`](06_Stream绠＄悊.md#aclrtStreamWaitEventWithTimeout) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰锛岀畝鍖栦簡鎺ュ彛璋冪敤銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| stream | 杈撳叆 | Stream 鐨勬寚閽堛€傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|
| event | 杈撳叆 | Event 鐨勬寚閽堛€傜被鍨嬪畾涔夎鍙傝 [`aclrtEvent`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtEvent)銆?|
| timeout | 杈撳叆 | 瓒呮椂鏃堕棿锛屽崟浣嶆绉掋€?br>鑻?timeout 鍙栧€煎ぇ浜?0锛屽綋绛夊緟鏃堕棿瓒呰繃 timeout 鏃讹紝鎺ュ彛浼氳繑鍥炶秴鏃堕敊璇爜锛涜嫢 timeout 鍙栧€煎皬浜庢垨绛変簬 0锛岃〃绀烘棤闄愮瓑寰呫€?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtCreateStream-cpp"></a>

### aclrtCreateStream锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtCreateStream(aclrtStream *stream, uint32_t priority, uint32_t flag)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍦ㄥ綋鍓嶈繘绋嬫垨绾跨▼涓垱寤?Stream锛屾敮鎸佽缃紭鍏堢骇鍜屾爣蹇椼€?
鏈帴鍙ｆ槸 [`aclrtCreateStreamWithConfig`](06_Stream绠＄悊.md#aclrtCreateStreamWithConfig) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰锛岀畝鍖栦簡鎺ュ彛璋冪敤銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| stream | 杈撳嚭 | Stream 鐨勬寚閽堛€傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|
| priority | 杈撳叆 | Stream 浼樺厛绾с€?br>鍙栧€艰寖鍥达細[0, 7]锛屾暟鍊艰秺澶т紭鍏堢骇瓒婇珮銆?|
| flag | 杈撳叆 | Stream 鍒涘缓鏍囧織銆傚綋鍓嶆敮鎸侊細<br>- 0锛氶粯璁ゅ€硷紝鍒涘缓鏅€?Stream<br>- 鍏朵粬鍊硷細棰勭暀锛屾殏涓嶆敮鎸?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

- 涓嶅悓鍨嬪彿鐨勭‖浠舵敮鎸佺殑 Stream 鏈€澶ф暟涓嶅悓锛岃鍙傝 [`aclrtCreateStream`](06_Stream绠＄悊.md#aclrtCreateStream) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtCreateEvent-cpp"></a>

### aclrtCreateEvent锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtCreateEvent(aclrtEvent *event, uint32_t flag)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍒涘缓 Event锛屾敮鎸佽缃爣蹇椼€?
鏈帴鍙ｆ槸 [`aclrtCreateEventExWithFlag`](07_Event绠＄悊.md#aclrtCreateEventExWithFlag) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰锛岀畝鍖栦簡鎺ュ彛璋冪敤銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| event | 杈撳嚭 | Event 鐨勬寚閽堛€傜被鍨嬪畾涔夎鍙傝 [`aclrtEvent`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtEvent)銆?|
| flag | 杈撳叆 | Event 鍒涘缓鏍囧織銆傚綋鍓嶆敮鎸侊細<br>- 0锛氶粯璁ゅ€硷紝鍒涘缓鏅€?Event<br>- 鍏朵粬鍊硷細棰勭暀锛屾殏涓嶆敮鎸?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtSetOpExecuteTimeOut-cpp"></a>

### aclrtSetOpExecuteTimeOut锛圕++ 閲嶈浇锛?
```cpp
aclError aclrtSetOpExecuteTimeOut(uint64_t timeout, uint64_t *actualTimeout)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

璁剧疆绠楀瓙鎵ц瓒呮椂鏃堕棿锛屽苟杩斿洖瀹為檯璁剧疆鐨勮秴鏃舵椂闂淬€?
鏈帴鍙ｆ槸 [`aclrtSetOpExecuteTimeOutV2`](24_鍏朵粬鎺ュ彛.md#aclrtSetOpExecuteTimeOutV2) 鎺ュ彛鐨?C++ 閲嶈浇鐗堟湰銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| timeout | 杈撳叆 | 绠楀瓙鎵ц瓒呮椂鏃堕棿锛屽崟浣嶆绉掋€?|
| actualTimeout | 杈撳嚭 | 瀹為檯璁剧疆鐨勮秴鏃舵椂闂达紝鍗曚綅姣銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

---

## 妯℃澘灏佽鎺ュ彛璇︾粏璇存槑

<a id="aclrtMalloc-cpp-1"></a>

### aclrtMalloc锛圕++ 妯℃澘锛岄粯璁ょ瓥鐣ワ級

```cpp
template <typename T>
aclError aclrtMalloc(T **devPtr, size_t size, aclrtMallocConfig *cfg = nullptr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍦?Device 涓婂垎閰嶅唴瀛橈紝浣跨敤榛樿鍐呭瓨鍒嗛厤绛栫暐锛坄ACL_MEM_MALLOC_HUGE_FIRST`锛夈€?
鏈帴鍙ｆ槸 [`aclrtMallocWithCfg`](11-01_璁惧鍐呭瓨鍒嗛厤涓庨噴鏀?md#aclrtMallocWithCfg) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| devPtr | 杈撳嚭 | Device 涓婂凡鍒嗛厤鍐呭瓨鐨勬寚閽堛€傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬶紝缂栬瘧鍣ㄨ嚜鍔ㄦ帹瀵肩被鍨嬨€?|
| size | 杈撳叆 | 鐢宠鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?br>size 涓嶈兘涓?0銆?|
| cfg | 杈撳叆 | 鍐呭瓨閰嶇疆淇℃伅銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMallocConfig`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMallocConfig)銆?br>榛樿鍊间负 nullptr锛屼笉鎸囧畾閰嶇疆銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

- 鍐呭瓨鍒嗛厤绛栫暐涓?`ACL_MEM_MALLOC_HUGE_FIRST`锛屼紭鍏堜娇鐢ㄥぇ椤靛唴瀛樸€?- 鍏朵粬绾︽潫璇峰弬瑙?[`aclrtMallocWithCfg`](11-01_璁惧鍐呭瓨鍒嗛厤涓庨噴鏀?md#aclrtMallocWithCfg) 鎺ュ彛銆?
<br>
<br>
<br>

<a id="aclrtMalloc-cpp-2"></a>

### aclrtMalloc锛圕++ 妯℃澘锛屾寚瀹氱瓥鐣ワ級

```cpp
template <typename T>
aclError aclrtMalloc(T **devPtr, size_t size, aclrtMemMallocPolicy policy, aclrtMallocConfig *cfg = nullptr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍦?Device 涓婂垎閰嶅唴瀛橈紝鏀寔鎸囧畾鍐呭瓨鍒嗛厤绛栫暐銆?
鏈帴鍙ｆ槸 [`aclrtMallocWithCfg`](11-01_璁惧鍐呭瓨鍒嗛厤涓庨噴鏀?md#aclrtMallocWithCfg) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| devPtr | 杈撳嚭 | Device 涓婂凡鍒嗛厤鍐呭瓨鐨勬寚閽堛€傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬶紝缂栬瘧鍣ㄨ嚜鍔ㄦ帹瀵肩被鍨嬨€?|
| size | 杈撳叆 | 鐢宠鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?br>size 涓嶈兘涓?0銆?|
| policy | 杈撳叆 | 鍐呭瓨鍒嗛厤瑙勫垯銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMemMallocPolicy`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemMallocPolicy)銆?|
| cfg | 杈撳叆 | 鍐呭瓨閰嶇疆淇℃伅銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMallocConfig`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMallocConfig)銆?br>榛樿鍊间负 nullptr锛屼笉鎸囧畾閰嶇疆銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMallocWithCfg`](11-01_璁惧鍐呭瓨鍒嗛厤涓庨噴鏀?md#aclrtMallocWithCfg) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMallocHost-cpp"></a>

### aclrtMallocHost锛圕++ 妯℃澘锛?
```cpp
template <typename T>
aclError aclrtMallocHost(T **hostPtr, size_t size, aclrtMallocConfig *cfg = nullptr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍦?Host 涓婂垎閰嶉攣椤靛唴瀛樸€?
鏈帴鍙ｆ槸 [`aclrtMallocHostWithCfg`](11-02_涓绘満鍐呭瓨绠＄悊.md#aclrtMallocHostWithCfg) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| hostPtr | 杈撳嚭 | Host 涓婂凡鍒嗛厤鍐呭瓨鐨勬寚閽堛€傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬶紝缂栬瘧鍣ㄨ嚜鍔ㄦ帹瀵肩被鍨嬨€?|
| size | 杈撳叆 | 鐢宠鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?|
| cfg | 杈撳叆 | 鍐呭瓨閰嶇疆淇℃伅銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMallocConfig`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMallocConfig)銆?br>榛樿鍊间负 nullptr锛屼笉鎸囧畾閰嶇疆銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtMemcpy-cpp"></a>

### aclrtMemcpy锛圕++ 妯℃澘锛?
```cpp
template <typename T, typename U>
aclError aclrtMemcpy(T *dst, size_t destMax, const U *src, size_t count, aclrtMemcpyKind kind)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鍚屾鍐呭瓨澶嶅埗銆?
鏈帴鍙ｆ槸 [`aclrtMemcpy`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpy) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dst | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMax | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鐨勬渶澶у唴瀛橀暱搴︼紝鍗曚綅 Byte銆?|
| src | 杈撳叆 | 婧愬唴瀛樺湴鍧€鎸囬拡銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| count | 杈撳叆 | 鍐呭瓨澶嶅埗鐨勯暱搴︼紝鍗曚綅 Byte銆?|
| kind | 杈撳叆 | 鍐呭瓨澶嶅埗鐨勭被鍨嬨€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyKind`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyKind)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpy`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpy) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyAsync-cpp"></a>

### aclrtMemcpyAsync锛圕++ 妯℃澘锛?
```cpp
template <typename T, typename U>
aclError aclrtMemcpyAsync(T *dst, size_t destMax, const U *src, size_t count,
                          aclrtMemcpyKind kind, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇寮傛鍐呭瓨澶嶅埗銆?
鏈帴鍙ｆ槸 [`aclrtMemcpyAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dst | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMax | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鐨勬渶澶у唴瀛橀暱搴︼紝鍗曚綅 Byte銆?|
| src | 杈撳叆 | 婧愬唴瀛樺湴鍧€鎸囬拡銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| count | 杈撳叆 | 鍐呭瓨澶嶅埗鐨勯暱搴︼紝鍗曚綅 Byte銆?|
| kind | 杈撳叆 | 鍐呭瓨澶嶅埗鐨勭被鍨嬨€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyKind`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyKind)銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц鍐呭瓨澶嶅埗浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyAsync) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpy2d-cpp"></a>

### aclrtMemcpy2d锛圕++ 妯℃澘锛?
```cpp
template <typename T, typename U>
aclError aclrtMemcpy2d(T *dst, size_t dpitch, const U *src, size_t spitch,
                       size_t width, size_t height, aclrtMemcpyKind kind)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鍚屾 2D 鍐呭瓨澶嶅埗锛屼富瑕佺敤浜庣煩闃垫暟鎹殑澶嶅埗銆?
鏈帴鍙ｆ槸 [`aclrtMemcpy2d`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpy2d) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dst | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| dpitch | 杈撳叆 | 鐩殑鍐呭瓨涓浉閭讳袱鍒楀悜閲忕殑鍦板潃璺濈銆?|
| src | 杈撳叆 | 婧愬唴瀛樺湴鍧€鎸囬拡銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| spitch | 杈撳叆 | 婧愬唴瀛樹腑鐩搁偦涓ゅ垪鍚戦噺鐨勫湴鍧€璺濈銆?|
| width | 杈撳叆 | 寰呭鍒剁殑鏁版嵁瀹藉害銆?|
| height | 杈撳叆 | 寰呭鍒剁殑鏁版嵁楂樺害銆?|
| kind | 杈撳叆 | 鍐呭瓨澶嶅埗鐨勭被鍨嬨€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyKind`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyKind)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpy2d`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpy2d) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpy2dAsync-cpp"></a>

### aclrtMemcpy2dAsync锛圕++ 妯℃澘锛?
```cpp
template <typename T, typename U>
aclError aclrtMemcpy2dAsync(T *dst, size_t dpitch, const U *src, size_t spitch,
                            size_t width, size_t height, aclrtMemcpyKind kind, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇寮傛 2D 鍐呭瓨澶嶅埗锛屼富瑕佺敤浜庣煩闃垫暟鎹殑澶嶅埗銆?
鏈帴鍙ｆ槸 [`aclrtMemcpy2dAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpy2dAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dst | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| dpitch | 杈撳叆 | 鐩殑鍐呭瓨涓浉閭讳袱鍒楀悜閲忕殑鍦板潃璺濈銆?|
| src | 杈撳叆 | 婧愬唴瀛樺湴鍧€鎸囬拡銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| spitch | 杈撳叆 | 婧愬唴瀛樹腑鐩搁偦涓ゅ垪鍚戦噺鐨勫湴鍧€璺濈銆?|
| width | 杈撳叆 | 寰呭鍒剁殑鏁版嵁瀹藉害銆?|
| height | 杈撳叆 | 寰呭鍒剁殑鏁版嵁楂樺害銆?|
| kind | 杈撳叆 | 鍐呭瓨澶嶅埗鐨勭被鍨嬨€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyKind`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyKind)銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц鍐呭瓨澶嶅埗浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpy2dAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpy2dAsync) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyBatch-cpp-1"></a>

### aclrtMemcpyBatch锛圕++ 妯℃澘锛屽崟灞炴€э級

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                          size_t numBatches, aclrtMemcpyBatchAttr attr, size_t *failIndex = nullptr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鎵归噺鍚屾鍐呭瓨澶嶅埗锛屼娇鐢ㄥ崟涓€鍐呭瓨澶嶅埗灞炴€с€?
鏈帴鍙ｆ槸 [`aclrtMemcpyBatchV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchV2) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€傞€傜敤浜庢墍鏈夊鍒舵搷浣滀娇鐢ㄧ浉鍚屽睘鎬х殑鍦烘櫙銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dsts | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMaxs | 杈撳叆 | 鍐呭瓨澶嶅埗鏈€澶ч暱搴︽暟缁勶紝鐢ㄤ簬瀛樻斁姣忎竴娈佃澶嶅埗鐨勫唴瀛樼殑鏈€澶ч暱搴︼紝鍗曚綅 Byte銆?|
| srcs | 杈撳叆 | 婧愬唴瀛樺湴鍧€鏁扮粍銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| sizes | 杈撳叆 | 鍐呭瓨澶嶅埗闀垮害鏁扮粍锛岀敤浜庡瓨鏀炬瘡涓€娈佃澶嶅埗鐨勫唴瀛樺ぇ灏忥紝鍗曚綅 Byte銆?|
| numBatches | 杈撳叆 | dsts銆乻rcs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| attr | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€с€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyBatchAttr`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyBatchAttr)銆?|
| failIndex | 杈撳嚭 | 棰勭暀鍙傛暟锛岄粯璁ゅ€间负 nullptr銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyBatchV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchV2) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyBatch-cpp-2"></a>

### aclrtMemcpyBatch锛圕++ 妯℃澘锛屽灞炴€э級

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatch(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                          size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                          size_t *attrsIndexes, size_t numAttrs, size_t *failIndex = nullptr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鎵归噺鍚屾鍐呭瓨澶嶅埗锛屾敮鎸佷负涓嶅悓澶嶅埗鎿嶄綔鎸囧畾涓嶅悓鐨勫睘鎬с€?
鏈帴鍙ｆ槸 [`aclrtMemcpyBatchV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchV2) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dsts | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMaxs | 杈撳叆 | 鍐呭瓨澶嶅埗鏈€澶ч暱搴︽暟缁勶紝鐢ㄤ簬瀛樻斁姣忎竴娈佃澶嶅埗鐨勫唴瀛樼殑鏈€澶ч暱搴︼紝鍗曚綅 Byte銆?|
| srcs | 杈撳叆 | 婧愬唴瀛樺湴鍧€鏁扮粍銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| sizes | 杈撳叆 | 鍐呭瓨澶嶅埗闀垮害鏁扮粍锛岀敤浜庡瓨鏀炬瘡涓€娈佃澶嶅埗鐨勫唴瀛樺ぇ灏忥紝鍗曚綅 Byte銆?|
| numBatches | 杈撳叆 | dsts銆乻rcs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| attrs | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€ф暟缁勩€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyBatchAttr`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyBatchAttr)銆?|
| attrsIndexes | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€х储寮曟暟缁勶紝鐢ㄤ簬鎸囧畾 attrs 鏁扮粍涓瘡涓潯鐩€傜敤鐨勫鍒惰寖鍥淬€?|
| numAttrs | 杈撳叆 | attrs 鍜?attrsIndexes 鏁扮粍鐨勯暱搴︺€?|
| failIndex | 杈撳嚭 | 棰勭暀鍙傛暟锛岄粯璁ゅ€间负 nullptr銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyBatchV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchV2) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-1"></a>

### aclrtMemcpyBatchAsync锛圕++ 妯℃澘锛屽崟灞炴€э級

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr attr, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛屼娇鐢ㄥ崟涓€鍐呭瓨澶嶅埗灞炴€с€?
鏈帴鍙ｆ槸 [`aclrtMemcpyBatchAsyncV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsyncV2) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dsts | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMaxs | 杈撳叆 | 鍐呭瓨澶嶅埗鏈€澶ч暱搴︽暟缁勶紝鐢ㄤ簬瀛樻斁姣忎竴娈佃澶嶅埗鐨勫唴瀛樼殑鏈€澶ч暱搴︼紝鍗曚綅 Byte銆?|
| srcs | 杈撳叆 | 婧愬唴瀛樺湴鍧€鏁扮粍銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| sizes | 杈撳叆 | 鍐呭瓨澶嶅埗闀垮害鏁扮粍锛岀敤浜庡瓨鏀炬瘡涓€娈佃澶嶅埗鐨勫唴瀛樺ぇ灏忥紝鍗曚綅 Byte銆?|
| numBatches | 杈撳叆 | dsts銆乻rcs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| attr | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€с€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyBatchAttr`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyBatchAttr)銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц鍐呭瓨澶嶅埗浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyBatchAsyncV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsyncV2) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-2"></a>

### aclrtMemcpyBatchAsync锛圕++ 妯℃澘锛屽灞炴€э級

```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                               size_t *attrsIndexes, size_t numAttrs, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛屾敮鎸佷负涓嶅悓澶嶅埗鎿嶄綔鎸囧畾涓嶅悓鐨勫睘鎬с€?
鏈帴鍙ｆ槸 [`aclrtMemcpyBatchAsyncV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsyncV2) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 鍜?`U` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dsts | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMaxs | 杈撳叆 | 鍐呭瓨澶嶅埗鏈€澶ч暱搴︽暟缁勶紝鐢ㄤ簬瀛樻斁姣忎竴娈佃澶嶅埗鐨勫唴瀛樼殑鏈€澶ч暱搴︼紝鍗曚綅 Byte銆?|
| srcs | 杈撳叆 | 婧愬唴瀛樺湴鍧€鏁扮粍銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| sizes | 杈撳叆 | 鍐呭瓨澶嶅埗闀垮害鏁扮粍锛岀敤浜庡瓨鏀炬瘡涓€娈佃澶嶅埗鐨勫唴瀛樺ぇ灏忥紝鍗曚綅 Byte銆?|
| numBatches | 杈撳叆 | dsts銆乻rcs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| attrs | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€ф暟缁勩€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyBatchAttr`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyBatchAttr)銆?|
| attrsIndexes | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€х储寮曟暟缁勶紝鐢ㄤ簬鎸囧畾 attrs 鏁扮粍涓瘡涓潯鐩€傜敤鐨勫鍒惰寖鍥淬€?|
| numAttrs | 杈撳叆 | attrs 鍜?attrsIndexes 鏁扮粍鐨勯暱搴︺€?|
| stream | 杈撳叆 | 鎸囧畾鎵ц鍐呭瓨澶嶅埗浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyBatchAsyncV2`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsyncV2) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-3"></a>

### aclrtMemcpyBatchAsync锛圕++ 妯℃澘锛屽崟灞炴€у甫澶辫触绱㈠紩锛?
```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr attr,
                               size_t *failIndex, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛屼娇鐢ㄥ崟涓€鍐呭瓨澶嶅埗灞炴€э紝鏀寔鑾峰彇澶辫触绱㈠紩銆?
鏈帴鍙ｆ槸 [`aclrtMemcpyBatchAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dsts | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMaxs | 杈撳叆 | 鍐呭瓨澶嶅埗鏈€澶ч暱搴︽暟缁勶紝鐢ㄤ簬瀛樻斁姣忎竴娈佃澶嶅埗鐨勫唴瀛樼殑鏈€澶ч暱搴︼紝鍗曚綅 Byte銆?|
| srcs | 杈撳叆 | 婧愬唴瀛樺湴鍧€鏁扮粍銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| sizes | 杈撳叆 | 鍐呭瓨澶嶅埗闀垮害鏁扮粍锛岀敤浜庡瓨鏀炬瘡涓€娈佃澶嶅埗鐨勫唴瀛樺ぇ灏忥紝鍗曚綅 Byte銆?|
| numBatches | 杈撳叆 | dsts銆乻rcs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| attr | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€с€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyBatchAttr`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyBatchAttr)銆?|
| failIndex | 杈撳嚭 | 鐢ㄤ簬鍙戠敓閿欒鏃舵寚绀哄嚭閿欑殑澶嶅埗椤逛笅鏍囥€傝嫢閿欒涓嶆秹鍙婄壒瀹氬鍒舵搷浣滐紝璇ュ€煎皢涓?SIZE_MAX銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц鍐呭瓨澶嶅埗浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyBatchAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsync) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtMemcpyBatchAsync-cpp-4"></a>

### aclrtMemcpyBatchAsync锛圕++ 妯℃澘锛屽灞炴€у甫澶辫触绱㈠紩锛?
```cpp
template <typename T, typename U>
aclError aclrtMemcpyBatchAsync(T **dsts, size_t *destMaxs, U **srcs, size_t *sizes,
                               size_t numBatches, aclrtMemcpyBatchAttr *attrs,
                               size_t *attrsIndexes, size_t numAttrs, size_t *failIndex,
                               aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

瀹炵幇鎵归噺寮傛鍐呭瓨澶嶅埗锛屾敮鎸佷负涓嶅悓澶嶅埗鎿嶄綔鎸囧畾涓嶅悓鐨勫睘鎬э紝骞惰幏鍙栧け璐ョ储寮曘€?
鏈帴鍙ｆ槸 [`aclrtMemcpyBatchAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛屾彁渚涘畬鏁村弬鏁版敮鎸併€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| dsts | 杈撳叆 | 鐩殑鍐呭瓨鍦板潃鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鐩殑鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| destMaxs | 杈撳叆 | 鍐呭瓨澶嶅埗鏈€澶ч暱搴︽暟缁勶紝鐢ㄤ簬瀛樻斁姣忎竴娈佃澶嶅埗鐨勫唴瀛樼殑鏈€澶ч暱搴︼紝鍗曚綅 Byte銆?|
| srcs | 杈撳叆 | 婧愬唴瀛樺湴鍧€鏁扮粍銆傛ā鏉垮弬鏁?`U` 鎸囧畾婧愭寚閽堟寚鍚戠殑鏁版嵁绫诲瀷銆?|
| sizes | 杈撳叆 | 鍐呭瓨澶嶅埗闀垮害鏁扮粍锛岀敤浜庡瓨鏀炬瘡涓€娈佃澶嶅埗鐨勫唴瀛樺ぇ灏忥紝鍗曚綅 Byte銆?|
| numBatches | 杈撳叆 | dsts銆乻rcs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| attrs | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€ф暟缁勩€傜被鍨嬪畾涔夎鍙傝 [`aclrtMemcpyBatchAttr`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemcpyBatchAttr)銆?|
| attrsIndexes | 杈撳叆 | 鍐呭瓨澶嶅埗灞炴€х储寮曟暟缁勶紝鐢ㄤ簬鎸囧畾 attrs 鏁扮粍涓瘡涓潯鐩€傜敤鐨勫鍒惰寖鍥淬€?|
| numAttrs | 杈撳叆 | attrs 鍜?attrsIndexes 鏁扮粍鐨勯暱搴︺€?|
| failIndex | 杈撳嚭 | 鐢ㄤ簬鍙戠敓閿欒鏃舵寚绀哄嚭閿欑殑澶嶅埗椤逛笅鏍囥€傝嫢閿欒涓嶆秹鍙婄壒瀹氬鍒舵搷浣滐紝璇ュ€煎皢涓?SIZE_MAX銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц鍐呭瓨澶嶅埗浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
#### 绾︽潫璇存槑

璇峰弬瑙?[`aclrtMemcpyBatchAsync`](11-03_鍐呭瓨鎷疯礉涓庤缃?md#aclrtMemcpyBatchAsync) 鎺ュ彛鐨勭害鏉熻鏄庛€?
<br>
<br>
<br>

<a id="aclrtPointerGetAttributes-cpp"></a>

### aclrtPointerGetAttributes锛圕++ 妯℃澘锛?
```cpp
template <typename T>
aclError aclrtPointerGetAttributes(const T *ptr, aclrtPtrAttributes *attributes)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鑾峰彇鎸囬拡灞炴€т俊鎭€?
鏈帴鍙ｆ槸 [`aclrtPointerGetAttributes`](11-05_缁熶竴瀵诲潃.md#aclrtPointerGetAttributes) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptr | 杈撳叆 | 鎸囬拡鍦板潃銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| attributes | 杈撳嚭 | 鎸囬拡灞炴€т俊鎭€傜被鍨嬪畾涔夎鍙傝 [`aclrtPtrAttributes`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtPtrAttributes)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtHostRegister-cpp-1"></a>

### aclrtHostRegister锛圕++ 妯℃澘锛岃繑鍥?Device 鎸囬拡锛?
```cpp
template <typename T>
aclError aclrtHostRegister(T *ptr, uint64_t size, aclrtHostRegisterType type, T **devPtr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

娉ㄥ唽 Host 鍐呭瓨骞惰繑鍥炲搴旂殑 Device 鎸囬拡銆?
鏈帴鍙ｆ槸 [`aclrtHostRegister`](11-05_缁熶竴瀵诲潃.md#aclrtHostRegister) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptr | 杈撳叆 | Host 鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| size | 杈撳叆 | 娉ㄥ唽鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?|
| type | 杈撳叆 | 娉ㄥ唽绫诲瀷銆傜被鍨嬪畾涔夎鍙傝 [`aclrtHostRegisterType`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtHostRegisterType)銆?|
| devPtr | 杈撳嚭 | 杩斿洖鐨?Device 鍐呭瓨鍦板潃鎸囬拡銆傜被鍨嬩笌杈撳叆鎸囬拡绫诲瀷鐩稿悓銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtHostRegister-cpp-2"></a>

### aclrtHostRegister锛圕++ 妯℃澘锛屼娇鐢ㄦ爣蹇楋級

```cpp
template <typename T>
aclError aclrtHostRegister(T *ptr, uint64_t size, uint32_t flag)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

娉ㄥ唽 Host 鍐呭瓨锛屼娇鐢ㄦ爣蹇楀弬鏁般€?
鏈帴鍙ｆ槸 [`aclrtHostRegisterV2`](11-05_缁熶竴瀵诲潃.md#aclrtHostRegisterV2) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptr | 杈撳叆 | Host 鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| size | 杈撳叆 | 娉ㄥ唽鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?|
| flag | 杈撳叆 | 娉ㄥ唽鏍囧織銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtHostGetDevicePointer-cpp"></a>

### aclrtHostGetDevicePointer锛圕++ 妯℃澘锛?
```cpp
template <typename T>
aclError aclrtHostGetDevicePointer(T *pHost, T **pDevice, uint32_t flag)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鑾峰彇 Host 鍐呭瓨瀵瑰簲鐨?Device 鎸囬拡銆?
鏈帴鍙ｆ槸 [`aclrtHostGetDevicePointer`](11-05_缁熶竴瀵诲潃.md#aclrtHostGetDevicePointer) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| pHost | 杈撳叆 | Host 鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| pDevice | 杈撳嚭 | 杩斿洖鐨?Device 鍐呭瓨鍦板潃鎸囬拡銆傜被鍨嬩笌杈撳叆鎸囬拡绫诲瀷鐩稿悓銆?|
| flag | 杈撳叆 | 棰勭暀鍙傛暟锛屽綋鍓嶅浐瀹氶厤缃负 0銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtHostUnregister-cpp"></a>

### aclrtHostUnregister锛圕++ 妯℃澘锛?
```cpp
template <typename T>
aclError aclrtHostUnregister(T *ptr)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍙栨秷娉ㄥ唽 Host 鍐呭瓨銆?
鏈帴鍙ｆ槸 [`aclrtHostUnregister`](11-05_缁熶竴瀵诲潃.md#aclrtHostUnregister) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptr | 杈撳叆 | Host 鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtMemAllocManaged-cpp"></a>

### aclrtMemAllocManaged锛圕++ 妯℃澘锛?
```cpp
template <typename T>
aclError aclrtMemAllocManaged(T **devPtr, size_t size, uint32_t flags = ACL_RT_MEM_ATTACH_GLOBAL)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鍒嗛厤缁熶竴鍐呭瓨锛屾敮鎸?Host 鍜?Device 缁熶竴璁块棶銆?
鏈帴鍙ｆ槸 [`aclrtMemAllocManaged`](11-05_缁熶竴瀵诲潃.md#aclrtMemAllocManaged) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| devPtr | 杈撳嚭 | 鍒嗛厤鐨勭粺涓€鍐呭瓨鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| size | 杈撳叆 | 鐢宠鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?|
| flags | 杈撳叆 | 鍐呭瓨闄勫姞鏍囧織銆傞粯璁ゅ€间负 `ACL_RT_MEM_ATTACH_GLOBAL`銆?br>绫诲瀷瀹氫箟璇峰弬瑙佺粺涓€鍐呭瓨鐩稿叧鏋氫妇鍊笺€?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync-cpp-1"></a>

### aclrtMemManagedPrefetchAsync锛圕++ 妯℃澘锛屽崟鎸囬拡锛?
```cpp
template <typename T>
aclError aclrtMemManagedPrefetchAsync(const T *ptr, size_t size,
                                      aclrtMemManagedLocation location, uint32_t flags, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

棰勫彇缁熶竴鍐呭瓨鍒版寚瀹氫綅缃€?
鏈帴鍙ｆ槸 [`aclrtMemManagedPrefetchAsync`](11-05_缁熶竴瀵诲潃.md#aclrtMemManagedPrefetchAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€氳繃妯℃澘鍙傛暟 `T` 瀹炵幇绫诲瀷瀹夊叏鐨勬寚閽堟搷浣溿€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptr | 杈撳叆 | 缁熶竴鍐呭瓨鍦板潃鎸囬拡銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| size | 杈撳叆 | 棰勫彇鍐呭瓨鐨勫ぇ灏忥紝鍗曚綅 Byte銆?|
| location | 杈撳叆 | 棰勫彇鐩爣浣嶇疆銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMemManagedLocation`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemManagedLocation)銆?|
| flags | 杈撳叆 | 棰勫彇鏍囧織锛岄鐣欏弬鏁帮紝褰撳墠鍥哄畾閰嶇疆涓?0銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц棰勫彇浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync-cpp-2"></a>

### aclrtMemManagedPrefetchBatchAsync锛圕++ 妯℃澘锛屽崟浣嶇疆锛?
```cpp
template <typename T>
aclError aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count,
                                           aclrtMemManagedLocation prefetchLoc,
                                           uint64_t flags, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鎵归噺棰勫彇缁熶竴鍐呭瓨鍒板悓涓€浣嶇疆銆?
鏈帴鍙ｆ槸 [`aclrtMemManagedPrefetchBatchAsync`](11-05_缁熶竴瀵诲潃.md#aclrtMemManagedPrefetchBatchAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛岄€傜敤浜庢墍鏈夐鍙栨搷浣滅洰鏍囩浉鍚屼綅缃殑鍦烘櫙銆?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptrs | 杈撳叆 | 缁熶竴鍐呭瓨鍦板潃鎸囬拡鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| sizes | 杈撳叆 | 棰勫彇鍐呭瓨澶у皬鏁扮粍锛屽崟浣?Byte銆?|
| count | 杈撳叆 | ptrs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| prefetchLoc | 杈撳叆 | 棰勫彇鐩爣浣嶇疆銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMemManagedLocation`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemManagedLocation)銆?|
| flags | 杈撳叆 | 棰勫彇鏍囧織锛岄鐣欏弬鏁帮紝褰撳墠鍥哄畾閰嶇疆涓?0銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц棰勫彇浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

<a id="aclrtMemManagedPrefetchAsync-cpp-3"></a>

### aclrtMemManagedPrefetchBatchAsync锛圕++ 妯℃澘锛屽浣嶇疆锛?
```cpp
template <typename T>
aclError aclrtMemManagedPrefetchBatchAsync(const T **ptrs, size_t *sizes, size_t count,
                                           aclrtMemManagedLocation *prefetchLocs,
                                           size_t *prefetchLocIdxs, size_t numPrefetchLocs,
                                           uint64_t flags, aclrtStream stream)
```

#### 浜у搧鏀寔鎯呭喌

| 浜у搧 | 鏄惁鏀寔 |
| --- | :---: |
| Ascend 950PR/Ascend 950DT | 鈭?|
| Atlas A3 璁粌绯诲垪浜у搧/Atlas A3 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|
| Atlas A2 璁粌绯诲垪浜у搧/Atlas A2 鎺ㄧ悊绯诲垪浜у搧 | 鈭?|

#### 鍔熻兘璇存槑

鎵归噺棰勫彇缁熶竴鍐呭瓨鍒板涓笉鍚屼綅缃€?
鏈帴鍙ｆ槸 [`aclrtMemManagedPrefetchBatchAsync`](11-05_缁熶竴瀵诲潃.md#aclrtMemManagedPrefetchBatchAsync) 鎺ュ彛鐨?C++ 妯℃澘灏佽锛屾敮鎸佷负涓嶅悓棰勫彇鎿嶄綔鎸囧畾涓嶅悓鐨勭洰鏍囦綅缃€?
#### 鍙傛暟璇存槑

| 鍙傛暟鍚?| 杈撳叆/杈撳嚭 | 璇存槑 |
| --- | :---: | --- |
| ptrs | 杈撳叆 | 缁熶竴鍐呭瓨鍦板潃鎸囬拡鏁扮粍銆傛ā鏉垮弬鏁?`T` 鎸囧畾鎸囬拡鎸囧悜鐨勬暟鎹被鍨嬨€?|
| sizes | 杈撳叆 | 棰勫彇鍐呭瓨澶у皬鏁扮粍锛屽崟浣?Byte銆?|
| count | 杈撳叆 | ptrs 鍜?sizes 鏁扮粍鐨勯暱搴︺€?|
| prefetchLocs | 杈撳叆 | 棰勫彇鐩爣浣嶇疆鏁扮粍銆傜被鍨嬪畾涔夎鍙傝 [`aclrtMemManagedLocation`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtMemManagedLocation)銆?|
| prefetchLocIdxs | 杈撳叆 | 棰勫彇浣嶇疆绱㈠紩鏁扮粍锛岀敤浜庢寚瀹?prefetchLocs 鏁扮粍涓瘡涓潯鐩€傜敤鐨勯鍙栬寖鍥淬€?|
| numPrefetchLocs | 杈撳叆 | prefetchLocs 鍜?prefetchLocIdxs 鏁扮粍鐨勯暱搴︺€?|
| flags | 杈撳叆 | 棰勫彇鏍囧織锛岄鐣欏弬鏁帮紝褰撳墠鍥哄畾閰嶇疆涓?0銆?|
| stream | 杈撳叆 | 鎸囧畾鎵ц棰勫彇浠诲姟鐨?Stream銆傜被鍨嬪畾涔夎鍙傝 [`aclrtStream`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclrtStream)銆?|

#### 杩斿洖鍊艰鏄?
杩斿洖 0 琛ㄧず鎴愬姛锛岃繑鍥炲叾浠栧€艰〃绀哄け璐ワ紝璇峰弬瑙?[`aclError`](25_鏁版嵁绫诲瀷鍙婂叾鎿嶄綔鎺ュ彛.md#aclError)銆?
<br>
<br>
<br>

---

## 浣跨敤绀轰緥

### 绀轰緥 1锛氫娇鐢ㄦā鏉垮垎閰嶇被鍨嬪畨鍏ㄧ殑 Device 鍐呭瓨

```cpp
#include "acl_rt_api.h"

// C++ 妯℃澘鏂瑰紡锛氳嚜鍔ㄧ被鍨嬫帹瀵?float *devPtr = nullptr;
aclError ret = aclrtMalloc(&devPtr, 1024 * sizeof(float));  // 鑷姩鎺ㄥ涓?float**
if (ret != ACL_SUCCESS) {
    // 閿欒澶勭悊
}

// 浣跨敤鍐呭瓨
// ...

// 閲婃斁鍐呭瓨
aclrtFree(devPtr);
```

### 绀轰緥 2锛氫娇鐢ㄦā鏉胯繘琛岀被鍨嬪畨鍏ㄧ殑鍐呭瓨澶嶅埗

```cpp
#include "acl_rt_api.h"

// Host 渚ф暟鎹?float hostData[100];
// Device 渚ф暟鎹?float *devData = nullptr;

aclrtMalloc(&devData, 100 * sizeof(float));

// C++ 妯℃澘鏂瑰紡锛氱被鍨嬪畨鍏ㄧ殑鍐呭瓨澶嶅埗
aclError ret = aclrtMemcpy(devData, 100 * sizeof(float),
                           hostData, 100 * sizeof(float),
                           ACL_MEMCPY_HOST_TO_DEVICE);
if (ret != ACL_SUCCESS) {
    // 閿欒澶勭悊
}
```

### 绀轰緥 3锛氫娇鐢ㄥ嚱鏁伴噸杞界畝鍖栧悓姝ョ瓑寰?
```cpp
#include "acl_rt_api.h"

aclrtStream stream;
aclrtCreateStream(&stream);

// 涓嬪彂浠诲姟鍒?stream
// ...

// C++ 閲嶈浇鏂瑰紡锛氱洿鎺ヤ紶鍏ヨ秴鏃跺弬鏁?aclError ret = aclrtSynchronizeStream(stream, 5000);  // 5绉掕秴鏃?if (ret != ACL_SUCCESS) {
    if (ret == ACL_ERROR_RT_TIMEOUT) {
        // 瓒呮椂澶勭悊
    } else {
        // 鍏朵粬閿欒澶勭悊
    }
}

aclrtDestroyStream(stream);
```

### 绀轰緥 4锛氫娇鐢ㄦā鏉挎壒閲忓唴瀛樺鍒?
```cpp
#include "acl_rt_api.h"

// 鎵归噺澶嶅埗锛氫粠 Host 鍒?Device
float *devPtrs[3];
float *hostPtrs[3];
size_t sizes[3] = {1024, 2048, 512};

// 鍒嗛厤 Device 鍐呭瓨
for (int i = 0; i < 3; i++) {
    aclrtMalloc(&devPtrs[i], sizes[i]);
}

// 鍑嗗 Host 鏁版嵁
for (int i = 0; i < 3; i++) {
    hostPtrs[i] = new float[sizes[i] / sizeof(float)];
}

// C++ 妯℃澘鏂瑰紡锛氭壒閲忓鍒?aclrtMemcpyBatchAttr attr;
attr.copyKind = ACL_MEMCPY_HOST_TO_DEVICE;

aclError ret = aclrtMemcpyBatch(devPtrs, sizes, hostPtrs, sizes, 3, attr);
if (ret != ACL_SUCCESS) {
    // 閿欒澶勭悊
}
```

### 绀轰緥 5锛氫娇鐢ㄦā鏉挎敞鍐?Host 鍐呭瓨

```cpp
#include "acl_rt_api.h"

// Host 渚у垎閰嶅唴瀛?float *hostPtr = new float[1000];

// C++ 妯℃澘鏂瑰紡锛氭敞鍐屽苟鑾峰彇 Device 鎸囬拡
float *devPtr = nullptr;
aclError ret = aclrtHostRegister(hostPtr, 1000 * sizeof(float),
                                 ACL_HOST_REGISTER_TYPE_DEV, &devPtr);
if (ret != ACL_SUCCESS) {
    // 閿欒澶勭悊
}

// 鐜板湪鍙互閫氳繃 devPtr 鍦?Device 渚ц闂鍐呭瓨
// ...

// 鍙栨秷娉ㄥ唽
aclrtHostUnregister(hostPtr);
delete[] hostPtr;
```

### 绀轰緥 6锛氫娇鐢ㄧ粺涓€鍐呭瓨妯℃澘鎺ュ彛

```cpp
#include "acl_rt_api.h"

// C++ 妯℃澘鏂瑰紡锛氬垎閰嶇粺涓€鍐呭瓨
float *managedPtr = nullptr;
aclError ret = aclrtMemAllocManaged(&managedPtr, 1024 * sizeof(float));
if (ret != ACL_SUCCESS) {
    // 閿欒澶勭悊
}

// 鍙互鍦?Host 鍜?Device 渚х粺涓€璁块棶
// Host 渚у垵濮嬪寲
for (int i = 0; i < 1024; i++) {
    managedPtr[i] = static_cast<float>(i);
}

// 棰勫彇鍒?Device
aclrtStream stream;
aclrtCreateStream(&stream);
aclrtMemManagedPrefetchAsync(managedPtr, 1024 * sizeof(float),
                             ACL_MEM_MANAGED_LOCATION_DEVICE, 0, stream);
aclrtSynchronizeStream(stream);

// Device 渚у鐞?// ...

// 閲婃斁鍐呭瓨
aclrtFree(managedPtr);
aclrtDestroyStream(stream);
```

---

## 浣跨敤绾︽潫

### 缂栬瘧鐜瑕佹眰

- 浠呭湪 C++ 缂栬瘧鐜涓嬪彲鐢紙`__cplusplus` 瀹忓畾涔夊瓨鍦ㄦ椂锛夈€?- C 缂栬瘧鐜涓嬶紝璇ュご鏂囦欢浠呭寘鍚?`acl_rt.h`锛屼笉鎻愪緵涓婅堪鎵╁睍鎺ュ彛銆?
### 妯℃澘鍙傛暟绾︽潫

- 妯℃澘鍙傛暟 `T` 鍜?`U` 蹇呴』鏄湁鏁堢被鍨嬶紝涓嶈兘鏄?`void`锛堥渶鏄惧紡鎸囧畾鍏蜂綋绫诲瀷锛夈€?- 缂栬瘧鍣ㄤ細鑷姩杩涜绫诲瀷鎺ㄥ锛岀‘淇濇寚閽堢被鍨嬪尮閰嶃€?
### 鎺ュ彛鍏煎鎬?
- 鎵€鏈?C++ 妯℃澘鎺ュ彛鍜屽嚱鏁伴噸杞芥帴鍙ｅ湪鍔熻兘涓婁笌瀵瑰簲鐨?C 鎺ュ彛瀹屽叏绛変环銆?- 鍙互鍦ㄥ悓涓€椤圭洰涓贩鐢?C 鎺ュ彛鍜?C++ 鎺ュ彛銆?- C++ 鎺ュ彛涓嶅紩鍏ラ澶栫殑鎬ц兘寮€閿€锛屼粎鎻愪緵绫诲瀷瀹夊叏鍜岃皟鐢ㄤ究鎹锋€с€
