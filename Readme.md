# ESP32 FreeRTOS Multi-Core Task Visualization Demo

## Overview
This project demonstrates how to use **FreeRTOS** on a **dual-core ESP32** to create multiple tasks,  
assign them to different cores with distinct priorities, and observe **scheduling behavior, CPU starvation, and core isolation** through Serial interaction.

---

## System Architecture

| Task Name | Core | Priority | Description |
|------------|-------|-----------|-------------|
| `boardBlinkTask` | Core 0 | 1 | Controls the onboard LED, blinking every 1 second |
| `externalBlinkTask` | Core 1 | 1 | Controls the external LED, blinking every 0.3 seconds |
| `monitorTask` | Core 0 or 1 (configurable) | 3 (High) | Prints status and can simulate CPU monopolization |

---

## Serial Commands

| Command | Description |
|----------|-------------|
| `stop board LED` / `resume board LED` | Suspend or resume the onboard LED task |
| `stop external LED` / `resume external LED` | Suspend or resume the external LED task |
| `stop monitor` / `resume monitor` | Suspend or resume the monitor task |
| `delete board LED` / `delete external LED` / `delete monitor` | Permanently delete a specific task |
| `stop monitor delay` | Remove delay inside the monitor task → simulate a high-priority task fully occupying CPU time |
| `keep monitor delay` | Re-enable delay, allowing other tasks to run normally |

---

## Observation Topics

### 1. Task Priority and Starvation
- `monitorTask` has a **priority of 3**, higher than the LED tasks (priority 1).  
- When its internal `vTaskDelay()` is disabled, FreeRTOS will continuously schedule this high-priority task.  
- Result: other tasks on the same core cannot run — a clear **CPU starvation** scenario.



### 2️. Core 1 vs. Core 0 Behavior

| Aspect | Core 1 (Application Core) | Core 0 (System Core) |
|---------|---------------------------|----------------------|
| Runs Arduino `loop()` | ✅ Yes | ❌ No |
| Includes Wi-Fi / Timer / Idle tasks | ❌ Few | ✅ Many |
| When high-priority task has no delay | Completely locks CPU — LEDs and Serial stop responding | Cannot fully monopolize, still interrupted by ISRs |
| Need to manually call `vTaskDelay(1)` to yield | ✅ Required (otherwise `loop()` freezes) | ⚠️ Optional, system ISRs will preempt |

**Conclusion:**  
- **Core 1** is the Arduino application core. A high-priority task with no delay can monopolize it completely.  
- **Core 0** handles Wi-Fi, timers, and system scheduling, so even a busy loop cannot freeze it entirely — interrupts still occur.

---

## Experiment Checklist

1. **Normal Operation**  
   - Both LEDs blink alternately, and the monitor prints once per second.

2. **Input `stop monitor delay` (with monitor on Core 1)**  
   - The external LED and Serial output stop — CPU is fully occupied by the monitor task.

3. **Input `keep monitor delay`**  
   - Since `monitorTask` is designed to *insert a 1-second delay after 10 seconds of continuous execution*, you’ll notice that after sending `stop monitor delay`, Serial input becomes responsive again briefly every 10 seconds, and the external LED blinks for that 1-second interval.

4. **Move the monitor task to Core 0 and test again**
   ```cpp
   xTaskCreatePinnedToCore(TaskMonitor, "monitorTask", 2048, NULL, 3, &monitorHandle, 0);
   ```
   - External LED and Serial remain responsive.  
   - Onboard LED continues blinking due to timer ISR preemption.

---

## Key API Concepts

| Function | Purpose |
|-----------|----------|
| `xTaskCreatePinnedToCore()` | Creates a FreeRTOS task and binds it to a specific CPU core |
| `vTaskDelay()` | Pauses a task and yields CPU time to others |
| `vTaskSuspend()` / `vTaskResume()` | Manually suspend or resume a task |
| `pcTaskGetName(NULL)` | Returns the current task’s name |
| `xPortGetCoreID()` | Returns which core the current task runs on |
| `volatile` variable | Ensures the latest memory value is read across tasks (avoids compiler optimization) |

---

## Design Guidelines

| Use Case | Recommended Core | Notes |
|-----------|------------------|-------|
| Sensor or background tasks | Core 0 | Keeps `loop()` and Serial free |
| Main logic / communication | Core 1 | Default Arduino core |
| High-priority tasks | Core 0 or 1 | Always call `vTaskDelay(1)` periodically to avoid starvation |
| CPU load simulation | Core 1 | Place on Core 1 to observe full CPU monopolization |

---

## Summary

| Concept | Demonstrated Through |
|----------|----------------------|
| Multi-core FreeRTOS scheduling | Separate tasks on Core 0 and Core 1 |
| Priority and starvation | Disabling monitor delay |
| Interrupt-driven preemption | Core 0 continues blinking even under load |


**Conclusion:**  
This experiment shows **dual-core scheduling, task priority, and interrupt behavior** on ESP32,  
and why **Core 1** can be fully monopolized by a busy task while **Core 0** remains interrupt-driven and partially responsive.
