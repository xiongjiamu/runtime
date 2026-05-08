#!/bin/bash
# 更新 GitCode PR #1777 描述的脚本
# 使用方法：在有网络访问的环境下执行此脚本

TOKEN="camsKb84DBx-e8QW32kFZqmF"
PR_NUMBER=1777
OWNER="cann"
REPO="runtime"

# 读取PR描述文件
BODY=$(cat pr_1777_description.md | jq -Rs .)

# 发送API请求更新PR描述
curl -X PATCH \
  -H "Authorization: Bearer $TOKEN" \
  -H "Content-Type: application/json" \
  -H "Accept: application/vnd.github+json" \
  "https://api.gitcode.com/api/v5/repos/${OWNER}/${REPO}/pulls/${PR_NUMBER}" \
  -d "{\"body\":${BODY}}" \
  -w "\nHTTP Status: %{http_code}\n"

echo "PR #1777 描述更新完成"
echo "访问: https://gitcode.com/${OWNER}/${REPO}/pull/${PR_NUMBER}"