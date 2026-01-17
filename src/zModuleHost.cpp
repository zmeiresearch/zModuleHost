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
//  Includes
//==============================================================================
#include <Arduino.h>
#include "zModuleHost.h"
#include <logger.h>

//==============================================================================
//  Defines
//==============================================================================
#define CMP_NAME "zModuleHost"

//==============================================================================
//  Local types
//==============================================================================
typedef struct _ModuleState
{
    TaskHandle_t    taskHandle;
    bool            isRunning;
} ModuleState;

//==============================================================================
//  Local function definitions
//==============================================================================
static void     moduleHost(void* param);
static eStatus  startModulesForRunlevel(uint8_t runlevel);

//==============================================================================
//  Local data
//==============================================================================
static const Module* modules = NULL;
static uint32_t moduleCount = 0;
static ModuleState* moduleStates = NULL;
static uint8_t currentRunlevel = RUNLEVEL_STOP;

//==============================================================================
//  Local functions
//==============================================================================

//------------------------------------------------------------------------------
// Module task wrapper
//------------------------------------------------------------------------------
static void moduleHost(void* param)
{
    eStatus retVal = eOK;
    const Module* const module = (const Module* const)param;

    // Call init function if provided
    if (NULL != module->Init)
    {
        retVal = module->Init(module->Params);
    }

    // Run loop function if provided and init succeeded
    if (NULL != module->Loop)
    {
        while (eOK == retVal)
        {
            retVal = module->Loop();
            if (0 != module->Period)
            {
                vTaskDelay(module->Period / portTICK_PERIOD_MS);
            }
        }
    }

    // Task is exiting
    LOG(eLogInfo, "Module %s exiting", module->Name);
    vTaskDelete(NULL);
}

//------------------------------------------------------------------------------
// Start modules that should run at or below the specified runlevel
//------------------------------------------------------------------------------
static eStatus startModulesForRunlevel(uint8_t runlevel)
{
    eStatus retVal = eOK;

    if (modules == NULL || moduleStates == NULL)
    {
        LOG(eLogError, "Modules not initialized");
        return eFAILED;
    }

    for (uint32_t i = 0; i < moduleCount; i++)
    {
        // Only start modules that:
        // 1. Should be running at this runlevel or earlier
        // 2. Are not already running
        if (modules[i].Runlevel <= runlevel && !moduleStates[i].isRunning)
        {
            xTaskCreate(moduleHost,
                    modules[i].Name,
                    modules[i].StackSize,
                    (void*)&modules[i],
                    modules[i].Priority,
                    &moduleStates[i].taskHandle);

            if (moduleStates[i].taskHandle == NULL)
            {
                LOG(eLogCrit, "Error creating task for %s at runlevel %d",
                    modules[i].Name, runlevel);
                // Logger may not be working at that time!
                Serial.begin(115200);
                Serial.print("Error creating task for ");
                Serial.println(modules[i].Name);
                retVal = eFAILED;
            }
            else
            {
                moduleStates[i].isRunning = true;
                LOG(eLogInfo, "Started module %s at runlevel %d",
                    modules[i].Name, runlevel);
            }
        }
    }
    return retVal;
}

//==============================================================================
//  Exported functions
//==============================================================================

//------------------------------------------------------------------------------
// Initialize the module host with the module list
//------------------------------------------------------------------------------
eStatus ModuleHost_Start(const Module* const _modules, const uint32_t _moduleCount)
{
    eStatus retVal = eOK;

    // Store module list for later runlevel management
    modules = _modules;
    moduleCount = _moduleCount;

    // Allocate state tracking for all modules
    moduleStates = (ModuleState*)calloc(moduleCount, sizeof(ModuleState));
    if (moduleStates == NULL)
    {
        LOG(eLogCrit, "Failed to allocate module state array");
        return eFAILED;
    }

    // Initialize all module states
    for (uint32_t i = 0; i < moduleCount; i++)
    {
        moduleStates[i].taskHandle = NULL;
        moduleStates[i].isRunning = false;
    }

    // Start at runlevel 0 (boot start)
    currentRunlevel = RUNLEVEL_INIT_START;
    LOG(eLogInfo, "Module host initialized, starting at runlevel %d", currentRunlevel);
    startModulesForRunlevel(currentRunlevel);

    return retVal;
}

//------------------------------------------------------------------------------
// Set the system runlevel and start appropriate modules
//------------------------------------------------------------------------------
eStatus ModuleHost_SetRunlevel(uint8_t newRunlevel)
{
    eStatus retVal = eOK;

    if (newRunlevel > RUNLEVEL_STOP)
    {
        LOG(eLogError, "Invalid runlevel %d (max is %d)", newRunlevel, RUNLEVEL_STOP);
        return eFAILED;
    }

    if ((currentRunlevel <= 8) && (newRunlevel <= currentRunlevel))
    {
        LOG(eLogWarn, "Spurious transition %d -> %d ignored", currentRunlevel, newRunlevel);
        retVal = eINVALIDARG;
    }
    else
    {
        LOG(eLogInfo, "Transitioning from runlevel %d to %d", currentRunlevel, newRunlevel);

        // For runlevels 0-8 (boot and normal operation), ensure all modules
        // with runlevel <= current are started
        if (newRunlevel <= RUNLEVEL_RUNNING)
        {
            retVal = startModulesForRunlevel(newRunlevel);
            if (retVal != eOK)
            {
                LOG(eLogError, "Failed transitioning to runlevel %d", newRunlevel);
            }
        }

        currentRunlevel = newRunlevel;
        LOG(eLogInfo, "Now at runlevel %d", currentRunlevel);
    }

    return retVal;
}

//------------------------------------------------------------------------------
// Get the current runlevel
//------------------------------------------------------------------------------
uint8_t ModuleHost_GetRunlevel(void)
{
    return currentRunlevel;
}
