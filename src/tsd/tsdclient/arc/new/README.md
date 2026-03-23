# TSD Client Refactored Architecture

This directory contains UML architecture diagrams for the **refactored** TSD Client module, showing the improved design based on the refactoring recommendations.

## Overview

The refactored TSD Client architecture addresses the issues identified in the original `ProcessModeManager` class:

- **Single Responsibility Principle**: Each class has one clear purpose
- **Reduced Complexity**: Methods and attributes distributed across focused classes
- **Improved Testability**: Smaller, focused classes are easier to test
- **Better Maintainability**: Clear separation of concerns
- **Enhanced Extensibility**: Strategy and factory patterns for flexibility

## Diagrams

### 1. Refactored Class Diagram (`refactored_class_diagram.puml`)

**Purpose**: Shows the complete refactored class structure with all new classes and their relationships.

**New Classes by Layer**:

#### Core Layer
- **ClientManager**: Abstract base class (simplified)
- **TsdStateManager**: Manages TSD lifecycle states (UNINITIALIZED → INITIALIZED → OPENED → CLOSED)

#### Communication Layer
- **DeviceCommunicator**: Encapsulates HDC communication
  - `SendAndReceive()`: Combined send/receive with timeout
  - `SendMessage()`: Send only
  - `ReceiveMessage()`: Receive only
  - `IsConnected()`: Connection status
- **HdcClient**: Unchanged (existing HDC client wrapper)

- **MessageBuilder**: Constructs protocol messages
  - `BuildOpenMessage()`
  - `BuildCloseMessage()`
  - `BuildCapabilityMessage()`
  - `BuildPackageMessage()`
  - `BuildSubProcessMessage()`

- **ResponseHandler**: Processes device responses
  - `HandleResponse()`: Centralized response handling
  - `ExtractErrorCode()`
  - `ExtractErrorMessage()`
  - `ExtractCapabilityResult()`

#### Package Management Layer
- **PackageManager**: Centralized package loading
  - `LoadAicpuKernel()`
  - `LoadRuntimePackage()`
  - `LoadDShapePackage()`
  - `LoadCommonSinkPackages()`
  - `LoadDriverExtendPackage()`
  - `LoadPackagesByConfig()`

- **PackageLoadStrategy** (Strategy Pattern): Abstract base for package loading strategies
  - `CommonSinkPackageStrategy`: For common sink packages
  - `LegacyPackageStrategy`: For legacy packages

- **FileTransferer**: Handles file transfer with retry and locking
  - `Transfer()`: Basic transfer
  - `TransferWithRetry()`: With retry logic
  - `TransferWithLock()`: With file locking
  - `CalculateChecksum()`: SHA256 calculation
  - `VerifyChecksum()`: Checksum verification

- **PackageConfigManager**: Manages package configuration
  - `LoadConfig()`: Load from file
  - `GetPackageConfig()`: Get specific config
  - `GetAllConfigs()`: Get all configs
  - `UpdateConfig()`: Update config
  - `SaveConfig()`: Persist to file

#### Capability Layer
- **CapabilityManager**: Manages device capability queries
  - `IsSupportCommonSink()`
  - `IsSupportHeterogeneousInterface()`
  - `IsSupportBuiltinUdfInterface()`
  - `IsSupportAdprofInterface()`
  - `IsSupportMultipleHccp()`
  - `GetCapability()`: Generic capability query
  - `QueryCapabilities()`: Query all capabilities
  - `CacheCapability()`: Cache result
  - `GetCachedCapability()`: Get cached result

- **CapabilityQuery**: Queries device for capabilities
  - `QueryCommonSink()`
  - `QueryHeterogeneousInterface()`
  - `QueryBuiltinUdf()`
  - `QueryAdprof()`
  - `QueryMultipleHccp()`

#### Process Management Layer
- **ProcessManager**: Generic process lifecycle management
  - `StartProcess()`: Start a process
  - `StopProcess()`: Stop a process
  - `StopProcessList()`: Stop multiple processes
  - `GetProcessStatus()`: Get status
  - `GetProcessListStatus()`: Get list status
  - `IsProcessRunning()`: Check if running
  - `GetProcessPid()`: Get PID by type

- **SubProcessManager**: Manages subprocesses
  - `OpenSubProcess()`: Open subprocess
  - `CloseSubProcess()`: Close subprocess
  - `CloseSubProcessList()`: Close multiple
  - `GetSubProcessStatus()`: Get status
  - `GetSubProcessListStatus()`: Get list status

- **NetServiceManager**: Manages network service
  - `OpenNetService()`: Open service
  - `CloseNetService()`: Close service
  - `IsServiceRunning()`: Check status
  - `GetServicePid()`: Get PID

#### Mode Implementations
- **ProcessModeManager** (Refactored): Simplified process mode
  - Delegates to specialized managers
  - ~10-15 public methods (down from ~50)
  - ~5-8 private methods (down from ~30)
  - Composition of: StateManager, Communicator, PackageManager, CapabilityManager, SubProcessManager, NetServiceManager

- **ThreadModeManager** (Refactored): Simplified thread mode
  - Delegates to specialized managers
  - Dynamic library management
  - ~10-15 public methods
  - ~5-8 private methods

- **AicpuThreadModeManager**: Hybrid mode
  - Combines ProcessModeManager and ThreadModeManager
  - Delegates to appropriate manager based on operation

#### Utility Layer
- **PathUtils**: Path manipulation utilities
  - `JoinPath()`: Join path components
  - `EnsureTrailingSlash()`: Add trailing slash
  - `ValidatePath()`: Validate path
  - `GetFileName()`: Extract filename
  - `GetDirectory()`: Extract directory
  - `NormalizePath()`: Normalize path separators

- **ErrorHandler**: Error handling utilities
  - `ExecuteWithErrorHandling()`: Execute with error handling
  - `LogError()`: Log error
  - `ReportInputError()`: Report input error
  - `ConvertToTsdStatus()`: Convert error code

- **EnvHelper**: Environment variable utilities
  - `GetEnv()`: Get environment variable
  - `GetEnvFromMmSys()`: Get from MMPA
  - `IsFpgaMmSysEnv()`: Check FPGA environment
  - `IsAsanMmSysEnv()`: Check ASAN environment
  - `IsAdcEnv()`: Check ADC environment
  - `GetFlagFromMmSys()`: Get flag from MMPA

- **RetryHelper**: Retry logic utilities
  - `RetryWithBackoff()`: Retry with backoff
  - `RetryWithExponentialBackoff()`: Exponential backoff
  - `ExecuteWithRetry()`: Execute with retry

**To view**:
```bash
plantuml -tpng refactored_class_diagram.puml
```

### 2. Refactored Sequence Diagram (`refactored_sequence_open.puml`)

**Purpose**: Shows the improved `TsdOpen` flow with refactored architecture.

**Key Improvements**:
1. **State Management**: Explicit state checks via `TsdStateManager`
2. **Package Management**: Centralized via `PackageManager` with strategy pattern
3. **Communication**: Simplified via `DeviceCommunicator`
4. **Message Building**: Separated via `MessageBuilder`
5. **Error Handling**: Consistent via `ErrorHandler`

**Flow**:
1. User calls `TsdOpen(deviceId, rankSize)`
2. API retrieves `ClientManager` instance via factory
3. `ProcessModeManager::Open()` executes:
   - Check state transition validity
   - Initialize components (Communicator, PackageManager, etc.)
   - Load AICPU kernel via PackageManager
     - Check if already loaded
     - Compare checksums
     - Transfer file if needed
   - Load packages by configuration
     - Use strategy pattern for different package types
   - Build open message via MessageBuilder
   - Send and receive via DeviceCommunicator
   - Wait for device response
   - Transition state to OPENED
4. Return success to user

**To view**:
```bash
plantuml -tpng refactored_sequence_open.puml
```

### 3. Refactored Component Diagram (`refactored_component_diagram.puml`)

**Purpose**: Shows the high-level component architecture after refactoring.

**Layers**:
1. **External API Layer**: Public C APIs
2. **Core Management Layer**: Factory and state management
3. **Communication Layer**: Device communication and messaging
4. **Package Management Layer**: Package loading and configuration
5. **Capability Layer**: Device capability queries
6. **Process Management Layer**: Process lifecycle management
7. **Mode Implementations**: Mode-specific implementations
8. **Utility Layer**: Common utilities
9. **External Dependencies**: TSDaemon, Driver HAL, MMPA, Profiling

**To view**:
```bash
plantuml -tpng refactored_component_diagram.puml
```

## Refactoring Benefits

### Before Refactoring
```
ProcessModeManager
├── ~50 public methods
├── ~30 private methods
├── ~30 member variables
└── Violates Single Responsibility Principle
```

### After Refactoring
```
ProcessModeManager (Coordinator)
├── ~10-15 public methods
├── ~5-8 private methods
├── ~5-8 member variables
└── Delegates to specialized managers:
    ├── TsdStateManager (state management)
    ├── DeviceCommunicator (communication)
    ├── PackageManager (package management)
    │   ├── PackageLoadStrategy (strategy pattern)
    │   ├── FileTransferer (file operations)
    │   └── PackageConfigManager (configuration)
    ├── CapabilityManager (capability queries)
    │   └── CapabilityQuery (query execution)
    ├── SubProcessManager (subprocess management)
    ├── NetServiceManager (network service)
    └── MessageBuilder (message construction)
```

## Design Patterns Applied

1. **Singleton Pattern**: `ClientManager::GetInstance()`
2. **Factory Pattern**: `ClientManager` creates mode managers
3. **Strategy Pattern**: `PackageLoadStrategy` for different package types
4. **Template Method**: Base classes define algorithm structure
5. **Composition**: Managers composed of specialized components
6. **Facade Pattern**: `ProcessModeManager` as facade to subsystems
7. **State Pattern**: `TsdStateManager` for lifecycle management
8. **Dependency Injection**: Managers injected into mode managers

## Migration Path

### Phase 1: Extract Utilities (Low Risk)
1. Create `PathUtils`, `ErrorHandler`, `EnvHelper`, `RetryHelper`
2. Update existing code to use new utilities
3. Test thoroughly

### Phase 2: Extract Communication Layer (Medium Risk)
1. Create `DeviceCommunicator`, `MessageBuilder`, `ResponseHandler`
2. Migrate communication logic from `ProcessModeManager`
3. Update to use new communication layer
4. Test with existing tests

### Phase 3: Extract Package Management (Medium Risk)
1. Create `PackageManager`, `PackageLoadStrategy`, `FileTransferer`, `PackageConfigManager`
2. Implement strategy pattern for package loading
3. Migrate package loading logic
4. Test package loading

### Phase 4: Extract Capability Layer (Low Risk)
1. Create `CapabilityManager`, `CapabilityQuery`
2. Migrate capability query logic
3. Test capability queries

### Phase 5: Extract Process Management (Low Risk)
1. Create `ProcessManager`, `SubProcessManager`, `NetServiceManager`
2. Migrate process management logic
3. Test process operations

### Phase 6: Refactor Mode Managers (High Risk)
1. Create `TsdStateManager`
2. Refactor `ProcessModeManager` to use new components
3. Refactor `ThreadModeManager` to use new components
4. Update `AicpuThreadModeManager`
5. Comprehensive testing

### Phase 7: Update Tests and Documentation
1. Update unit tests for new classes
2. Update integration tests
3. Update API documentation
4. Update architecture diagrams

## Testing Strategy

### Unit Tests
Each new class should have unit tests:
- `PathUtils`: Path manipulation tests
- `ErrorHandler`: Error handling tests
- `PackageManager`: Package loading tests (mock DeviceCommunicator)
- `CapabilityManager`: Capability query tests (mock DeviceCommunicator)
- `TsdStateManager`: State transition tests
- `DeviceCommunicator`: Communication tests (mock HdcClient)

### Integration Tests
- End-to-end `TsdOpen` flow
- Package loading with different strategies
- Capability queries with caching
- Process lifecycle management

### Regression Tests
- Ensure all existing functionality still works
- Compare behavior before/after refactoring
- Performance benchmarks

## Performance Considerations

### Caching
- **Capability caching**: Avoid repeated device queries
- **Package checksum caching**: Avoid recalculating checksums
- **Configuration caching**: Avoid reloading config files

### Concurrency
- **Thread safety**: State manager with mutex
- **File locking**: `FileTransferer` with flock
- **Process map**: Thread-safe process tracking

### Resource Management
- **RAII**: Use ScopeGuard for resources
- **Connection pooling**: Reuse HDC connections
- **Lazy initialization**: Initialize components on demand

## How to Generate Images

### Using PlantUML CLI
```bash
# Install PlantUML
# Download from https://plantuml.com/download

# Generate PNG
plantuml -tpng refactored_class_diagram.puml
plantuml -tpng refactored_sequence_open.puml
plantuml -tpng refactored_component_diagram.puml

# Generate SVG
plantuml -tsvg refactored_class_diagram.puml
plantuml -tsvg refactored_sequence_open.puml
plantuml -tsvg refactored_component_diagram.puml

# Generate all at once
for file in *.puml; do
    plantuml -tpng "$file"
    plantuml -tsvg "$file"
done
```

### Using Online Tool
1. Visit https://plantuml.com/online
2. Copy and paste diagram content
3. View or download rendered image

### Using VS Code Extension
1. Install "PlantUML" extension
2. Open a `.puml` file
3. Preview with `Alt+D` (Windows/Linux) or `Option+D` (Mac)

## Comparison with Original

| Aspect | Original | Refactored | Improvement |
|---------|----------|-------------|-------------|
| Classes | 4 main classes | 20+ focused classes | Better separation |
| Methods per class | ~50 (ProcessModeManager) | ~10-15 (most classes) | Reduced complexity |
| Responsibilities per class | Multiple | Single | SRP compliance |
| Testability | Difficult | Easy | Improved test coverage |
| Extensibility | Limited | High (strategies) | Easier to extend |
| Maintainability | Low (2391 lines) | High (multiple files) | Easier to maintain |
| Code duplication | High | Low | Reusable components |

## File Structure (After Refactoring)

```
src/tsd/tsdclient/
├── inc/                           # Header files
│   ├── client_manager.h             # Abstract base class
│   ├── process_mode_manager.h       # Process mode (refactored)
│   ├── thread_mode_manager.h        # Thread mode (refactored)
│   ├── aicpu_thread_mode_manager.h  # Hybrid mode
│   ├── tsd_event_interface.h       # Event handling
│   ├── tsd_state_manager.h        # NEW: State management
│   ├── device_communicator.h       # NEW: Communication
│   ├── message_builder.h            # NEW: Message building
│   ├── response_handler.h            # NEW: Response handling
│   ├── package_manager.h            # NEW: Package management
│   ├── package_load_strategy.h      # NEW: Package strategy
│   ├── file_transferer.h            # NEW: File transfer
│   ├── package_config_manager.h      # NEW: Package config
│   ├── capability_manager.h          # NEW: Capability management
│   ├── capability_query.h           # NEW: Capability query
│   ├── process_manager.h            # NEW: Process management
│   ├── sub_process_manager.h        # NEW: Subprocess management
│   ├── net_service_manager.h        # NEW: Network service
│   ├── path_utils.h                # NEW: Path utilities
│   ├── error_handler.h              # NEW: Error handling
│   ├── env_helper.h                # NEW: Environment helpers
│   └── retry_helper.h              # NEW: Retry logic
├── src/                           # Implementation files
│   ├── tsd_client.cpp              # Public API
│   ├── client_manager.cpp
│   ├── process_mode_manager.cpp
│   ├── thread_mode_manager.cpp
│   ├── aicpu_thread_mode_manager.cpp
│   ├── tsd_state_manager.cpp       # NEW
│   ├── device_communicator.cpp       # NEW
│   ├── message_builder.cpp            # NEW
│   ├── response_handler.cpp            # NEW
│   ├── package_manager.cpp            # NEW
│   ├── package_load_strategy.cpp      # NEW
│   ├── file_transferer.cpp            # NEW
│   ├── package_config_manager.cpp      # NEW
│   ├── capability_manager.cpp          # NEW
│   ├── capability_query.cpp           # NEW
│   ├── process_manager.cpp            # NEW
│   ├── sub_process_manager.cpp        # NEW
│   ├── net_service_manager.cpp        # NEW
│   ├── path_utils.cpp                # NEW
│   ├── error_handler.cpp              # NEW
│   ├── env_helper.cpp                # NEW
│   └── retry_helper.cpp              # NEW
└── arc/                           # Architecture diagrams
    ├── tsdclient_class_diagram.puml       # Original class diagram
    ├── component_diagram.puml               # Original component diagram
    ├── sequence_open.puml                   # Original sequence diagram
    ├── SYNTAX_FIXES.md                     # Syntax fixes documentation
    ├── README.md                           # Original README
    └── new/                                # Refactored diagrams
        ├── refactored_class_diagram.puml       # Refactored class diagram
        ├── refactored_sequence_open.puml       # Refactored sequence diagram
        ├── refactored_component_diagram.puml    # Refactored component diagram
        └── README.md                           # This file
```

## Maintenance Notes

When maintaining the refactored TSD Client:

1. **Follow Single Responsibility**: Each class has one purpose
2. **Use Composition**: Prefer composition over inheritance
3. **Apply Patterns**: Use established patterns (Strategy, Factory, etc.)
4. **Write Tests**: Test each component independently
5. **Document Changes**: Update diagrams when architecture changes
6. **Keep Utilities Reusable**: Utility classes should be framework-independent

## Contact

For questions about the refactored architecture or implementation guidance, please contact the TSD team.
