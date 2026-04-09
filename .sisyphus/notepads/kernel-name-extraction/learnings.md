Kernel name extraction for Davinci tasks
- Davinci task kernel name sources:
  - AICORE/AIVEC: taskInfo.u.aicTaskInfo.kernel->Name_() // if non-null
  - AICPU: GetKernelNameForAiCpu(taskInfo, name) reads KERNEL_NAME from aicpuTaskInfo.funcName via ArgLoader
  - Helper GetTaskKernelName(taskInfo) consolidates both sources
- PrintErrorInfoForDavinciTask precedence:
  1) Prefer aicTaskInfo.kernel->Name_() for AICORE/AIVEC
  2) If AICPU: use GetKernelNameForAiCpu(...)
  3) Final override: if kernel pointer present, use kernel->GetCpuOpType() as final kernelName
- Relevant code surfaces:
  - TaskInfo structure: src/runtime/core/inc/task/task_info.hpp
    - union members: aicTaskInfo, aicpuTaskInfo
    - kernel access: taskInfo.u.aicTaskInfo.kernel or taskInfo.u.aicpuTaskInfo.kernel
  - Davinci helpers: src/runtime/core/src/task/task_info/davinci_kernel_task.cc
    - GetKernelNameForAiCpu(TaskInfo*, std::string&)
    - GetTaskKernelName(const TaskInfo*)
    - PrintErrorInfoForDavinciTask(TaskInfo*, uint32_t)
- Verification plan:
  - Unit test for AICORE/AIVEC path returns Name_()
  - Unit test for AICPU path returns GetKernelNameForAiCpu result
  - Test final override path with kernel->GetCpuOpType()
- Notepad wisdom:
  - Record field names and precedence to ensure future debug consistency
