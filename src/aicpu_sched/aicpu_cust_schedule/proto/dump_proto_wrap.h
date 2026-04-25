/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 *
 * dump_proto_wrap.h -- C++ facade over protobuf-c-generated types for the
 * aicpu.dump and toolkit.dumpdata schemas. Mirrors the libprotobuf C++ API
 * surface (set_*, mutable_*, add_*, *_size(), Get(), iteration, ParseFrom*,
 * SerializeTo*, ByteSizeLong) used by the existing dump_task sources so the
 * call sites compile unchanged. Internal storage is owned by the wrappers;
 * Sync() rebuilds the C struct and pointer arrays before pack/unpack.
 *
 * NOTE: This wrapper is a compatibility layer. It is intentionally minimal
 * and only implements the subset of the protobuf C++ API actually used by
 * dump_task.{h,cpp} and dump_task_manager.cpp. New call sites should prefer
 * either the protobuf-c C API directly or extend this wrapper carefully.
 */
#ifndef AICPU_DUMP_PROTO_WRAP_H
#define AICPU_DUMP_PROTO_WRAP_H

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "dump_data.pb-c.h"
#include "op_mapping_info.pb-c.h"

namespace aicpu_dump_wrap_detail {
inline char *AssignString(const std::string &v, std::string &storage)
{
    storage = v;
    return const_cast<char *>(storage.c_str());
}

template <typename CType, typename WrapType>
class RepeatedPtrField {
public:
    using value_type = WrapType;

    int size() const noexcept { return static_cast<int>(items_.size()); }
    bool empty() const noexcept { return items_.empty(); }

    const WrapType &Get(int idx) const { return *items_.at(static_cast<size_t>(idx)); }
    WrapType *Mutable(int idx) { return items_.at(static_cast<size_t>(idx)).get(); }
    WrapType *Add()
    {
        items_.emplace_back(std::unique_ptr<WrapType>(new WrapType()));
        return items_.back().get();
    }
    void Add(WrapType &&v)
    {
        items_.emplace_back(std::unique_ptr<WrapType>(new WrapType(std::move(v))));
    }
    void Clear() { items_.clear(); }

    // Iterators.
    class const_iterator {
    public:
        using value_type = WrapType;
        const_iterator(const std::vector<std::unique_ptr<WrapType>> *v, size_t i) : v_(v), i_(i) {}
        const WrapType &operator*() const { return *(*v_)[i_]; }
        const WrapType *operator->() const { return (*v_)[i_].get(); }
        const_iterator &operator++() { ++i_; return *this; }
        bool operator!=(const const_iterator &o) const { return i_ != o.i_; }
        bool operator==(const const_iterator &o) const { return i_ == o.i_; }
    private:
        const std::vector<std::unique_ptr<WrapType>> *v_;
        size_t i_;
    };
    class iterator {
    public:
        using value_type = WrapType;
        iterator(std::vector<std::unique_ptr<WrapType>> *v, size_t i) : v_(v), i_(i) {}
        WrapType &operator*() const { return *(*v_)[i_]; }
        WrapType *operator->() const { return (*v_)[i_].get(); }
        iterator &operator++() { ++i_; return *this; }
        bool operator!=(const iterator &o) const { return i_ != o.i_; }
        bool operator==(const iterator &o) const { return i_ == o.i_; }
    private:
        std::vector<std::unique_ptr<WrapType>> *v_;
        size_t i_;
    };
    const_iterator begin() const { return const_iterator(&items_, 0); }
    const_iterator end() const { return const_iterator(&items_, items_.size()); }
    iterator begin() { return iterator(&items_, 0); }
    iterator end() { return iterator(&items_, items_.size()); }

    // For compatibility with internal Sync() builders in this wrapper.
    std::vector<std::unique_ptr<WrapType>> &storage() { return items_; }
    const std::vector<std::unique_ptr<WrapType>> &storage() const { return items_; }

private:
    std::vector<std::unique_ptr<WrapType>> items_;
};

template <typename T>
class RepeatedField {
public:
    int size() const noexcept { return static_cast<int>(items_.size()); }
    bool empty() const noexcept { return items_.empty(); }
    T Get(int idx) const { return items_.at(static_cast<size_t>(idx)); }
    void Set(int idx, T v) { items_.at(static_cast<size_t>(idx)) = v; }
    void Add(T v) { items_.push_back(v); }
    void Clear() { items_.clear(); }

    typename std::vector<T>::const_iterator begin() const { return items_.begin(); }
    typename std::vector<T>::const_iterator end() const { return items_.end(); }

    std::vector<T> &storage() { return items_; }
    const std::vector<T> &storage() const { return items_; }

private:
    std::vector<T> items_;
};
}  // namespace aicpu_dump_wrap_detail

namespace toolkit { namespace dumpdata {

// ---------------------------------------------------------------------------
// Enums
// ---------------------------------------------------------------------------
using OutputDataType = int32_t;
constexpr OutputDataType DT_UNDEFINED = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UNDEFINED;
constexpr OutputDataType DT_FLOAT = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT;
constexpr OutputDataType DT_FLOAT16 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT16;
constexpr OutputDataType DT_INT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_INT8;
constexpr OutputDataType DT_UINT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UINT8;
constexpr OutputDataType DT_INT16 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_INT16;
constexpr OutputDataType DT_UINT16 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UINT16;
constexpr OutputDataType DT_INT32 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_INT32;
constexpr OutputDataType DT_INT64 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_INT64;
constexpr OutputDataType DT_UINT32 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UINT32;
constexpr OutputDataType DT_UINT64 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UINT64;
constexpr OutputDataType DT_BOOL = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_BOOL;
constexpr OutputDataType DT_DOUBLE = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_DOUBLE;
constexpr OutputDataType DT_STRING = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_STRING;
constexpr OutputDataType DT_DUAL_SUB_INT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_DUAL_SUB_INT8;
constexpr OutputDataType DT_DUAL_SUB_UINT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_DUAL_SUB_UINT8;
constexpr OutputDataType DT_COMPLEX64 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_COMPLEX64;
constexpr OutputDataType DT_COMPLEX128 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_COMPLEX128;
constexpr OutputDataType DT_QINT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_QINT8;
constexpr OutputDataType DT_QINT16 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_QINT16;
constexpr OutputDataType DT_QINT32 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_QINT32;
constexpr OutputDataType DT_QUINT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_QUINT8;
constexpr OutputDataType DT_QUINT16 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_QUINT16;
constexpr OutputDataType DT_RESOURCE = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_RESOURCE;
constexpr OutputDataType DT_STRING_REF = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_STRING_REF;
constexpr OutputDataType DT_DUAL = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_DUAL;
constexpr OutputDataType DT_VARIANT = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_VARIANT;
constexpr OutputDataType DT_BF16 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_BF16;
constexpr OutputDataType DT_INT4 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_INT4;
constexpr OutputDataType DT_UINT1 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UINT1;
constexpr OutputDataType DT_INT2 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_INT2;
constexpr OutputDataType DT_UINT2 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_UINT2;
constexpr OutputDataType DT_COMPLEX32 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_COMPLEX32;
constexpr OutputDataType DT_HIFLOAT8 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_HIFLOAT8;
constexpr OutputDataType DT_FLOAT8_E5M2 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT8_E5M2;
constexpr OutputDataType DT_FLOAT8_E4M3FN = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT8_E4M3FN;
constexpr OutputDataType DT_FLOAT8_E8M0 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT8_E8M0;
constexpr OutputDataType DT_FLOAT6_E3M2 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT6_E3M2;
constexpr OutputDataType DT_FLOAT6_E2M3 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT6_E2M3;
constexpr OutputDataType DT_FLOAT4_E2M1 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT4_E2M1;
constexpr OutputDataType DT_FLOAT4_E1M2 = TOOLKIT__DUMPDATA__OUTPUT_DATA_TYPE__DT_FLOAT4_E1M2;

using OutputFormat = int32_t;

using BufferType = int32_t;

// ---------------------------------------------------------------------------
// Messages (forward declarations)
// ---------------------------------------------------------------------------
class OriginalOp;
class Shape;
class DimRange;
class OpOutput;
class OpInput;
class OpBuffer;
class OpAttr;
class Workspace;
class DumpData;

// ---------------------------------------------------------------------------
// Shape
// ---------------------------------------------------------------------------
class Shape {
public:
    Shape() { toolkit__dumpdata__shape__init(&impl_); }
    int dim_size() const { return dim_.size(); }
    uint64_t dim(int idx) const { return dim_.Get(idx); }
    void add_dim(uint64_t v) { dim_.Add(v); }
    void clear_dim() { dim_.Clear(); }
    aicpu_dump_wrap_detail::RepeatedField<uint64_t> &mutable_dim() { return dim_; }
    const aicpu_dump_wrap_detail::RepeatedField<uint64_t> &dim() const { return dim_; }

    Toolkit__Dumpdata__Shape *Sync()
    {
        toolkit__dumpdata__shape__init(&impl_);
        impl_.n_dim = dim_.storage().size();
        impl_.dim = dim_.storage().empty() ? nullptr : dim_.storage().data();
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__Shape &c)
    {
        dim_.Clear();
        for (size_t i = 0; i < c.n_dim; ++i) {
            dim_.Add(c.dim[i]);
        }
    }

private:
    Toolkit__Dumpdata__Shape impl_{};
    aicpu_dump_wrap_detail::RepeatedField<uint64_t> dim_;
};

// ---------------------------------------------------------------------------
// DimRange
// ---------------------------------------------------------------------------
class DimRange {
public:
    DimRange() { toolkit__dumpdata__dim_range__init(&impl_); }
    uint64_t dim_start() const { return impl_.dim_start; }
    void set_dim_start(uint64_t v) { impl_.dim_start = v; }
    uint64_t dim_end() const { return impl_.dim_end; }
    void set_dim_end(uint64_t v) { impl_.dim_end = v; }

    Toolkit__Dumpdata__DimRange *Sync()
    {
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__DimRange &c) { impl_ = c; }

private:
    Toolkit__Dumpdata__DimRange impl_{};
};

// ---------------------------------------------------------------------------
// OriginalOp
// ---------------------------------------------------------------------------
class OriginalOp {
public:
    OriginalOp() { toolkit__dumpdata__original_op__init(&impl_); }
    const char *name() const { return impl_.name ? impl_.name : ""; }
    void set_name(const std::string &v) { impl_.name = aicpu_dump_wrap_detail::AssignString(v, name_); }

    uint32_t output_index() const { return impl_.output_index; }
    void set_output_index(uint32_t v) { impl_.output_index = v; }

    OutputDataType data_type() const { return impl_.data_type; }
    void set_data_type(OutputDataType v) { impl_.data_type = static_cast<Toolkit__Dumpdata__OutputDataType>(v); }

    OutputFormat format() const { return impl_.format; }
    void set_format(OutputFormat v) { impl_.format = static_cast<Toolkit__Dumpdata__OutputFormat>(v); }

    Toolkit__Dumpdata__OriginalOp *Sync()
    {
        impl_.name = name_.empty() ? nullptr : const_cast<char *>(name_.c_str());
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__OriginalOp &c)
    {
        impl_ = c;
        name_ = (c.name != nullptr) ? c.name : "";
        impl_.name = name_.empty() ? nullptr : const_cast<char *>(name_.c_str());
    }

private:
    Toolkit__Dumpdata__OriginalOp impl_{};
    std::string name_;
};

// ---------------------------------------------------------------------------
// OpOutput
// ---------------------------------------------------------------------------
class OpOutput {
public:
    OpOutput() { toolkit__dumpdata__op_output__init(&impl_); }

    OutputDataType data_type() const { return impl_.data_type; }
    void set_data_type(OutputDataType v) { impl_.data_type = static_cast<Toolkit__Dumpdata__OutputDataType>(v); }
    OutputFormat format() const { return impl_.format; }
    void set_format(OutputFormat v) { impl_.format = static_cast<Toolkit__Dumpdata__OutputFormat>(v); }

    const Shape &shape() const { return shape_ ? *shape_ : DefaultShape(); }
    Shape *mutable_shape()
    {
        if (!shape_) shape_.reset(new Shape());
        return shape_.get();
    }
    const Shape &original_shape() const { return original_shape_ ? *original_shape_ : DefaultShape(); }
    Shape *mutable_original_shape()
    {
        if (!original_shape_) original_shape_.reset(new Shape());
        return original_shape_.get();
    }

    const OriginalOp &original_op() const { return original_op_ ? *original_op_ : DefaultOriginalOp(); }
    OriginalOp *mutable_original_op()
    {
        if (!original_op_) original_op_.reset(new OriginalOp());
        return original_op_.get();
    }

    const std::string &data() const { return data_; }
    void set_data(const std::string &v) { data_ = v; }
    void set_data(const void *p, size_t len) { data_.assign(static_cast<const char *>(p), len); }

    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }

    int32_t sub_format() const { return impl_.sub_format; }
    void set_sub_format(int32_t v) { impl_.sub_format = v; }

    uint64_t address() const { return impl_.address; }
    void set_address(uint64_t v) { impl_.address = v; }

    uint64_t offset() const { return impl_.offset; }
    void set_offset(uint64_t v) { impl_.offset = v; }

    int dim_range_size() const { return dim_range_.size(); }
    const DimRange &dim_range(int idx) const { return dim_range_.Get(idx); }
    DimRange *add_dim_range() { return dim_range_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__DimRange, DimRange> &dim_range() const { return dim_range_; }

    Toolkit__Dumpdata__OpOutput *Sync()
    {
        impl_.shape = shape_ ? shape_->Sync() : nullptr;
        impl_.original_shape = original_shape_ ? original_shape_->Sync() : nullptr;
        impl_.original_op = original_op_ ? original_op_->Sync() : nullptr;
        impl_.data.len = data_.size();
        impl_.data.data = data_.empty() ? nullptr : reinterpret_cast<uint8_t *>(const_cast<char *>(data_.data()));
        // dim_range
        dim_range_ptrs_.clear();
        for (auto &p : dim_range_.storage()) dim_range_ptrs_.push_back(p->Sync());
        impl_.n_dim_range = dim_range_ptrs_.size();
        impl_.dim_range = dim_range_ptrs_.empty() ? nullptr : dim_range_ptrs_.data();
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__OpOutput &c)
    {
        impl_ = c;
        if (c.shape) { shape_.reset(new Shape()); shape_->CopyFromC(*c.shape); }
        if (c.original_shape) { original_shape_.reset(new Shape()); original_shape_->CopyFromC(*c.original_shape); }
        if (c.original_op) { original_op_.reset(new OriginalOp()); original_op_->CopyFromC(*c.original_op); }
        data_.assign(reinterpret_cast<const char *>(c.data.data), c.data.len);
        dim_range_.Clear();
        for (size_t i = 0; i < c.n_dim_range; ++i) {
            auto *w = dim_range_.Add();
            w->CopyFromC(*c.dim_range[i]);
        }
    }

private:
    static const Shape &DefaultShape() { static Shape s; return s; }
    static const OriginalOp &DefaultOriginalOp() { static OriginalOp o; return o; }
    Toolkit__Dumpdata__OpOutput impl_{};
    std::unique_ptr<Shape> shape_;
    std::unique_ptr<Shape> original_shape_;
    std::unique_ptr<OriginalOp> original_op_;
    std::string data_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__DimRange, DimRange> dim_range_;
    std::vector<Toolkit__Dumpdata__DimRange *> dim_range_ptrs_;
};

// ---------------------------------------------------------------------------
// OpInput
// ---------------------------------------------------------------------------
class OpInput {
public:
    OpInput() { toolkit__dumpdata__op_input__init(&impl_); }

    OutputDataType data_type() const { return impl_.data_type; }
    void set_data_type(OutputDataType v) { impl_.data_type = static_cast<Toolkit__Dumpdata__OutputDataType>(v); }
    OutputFormat format() const { return impl_.format; }
    void set_format(OutputFormat v) { impl_.format = static_cast<Toolkit__Dumpdata__OutputFormat>(v); }

    const Shape &shape() const { return shape_ ? *shape_ : DefaultShape(); }
    Shape *mutable_shape()
    {
        if (!shape_) shape_.reset(new Shape());
        return shape_.get();
    }
    const Shape &original_shape() const { return original_shape_ ? *original_shape_ : DefaultShape(); }
    Shape *mutable_original_shape()
    {
        if (!original_shape_) original_shape_.reset(new Shape());
        return original_shape_.get();
    }

    const std::string &data() const { return data_; }
    void set_data(const std::string &v) { data_ = v; }
    void set_data(const void *p, size_t len) { data_.assign(static_cast<const char *>(p), len); }

    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }

    int32_t sub_format() const { return impl_.sub_format; }
    void set_sub_format(int32_t v) { impl_.sub_format = v; }

    uint64_t address() const { return impl_.address; }
    void set_address(uint64_t v) { impl_.address = v; }

    uint64_t offset() const { return impl_.offset; }
    void set_offset(uint64_t v) { impl_.offset = v; }

    uint32_t arg_index() const { return impl_.arg_index; }
    void set_arg_index(uint32_t v) { impl_.arg_index = v; }

    uint32_t input_type() const { return impl_.input_type; }
    void set_input_type(uint32_t v) { impl_.input_type = v; }

    Toolkit__Dumpdata__OpInput *Sync()
    {
        impl_.shape = shape_ ? shape_->Sync() : nullptr;
        impl_.original_shape = original_shape_ ? original_shape_->Sync() : nullptr;
        impl_.data.len = data_.size();
        impl_.data.data = data_.empty() ? nullptr : reinterpret_cast<uint8_t *>(const_cast<char *>(data_.data()));
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__OpInput &c)
    {
        impl_ = c;
        if (c.shape) { shape_.reset(new Shape()); shape_->CopyFromC(*c.shape); }
        if (c.original_shape) { original_shape_.reset(new Shape()); original_shape_->CopyFromC(*c.original_shape); }
        data_.assign(reinterpret_cast<const char *>(c.data.data), c.data.len);
    }

private:
    static const Shape &DefaultShape() { static Shape s; return s; }
    Toolkit__Dumpdata__OpInput impl_{};
    std::unique_ptr<Shape> shape_;
    std::unique_ptr<Shape> original_shape_;
    std::string data_;
};

// ---------------------------------------------------------------------------
// OpBuffer
// ---------------------------------------------------------------------------
class OpBuffer {
public:
    OpBuffer() { toolkit__dumpdata__op_buffer__init(&impl_); }
    BufferType buffer_type() const { return impl_.buffer_type; }
    void set_buffer_type(BufferType v) { impl_.buffer_type = static_cast<Toolkit__Dumpdata__BufferType>(v); }
    const std::string &data() const { return data_; }
    void set_data(const std::string &v) { data_ = v; }
    void set_data(const void *p, size_t len) { data_.assign(static_cast<const char *>(p), len); }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }

    Toolkit__Dumpdata__OpBuffer *Sync()
    {
        impl_.data.len = data_.size();
        impl_.data.data = data_.empty() ? nullptr : reinterpret_cast<uint8_t *>(const_cast<char *>(data_.data()));
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__OpBuffer &c)
    {
        impl_ = c;
        data_.assign(reinterpret_cast<const char *>(c.data.data), c.data.len);
    }

private:
    Toolkit__Dumpdata__OpBuffer impl_{};
    std::string data_;
};

// ---------------------------------------------------------------------------
// OpAttr
// ---------------------------------------------------------------------------
class OpAttr {
public:
    OpAttr() { toolkit__dumpdata__op_attr__init(&impl_); }
    const char *name() const { return impl_.name ? impl_.name : ""; }
    void set_name(const std::string &v) { impl_.name = aicpu_dump_wrap_detail::AssignString(v, name_); }
    const char *value() const { return impl_.value ? impl_.value : ""; }
    void set_value(const std::string &v) { impl_.value = aicpu_dump_wrap_detail::AssignString(v, value_); }

    Toolkit__Dumpdata__OpAttr *Sync()
    {
        impl_.name = name_.empty() ? nullptr : const_cast<char *>(name_.c_str());
        impl_.value = value_.empty() ? nullptr : const_cast<char *>(value_.c_str());
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__OpAttr &c)
    {
        impl_ = c;
        name_ = (c.name != nullptr) ? c.name : "";
        value_ = (c.value != nullptr) ? c.value : "";
    }

private:
    Toolkit__Dumpdata__OpAttr impl_{};
    std::string name_;
    std::string value_;
};

// ---------------------------------------------------------------------------
// Workspace (toolkit::dumpdata)
// ---------------------------------------------------------------------------
class Workspace {
public:
    using SpaceType = int32_t;
    static constexpr SpaceType LOG = TOOLKIT__DUMPDATA__WORKSPACE__SPACE_TYPE__LOG;

    Workspace() { toolkit__dumpdata__workspace__init(&impl_); }
    SpaceType type() const { return impl_.type; }
    void set_type(SpaceType v) { impl_.type = static_cast<Toolkit__Dumpdata__Workspace__SpaceType>(v); }
    const std::string &data() const { return data_; }
    void set_data(const std::string &v) { data_ = v; }
    void set_data(const void *p, size_t len) { data_.assign(static_cast<const char *>(p), len); }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }

    Toolkit__Dumpdata__Workspace *Sync()
    {
        impl_.data.len = data_.size();
        impl_.data.data = data_.empty() ? nullptr : reinterpret_cast<uint8_t *>(const_cast<char *>(data_.data()));
        return &impl_;
    }
    void CopyFromC(const Toolkit__Dumpdata__Workspace &c)
    {
        impl_ = c;
        data_.assign(reinterpret_cast<const char *>(c.data.data), c.data.len);
    }

private:
    Toolkit__Dumpdata__Workspace impl_{};
    std::string data_;
};

// ---------------------------------------------------------------------------
// DumpData
// ---------------------------------------------------------------------------
class DumpData {
public:
    DumpData() { toolkit__dumpdata__dump_data__init(&impl_); }

    void Clear() { *this = DumpData(); }

    const char *version() const { return impl_.version ? impl_.version : ""; }
    void set_version(const std::string &v) { impl_.version = aicpu_dump_wrap_detail::AssignString(v, version_); }

    uint64_t dump_time() const { return impl_.dump_time; }
    void set_dump_time(uint64_t v) { impl_.dump_time = v; }

    int output_size() const { return output_.size(); }
    const OpOutput &output(int idx) const { return output_.Get(idx); }
    OpOutput *mutable_output(int idx) { return output_.Mutable(idx); }
    OpOutput *add_output() { return output_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpOutput, OpOutput> &output() const { return output_; }

    int input_size() const { return input_.size(); }
    const OpInput &input(int idx) const { return input_.Get(idx); }
    OpInput *mutable_input(int idx) { return input_.Mutable(idx); }
    OpInput *add_input() { return input_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpInput, OpInput> &input() const { return input_; }

    int buffer_size() const { return buffer_.size(); }
    const OpBuffer &buffer(int idx) const { return buffer_.Get(idx); }
    OpBuffer *add_buffer() { return buffer_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpBuffer, OpBuffer> &buffer() const { return buffer_; }

    const char *op_name() const { return impl_.op_name ? impl_.op_name : ""; }
    void set_op_name(const std::string &v) { impl_.op_name = aicpu_dump_wrap_detail::AssignString(v, op_name_); }

    int attr_size() const { return attr_.size(); }
    const OpAttr &attr(int idx) const { return attr_.Get(idx); }
    OpAttr *add_attr() { return attr_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpAttr, OpAttr> &attr() const { return attr_; }

    int space_size() const { return space_.size(); }
    const Workspace &space(int idx) const { return space_.Get(idx); }
    Workspace *add_space() { return space_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__Workspace, Workspace> &space() const { return space_; }

    const char *dfx_message() const { return impl_.dfx_message ? impl_.dfx_message : ""; }
    void set_dfx_message(const std::string &v) { impl_.dfx_message = aicpu_dump_wrap_detail::AssignString(v, dfx_message_); }

    Toolkit__Dumpdata__DumpData *Sync()
    {
        impl_.version = version_.empty() ? nullptr : const_cast<char *>(version_.c_str());
        impl_.op_name = op_name_.empty() ? nullptr : const_cast<char *>(op_name_.c_str());
        impl_.dfx_message = dfx_message_.empty() ? nullptr : const_cast<char *>(dfx_message_.c_str());
        output_ptrs_.clear();
        for (auto &p : output_.storage()) output_ptrs_.push_back(p->Sync());
        impl_.n_output = output_ptrs_.size();
        impl_.output = output_ptrs_.empty() ? nullptr : output_ptrs_.data();
        input_ptrs_.clear();
        for (auto &p : input_.storage()) input_ptrs_.push_back(p->Sync());
        impl_.n_input = input_ptrs_.size();
        impl_.input = input_ptrs_.empty() ? nullptr : input_ptrs_.data();
        buffer_ptrs_.clear();
        for (auto &p : buffer_.storage()) buffer_ptrs_.push_back(p->Sync());
        impl_.n_buffer = buffer_ptrs_.size();
        impl_.buffer = buffer_ptrs_.empty() ? nullptr : buffer_ptrs_.data();
        attr_ptrs_.clear();
        for (auto &p : attr_.storage()) attr_ptrs_.push_back(p->Sync());
        impl_.n_attr = attr_ptrs_.size();
        impl_.attr = attr_ptrs_.empty() ? nullptr : attr_ptrs_.data();
        space_ptrs_.clear();
        for (auto &p : space_.storage()) space_ptrs_.push_back(p->Sync());
        impl_.n_space = space_ptrs_.size();
        impl_.space = space_ptrs_.empty() ? nullptr : space_ptrs_.data();
        return &impl_;
    }

    size_t ByteSizeLong()
    {
        return toolkit__dumpdata__dump_data__get_packed_size(Sync());
    }

    bool SerializeToArray(void *buf, int size)
    {
        if (buf == nullptr || size < 0) return false;
        size_t need = ByteSizeLong();
        if (static_cast<size_t>(size) < need) return false;
        size_t written = toolkit__dumpdata__dump_data__pack(Sync(), static_cast<uint8_t *>(buf));
        return written == need;
    }

    bool ParseFromArray(const void *buf, int size)
    {
        if (buf == nullptr || size < 0) return false;
        Toolkit__Dumpdata__DumpData *m =
            toolkit__dumpdata__dump_data__unpack(nullptr, static_cast<size_t>(size), static_cast<const uint8_t *>(buf));
        if (m == nullptr) return false;
        CopyFromC(*m);
        toolkit__dumpdata__dump_data__free_unpacked(m, nullptr);
        return true;
    }

    bool ParseFromString(const std::string &s)
    {
        return ParseFromArray(s.data(), static_cast<int>(s.size()));
    }

    std::string DebugString() const { return std::string(); }

    void CopyFromC(const Toolkit__Dumpdata__DumpData &c)
    {
        version_ = (c.version != nullptr) ? c.version : "";
        op_name_ = (c.op_name != nullptr) ? c.op_name : "";
        dfx_message_ = (c.dfx_message != nullptr) ? c.dfx_message : "";
        impl_.dump_time = c.dump_time;
        output_.Clear();
        for (size_t i = 0; i < c.n_output; ++i) {
            auto *w = output_.Add();
            w->CopyFromC(*c.output[i]);
        }
        input_.Clear();
        for (size_t i = 0; i < c.n_input; ++i) {
            auto *w = input_.Add();
            w->CopyFromC(*c.input[i]);
        }
        buffer_.Clear();
        for (size_t i = 0; i < c.n_buffer; ++i) {
            auto *w = buffer_.Add();
            w->CopyFromC(*c.buffer[i]);
        }
        attr_.Clear();
        for (size_t i = 0; i < c.n_attr; ++i) {
            auto *w = attr_.Add();
            w->CopyFromC(*c.attr[i]);
        }
        space_.Clear();
        for (size_t i = 0; i < c.n_space; ++i) {
            auto *w = space_.Add();
            w->CopyFromC(*c.space[i]);
        }
    }

private:
    Toolkit__Dumpdata__DumpData impl_{};
    std::string version_;
    std::string op_name_;
    std::string dfx_message_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpOutput, OpOutput> output_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpInput, OpInput> input_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpBuffer, OpBuffer> buffer_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__OpAttr, OpAttr> attr_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Toolkit__Dumpdata__Workspace, Workspace> space_;
    std::vector<Toolkit__Dumpdata__OpOutput *> output_ptrs_;
    std::vector<Toolkit__Dumpdata__OpInput *> input_ptrs_;
    std::vector<Toolkit__Dumpdata__OpBuffer *> buffer_ptrs_;
    std::vector<Toolkit__Dumpdata__OpAttr *> attr_ptrs_;
    std::vector<Toolkit__Dumpdata__Workspace *> space_ptrs_;
};

}}  // namespace toolkit::dumpdata


namespace aicpu { namespace dump {

using AddressType = int32_t;
constexpr AddressType TRADITIONAL_ADDR = AICPU__DUMP__ADDRESS_TYPE__TRADITIONAL_ADDR;
constexpr AddressType NOTILING_ADDR = AICPU__DUMP__ADDRESS_TYPE__NOTILING_ADDR;
constexpr AddressType RAW_ADDR = AICPU__DUMP__ADDRESS_TYPE__RAW_ADDR;

using BufferType = int32_t;

// DumpData enum (proto-level enum, not message)
enum DumpData : int32_t {
    TENSOR_DUMP_DATA = AICPU__DUMP__DUMP_DATA__TENSOR_DUMP_DATA,
    STATS_DUMP_DATA = AICPU__DUMP__DUMP_DATA__STATS_DUMP_DATA,
};

class Shape;
class DimRange;
class Workspace;
class Output;
class Input;
class OpBuffer;
class Op;
class OpAttr;
class RealAddressAndSize;
class Context;
class Task;
class OpMappingInfo;

class Shape {
public:
    Shape() { aicpu__dump__shape__init(&impl_); }
    int dim_size() const { return dim_.size(); }
    uint64_t dim(int idx) const { return dim_.Get(idx); }
    void add_dim(uint64_t v) { dim_.Add(v); }
    const aicpu_dump_wrap_detail::RepeatedField<uint64_t> &dim() const { return dim_; }

    Aicpu__Dump__Shape *Sync()
    {
        aicpu__dump__shape__init(&impl_);
        impl_.n_dim = dim_.storage().size();
        impl_.dim = dim_.storage().empty() ? nullptr : dim_.storage().data();
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__Shape &c)
    {
        dim_.Clear();
        for (size_t i = 0; i < c.n_dim; ++i) dim_.Add(c.dim[i]);
    }

private:
    Aicpu__Dump__Shape impl_{};
    aicpu_dump_wrap_detail::RepeatedField<uint64_t> dim_;
};

class DimRange {
public:
    DimRange() { aicpu__dump__dim_range__init(&impl_); }
    uint64_t dim_start() const { return impl_.dim_start; }
    void set_dim_start(uint64_t v) { impl_.dim_start = v; }
    uint64_t dim_end() const { return impl_.dim_end; }
    void set_dim_end(uint64_t v) { impl_.dim_end = v; }
    Aicpu__Dump__DimRange *Sync() { return &impl_; }
    void CopyFromC(const Aicpu__Dump__DimRange &c) { impl_ = c; }
private:
    Aicpu__Dump__DimRange impl_{};
};

class Workspace {
public:
    using SpaceType = int32_t;
    static constexpr SpaceType LOG = AICPU__DUMP__WORKSPACE__SPACE_TYPE__LOG;
    Workspace() { aicpu__dump__workspace__init(&impl_); }
    SpaceType type() const { return impl_.type; }
    void set_type(SpaceType v) { impl_.type = static_cast<Aicpu__Dump__Workspace__SpaceType>(v); }
    uint64_t data_addr() const { return impl_.data_addr; }
    void set_data_addr(uint64_t v) { impl_.data_addr = v; }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }
    Aicpu__Dump__Workspace *Sync() { return &impl_; }
    void CopyFromC(const Aicpu__Dump__Workspace &c) { impl_ = c; }
private:
    Aicpu__Dump__Workspace impl_{};
};

class Output {
public:
    Output() { aicpu__dump__output__init(&impl_); }
    int32_t data_type() const { return impl_.data_type; }
    void set_data_type(int32_t v) { impl_.data_type = v; }
    int32_t format() const { return impl_.format; }
    void set_format(int32_t v) { impl_.format = v; }
    const Shape &shape() const { return shape_ ? *shape_ : DefaultShape(); }
    Shape *mutable_shape() { if (!shape_) shape_.reset(new Shape()); return shape_.get(); }
    uint64_t address() const { return impl_.address; }
    void set_address(uint64_t v) { impl_.address = v; }
    const char *original_name() const { return impl_.original_name ? impl_.original_name : ""; }
    void set_original_name(const std::string &v) { impl_.original_name = aicpu_dump_wrap_detail::AssignString(v, original_name_); }
    int32_t original_output_index() const { return impl_.original_output_index; }
    void set_original_output_index(int32_t v) { impl_.original_output_index = v; }
    int32_t original_output_data_type() const { return impl_.original_output_data_type; }
    void set_original_output_data_type(int32_t v) { impl_.original_output_data_type = v; }
    int32_t original_output_format() const { return impl_.original_output_format; }
    void set_original_output_format(int32_t v) { impl_.original_output_format = v; }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }
    const Shape &origin_shape() const { return origin_shape_ ? *origin_shape_ : DefaultShape(); }
    Shape *mutable_origin_shape() { if (!origin_shape_) origin_shape_.reset(new Shape()); return origin_shape_.get(); }
    AddressType addr_type() const { return impl_.addr_type; }
    void set_addr_type(AddressType v) { impl_.addr_type = static_cast<Aicpu__Dump__AddressType>(v); }
    uint64_t offset() const { return impl_.offset; }
    void set_offset(uint64_t v) { impl_.offset = v; }
    int dim_range_size() const { return dim_range_.size(); }
    const DimRange &dim_range(int idx) const { return dim_range_.Get(idx); }
    DimRange *add_dim_range() { return dim_range_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__DimRange, DimRange> &dim_range() const { return dim_range_; }

    Aicpu__Dump__Output *Sync()
    {
        impl_.shape = shape_ ? shape_->Sync() : nullptr;
        impl_.origin_shape = origin_shape_ ? origin_shape_->Sync() : nullptr;
        impl_.original_name = original_name_.empty() ? nullptr : const_cast<char *>(original_name_.c_str());
        dim_range_ptrs_.clear();
        for (auto &p : dim_range_.storage()) dim_range_ptrs_.push_back(p->Sync());
        impl_.n_dim_range = dim_range_ptrs_.size();
        impl_.dim_range = dim_range_ptrs_.empty() ? nullptr : dim_range_ptrs_.data();
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__Output &c)
    {
        impl_ = c;
        original_name_ = (c.original_name != nullptr) ? c.original_name : "";
        if (c.shape) { shape_.reset(new Shape()); shape_->CopyFromC(*c.shape); }
        if (c.origin_shape) { origin_shape_.reset(new Shape()); origin_shape_->CopyFromC(*c.origin_shape); }
        dim_range_.Clear();
        for (size_t i = 0; i < c.n_dim_range; ++i) {
            auto *w = dim_range_.Add();
            w->CopyFromC(*c.dim_range[i]);
        }
    }

private:
    static const Shape &DefaultShape() { static Shape s; return s; }
    Aicpu__Dump__Output impl_{};
    std::unique_ptr<Shape> shape_;
    std::unique_ptr<Shape> origin_shape_;
    std::string original_name_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__DimRange, DimRange> dim_range_;
    std::vector<Aicpu__Dump__DimRange *> dim_range_ptrs_;
};

class Input {
public:
    Input() { aicpu__dump__input__init(&impl_); }
    int32_t data_type() const { return impl_.data_type; }
    void set_data_type(int32_t v) { impl_.data_type = v; }
    int32_t format() const { return impl_.format; }
    void set_format(int32_t v) { impl_.format = v; }
    const Shape &shape() const { return shape_ ? *shape_ : DefaultShape(); }
    Shape *mutable_shape() { if (!shape_) shape_.reset(new Shape()); return shape_.get(); }
    uint64_t address() const { return impl_.address; }
    void set_address(uint64_t v) { impl_.address = v; }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }
    const Shape &origin_shape() const { return origin_shape_ ? *origin_shape_ : DefaultShape(); }
    Shape *mutable_origin_shape() { if (!origin_shape_) origin_shape_.reset(new Shape()); return origin_shape_.get(); }
    AddressType addr_type() const { return impl_.addr_type; }
    void set_addr_type(AddressType v) { impl_.addr_type = static_cast<Aicpu__Dump__AddressType>(v); }
    uint64_t offset() const { return impl_.offset; }
    void set_offset(uint64_t v) { impl_.offset = v; }

    Aicpu__Dump__Input *Sync()
    {
        impl_.shape = shape_ ? shape_->Sync() : nullptr;
        impl_.origin_shape = origin_shape_ ? origin_shape_->Sync() : nullptr;
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__Input &c)
    {
        impl_ = c;
        if (c.shape) { shape_.reset(new Shape()); shape_->CopyFromC(*c.shape); }
        if (c.origin_shape) { origin_shape_.reset(new Shape()); origin_shape_->CopyFromC(*c.origin_shape); }
    }

private:
    static const Shape &DefaultShape() { static Shape s; return s; }
    Aicpu__Dump__Input impl_{};
    std::unique_ptr<Shape> shape_;
    std::unique_ptr<Shape> origin_shape_;
};

class OpBuffer {
public:
    OpBuffer() { aicpu__dump__op_buffer__init(&impl_); }
    BufferType buffer_type() const { return impl_.buffer_type; }
    void set_buffer_type(BufferType v) { impl_.buffer_type = static_cast<Aicpu__Dump__BufferType>(v); }
    uint64_t address() const { return impl_.address; }
    void set_address(uint64_t v) { impl_.address = v; }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }
    Aicpu__Dump__OpBuffer *Sync() { return &impl_; }
    void CopyFromC(const Aicpu__Dump__OpBuffer &c) { impl_ = c; }
private:
    Aicpu__Dump__OpBuffer impl_{};
};

class Op {
public:
    Op() { aicpu__dump__op__init(&impl_); }
    const char *op_name() const { return impl_.op_name ? impl_.op_name : ""; }
    void set_op_name(const std::string &v) { impl_.op_name = aicpu_dump_wrap_detail::AssignString(v, op_name_); }
    const char *op_type() const { return impl_.op_type ? impl_.op_type : ""; }
    void set_op_type(const std::string &v) { impl_.op_type = aicpu_dump_wrap_detail::AssignString(v, op_type_); }

    Aicpu__Dump__Op *Sync()
    {
        impl_.op_name = op_name_.empty() ? nullptr : const_cast<char *>(op_name_.c_str());
        impl_.op_type = op_type_.empty() ? nullptr : const_cast<char *>(op_type_.c_str());
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__Op &c)
    {
        op_name_ = (c.op_name != nullptr) ? c.op_name : "";
        op_type_ = (c.op_type != nullptr) ? c.op_type : "";
    }

private:
    Aicpu__Dump__Op impl_{};
    std::string op_name_;
    std::string op_type_;
};

class OpAttr {
public:
    OpAttr() { aicpu__dump__op_attr__init(&impl_); }
    const char *name() const { return impl_.name ? impl_.name : ""; }
    void set_name(const std::string &v) { impl_.name = aicpu_dump_wrap_detail::AssignString(v, name_); }
    const char *value() const { return impl_.value ? impl_.value : ""; }
    void set_value(const std::string &v) { impl_.value = aicpu_dump_wrap_detail::AssignString(v, value_); }
    Aicpu__Dump__OpAttr *Sync()
    {
        impl_.name = name_.empty() ? nullptr : const_cast<char *>(name_.c_str());
        impl_.value = value_.empty() ? nullptr : const_cast<char *>(value_.c_str());
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__OpAttr &c)
    {
        name_ = (c.name != nullptr) ? c.name : "";
        value_ = (c.value != nullptr) ? c.value : "";
    }
private:
    Aicpu__Dump__OpAttr impl_{};
    std::string name_;
    std::string value_;
};

class RealAddressAndSize {
public:
    RealAddressAndSize() { aicpu__dump__real_address_and_size__init(&impl_); }
    uint64_t address() const { return impl_.address; }
    void set_address(uint64_t v) { impl_.address = v; }
    uint64_t size() const { return impl_.size; }
    void set_size(uint64_t v) { impl_.size = v; }
    Aicpu__Dump__RealAddressAndSize *Sync() { return &impl_; }
    void CopyFromC(const Aicpu__Dump__RealAddressAndSize &c) { impl_ = c; }
private:
    Aicpu__Dump__RealAddressAndSize impl_{};
};

class Context {
public:
    Context() { aicpu__dump__context__init(&impl_); }
    uint32_t context_id() const { return impl_.context_id; }
    void set_context_id(uint32_t v) { impl_.context_id = v; }
    uint32_t thread_id() const { return impl_.thread_id; }
    void set_thread_id(uint32_t v) { impl_.thread_id = v; }
    int input_size() const { return input_.size(); }
    const RealAddressAndSize &input(int idx) const { return input_.Get(idx); }
    RealAddressAndSize *add_input() { return input_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__RealAddressAndSize, RealAddressAndSize> &input() const { return input_; }
    int output_size() const { return output_.size(); }
    const RealAddressAndSize &output(int idx) const { return output_.Get(idx); }
    RealAddressAndSize *add_output() { return output_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__RealAddressAndSize, RealAddressAndSize> &output() const { return output_; }

    Aicpu__Dump__Context *Sync()
    {
        input_ptrs_.clear();
        for (auto &p : input_.storage()) input_ptrs_.push_back(p->Sync());
        impl_.n_input = input_ptrs_.size();
        impl_.input = input_ptrs_.empty() ? nullptr : input_ptrs_.data();
        output_ptrs_.clear();
        for (auto &p : output_.storage()) output_ptrs_.push_back(p->Sync());
        impl_.n_output = output_ptrs_.size();
        impl_.output = output_ptrs_.empty() ? nullptr : output_ptrs_.data();
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__Context &c)
    {
        impl_.context_id = c.context_id;
        impl_.thread_id = c.thread_id;
        input_.Clear();
        for (size_t i = 0; i < c.n_input; ++i) {
            auto *w = input_.Add();
            w->CopyFromC(*c.input[i]);
        }
        output_.Clear();
        for (size_t i = 0; i < c.n_output; ++i) {
            auto *w = output_.Add();
            w->CopyFromC(*c.output[i]);
        }
    }

    std::string DebugString() const { return std::string(); }

private:
    Aicpu__Dump__Context impl_{};
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__RealAddressAndSize, RealAddressAndSize> input_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__RealAddressAndSize, RealAddressAndSize> output_;
    std::vector<Aicpu__Dump__RealAddressAndSize *> input_ptrs_;
    std::vector<Aicpu__Dump__RealAddressAndSize *> output_ptrs_;
};

class Task {
public:
    using TaskType = int32_t;
    static constexpr TaskType AICORE = AICPU__DUMP__TASK__TASK_TYPE__AICORE;
    static constexpr TaskType AICPU = AICPU__DUMP__TASK__TASK_TYPE__AICPU;
    static constexpr TaskType DEBUG = AICPU__DUMP__TASK__TASK_TYPE__DEBUG;
    static constexpr TaskType SDMA = AICPU__DUMP__TASK__TASK_TYPE__SDMA;
    static constexpr TaskType FFTSPLUS = AICPU__DUMP__TASK__TASK_TYPE__FFTSPLUS;

    Task() { aicpu__dump__task__init(&impl_); }

    uint32_t task_id() const { return impl_.task_id; }
    void set_task_id(uint32_t v) { impl_.task_id = v; }
    uint32_t stream_id() const { return impl_.stream_id; }
    void set_stream_id(uint32_t v) { impl_.stream_id = v; }
    const Op &op() const { return op_ ? *op_ : DefaultOp(); }
    Op *mutable_op() { if (!op_) op_.reset(new Op()); return op_.get(); }
    int output_size() const { return output_.size(); }
    const Output &output(int idx) const { return output_.Get(idx); }
    Output *add_output() { return output_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Output, Output> &output() const { return output_; }
    bool end_graph() const { return impl_.end_graph; }
    void set_end_graph(bool v) { impl_.end_graph = v; }
    int input_size() const { return input_.size(); }
    const Input &input(int idx) const { return input_.Get(idx); }
    Input *add_input() { return input_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Input, Input> &input() const { return input_; }
    int buffer_size() const { return buffer_.size(); }
    const OpBuffer &buffer(int idx) const { return buffer_.Get(idx); }
    OpBuffer *add_buffer() { return buffer_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__OpBuffer, OpBuffer> &buffer() const { return buffer_; }
    TaskType tasktype() const { return impl_.tasktype; }
    void set_tasktype(TaskType v) { impl_.tasktype = static_cast<Aicpu__Dump__Task__TaskType>(v); }
    uint32_t context_id() const { return impl_.context_id; }
    void set_context_id(uint32_t v) { impl_.context_id = v; }
    int attr_size() const { return attr_.size(); }
    const OpAttr &attr(int idx) const { return attr_.Get(idx); }
    OpAttr *add_attr() { return attr_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__OpAttr, OpAttr> &attr() const { return attr_; }
    int space_size() const { return space_.size(); }
    const Workspace &space(int idx) const { return space_.Get(idx); }
    Workspace *add_space() { return space_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Workspace, Workspace> &space() const { return space_; }
    int context_size() const { return context_.size(); }
    const Context &context(int idx) const { return context_.Get(idx); }
    Context *add_context() { return context_.Add(); }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Context, Context> &context() const { return context_; }
    uint32_t thread_id() const { return impl_.thread_id; }
    void set_thread_id(uint32_t v) { impl_.thread_id = v; }

    Aicpu__Dump__Task *Sync()
    {
        impl_.op = op_ ? op_->Sync() : nullptr;
        output_ptrs_.clear();
        for (auto &p : output_.storage()) output_ptrs_.push_back(p->Sync());
        impl_.n_output = output_ptrs_.size();
        impl_.output = output_ptrs_.empty() ? nullptr : output_ptrs_.data();
        input_ptrs_.clear();
        for (auto &p : input_.storage()) input_ptrs_.push_back(p->Sync());
        impl_.n_input = input_ptrs_.size();
        impl_.input = input_ptrs_.empty() ? nullptr : input_ptrs_.data();
        buffer_ptrs_.clear();
        for (auto &p : buffer_.storage()) buffer_ptrs_.push_back(p->Sync());
        impl_.n_buffer = buffer_ptrs_.size();
        impl_.buffer = buffer_ptrs_.empty() ? nullptr : buffer_ptrs_.data();
        attr_ptrs_.clear();
        for (auto &p : attr_.storage()) attr_ptrs_.push_back(p->Sync());
        impl_.n_attr = attr_ptrs_.size();
        impl_.attr = attr_ptrs_.empty() ? nullptr : attr_ptrs_.data();
        space_ptrs_.clear();
        for (auto &p : space_.storage()) space_ptrs_.push_back(p->Sync());
        impl_.n_space = space_ptrs_.size();
        impl_.space = space_ptrs_.empty() ? nullptr : space_ptrs_.data();
        context_ptrs_.clear();
        for (auto &p : context_.storage()) context_ptrs_.push_back(p->Sync());
        impl_.n_context = context_ptrs_.size();
        impl_.context = context_ptrs_.empty() ? nullptr : context_ptrs_.data();
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__Task &c)
    {
        impl_.task_id = c.task_id;
        impl_.stream_id = c.stream_id;
        impl_.end_graph = c.end_graph;
        impl_.tasktype = c.tasktype;
        impl_.context_id = c.context_id;
        impl_.thread_id = c.thread_id;
        if (c.op) { op_.reset(new Op()); op_->CopyFromC(*c.op); }
        output_.Clear();
        for (size_t i = 0; i < c.n_output; ++i) { auto *w = output_.Add(); w->CopyFromC(*c.output[i]); }
        input_.Clear();
        for (size_t i = 0; i < c.n_input; ++i) { auto *w = input_.Add(); w->CopyFromC(*c.input[i]); }
        buffer_.Clear();
        for (size_t i = 0; i < c.n_buffer; ++i) { auto *w = buffer_.Add(); w->CopyFromC(*c.buffer[i]); }
        attr_.Clear();
        for (size_t i = 0; i < c.n_attr; ++i) { auto *w = attr_.Add(); w->CopyFromC(*c.attr[i]); }
        space_.Clear();
        for (size_t i = 0; i < c.n_space; ++i) { auto *w = space_.Add(); w->CopyFromC(*c.space[i]); }
        context_.Clear();
        for (size_t i = 0; i < c.n_context; ++i) { auto *w = context_.Add(); w->CopyFromC(*c.context[i]); }
    }

    std::string DebugString() const { return std::string(); }

private:
    static const Op &DefaultOp() { static Op o; return o; }
    Aicpu__Dump__Task impl_{};
    std::unique_ptr<Op> op_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Output, Output> output_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Input, Input> input_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__OpBuffer, OpBuffer> buffer_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__OpAttr, OpAttr> attr_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Workspace, Workspace> space_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Context, Context> context_;
    std::vector<Aicpu__Dump__Output *> output_ptrs_;
    std::vector<Aicpu__Dump__Input *> input_ptrs_;
    std::vector<Aicpu__Dump__OpBuffer *> buffer_ptrs_;
    std::vector<Aicpu__Dump__OpAttr *> attr_ptrs_;
    std::vector<Aicpu__Dump__Workspace *> space_ptrs_;
    std::vector<Aicpu__Dump__Context *> context_ptrs_;
};

class OpMappingInfo {
public:
    // Mirrors libprotobuf-emitted oneof case enums.
    enum ModelNameParamCase : int { MODEL_NAME_PARAM_NOT_SET = 0, kModelName = 2 };
    enum ModelIdParamCase : int { MODEL_ID_PARAM_NOT_SET = 0, kModelId = 3 };
    enum StepIdCase : int { STEP_ID_NOT_SET = 0, kStepIdAddr = 4 };
    enum IterationsPerLoopCase : int { ITERATIONS_PER_LOOP_NOT_SET = 0, kIterationsPerLoopAddr = 5 };
    enum LoopCondCase : int { LOOP_COND_NOT_SET = 0, kLoopCondAddr = 6 };

    OpMappingInfo() { aicpu__dump__op_mapping_info__init(&impl_); }

    const char *dump_path() const { return impl_.dump_path ? impl_.dump_path : ""; }
    void set_dump_path(const std::string &v) { impl_.dump_path = aicpu_dump_wrap_detail::AssignString(v, dump_path_); }

    ModelNameParamCase model_name_param_case() const
    {
        return (impl_.model_name_param_case == AICPU__DUMP__OP_MAPPING_INFO__MODEL_NAME_PARAM_MODEL_NAME)
            ? kModelName : MODEL_NAME_PARAM_NOT_SET;
    }
    const char *model_name() const { return model_name_.c_str(); }
    void set_model_name(const std::string &v)
    {
        model_name_ = v;
        impl_.model_name_param_case = AICPU__DUMP__OP_MAPPING_INFO__MODEL_NAME_PARAM_MODEL_NAME;
        impl_.model_name = const_cast<char *>(model_name_.c_str());
    }

    ModelIdParamCase model_id_param_case() const
    {
        return (impl_.model_id_param_case == AICPU__DUMP__OP_MAPPING_INFO__MODEL_ID_PARAM_MODEL_ID)
            ? kModelId : MODEL_ID_PARAM_NOT_SET;
    }
    uint32_t model_id() const { return impl_.model_id; }
    void set_model_id(uint32_t v)
    {
        impl_.model_id_param_case = AICPU__DUMP__OP_MAPPING_INFO__MODEL_ID_PARAM_MODEL_ID;
        impl_.model_id = v;
    }

    StepIdCase step_id_case() const
    {
        return (impl_.step_id_case == AICPU__DUMP__OP_MAPPING_INFO__STEP_ID_STEP_ID_ADDR)
            ? kStepIdAddr : STEP_ID_NOT_SET;
    }
    uint64_t step_id_addr() const { return impl_.step_id_addr; }
    void set_step_id_addr(uint64_t v)
    {
        impl_.step_id_case = AICPU__DUMP__OP_MAPPING_INFO__STEP_ID_STEP_ID_ADDR;
        impl_.step_id_addr = v;
    }

    IterationsPerLoopCase iterations_per_loop_case() const
    {
        return (impl_.iterations_per_loop_case == AICPU__DUMP__OP_MAPPING_INFO__ITERATIONS_PER_LOOP_ITERATIONS_PER_LOOP_ADDR)
            ? kIterationsPerLoopAddr : ITERATIONS_PER_LOOP_NOT_SET;
    }
    uint64_t iterations_per_loop_addr() const { return impl_.iterations_per_loop_addr; }
    void set_iterations_per_loop_addr(uint64_t v)
    {
        impl_.iterations_per_loop_case = AICPU__DUMP__OP_MAPPING_INFO__ITERATIONS_PER_LOOP_ITERATIONS_PER_LOOP_ADDR;
        impl_.iterations_per_loop_addr = v;
    }

    LoopCondCase loop_cond_case() const
    {
        return (impl_.loop_cond_case == AICPU__DUMP__OP_MAPPING_INFO__LOOP_COND_LOOP_COND_ADDR)
            ? kLoopCondAddr : LOOP_COND_NOT_SET;
    }
    uint64_t loop_cond_addr() const { return impl_.loop_cond_addr; }
    void set_loop_cond_addr(uint64_t v)
    {
        impl_.loop_cond_case = AICPU__DUMP__OP_MAPPING_INFO__LOOP_COND_LOOP_COND_ADDR;
        impl_.loop_cond_addr = v;
    }

    uint32_t flag() const { return impl_.flag; }
    void set_flag(uint32_t v) { impl_.flag = v; }

    int task_size() const { return task_.size(); }
    const Task &task(int idx) const { return task_.Get(idx); }
    Task *add_task() { return task_.Add(); }
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Task, Task> *mutable_task() { return &task_; }
    const aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Task, Task> &task() const { return task_; }

    const char *dump_step() const { return impl_.dump_step ? impl_.dump_step : ""; }
    void set_dump_step(const std::string &v) { impl_.dump_step = aicpu_dump_wrap_detail::AssignString(v, dump_step_); }

    DumpData dump_data() const { return static_cast<DumpData>(impl_.dump_data); }
    void set_dump_data(DumpData v) { impl_.dump_data = static_cast<Aicpu__Dump__DumpData>(v); }

    Aicpu__Dump__OpMappingInfo *Sync()
    {
        impl_.dump_path = dump_path_.empty() ? nullptr : const_cast<char *>(dump_path_.c_str());
        impl_.dump_step = dump_step_.empty() ? nullptr : const_cast<char *>(dump_step_.c_str());
        if (impl_.model_name_param_case == AICPU__DUMP__OP_MAPPING_INFO__MODEL_NAME_PARAM_MODEL_NAME) {
            impl_.model_name = const_cast<char *>(model_name_.c_str());
        }
        task_ptrs_.clear();
        for (auto &p : task_.storage()) task_ptrs_.push_back(p->Sync());
        impl_.n_task = task_ptrs_.size();
        impl_.task = task_ptrs_.empty() ? nullptr : task_ptrs_.data();
        return &impl_;
    }
    void CopyFromC(const Aicpu__Dump__OpMappingInfo &c)
    {
        dump_path_ = (c.dump_path != nullptr) ? c.dump_path : "";
        dump_step_ = (c.dump_step != nullptr) ? c.dump_step : "";
        impl_.flag = c.flag;
        impl_.dump_data = c.dump_data;
        impl_.model_name_param_case = c.model_name_param_case;
        impl_.model_id_param_case = c.model_id_param_case;
        impl_.step_id_case = c.step_id_case;
        impl_.iterations_per_loop_case = c.iterations_per_loop_case;
        impl_.loop_cond_case = c.loop_cond_case;
        if (c.model_name_param_case == AICPU__DUMP__OP_MAPPING_INFO__MODEL_NAME_PARAM_MODEL_NAME) {
            model_name_ = (c.model_name != nullptr) ? c.model_name : "";
        }
        if (c.model_id_param_case == AICPU__DUMP__OP_MAPPING_INFO__MODEL_ID_PARAM_MODEL_ID) {
            impl_.model_id = c.model_id;
        }
        if (c.step_id_case == AICPU__DUMP__OP_MAPPING_INFO__STEP_ID_STEP_ID_ADDR) {
            impl_.step_id_addr = c.step_id_addr;
        }
        if (c.iterations_per_loop_case == AICPU__DUMP__OP_MAPPING_INFO__ITERATIONS_PER_LOOP_ITERATIONS_PER_LOOP_ADDR) {
            impl_.iterations_per_loop_addr = c.iterations_per_loop_addr;
        }
        if (c.loop_cond_case == AICPU__DUMP__OP_MAPPING_INFO__LOOP_COND_LOOP_COND_ADDR) {
            impl_.loop_cond_addr = c.loop_cond_addr;
        }
        task_.Clear();
        for (size_t i = 0; i < c.n_task; ++i) {
            auto *w = task_.Add();
            w->CopyFromC(*c.task[i]);
        }
    }

    bool ParseFromString(const std::string &s)
    {
        return ParseFromArray(s.data(), static_cast<int>(s.size()));
    }
    bool ParseFromArray(const void *buf, int size)
    {
        if (buf == nullptr || size < 0) return false;
        Aicpu__Dump__OpMappingInfo *m =
            aicpu__dump__op_mapping_info__unpack(nullptr, static_cast<size_t>(size), static_cast<const uint8_t *>(buf));
        if (m == nullptr) return false;
        CopyFromC(*m);
        aicpu__dump__op_mapping_info__free_unpacked(m, nullptr);
        return true;
    }
    size_t ByteSizeLong()
    {
        return aicpu__dump__op_mapping_info__get_packed_size(Sync());
    }
    bool SerializeToArray(void *buf, int size)
    {
        if (buf == nullptr || size < 0) return false;
        size_t need = ByteSizeLong();
        if (static_cast<size_t>(size) < need) return false;
        return aicpu__dump__op_mapping_info__pack(Sync(), static_cast<uint8_t *>(buf)) == need;
    }

    std::string DebugString() const { return std::string(); }

private:
    Aicpu__Dump__OpMappingInfo impl_{};
    std::string dump_path_;
    std::string dump_step_;
    std::string model_name_;
    aicpu_dump_wrap_detail::RepeatedPtrField<Aicpu__Dump__Task, Task> task_;
    std::vector<Aicpu__Dump__Task *> task_ptrs_;
};

}}  // namespace aicpu::dump

#endif  // AICPU_DUMP_PROTO_WRAP_H
