# zModuleHost

FreeRTOS-based module hosting system with runlevel support for ESP32. Provides structured initialization sequencing and lifecycle management for application modules.

## Features

- **Modular Architecture**: Organize application into independent modules with init/loop functions
- **Runlevel Support**: Control module startup order with runlevel-based sequencing
- **FreeRTOS Integration**: Each module runs in its own FreeRTOS task
- **Flexible Configuration**: Configure stack size, priority, and period per module
- **Automatic Task Management**: Creates and manages FreeRTOS tasks automatically
- **State Tracking**: Monitors which modules are running
- **Boot Sequencing**: Orderly startup from initialization through normal operation
- **Power Management Ready**: Runlevels support sleep and shutdown sequences

## Use Cases

- **Complex Applications**: Structure large ESP32 applications into manageable modules
- **Boot Sequencing**: Control the order in which subsystems initialize
- **Service Management**: Manage multiple concurrent services (WiFi, sensors, displays, etc.)
- **Power Management**: Coordinate transitions between operational states
- **Resource Coordination**: Ensure dependencies start in correct order

## Dependencies

- **zGlobals**: Status codes and utility macros - `https://github.com/zmeiresearch/zGlobals.git`
- **zLogger**: Logging library - `https://github.com/zmeiresearch/zLogger.git`
- **ESP32 Arduino Framework**: FreeRTOS
- **ESP-IDF**: FreeRTOS support

## Installation

### PlatformIO

Add to your `platformio.ini`:

```ini
lib_deps =
    https://github.com/zmeiresearch/zModuleHost.git
```

For a specific version or branch:

```ini
lib_deps =
    https://github.com/zmeiresearch/zModuleHost.git#v1.0.0
```

## Quick Start

### Basic Example

```cpp
#include <Arduino.h>
#include <logger.h>
#include <zModuleHost.h>

#define CMP_NAME "MyModule"

// Module init function
eStatus MyModule_Init(void* params) {
    LOG(eLogInfo, "MyModule initializing");
    // Initialize hardware, allocate resources, etc.
    return eOK;
}

// Module loop function
eStatus MyModule_Task() {
    LOG(eLogInfo, "MyModule running");
    // Do periodic work
    return eOK;  // Return eOK to keep running
}

// Define modules
const Module modules[] = {
    // Name,      Init,           Loop,           Period, Params, Stack,  Priority, Runlevel
    { "Logger",   LogInit,        LogTask,        5,      NULL,   4096,   2,        0 },
    { "MyModule", MyModule_Init,  MyModule_Task,  1000,   NULL,   8192,   1,        0 },
};

void setup() {
    Serial.begin(115200);

    // Start module host with modules
    ModuleHost_Start(modules, ARRAY_SIZE(modules));
}

void loop() {
    // FreeRTOS tasks handle everything
    vTaskDelay(portMAX_DELAY);
}
```

## Concepts

### Modules

A module is a logical component of your application with:
- **Init function**: Called once when the module starts (optional)
- **Loop function**: Called periodically while module runs (optional)
- **Configuration**: Stack size, priority, period, runlevel, etc.

### Runlevels

Runlevels control when modules start during boot and operation:

| Runlevel | Name | Purpose |
|----------|------|---------|
| 0 | RUNLEVEL_INIT_START | Early initialization (logger, basic services) |
| 1-7 | RUNLEVEL_INIT_* | Progressive initialization stages |
| 8 | RUNLEVEL_RUNNING | Normal operation (all services active) |
| 9 | RUNLEVEL_SLEEP_LIGHT | Light sleep mode |
| 10 | RUNLEVEL_SLEEP_DEEP | Deep sleep mode |
| 11 | RUNLEVEL_SLEEP_HIBERN | Hibernation mode |
| 12-14 | RUNLEVEL_SHUTDOWN_* | Shutdown sequence |
| 15 | RUNLEVEL_STOP | Full stop |

### Module Lifecycle

```
Boot → RUNLEVEL_INIT_START (0)
        ↓
     Modules with runlevel 0 start
        ↓
     SetRunlevel(1)
        ↓
     Modules with runlevel ≤ 1 start
        ↓
     ... (progressive startup)
        ↓
     SetRunlevel(RUNLEVEL_RUNNING)
        ↓
     All modules with runlevel ≤ 8 running
        ↓
     Normal Operation
```

## API Reference

### Module Structure

```cpp
typedef struct _Module {
    const char*     Name;       // Module name (for task and logging)
    ModuleInitFn    Init;       // Init function (can be NULL)
    ModuleLoopFn    Loop;       // Loop function (can be NULL)
    uint32_t        Period;     // Loop period in ms (0 = Loop manages delays)
    void*           Params;     // Optional parameters for Init
    uint32_t        StackSize;  // FreeRTOS stack size in bytes
    uint8_t         Priority;   // FreeRTOS priority (0=low, configMAX_PRIORITIES-1=high)
    uint8_t         Runlevel;   // Runlevel when module starts (0-15)
} Module;
```

### Function Signatures

```cpp
// Module init function
eStatus (*ModuleInitFn)(void* params);

// Module loop function
eStatus (*ModuleLoopFn)();
```

Return `eOK` to continue, error code to stop module.

### Module Host Functions

#### Start Module Host

```cpp
eStatus ModuleHost_Start(const Module* const modules, const uint32_t moduleCount);
```

Initialize and start the module host. Automatically starts all modules at runlevel 0.

**Parameters:**
- `modules`: Array of Module structures
- `moduleCount`: Number of modules in array

**Returns:** `eOK` on success, error code on failure

**Example:**
```cpp
const Module modules[] = {
    { "Logger", LogInit, LogTask, 5, NULL, 4096, 2, 0 },
    { "WiFi", WiFiInit, WiFiTask, 1000, &config, 8192, 1, 3 },
};
ModuleHost_Start(modules, ARRAY_SIZE(modules));
```

#### Set Runlevel

```cpp
eStatus ModuleHost_SetRunlevel(uint8_t newRunlevel);
```

Transition to a new runlevel. Starts all modules assigned to that runlevel or below.

**Parameters:**
- `newRunlevel`: Target runlevel (0-15)

**Returns:** `eOK` on success, error code on failure

**Note:** During boot (runlevels 0-8), only forward transitions are allowed.

**Example:**
```cpp
// Boot sequence
ModuleHost_SetRunlevel(1);  // Start runlevel 1 modules
ModuleHost_SetRunlevel(3);  // Start runlevel 2-3 modules
ModuleHost_SetRunlevel(RUNLEVEL_RUNNING);  // Start all remaining modules
```

#### Get Current Runlevel

```cpp
uint8_t ModuleHost_GetRunlevel(void);
```

Returns the current system runlevel.

## Examples

### Multi-Stage Boot Sequence

```cpp
#include <zModuleHost.h>

// Runlevel 0: Core services
eStatus Logger_Init(void* p) { /* ... */ return eOK; }
eStatus Logger_Task() { /* ... */ return eOK; }

// Runlevel 1: System state management
eStatus SysState_Init(void* p) { /* ... */ return eOK; }
eStatus SysState_Task() { /* ... */ return eOK; }

// Runlevel 3: Network services
eStatus WiFi_Init(void* p) { /* ... */ return eOK; }
eStatus WiFi_Task() { /* ... */ return eOK; }

// Runlevel 5: Application services
eStatus App_Init(void* p) { /* ... */ return eOK; }
eStatus App_Task() { /* ... */ return eOK; }

const Module modules[] = {
    // Core services start first
    { "Logger",   Logger_Init,   Logger_Task,   5,    NULL, 4096,  2, 0 },

    // System state management
    { "SysState", SysState_Init, SysState_Task, 1000, NULL, 8192,  1, 1 },

    // Network services
    { "WiFi",     WiFi_Init,     WiFi_Task,     1000, NULL, 8192,  1, 3 },

    // Application services
    { "App",      App_Init,      App_Task,      100,  NULL, 16384, 1, 5 },
};

void setup() {
    // Start at runlevel 0
    ModuleHost_Start(modules, ARRAY_SIZE(modules));

    // Progress through boot stages
    delay(100);
    ModuleHost_SetRunlevel(1);  // Start system state

    delay(100);
    ModuleHost_SetRunlevel(3);  // Start WiFi

    delay(1000);  // Wait for WiFi connection
    ModuleHost_SetRunlevel(RUNLEVEL_RUNNING);  // Start app
}
```

### Module with Parameters

```cpp
typedef struct {
    int sensorPin;
    float threshold;
} SensorParams;

eStatus Sensor_Init(void* params) {
    SensorParams* cfg = (SensorParams*)params;
    LOG(eLogInfo, "Sensor on pin %d, threshold %.2f", cfg->sensorPin, cfg->threshold);
    pinMode(cfg->sensorPin, INPUT);
    return eOK;
}

eStatus Sensor_Task() {
    // Read sensor...
    return eOK;
}

// Configuration
SensorParams sensorCfg = {
    .sensorPin = 34,
    .threshold = 25.0
};

const Module modules[] = {
    { "Sensor", Sensor_Init, Sensor_Task, 500, &sensorCfg, 8192, 1, 0 },
};
```

### Blocking Module (No Loop)

```cpp
// Module that blocks in Init (e.g., WiFi event handler)
eStatus WiFiEvents_Init(void* params) {
    LOG(eLogInfo, "WiFi event handler starting");

    // Register callbacks
    WiFi.onEvent(onWiFiEvent);

    // Block forever handling events
    while(1) {
        vTaskDelay(portMAX_DELAY);
    }

    return eOK;  // Never reached
}

const Module modules[] = {
    // No Loop function needed - Init blocks
    { "WiFiEvents", WiFiEvents_Init, NULL, 0, NULL, 4096, 1, 3 },
};
```

### Self-Managing Loop

```cpp
// Loop that manages its own delays (Period = 0)
eStatus FastTask_Loop() {
    while(1) {
        // Do very fast work
        processData();

        // Custom delay logic
        if (dataAvailable()) {
            vTaskDelay(1);  // Short delay if data ready
        } else {
            vTaskDelay(100);  // Longer delay if idle
        }
    }
    return eOK;  // Never reached
}

const Module modules[] = {
    // Period=0, Loop manages its own delays
    { "FastTask", NULL, FastTask_Loop, 0, NULL, 8192, 2, 0 },
};
```

### System State Machine

```cpp
typedef enum {
    STATE_BOOT,
    STATE_WIFI_CONNECTING,
    STATE_RUNNING,
    STATE_ERROR
} SystemState;

SystemState currentState = STATE_BOOT;

eStatus StateMachine_Task() {
    switch(currentState) {
        case STATE_BOOT:
            LOG(eLogInfo, "Boot complete, connecting WiFi");
            ModuleHost_SetRunlevel(3);  // Start WiFi
            currentState = STATE_WIFI_CONNECTING;
            break;

        case STATE_WIFI_CONNECTING:
            if (WiFi.status() == WL_CONNECTED) {
                LOG(eLogInfo, "WiFi connected, starting app");
                ModuleHost_SetRunlevel(RUNLEVEL_RUNNING);
                currentState = STATE_RUNNING;
            }
            break;

        case STATE_RUNNING:
            // Normal operation
            break;

        case STATE_ERROR:
            LOG(eLogError, "System error, rebooting");
            ESP.restart();
            break;
    }
    return eOK;
}

const Module modules[] = {
    { "StateMachine", NULL, StateMachine_Task, 1000, NULL, 4096, 1, 0 },
    // ... other modules
};
```

## Advanced Usage

### Runlevel-Based Service Management

```cpp
// Different services at different runlevels
const Module modules[] = {
    // Runlevel 0: Essential services
    { "Logger",    LogInit,    LogTask,    5,    NULL, 4096,  2, 0 },
    { "Config",    CfgInit,    NULL,       0,    NULL, 4096,  1, 0 },

    // Runlevel 1: System management
    { "SysState",  StateInit,  StateTask,  1000, NULL, 8192,  1, 1 },

    // Runlevel 3: Connectivity
    { "WiFi",      WiFiInit,   WiFiTask,   1000, NULL, 8192,  1, 3 },
    { "Time",      TimeInit,   TimeTask,   60000,NULL, 4096,  1, 3 },

    // Runlevel 5: Application services
    { "MQTT",      MQTTInit,   MQTTTask,   100,  NULL, 8192,  1, 5 },
    { "WebServer", WebInit,    WebTask,    10,   NULL, 16384, 1, 5 },
    { "Sensors",   SensorInit, SensorTask, 1000, NULL, 8192,  1, 5 },

    // Runlevel 8: Full operation
    { "Display",   DispInit,   DispTask,   50,   NULL, 16384, 1, 8 },
};

void setup() {
    Serial.begin(115200);

    // Start core services
    ModuleHost_Start(modules, ARRAY_SIZE(modules));

    // Progressive startup
    vTaskDelay(pdMS_TO_TICKS(100));
    ModuleHost_SetRunlevel(1);  // System management

    vTaskDelay(pdMS_TO_TICKS(100));
    ModuleHost_SetRunlevel(3);  // Connectivity

    // Wait for WiFi
    int timeout = 30;
    while (WiFi.status() != WL_CONNECTED && timeout > 0) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        timeout--;
    }

    if (WiFi.status() == WL_CONNECTED) {
        ModuleHost_SetRunlevel(5);  // Application services
        vTaskDelay(pdMS_TO_TICKS(500));
        ModuleHost_SetRunlevel(RUNLEVEL_RUNNING);  // Full operation
    }
}
```

### Priority and Stack Size Guidelines

```cpp
const Module modules[] = {
    // High priority, small stack: Time-critical, simple task
    { "Watchdog",  WDInit,  WDTask,  100, NULL, 2048,  3, 0 },

    // High priority, large stack: Time-critical, complex task
    { "ISRHandler",ISRInit, ISRTask, 1,   NULL, 8192,  3, 0 },

    // Normal priority, medium stack: Regular service
    { "Sensor",    SnsInit, SnsTask, 1000,NULL, 4096,  1, 3 },

    // Low priority, large stack: Background processing
    { "DataProc",  PrcInit, PrcTask, 5000,NULL, 16384, 0, 5 },
};
```

## Best Practices

### Module Design

1. **Keep Init Short**: Init should set up resources and return quickly
2. **Handle Errors**: Return error codes to stop module if initialization fails
3. **Use Runlevels**: Assign runlevels based on dependencies
4. **Size Stack Appropriately**: Monitor stack usage and adjust
5. **Choose Period Wisely**: Balance responsiveness with CPU usage

### Runlevel Assignment

```cpp
// Runlevel 0: No dependencies (core services)
- Logger
- Configuration
- Hardware initialization

// Runlevel 1-2: System infrastructure
- System state management
- Memory management
- Basic I/O

// Runlevel 3-4: Connectivity
- WiFi
- Network time
- Basic protocols

// Runlevel 5-7: Application services
- MQTT, HTTP clients
- Sensor management
- Data processing

// Runlevel 8: Full operation
- User interface
- Advanced features
- Optional services
```

### Error Handling

```cpp
eStatus MyModule_Init(void* params) {
    if (!initializeHardware()) {
        LOG(eLogError, "Hardware init failed");
        return eFAILED;  // Module will not start Loop
    }
    return eOK;
}

eStatus MyModule_Task() {
    if (errorCondition()) {
        LOG(eLogError, "Fatal error, stopping module");
        return eFAILED;  // Task will exit
    }
    return eOK;  // Continue running
}
```

## Troubleshooting

### Module Won't Start

1. Check that `ModuleHost_Start()` was called
2. Verify runlevel has been set high enough: `ModuleHost_SetRunlevel()`
3. Check Init function return value (must be `eOK`)
4. Enable debug logging to see module state transitions

### Stack Overflow

1. Monitor stack usage during development
2. Increase StackSize in Module definition
3. Reduce local variable usage
4. Move large buffers to heap

### Task Priority Issues

1. Higher priority tasks preempt lower priority
2. Avoid priority inversion (low priority blocking high priority)
3. Use appropriate priorities (0-3 typically sufficient)
4. Time-critical tasks get higher priority

### Runlevel Transition Fails

1. Check that transition is forward (0→8) during boot
2. Verify newRunlevel ≤ RUNLEVEL_STOP (15)
3. Check logger output for specific error messages

## Performance Considerations

- **Stack Usage**: Each task allocates stack from heap - monitor total RAM usage
- **Task Switching**: More tasks = more context switching overhead
- **Priority**: Use priorities wisely to avoid starvation
- **Period**: Shorter periods = more CPU usage, longer = less responsive

## Notes

- Module array must remain valid for program lifetime (typically const global)
- Runlevel transitions during boot (0-8) must be forward only
- Each module runs in its own FreeRTOS task
- Tasks are created when their runlevel is reached
- Currently, tasks cannot be stopped (no downward runlevel transitions)
- Logger should be initialized before ModuleHost for best logging

## License

MIT License - see LICENSE file for details

## Author

Ivan Vasilev, Zmei Research Ltd.

## Contributing

Contributions welcome! Please submit pull requests or open issues on GitHub.
