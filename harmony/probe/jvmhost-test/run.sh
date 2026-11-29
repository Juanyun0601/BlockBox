#!/usr/bin/env bash
# HarmonyJvmHost 主机回归：在 Linux/WSL + 桌面 JDK 上验证「进程内建 JVM → 调 main」这条链路。
#
#   bash run.sh [JDK_ROOT] [PROBE_JAR]
# 默认 JDK_ROOT=/usr/lib/jvm/java-17-openjdk-amd64，PROBE_JAR=../java/probe.jar
#
# 依赖：g++（build-essential）、一份 JDK 17+、以及 ../java/probe.jar（用 build-probe-jar.ps1 生成）。
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo="$(cd "$here/../../.." && pwd)"   # -> C-BlockBox
jdk_root="${1:-/usr/lib/jvm/java-17-openjdk-amd64}"
probe_jar="${2:-$here/../java/probe.jar}"

if [ ! -d "$jdk_root" ]; then
  echo "找不到 JDK: $jdk_root" >&2
  exit 1
fi
if [ ! -f "$probe_jar" ]; then
  echo "找不到 probe.jar: $probe_jar（先跑 harmony/probe/java/build-probe-jar.ps1）" >&2
  exit 1
fi

tmp="$(mktemp -d)"
echo "构建 host-test ..."
g++ -std=c++17 -DHARMONY_OS -Wall \
  -I"$repo/utils/harmony" \
  "$here/host-test.cpp" "$repo/utils/harmony/HarmonyJvmHost.cpp" \
  -o "$tmp/host-test" -ldl

echo "运行 ..."
"$tmp/host-test" "$jdk_root" "$probe_jar"

# ValidateJdkTree 对真实 ohos JDK 包的回归（可选：第一个参数传 JDK 目录时顺带跑）
if [ "${BB_SKIP_VALIDATE:-0}" != "1" ]; then
  echo "校验 JDK 树识别（validate-test）..."
  g++ -std=c++17 -DHARMONY_OS -Wall \
    -I"$repo/utils/harmony" \
    "$here/validate-test.cpp" "$repo/utils/harmony/HarmonyJvmHost.cpp" \
    -o "$tmp/validate-test" -ldl
  mkdir -p "$tmp/not-a-jdk"
  "$tmp/validate-test" "$jdk_root" "$tmp/not-a-jdk" || true

  # 常驻 JVM + 反复加载不同 classpath（加载器处理器链的前提）
  if [ -f "$here/../java/testapp.jar" ]; then
    echo "常驻 JVM 执行器（runclass-test）..."
    g++ -std=c++17 -DHARMONY_OS -Wall \
      -I"$repo/utils/harmony" \
      "$here/runclass-test.cpp" "$repo/utils/harmony/HarmonyJvmHost.cpp" \
      -o "$tmp/runclass-test" -ldl
    "$tmp/runclass-test" "$jdk_root" "$probe_jar" "$here/../java/testapp.jar" 2>&1 | grep -E "RunClass|全部通过|存在失败" || true

    # ClassRunner：按 classpath + 主类跑程序，并把输出落到捕获文件（处理器进度要用）
    echo "classpath 执行器（ClassRunner）..."
    cap="$tmp/capture.log"
    rm -f "$cap"
    BB_TEST_VMOPT="-Djava.security.manager=allow;-Dblockbox.capturefile=$cap" \
      "$tmp/host-test" "$jdk_root" "$probe_jar" \
      bb.launcher.GameBootstrap bb.launcher.ClassRunner \
      "$here/../java/testapp.jar" bb.probe.ExitProbe 2>&1 | grep -E "ClassRunner|Start.ok" || true
    if grep -q "准备 System.exit" "$cap" 2>/dev/null; then
      echo "  [ ok ] 捕获文件里有程序输出（$(wc -c < "$cap") 字节）"
    else
      echo "  [FAIL] 捕获文件缺失或没有输出"
    fi
  fi
fi
