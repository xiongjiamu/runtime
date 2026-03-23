# TSDClient Class Diagram - Syntax Fixes Applied

## Fixed Syntax Errors

### 1. Line 48: Removed ® character
**Before:**
```plantuml
+ {abstract}® CloseNetService() : TSD_StatusT
```

**After:**
```plantuml
+ {abstract} CloseNetService() : TSD_StatusT
```

### 2. Lines 52-53: Array syntax changed
**Before:**
```plantuml
# packagePath_[TSD_PKG_TYPE_MAX] : string
# packageName_[TSD_PKG_TYPE_MAX] : string
```

**After:**
```plantuml
# packagePath_ : string[]
# packageName_ : string[]
```

### 3. Lines 19, 155, 176: Generic type syntax
**Before:**
```plantuml
shared_ptr<ClientManager>
shared_ptr<HdcClient>
map<SubProcType, VersionCheckFunc>
```

**After:**
```plantuml
shared_ptr~ClientManager~
shared_ptr~HdcClient~
map~SubProcType, VersionCheckFunc~
```

### 4. Lines 388-391: Relationship multiplicity syntax
**Before:**
```plantuml
ProcessModeManager *-- HdcClient : uses (1..*)
AicpuThreadModeManager *-- ThreadModeManager : composition (1..1)
```

**After:**
```plantuml
ProcessModeManager "1" *-- "*" HdcClient : uses
AicpuThreadModeManager "1" *-- "1" ThreadModeManager : composition
```

### 5. Line 332: Array in struct simplified
**Before:**
```plantuml
+ groupNameList[MAX_GROUP_NAME_LENGTH] : char_t
```

**After:**
```plantuml
+ groupNameList : char_t[]
```

### 6. Lines 182-183: Array syntax in member variables
**Before:**
```plantuml
- packagePeerCheckCode_[TSD_PKG_TYPE_MAX] : uint32_t
- packageHostCheckCode_[TSD_PKG_TYPE_MAX] : uint32_t
```

**After:**
```plantuml
- packagePeerCheckCode_ : uint32_t[]
- packageHostCheckCode_ : uint32_t[]
```

### 7. Added note for HDCMessage class
Added clarification note:
```plantuml
note top of HDCMessage
  Generated from tsd_message.proto
  Represents HDC communication messages
  between host and device
end note
```

## PlantUML Compatibility Notes

1. **Generic Types**: Use `~` instead of `<>` for better compatibility
2. **Arrays**: Use `[]` suffix instead of `[SIZE]` notation
3. **Multiplicities**: Place on arrow ends as `"left" *-- "right"`
4. **Special Characters**: Avoid Unicode symbols like ® in method signatures

## Testing the Diagram

To verify the fixes, run:
```bash
plantuml -tpng tsdclient_class_diagram.puml
```

Or use online: https://plantuml.com/online
