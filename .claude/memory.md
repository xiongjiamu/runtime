# Memory.md

## Goal
- Add comprehensive unit test coverage for dump_config_converter.cpp, reduce repetitive test code, implement EP0006/EP0007/EP0008 error codes for aclopStartDumpArgs and acldumpRegCallback APIs

## Constraints & Preferences
- Test cases must validate error codes (EP0001-EP0008) and Reason messages
- Error messages must be user-friendly and guide users to fix issues
- Use helper functions to reduce repetitive code patterns
- Cover all functional scenarios not just code branches
- Lines must not exceed 120 characters
- Use std::string for configPath instead of char*
- Use Path class instead of direct system calls (stat, realpath, mmAccess2)
- All IP addresses in tests must use safe private IP ranges (192.168.x.x)

## Progress
### Done
- Created helper functions: TestFailureHelper(), TestSuccessHelper()
- Refactored test cases using helpers (reduced ~40% code)
- TestDumpPathValueError: 12 functional scenarios for CheckDumpPath validation
- TestMinimalDumpConfig: 7 scenarios covering all IsNeedDump=false cases
- TestJsonSyntaxErrors: Extended with invalid_json, json_too_deep, json_too_many_array scenarios
- TestDumpStepConstraints: Added DUMP_STEP_EXCEED_LIMIT (101 intervals) scenario
- Deleted 9 redundant test data files from TestConvertCommon
- Deleted 5 unused Reason constants
- Fixed IP address security: Replaced 10.174.28.162 → 192.168.1.162 (17 occurrences)
- Implemented EP0006/EP0007/EP0008 error codes in adump_error_manager.h
- Modified aclopStartDumpArgs: 
  - Changed check from `(dumpType & ACL_OP_DUMP_OP_AICORE_ARGS)` to `dumpType != ACL_OP_DUMP_OP_AICORE_ARGS`
  - Used ADUMP_REASON_RESERVED_PARAM_MUST_EQUAL for error message
  - 3 error scenarios (path null EP0007, dumpType != 1 EP0006, StartDumpArgs failed EP0008)
- Modified acldumpRegCallback: 3 error scenarios (messageCallback null EP0007, flag != 0 EP0006, register failed EP0008)
- Moved acl_dump_utest.cc from adx_hdc_dump_utest to adump_base_utest (renamed to .cpp)
- Added EP0006/EP0007/EP0008 templates to error_manager_stub.cpp
- Added Test_aclopStartDumpArgs_NullPath and Test_aclopStartDumpArgs_InvalidDumpType in adump_api_utest.cpp
- Added error_manager_stub.cpp to adx_hdc_dump_utest (tests/ut/adump/ut/stub/)
- All tests pass: adump_base_utest (262 tests), adx_hdc_dump_utest (195 tests)

### Completed
- acl_dump_utest.cc integration complete - all error messages validated
- aclopStartDumpArgs error handling complete - using ADUMP_REASON_RESERVED_PARAM_MUST_EQUAL
- acldumpRegCallback error handling complete - all 3 scenarios validated

## Key Decisions
- Move acl_dump_utest to adump_base_utest to leverage existing error_manager_stub.cpp
- Add EP0006/EP0007/EP0008 templates in error_manager_stub.cpp for test validation
- Use inline JSON strings in tests instead of external data files
- EP0006 for invalid argument values, EP0007 for null pointers, EP0008 for API call failures

## Critical Context
- **Error code definitions (error_code.json)**:
  - EP0006: "%s failed. Value %s for parameter %s is invalid. Reason: %s"
  - EP0007: "%s failed because %s cannot be a NULL pointer."
  - EP0008: "%s failed. Reason: %s."
- **Reason constants**: 21 total (EP0001: 7, EP0003: 10, EP0005: 4)
- **Test validation**: Error messages properly formatted in unit tests
- **Example error messages**:
  - EP0007: "acldumpRegCallback failed because messageCallback cannot be a NULL pointer."
  - EP0006: "acldumpRegCallback failed. Value 1 for parameter flag is invalid. Reason: The parameter is reserved and must equal to 0"

## Relevant Files
- `/tests/ut/adump/adump_base/testcase/impl/dump_config_converter_utest.cpp` - 45 tests, optimized with helpers
- `/tests/ut/adump/adump_base/testcase/impl/acl_dump_utest.cpp` - 5 tests for acldumpRegCallback
- `/src/dfx/adump/adump/manage/adump_api_platform.cpp` - aclopStartDumpArgs implementation
- `/src/dfx/adump/adump/host/adx_datadump_callback.cpp` - acldumpRegCallback implementation
- `/src/dfx/adump/adump/common/adump_error_manager.h` - Error macros and Reason constants
- `/tests/ut/adump/adump_base/stub/error_manager_stub.cpp` - Mock ErrorManager with EP0006/7/8 templates
- `/tests/ut/adump/adump_base/CMakeLists.txt` - Added acl_dump_utest.cpp to test list
- `/tests/ut/adump/adx_hdc_dump/CMakeLists.txt` - Removed acl_dump_utest.cc from test list