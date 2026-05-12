/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include <string>
#include <vector>
#include <unordered_map>

#define protected public
#define private public
#include "json/json.h"

using namespace NanoJson;

class JSON_EXTRA_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(JSON_EXTRA_TEST, JsonValueAssignments)
{
    JsonValue v;
    EXPECT_EQ(JsonValueType::INVALID, v.type);

    v = static_cast<int64_t>(-100);
    EXPECT_EQ(JsonValueType::INT, v.type);
    EXPECT_EQ(-100, v.GetValue<int64_t>());

    v = static_cast<int32_t>(123);
    EXPECT_EQ(JsonValueType::INT, v.type);
    EXPECT_EQ(123, v.GetValue<int32_t>());

    v = static_cast<uint64_t>(200);
    EXPECT_EQ(JsonValueType::UINT, v.type);
    EXPECT_EQ(200U, v.GetValue<uint64_t>());

    v = static_cast<uint32_t>(50);
    EXPECT_EQ(JsonValueType::UINT, v.type);
    EXPECT_EQ(50U, v.GetValue<uint32_t>());

    v = 3.14;
    EXPECT_EQ(JsonValueType::DOUBLE, v.type);
    EXPECT_DOUBLE_EQ(3.14, v.GetValue<double>());

    v = true;
    EXPECT_EQ(JsonValueType::BOOLEAN, v.type);
    EXPECT_TRUE(v.GetValue<bool>());

    JsonValue s;
    s = std::string("hello");
    EXPECT_EQ(JsonValueType::STRING, s.type);
    EXPECT_EQ("hello", s.GetValue<std::string>());
    s = std::string("world");
    EXPECT_EQ("world", s.GetValue<std::string>());

    JsonValue arrV;
    std::vector<int64_t> arr = {1, 2, 3};
    arrV = arr;
    EXPECT_EQ(JsonValueType::ARRAY, arrV.type);
    EXPECT_EQ(3U, arrV.GetValue<JsonArray>().size());

    JsonValue objV;
    std::unordered_map<std::string, int64_t> m{{"a", 1}, {"b", 2}};
    objV = m;
    EXPECT_EQ(JsonValueType::OBJECT, objV.type);
    EXPECT_EQ(2U, objV.GetValue<JsonObj>().size());

    JsonValue arr2;
    int64_t carr[] = {1, 2, 3};
    arr2 = carr;
    EXPECT_EQ(JsonValueType::ARRAY, arr2.type);
    EXPECT_EQ(3U, arr2.GetValue<JsonArray>().size());

    JsonValue arr3;
    arr3 = "literal_str";
    EXPECT_EQ(JsonValueType::STRING, arr3.type);
}

TEST_F(JSON_EXTRA_TEST, JsonValueGetters_InvalidType)
{
    JsonValue v;
    v.type = JsonValueType::INVALID;
    EXPECT_EQ(false, v.GetValue<bool>());
    EXPECT_DOUBLE_EQ(0.0, v.GetValue<double>());
    EXPECT_EQ(0, v.GetValue<int64_t>());
    EXPECT_EQ(0U, v.GetValue<uint64_t>());
    EXPECT_EQ(0, v.GetValue<int32_t>());
    EXPECT_EQ(0U, v.GetValue<uint32_t>());
    EXPECT_EQ(nullptr, v.GetValue<void *>());
    EXPECT_EQ("", v.GetValue<std::string>());
    EXPECT_TRUE(v.GetValue<JsonArray>().empty());
    EXPECT_TRUE(v.GetValue<JsonObj>().empty());
}

TEST_F(JSON_EXTRA_TEST, JsonValueGetters_TypeMismatch)
{
    JsonValue v;
    v = static_cast<int64_t>(1);
    EXPECT_DOUBLE_EQ(0.0, v.GetValue<double>());
    EXPECT_EQ("", v.GetValue<std::string>());
    EXPECT_TRUE(v.GetValue<JsonArray>().empty());
    EXPECT_TRUE(v.GetValue<JsonObj>().empty());

    JsonValue nullV(JsonValueType::NULL_TYPE);
    EXPECT_EQ(nullptr, nullV.GetValue<void *>());
}

TEST_F(JSON_EXTRA_TEST, JsonValueContains)
{
    JsonValue v;
    EXPECT_FALSE(v.Contains("key"));

    JsonValue arr(JsonValueType::ARRAY);
    EXPECT_FALSE(arr.Contains("key"));

    Json j;
    j["k1"] = static_cast<int64_t>(1);
    EXPECT_TRUE(j.GetJsonValue().Contains("k1"));
    EXPECT_FALSE(j.GetJsonValue().Contains("missing"));
}

TEST_F(JSON_EXTRA_TEST, JsonValueOperators)
{
    Json j;
    j["k1"] = static_cast<int64_t>(1);
    EXPECT_TRUE(j.Contains("k1"));
    j["k2"] = std::string("v2");
    EXPECT_TRUE(j.Contains("k2"));

    JsonValue arr;
    arr.SetArraySize(3);
    EXPECT_EQ(JsonValueType::ARRAY, arr.type);

    JsonValue val;
    val = static_cast<int64_t>(42);
    arr.PushBack(val);
    EXPECT_EQ(4U, arr.GetValue<JsonArray>().size());

    JsonValue bad;
    bad.SetArraySize(3);
    bad.SetArraySize(3);  // 2nd call should warn but not crash

    JsonValue notArr;
    notArr.type = JsonValueType::INT;
    JsonValue v2;
    notArr.PushBack(v2);

    JsonValue arrNoMem(JsonValueType::ARRAY);
    arrNoMem.value.arrayValue = nullptr;
    arrNoMem.PushBack(val);

    JsonValue invalidArr;
    JsonValue r = invalidArr[size_t(0)];
    (void)r;

    JsonValue arrFull;
    arrFull.SetArraySize(2);
    JsonValue &el = arrFull[size_t(5)];
    (void)el;
}

TEST_F(JSON_EXTRA_TEST, OperatorParentheses)
{
    JsonValue v;
    v = static_cast<int64_t>(42);
    EXPECT_EQ("42", v());

    JsonValue s;
    s = std::string("abc");
    EXPECT_EQ("\"abc\"", s());

    JsonValue b;
    b = true;
    EXPECT_EQ("true", b());

    JsonValue n(JsonValueType::NULL_TYPE);
    EXPECT_EQ("null", n());

    JsonValue uintV;
    uintV = static_cast<uint64_t>(100);
    EXPECT_EQ("100", uintV());

    JsonValue dv;
    dv = 1.5;
    EXPECT_NE("", dv());

    JsonValue invalid;
    EXPECT_EQ("", invalid());
}

TEST_F(JSON_EXTRA_TEST, JsonParseAndSerialize)
{
    Json j;
    j["name"] = std::string("test");
    j["num"] = static_cast<int64_t>(10);
    std::string s = j.ToString();
    EXPECT_NE(std::string::npos, s.find("name"));
    EXPECT_NE(std::string::npos, s.find("test"));

    Json j2;
    EXPECT_NO_THROW(j2.Parse("{\"a\":1,\"b\":\"v\",\"c\":true,\"d\":null,\"e\":3.14}"));
    EXPECT_TRUE(j2.Contains("a"));
    EXPECT_TRUE(j2.Contains("b"));
    EXPECT_TRUE(j2.Contains("c"));
    EXPECT_FALSE(j2.Contains("missing"));

    Json j3;
    EXPECT_NO_THROW(j3.Parse("{\"arr\":[1,2,3],\"obj\":{\"inner\":\"x\"}}"));

    Json j4;
    EXPECT_THROW(j4.Parse(""), std::runtime_error);

    Json j5;
    EXPECT_THROW(j5.Parse("not json"), std::runtime_error);

    Json j6;
    EXPECT_THROW(j6.Parse(std::string(2 * 1024 * 1024, 'a')), std::runtime_error);

    Json j7;
    j7["x"] = static_cast<int64_t>(1);
    j7["y"] = static_cast<int64_t>(2);
    j7.RemoveByKey("x");
    EXPECT_FALSE(j7.Contains("x"));
    EXPECT_TRUE(j7.Contains("y"));
    j7.RemoveByKey("nonexistent");

    JsonValue inner;
    inner = static_cast<int64_t>(99);
    JsonValue objVal(JsonValueType::OBJECT);
    objVal["nested"] = inner;
    j7.Insert(objVal);
    EXPECT_TRUE(j7.Contains("nested"));

    auto it = j7.Begin();
    auto end = j7.End();
    (void)(it != end);

    JsonValue gotten = j7.GetJsonValue();
    EXPECT_EQ(JsonValueType::OBJECT, gotten.type);
}

TEST_F(JSON_EXTRA_TEST, JsonParseAllTypes)
{
    Json j;
    std::string complex = "{\"i\":-100,\"u\":200,\"d\":3.14,\"s\":\"hello\","
                           "\"b\":true,\"n\":null,\"a\":[1,2,3],\"o\":{\"k\":1}}";
    EXPECT_NO_THROW(j.Parse(complex));
    EXPECT_TRUE(j.Contains("i"));
    EXPECT_TRUE(j.Contains("u"));
    EXPECT_TRUE(j.Contains("d"));
    EXPECT_TRUE(j.Contains("s"));
    EXPECT_TRUE(j.Contains("b"));
    EXPECT_TRUE(j.Contains("n"));
    EXPECT_TRUE(j.Contains("a"));
    EXPECT_TRUE(j.Contains("o"));

    std::string serialized = j.ToString();
    EXPECT_FALSE(serialized.empty());
}

TEST_F(JSON_EXTRA_TEST, JsonParseEdge)
{
    Json j;
    EXPECT_NO_THROW(j.Parse("{}"));

    Json j2;
    EXPECT_NO_THROW(j2.Parse("{\"empty_arr\":[],\"empty_obj\":{}}"));

    Json j3;
    EXPECT_NO_THROW(j3.Parse("{\"neg\":-100,\"big\":1234567}"));

    Json j5;
    EXPECT_THROW(j5.Parse("[1,2,3]"), std::runtime_error);

    Json j6;
    EXPECT_THROW(j6.Parse("{\"a\":"), std::runtime_error);

    Json j7;
    EXPECT_THROW(j7.Parse("{a:1}"), std::runtime_error);

    Json j8;
    EXPECT_THROW(j8.Parse("{\"a\":bad}"), std::runtime_error);
}

TEST_F(JSON_EXTRA_TEST, JsonConstructors)
{
    JsonValue objV(JsonValueType::OBJECT);
    objV["x"] = static_cast<int64_t>(1);
    Json j(objV);
    EXPECT_EQ(JsonValueType::OBJECT, j.GetJsonValue().type);

    JsonValue badV(JsonValueType::INT);
    EXPECT_THROW(Json bad(badV), std::runtime_error);

    EXPECT_NO_THROW(Json js("{\"k\":1}"));

    Json empty;
    EXPECT_EQ(JsonValueType::OBJECT, empty.GetJsonValue().type);
}

TEST_F(JSON_EXTRA_TEST, JsonAssignOp)
{
    Json j;
    JsonValue objV(JsonValueType::OBJECT);
    objV["x"] = static_cast<int64_t>(1);
    j = objV;
    EXPECT_EQ(JsonValueType::OBJECT, j.GetJsonValue().type);

    JsonValue badV(JsonValueType::STRING);
    j = badV;
}

TEST_F(JSON_EXTRA_TEST, JsonInsertEmpty)
{
    Json j;
    JsonValue empty;
    j.Insert(empty);

    JsonValue obj(JsonValueType::OBJECT);
    obj.value.objectValue = nullptr;
    j.Insert(obj);
}

TEST_F(JSON_EXTRA_TEST, JsonRemoveByKey_EmptyValue)
{
    Json j;
    j.RemoveByKey("anykey");
    j["k"] = static_cast<int64_t>(1);
    j.RemoveByKey("notpresent");
    j.RemoveByKey("k");
    EXPECT_FALSE(j.Contains("k"));
}

TEST_F(JSON_EXTRA_TEST, JsonValueObjectAccess_NotObject)
{
    JsonValue v;
    v.type = JsonValueType::INT;
    v.value.intValue = 0;
    JsonValue &r = v["key"];
    (void)r;
}

TEST_F(JSON_EXTRA_TEST, EnumeratedNumberTypes)
{
    Json j;
    EXPECT_NO_THROW(j.Parse("{\"a\":0,\"b\":-0,\"c\":1234,\"d\":-9999}"));
    EXPECT_NO_THROW(j.Parse("{\"d\":1.5,\"e\":-2.5,\"f\":0.5}"));
}
