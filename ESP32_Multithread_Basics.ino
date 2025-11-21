#include <Arduino.h>
#define LED_BOARD 2   // LED on BOARD
#define LED_EXTERNAL 4   // external LED

// task parameter structure
struct BlinkParams{
  const char* name;  // task name
  int pin;           // LED pin
  int interval;      // blink interval(ms)
};

// Handler
TaskHandle_t boardBlinkHandle = NULL;
TaskHandle_t externalBlinkHandle = NULL;
TaskHandle_t monitorHandle = NULL;

// gloabl variable to control monitor delay or not, volatile force take the newest value from memory, avoid optimizaion
volatile bool monitorDelayorNot = true;

// LED blink task
void TaskBlink(void *parameters)
{
  BlinkParams* blinkParams = (BlinkParams*) parameters;
  pinMode(blinkParams->pin, OUTPUT);

  Serial.printf("[%s] started on core %d (interval: %d ms)\n", 
                blinkParams->name, xPortGetCoreID(), blinkParams->interval);

  while(true)
  {
    digitalWrite(blinkParams->pin, HIGH);
    Serial.printf("[%s] HIGH  | time=%lu | core=%d\n",
                  blinkParams->name, millis(), xPortGetCoreID());
    vTaskDelay(blinkParams->interval / portTICK_PERIOD_MS);

    digitalWrite(blinkParams->pin, LOW);
    Serial.printf("[%s] LOW   | time=%lu | core=%d\n",
                  blinkParams->name, millis(), xPortGetCoreID());
    vTaskDelay(blinkParams->interval / portTICK_PERIOD_MS);

  }
}

// Monitor task
void TaskMonitor(void *parameters)
{
  while(true)
  {
    (void) parameters; // didn't use parameters
    // pcTaskGetName(NULL) -> return the running task name
    Serial.printf("[%s] started on core %d\n", pcTaskGetName(NULL), xPortGetCoreID());
    if(monitorDelayorNot == true )
    {
      vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    else
    {
      static unsigned long last = 0;
      if (millis() - last > 10000) // After running for 10 seconds, the monitor task yields the CPU for one second to allow other tasks to execute
      {
        vTaskDelay(1000 / portTICK_PERIOD_MS);  // give up control for 1 sec
      }
    }
  }


}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== FreeRTOS Multi-Core Priority Visualization Demo ===");
  static BlinkParams boardBlinkParams = {"boardBlinkTask", LED_BOARD, 1000};
  static BlinkParams externalBlinkParams = {"externalBlinkTask", LED_EXTERNAL, 300};

  // boardBlinkTask
  xTaskCreatePinnedToCore(
    TaskBlink,              // task function
    boardBlinkParams.name,  // task name
    2048,                   // stack size
    &boardBlinkParams,      // task parameters
    1,                      // task priority (bigger number, higher priority)
    &boardBlinkHandle,      // handle (to control task)
    0                       // core number
  );

  // externalBlinkTask
  xTaskCreatePinnedToCore(
    TaskBlink,
    externalBlinkParams.name,
    2048,
    &externalBlinkParams,
    1,
    &externalBlinkHandle,
    1
  );

  // monitorTask
  xTaskCreatePinnedToCore(
    TaskMonitor,
    "monitorTask",
    2048,
    NULL,
    3, // high priority
    &monitorHandle,
    1
  );
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input == "stop board LED") {
      Serial.println("[Suspending boardBlinkTask]");
      vTaskSuspend(boardBlinkHandle);
    }
    else if (input == "resume board LED") {
      Serial.println("[Resuming boardBlinkTask]");
      vTaskResume(boardBlinkHandle);
    }
    else if (input == "stop external LED") {
      Serial.println("[Suspending externalBlinkTask]");
      vTaskSuspend(externalBlinkHandle);
    }
    else if (input == "resume external LED") {
      Serial.println("[resuming externalBlinkTask]");
      vTaskResume(externalBlinkHandle);
    }
    else if (input == "stop monitor") {
      Serial.println("[Suspending monitorTask]");
      vTaskSuspend(monitorHandle);
    }
    else if (input == "resume monitor") {
      Serial.println("[resuming monitorTask]");
      vTaskResume(monitorHandle);
    }
    else if (input == "delete board LED") {
      Serial.println("[Deleting boardBlinkTask]");
      vTaskDelete(boardBlinkHandle);
      boardBlinkHandle = NULL;
    }
    else if (input == "delete external LED") {
      Serial.println("[Deleting externalBlinkTask]");
      vTaskDelete(externalBlinkHandle);
      externalBlinkHandle = NULL;
    }
    else if (input == "delete monitor") {
      Serial.println("[Deleting Monitor]");
      vTaskDelete(monitorHandle);
      monitorHandle = NULL;
    }
    else if (input == "stop monitor delay")
    {
      Serial.println("[Stoping Monitor delay]");
      monitorDelayorNot = false;
    }
    else if (input == "keep monitor delay")
    {
      Serial.println("[Keeping Monitor delay]");
      monitorDelayorNot = true;
    }
    else {
      Serial.println("[Unknown command]");
    }
  }
}























