/*==============================================================================
   zModuleHost - FreeRTOS-based module hosting system with runlevel support

   Copyright 2020-2026 Ivan Vasilev, Zmei Research Ltd.

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to deal
   in the Software without restriction, including without limitation the rights
   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
   copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
   SOFTWARE.
  ============================================================================*/

//==============================================================================
//  Multi-include guard
//==============================================================================
#ifndef INC_ZMODULEHOST_H
#define INC_ZMODULEHOST_H

//==============================================================================
//  Includes
//==============================================================================
#include <globals.h>

//==============================================================================
//  Defines
//==============================================================================

/**
 * @brief Runlevel definitions
 *
 * Runlevels control the order in which modules are started.
 * Lower runlevels start first during boot, higher runlevels during normal operation.
 */
#define RUNLEVEL_INIT_START     0       ///< System initialization start
#define RUNLEVEL_INIT_END       7       ///< System initialization end
#define RUNLEVEL_RUNNING        8       ///< Normal operation
#define RUNLEVEL_SLEEP_LIGHT    9       ///< Light sleep
#define RUNLEVEL_SLEEP_DEEP     10      ///< Deep sleep
#define RUNLEVEL_SLEEP_HIBERN   11      ///< Hibernation
#define RUNLEVEL_SHUTDOWN_START 12      ///< Shutdown start
#define RUNLEVEL_SHUTDOWN_END   14      ///< Shutdown end
#define RUNLEVEL_STOP           15      ///< Full stop

//==============================================================================
//  Exported types
//==============================================================================

/**
 * @brief Module initialization function pointer
 *
 * Called once when the module task starts.
 *
 * @param params Optional parameters passed from Module structure
 * @return eStatus - eOK to continue to Loop, error code to exit task
 */
typedef eStatus (*ModuleInitFn)(void* params);

/**
 * @brief Module loop function pointer
 *
 * Called periodically if Init succeeded. If the module has a non-zero Period,
 * this function is called repeatedly with delays. If Period is 0, the function
 * should not return and manage its own delays/yields.
 *
 * @return eStatus - eOK to continue running, error code to exit task
 */
typedef eStatus (*ModuleLoopFn)();

/**
 * @brief Module descriptor structure
 *
 * Defines a module's configuration including its init/loop functions,
 * FreeRTOS task parameters, and runlevel assignment.
 */
typedef struct _Module
{
    const char*     Name;       ///< Module name (used for task name and logging)
    ModuleInitFn    Init;       ///< Initialization function (can be NULL)
    ModuleLoopFn    Loop;       ///< Loop function (can be NULL if Init is blocking)
    uint32_t        Period;     ///< Loop period in milliseconds (0 = Loop manages its own delays)
    void*           Params;     ///< Optional parameters passed to Init function
    uint32_t        StackSize;  ///< FreeRTOS task stack size in bytes
    uint8_t         Priority;   ///< FreeRTOS task priority (0=lowest, configMAX_PRIORITIES-1=highest)
    uint8_t         Runlevel;   ///< Runlevel at which this module starts (0-15)
} Module;

//==============================================================================
//  Exported functions
//==============================================================================

/**
 * @brief Start the module host with a list of modules
 *
 * Initializes the module host and starts all modules at runlevel 0.
 * Each module runs in its own FreeRTOS task.
 *
 * @param modules Pointer to array of Module structures
 * @param moduleCount Number of modules in the array
 * @return eStatus - eOK on success, error code on failure
 *
 * @note This function should be called once during system initialization.
 * @note The module array must remain valid for the lifetime of the program.
 *
 * @example
 * const Module modules[] = {
 *     { "Logger", LogInit, LogTask, 5, NULL, 4096, 2, 0 },
 *     { "WiFi", WiFiInit, WiFiTask, 1000, &config, 8192, 1, 3 },
 * };
 * ModuleHost_Start(modules, ARRAY_SIZE(modules));
 */
eStatus ModuleHost_Start(const Module* const modules, const uint32_t moduleCount);

/**
 * @brief Set the system runlevel
 *
 * Transitions to a new runlevel and starts all modules assigned to that runlevel
 * or below. Used for boot sequencing and power management.
 *
 * @param newRunlevel Target runlevel (0-15)
 * @return eStatus - eOK on success, error code on failure
 *
 * @note Only transitions forward (to higher runlevels) are allowed during boot (0-8)
 * @note Modules are started automatically when their assigned runlevel is reached
 *
 * @example
 * // During boot sequence
 * ModuleHost_SetRunlevel(RUNLEVEL_RUNNING);  // Start all modules with runlevel <= 8
 */
eStatus ModuleHost_SetRunlevel(uint8_t newRunlevel);

/**
 * @brief Get the current system runlevel
 *
 * @return uint8_t - Current runlevel (0-15)
 */
uint8_t ModuleHost_GetRunlevel(void);

#endif // INC_ZMODULEHOST_H
