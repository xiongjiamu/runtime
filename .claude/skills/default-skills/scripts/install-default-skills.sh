#!/bin/bash

# 脚本功能：安装项目必备的 skills
# 默认技能技能列表
DEFAULT_SKILLS=("gitcode-pr" "gitcode-issue")

# 超时时间（秒）和最大重试次数
TIMEOUT_SECONDS=30
MAX_RETRY_COUNT=3

# 脚本所在目录的上上级目录为 .claude/skills/
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SKILLS_DIR="$(cd "$SCRIPT_DIR/../.." && pwd)"

# 创建临时目录
TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

# 克隆 skills 仓库（带超时和重试）
echo "Cloning skills repository..."
retry_count=0
clone_success=false

while [ $retry_count -lt $MAX_RETRY_COUNT ]; do
    if command -v timeout &> /dev/null; then
        timeout $TIMEOUT_SECONDS git clone --depth 1 https://gitcode.com/cann-agent/skills.git "$TEMP_DIR/skills" 2>&1
        exit_code=$?
        if [ $exit_code -eq 124 ]; then
            echo "Warning: Clone timed out after $TIMEOUT_SECONDS seconds (attempt $((retry_count + 1))/$MAX_RETRY_COUNT)"
        elif [ $exit_code -eq 0 ]; then
            clone_success=true
            break
        else
            echo "Warning: Clone failed (attempt $((retry_count + 1))/$MAX_RETRY_COUNT)"
        fi
    else
        GIT_HTTP_LOW_SPEED_LIMIT=1000
        GIT_HTTP_LOW_SPEED_TIME=$TIMEOUT_SECONDS
        export GIT_HTTP_LOW_SPEED_LIMIT GIT_HTTP_LOW_SPEED_TIME
        git clone --depth 1 https://gitcode.com/cann-agent/skills.git "$TEMP_DIR/skills" 2>&1
        if [ $? -eq 0 ]; then
            clone_success=true
            break
        fi
        echo "Warning: Clone failed (attempt $((retry_count + 1))/$MAX_RETRY_COUNT)"
    fi
    
    retry_count=$((retry_count + 1))
    if [ $retry_count -lt $MAX_RETRY_COUNT ]; then
        echo "Retrying in 2 seconds..."
        sleep 2
        rm -rf "$TEMP_DIR/skills"
    fi
done

if [ "$clone_success" = false ]; then
    echo "Error: Failed to clone skills repository after $MAX_RETRY_COUNT attempts"
    exit 1
fi

# 检查 skills 目录是否存在
if [ ! -d "$TEMP_DIR/skills/skills" ]; then
    echo "Error: skills directory not found in repository"
    exit 1
fi

# 拷贝技能到 .claude/skills/ 目录
echo "Installing skills..."
for skill in "${DEFAULT_SKILLS[@]}"; do
    if [ -d "$TEMP_DIR/skills/skills/$skill" ]; then
        cp -r "$TEMP_DIR/skills/skills/$skill" "$SKILLS_DIR/"
        echo "Installed skill: $skill"
    else
        echo "Warning: Skill '$skill' not found in repository"
    fi
done

echo "All skills installed successfully."
