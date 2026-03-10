# aclrtMemManagedAdvise
 	 
 	 ## 产品支持情况
 	 
 	 
 	 | 产品 | 是否支持 |
 	 | --- | --- |
 	 | Atlas A3 训练系列产品/Atlas A3 推理系列产品 | x |
 	 | Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |
 	 
 	 ## 功能说明
 	 
 	 实现对UVM内存的策略管理，可以向驱动提供关于数据访问模式和内存使用情况的建议。
 	 
 	 ## 函数原型
 	 
 	 ```
 	 aclError aclrtMemManagedAdvise(const void *const ptr, uint64_t size, aclrtMemManagedAdviseType advise, aclrtMemManagedLocation location)
 	 ```
 	 
 	 ## 参数说明
 	 
 	 
 	 | 参数名 | 输入/输出 | 说明 |
 	 | --- | --- | --- |
 	 | ptr | 输入 | 要设置属性的内存地址，范围必须在UVM内存范围之内 |
 	 | size | 输入 | 要设置属性的内存大小，单位Byte。<br>size不能为0，范围为(0,4T]。 |
 	 | advise | 输入 | 要设置的内存属性。<br>支持ACL_MEM_ADVISE_SET_READ_MOSTLY, ACL_MEM_ADVISE_UNSET_READ_MOSTLY, ACL_MEM_ADVISE_SET_PREFERRED_LOCATION, ACL_MEM_ADVISE_UNSET_PREFERRED_LOCATION, ACL_MEM_ADVISE_SET_ACCESSEDBY, ACL_MEM_ADVISE_UNSET_ACCESSEDBY|
     | location | 物理内存的位置信息 | location参数包含type和id两个成员 |
 	 
 	 ## 返回值说明
 	 
 	 返回0表示成功，返回其他值表示失败，请参见[aclError](aclError.md)。
 	 
 	 ## 约束说明