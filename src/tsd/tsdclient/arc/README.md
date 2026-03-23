# TSD Client UML Architecture Diagrams

This directory contains UML architecture diagrams for the TSD (TSDaemon Client) module located in `src/tsd/tsdclient/`.

## Overview

The TSD Client is responsible for managing communication between the host and device TSDaemon processes. It supports multiple running modes and provides APIs for framework integration.

## Diagrams

### 1. Class Diagram (`tsdclient_class_diagram.puml`)

**Purpose**: Shows the static structure of all classes, their relationships, and key methods/attributes.

**Key Classes**:
- **ClientManager**: Abstract base class providing factory pattern and common utilities
- **ProcessModeManager**: Main implementation for process-based mode (creates HCCP and Computer processes)
- **ThreadModeManager**: Implementation for thread-based mode (uses dynamic loading)
- **AicpuThreadModeManager**: Hybrid implementation combining both approaches
- **HdcClient**: Communication layer for Host-Device Communication (HDC)
- **TsdEventInterface**: Abstract event handler for device events

**Relationships**:
- Inheritance: `ProcessModeManager`, `ThreadModeManager` → `ClientManager`
- Composition: `AicpuThreadModeManager` contains `ThreadModeManager`
- Association: `ProcessModeManager` uses `HdcClient`

**To view**:
```bash
# Using PlantUML
plantuml tsdclient_class_diagram.puml

# Or online: https://plantuml.com/online
# Copy and paste the content
```

### 2. Component Diagram (`component_diagram.puml`)

**Purpose**: Shows the high-level component architecture and layer organization.

**Layers**:
1. **External API Layer**: Public C APIs (`TsdOpen`, `TsdClose`, etc.)
2. **Management Layer**: Factory and mode-specific managers
3. **Communication Layer**: HDC client and common utilities
4. **Protocol Layer**: Protobuf message definitions
5. **Event Handling**: Event subscription and processing
6. **Utility Layer**: Environment and internal APIs
7. **External Dependencies**: TSDaemon, Driver HAL, MMPA, Profiling

**Key Flows**:
- API → ClientManager → Mode-specific implementation
- Mode managers → HdcClient → TSDaemon (device)
- Thread mode uses dynamic loading for AICPU operations

**To view**:
```bash
plantuml component_diagram.puml
```

### 3. Sequence Diagram (`sequence_open.puml`)

**Purpose**: Shows the dynamic interaction flow for the `TsdOpen` operation in process mode.

**Sequence**:
1. User calls `TsdOpen(deviceId, rankSize)`
2. API retrieves `ClientManager` instance via factory
3. `ProcessModeManager::Open()` executes:
   - Check if already open
   - Load package configuration
   - Load system operator kernel (AICPU package)
   - Load packages by configuration
   - Initialize HDC client
   - Create HDC session
   - Send open message to device
   - Wait for device response
   - Update start status
4. Return success to user

**To view**:
```bash
plantuml sequence_open.puml
```

## Running Modes

### Process Mode (`PROCESS_MODE`)
- Creates separate HCCP and Computer processes on device
- Uses HDC for IPC
- Full-featured implementation
- Supports package management, profiling, capability queries
- Default mode for most scenarios

### Thread Mode (`THREAD_MODE`)
- Uses dynamic loading (dlopen/dlsym)
- Direct function calls to AICPU
- Lower overhead than process mode
- Lightweight implementation
- Used when process creation overhead is undesirable

### AICPU Thread Mode (`AICPU_THREAD_MODE`)
- Hybrid approach
- Uses `ProcessModeManager` for main operations
- Embeds `ThreadModeManager` for AICPU-specific tasks
- Combines benefits of both modes

## Key Design Patterns

1. **Singleton Pattern**: `ClientManager::GetInstance()` for per-device instances
2. **Factory Pattern**: `ClientManager` creates appropriate mode manager
3. **Strategy Pattern**: Different running modes as strategies
4. **Template Method**: Base class defines algorithm, derived classes implement specifics
5. **RAII**: ScopeGuard for resource management

## Communication Protocol

The TSD Client communicates with TSDaemon on the device using:

- **HDC (Host-Device Communication)**: Transport layer
- **Protobuf (HDCMessage)**: Message serialization
- **Session-based**: Each operation uses a session ID

**Message Types** (defined in `tsd_message.proto`):
- `TSD_START_PROC_MSG`: Start HCCP and Computer processes
- `TSD_CLOSE_PROC_MSG`: Close processes
- `TSD_UPDATE_PROIFILING_MSG`: Update profiling configuration
- `TSD_CHECK_PACKAGE`: Check if package needs to be sent
- `TSD_GET_DEVICE_RUNTIME_CHECKCODE`: Get package checksum from device
- And many more...

## Dependencies

### Internal
- `src/tsd/common/`: Shared TSD utilities
  - `hdc_client.h`: HDC communication
  - `internal_api.h`: Common macros and utilities
  - `package_process_config.h`: Package configuration
  - `tsd_util.h`: Utility functions

### External
- **Driver HAL**: Ascend hardware abstraction layer
- **MMPA API**: Memory and process abstraction
- **Profiling API**: Msprof integration
- **Protobuf**: Message serialization

## How to Generate Images

### Using PlantUML CLI
```bash
# Install PlantUML
# Download from https://plantuml.com/download

# Generate PNG
plantuml -tpng tsdclient_class_diagram.puml

# Generate SVG
plantuml -tsvg component_diagram.puml

# Generate all
for file in *.puml; do
    plantuml -tpng "$file"
done
```

### Using Online Tool
1. Visit https://plantuml.com/online
2. Copy and paste the diagram content
3. View or download the rendered image

### Using VS Code Extension
1. Install "PlantUML" extension
2. Open a `.puml` file
3. Preview with `Alt+D` (Windows/Linux) or `Option+D` (Mac)

## File Structure

```
src/tsd/tsdclient/
├── inc/                    # Header files
│   ├── client_manager.h       # Abstract base class
│   ├── process_mode_manager.h # Process mode implementation
│   ├── thread_mode_manager.h  # Thread mode implementation
│   ├── aicpu_thread_mode_manager.h # Hybrid mode
│   └── tsd_event_interface.h # Event handling
├── src/                    # Implementation files
│   ├── tsd_client.cpp        # Public API
│   ├── client_manager.cpp
│   ├── process_mode_manager.cpp
│   ├── thread_mode_manager.cpp
│   └── aicpu_thread_mode_manager.cpp
└── arc/                    # Architecture diagrams (this directory)
    ├── tsdclient_class_diagram.puml
    ├── component_diagram.puml
    ├── sequence_open.puml
    └── README.md
```

## Maintenance Notes

When modifying the TSD Client code:

1. **Update diagrams** if you:
   - Add/remove classes
   - Change inheritance relationships
   - Add significant public methods
   - Modify the layer structure

2. **Keep diagrams in sync** with actual code

3. **Document new flows** in sequence diagrams

4. **Update this README** if:
   - New running modes are added
   - Dependencies change
   - Architecture patterns change

## Contact

For questions about these diagrams or the TSD Client architecture, please contact the TSD team.
