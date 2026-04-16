/**
 * 构建冒泡排序指令序列
 * @param fc 指令容器
 * @param funcCallPara 函数调用参数
 */
void ConstructBubbleSortFc(RtStarsBubbleSortFc &fc, const RtBubbleSortFcPara &funcCallPara)
{
    // 寄存器定义
    constexpr rtStarsCondIsaRegister_t r0 = RT_STARS_COND_ISA_REGISTER_R0;
    constexpr rtStarsCondIsaRegister_t r1 = RT_STARS_COND_ISA_REGISTER_R1;
    constexpr rtStarsCondIsaRegister_t r2 = RT_STARS_COND_ISA_REGISTER_R2;
    constexpr rtStarsCondIsaRegister_t r3 = RT_STARS_COND_ISA_REGISTER_R3;
    constexpr rtStarsCondIsaRegister_t r4 = RT_STARS_COND_ISA_REGISTER_R4;
    constexpr rtStarsCondIsaRegister_t r5 = RT_STARS_COND_ISA_REGISTER_R5;
    constexpr rtStarsCondIsaRegister_t r6 = RT_STARS_COND_ISA_REGISTER_R6;
    constexpr rtStarsCondIsaRegister_t r7 = RT_STARS_COND_ISA_REGISTER_R7;
    constexpr rtStarsCondIsaRegister_t r8 = RT_STARS_COND_ISA_REGISTER_R8;
    constexpr rtStarsCondIsaRegister_t r9 = RT_STARS_COND_ISA_REGISTER_R9;
    constexpr rtStarsCondIsaRegister_t r10 = RT_STARS_COND_ISA_REGISTER_R10;

    // 加载数组地址到 r1
    ConstructLLWI(r1, funcCallPara.arrayAddr, fc.llwiArrayAddr);
    ConstructLHWI(r1, funcCallPara.arrayAddr, fc.lhwiArrayAddr);

    // 加载数组长度到 r2
    ConstructLLWI(r2, funcCallPara.arrayLength, fc.llwiArrayLength);
    ConstructLHWI(r2, funcCallPara.arrayLength, fc.lhwiArrayLength);

    // 外循环计数器 i 初始化为 0 (r3)
    ConstructOpImmAndi(r0, r3, 0, RT_STARS_COND_ISA_OP_IMM_FUNC3_ADDI, fc.addiInitI);

    // 外循环: for (i = 0; i < n-1; i++)
    uint64_t outerLoopStart = offsetof(RtStarsBubbleSortFc, llwiInnerInit);
    outerLoopStart = outerLoopStart / sizeof(uint32_t);
    ConstructSetJumpPcFc(r7, outerLoopStart, fc.jumpOuterLoop);

    // 计算 n-1 到 r4
    ConstructOpImmAndi(r2, r4, 1, RT_STARS_COND_ISA_OP_IMM_FUNC3_ADDI, fc.addiNMinus1);

    // 检查 i < n-1，如果不成立跳转到结束
    uint64_t endOffset = offsetof(RtStarsBubbleSortFc, end);
    endOffset = endOffset / sizeof(uint32_t);
    ConstructBranch(r3, r4, RT_STARS_COND_ISA_BRANCH_FUNC3_BLTU, endOffset, fc.bltOuterLoop);

    // 内循环计数器 j 初始化为 0 (r5)
    ConstructOpImmAndi(r0, r5, 0, RT_STARS_COND_ISA_OP_IMM_FUNC3_ADDI, fc.addiInitJ);

    // 计算 n-1-i 到 r6
    ConstructOpOp(r4, r3, r6, RT_STARS_COND_ISA_OP_FUNC3_SUB, RT_STARS_COND_ISA_OP_FUNC7_SUB, fc.subNMinusI);

    // 内循环: for (j = 0; j < n-1-i; j++)
    uint64_t innerLoopStart = offsetof(RtStarsBubbleSortFc, ldrCurrent);
    innerLoopStart = innerLoopStart / sizeof(uint32_t);
    ConstructSetJumpPcFc(r8, innerLoopStart, fc.jumpInnerLoop);

    // 检查 j < n-1-i，如果不成立跳转到外循环增量
    uint64_t outerIncrementOffset = offsetof(RtStarsBubbleSortFc, addiIncrementI);
    outerIncrementOffset = outerIncrementOffset / sizeof(uint32_t);
    ConstructBranch(r5, r6, RT_STARS_COND_ISA_BRANCH_FUNC3_BLTU, outerIncrementOffset, fc.bltInnerLoop);

    // 加载当前元素 array[j] 到 r9
    ConstructLoad(r1, 0U, r9, RT_STARS_COND_ISA_LOAD_FUNC3_LDR, fc.ldrCurrent);

    // 加载下一个元素 array[j+1] 到 r10
    ConstructOpImmAndi(r5, r10, 1, RT_STARS_COND_ISA_OP_IMM_FUNC3_ADDI, fc.addiJPlus1);
    ConstructLoad(r1, r10, r10, RT_STARS_COND_ISA_LOAD_FUNC3_LDR, fc.ldrNext);

    // 比较 array[j] 和 array[j+1]
    uint64_t swapOffset = offsetof(RtStarsBubbleSortFc, swCurrent);
    swapOffset = swapOffset / sizeof(uint32_t);
    ConstructBranch(r9, r10, RT_STARS_COND_ISA_BRANCH_FUNC3_BGT, swapOffset, fc.bgtSwap);

    // 如果不需要交换，跳转到内循环增量
    uint64_t innerIncrementOffset = offsetof(RtStarsBubbleSortFc, addiIncrementJ);
    innerIncrementOffset = innerIncrementOffset / sizeof(uint32_t);
    ConstructBranch(r0, r0, RT_STARS_COND_ISA_BRANCH_FUNC3_BEQ, innerIncrementOffset, fc.beqNoSwap);

    // 交换元素
    ConstructStore(r1, r10, 0U, RT_STARS_COND_ISA_STORE_FUNC3_SD, fc.swCurrent);
    ConstructStore(r1, r9, r10, RT_STARS_COND_ISA_STORE_FUNC3_SD, fc.swNext);

    // 内循环增量 j++
    ConstructOpImmAndi(r5, r5, 1, RT_STARS_COND_ISA_OP_IMM_FUNC3_ADDI, fc.addiIncrementJ);

    // 跳回内循环开始
    ConstructSetJumpPcFc(r8, innerLoopStart, fc.jumpBackInner);
    ConstructBranch(r0, r0, RT_STARS_COND_ISA_BRANCH_FUNC3_BEQ, innerLoopStart, fc.beqBackInner);

    // 外循环增量 i++
    ConstructOpImmAndi(r3, r3, 1, RT_STARS_COND_ISA_OP_IMM_FUNC3_ADDI, fc.addiIncrementI);

    // 跳回外循环开始
    ConstructSetJumpPcFc(r7, outerLoopStart, fc.jumpBackOuter);
    ConstructBranch(r0, r0, RT_STARS_COND_ISA_OP_IMM_FUNC3_BEQ, outerLoopStart, fc.beqBackOuter);

    // 结束指令
    ConstructNop(fc.end);

    // 打印指令序列（调试用）
    const uint32_t *const cmd = RtPtrToPtr<const uint32_t *>(&fc);
    for (size_t i = 0UL; i < (sizeof(RtStarsBubbleSortFc) / sizeof(uint32_t)); i++) {
        RT_LOG(RT_LOG_DEBUG, "bubble sort instr[%zu]=0x%08x", i, *(cmd + i));
    }
}