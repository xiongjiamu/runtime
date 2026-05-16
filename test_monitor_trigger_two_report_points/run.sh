#!/bin/bash
set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/../example/set_sample_env.sh"
cd "${SCRIPT_DIR}"
export ASCEND_CANN_PACKAGE_PATH=/home/developer/Ascend/cann-9.0.0
export LD_LIBRARY_PATH=${ASCEND_CANN_PACKAGE_PATH}/lib64:${LD_LIBRARY_PATH}

echo "=== Building test_monitor_trigger_two_report_points ==="
echo "ASCEND_CANN_PACKAGE_PATH: ${ASCEND_CANN_PACKAGE_PATH}"
echo "SOC_VERSION: ${SOC_VERSION}"
echo "ASCENDC_CMAKE_DIR: ${ASCENDC_CMAKE_DIR}"

rm -rf build
mkdir -p build
cd build

cmake -DASCENDC_CMAKE_DIR=${ASCENDC_CMAKE_DIR} \
      -DSOC_VERSION=${SOC_VERSION} \
      -DASCEND_CANN_PACKAGE_PATH=${ASCEND_C_CANN_PACKAGE_PATH} \
      ..

make -j8

echo "=== Build completed ==="

cd ..
echo "=== Running test ==="
echo ""

./build/test_monitor_trigger_two_report_points

echo ""
echo "=== Test execution completed ==="
echo "Please check device logs at: /var/log/npu/slog/"
echo "You should see output from:"
echo "  - PrintTaskErrorInfo (line 2106 in device_error_proc.cc)"
echo "  - func() like ProcessStarsCoreErrorInfo (line 2111)"