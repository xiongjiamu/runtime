/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: op_factory.h
 * Create: 2022-11-28
 */

#ifndef RTS_ENGINE_OPS_KERNEL_STORE_OP_OP_FFTS_PLUS_FACTORY_H_
#define RTS_ENGINE_OPS_KERNEL_STORE_OP_OP_FFTS_PLUS_FACTORY_H_

#include <string>
#include <memory>
#include <map>
#include <functional>

#include "op.h"

namespace cce {
namespace runtime {
using OP_CREATOR_FUNC = std::function<std::shared_ptr<Op>(const ge::Node &, ge::RunContext &)>;

/**
 * manage all the op, support create op.
 */
class OpFftsPlusFactory {
public:
    static OpFftsPlusFactory &Instance();

    /**
     *  @brief create Op.
     *  @param [in] node share ptr of node
     *  @param [in] runContext run context
     *  @return not nullptr success
     *  @return nullptr fail
     */
    std::shared_ptr<Op> CreateOp(const ge::Node &node, ge::RunContext &runContext);

    /**
     *  @brief Register Op create function.
     *  @param [in] type Op type
     *  @param [in] func Op create func
     */
    void RegisterCreator(const std::string &type, const OP_CREATOR_FUNC &func);

    const std::vector<std::string> &GetAllOps()
    {
        return allOps_;
    }

    OpFftsPlusFactory(const OpFftsPlusFactory &) = delete;

    OpFftsPlusFactory &operator=(const OpFftsPlusFactory &) = delete;

    OpFftsPlusFactory(OpFftsPlusFactory &&) = delete;

    OpFftsPlusFactory &operator=(OpFftsPlusFactory &&) = delete;

private:
    OpFftsPlusFactory() = default;

    ~OpFftsPlusFactory() = default;

private:
    // the op creator funtion map
    std::map<std::string, OP_CREATOR_FUNC> opCreatorMap_;
    std::vector<std::string> allOps_;
};

class OpFftsPlusRegistrar {
public:
    OpFftsPlusRegistrar(const std::string &type, const OP_CREATOR_FUNC &func)
    {
        OpFftsPlusFactory::Instance().RegisterCreator(type, func);
    }

    ~OpFftsPlusRegistrar() = default;

    OpFftsPlusRegistrar(const OpFftsPlusRegistrar &) = delete;

    OpFftsPlusRegistrar &operator=(const OpFftsPlusRegistrar &) = delete;

    OpFftsPlusRegistrar(OpFftsPlusRegistrar &&) = delete;

    OpFftsPlusRegistrar &operator=(OpFftsPlusRegistrar &&) = delete;
};

#define REGISTER_OP_FFTS_PLUS_CREATOR(type, clazz)                                                   \
    std::shared_ptr<Op> Creator_##type##OpFftsPlus(const ge::Node &node, ge::RunContext &runContext) \
    {                                                                                                \
        try {                                                                                        \
            return std::make_shared<clazz>(node, runContext);                                        \
        } catch (...) {                                                                              \
            return nullptr;                                                                          \
        }                                                                                            \
    }                                                                                                \
    OpFftsPlusRegistrar g_##type##OpFftsPlus_creator(#type, Creator_##type##OpFftsPlus)
}  // namespace runtime
}  // namespace cce

#endif
