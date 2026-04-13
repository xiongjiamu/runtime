### 针对errmsg的整改做代码检视
使用git diff origin/master找到所有的整改点 
### 检查范围
D:\runtime\runtime\src\acl\acl_tdt_channel
D:\runtime\runtime\src\acl\acl_tdt_queue
D:\runtime\runtime\src\acl\aclrt_impl
D:\runtime\runtime\src\acl\common

### 检视要求
1. 不能同时上报用户和内部错误码
2. 上报错误码分类合理
3. 没有遗漏上报
4. 检视意见以注释的方式备注
5. errormessage描述结尾不带句号
6. 宏名是否合理，表述信息清晰
7. 作为c++专家，审视新增的宏名是否星系
8. 检查空格缩进
