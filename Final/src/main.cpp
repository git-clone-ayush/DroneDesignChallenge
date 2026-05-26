#include <Arduino.h>
#include "config/BuildConfig.h"
#include "app/App.h"

App app;

void setup() {
#if LOG_SERIAL
  Serial.begin(115200);
  delay(200);
  Serial.println("\nBoot");
#endif

  app.begin();
}

void loop() {
  app.update();
}
