#include "src/UnoPad.h"
#include "src/Runner.h"

UnoPad pad;
bool finished = false;

void drawResult() {
  Runner::drawResult(false);
}

void setup() {
  pad.begin();
  Runner::start();
  pad.begin();
}

void loop() {
  const uint32_t now = millis();
  const uint8_t keys = pad.poll(now);
  if (finished) {
    if (keys & pad.buttons.ok()) {
      finished = false;
      Runner::start();
      pad.begin();
    }
  } else if (Runner::tick(now, keys)) {
    finished = true;
    pad.render(drawResult);
    pad.begin();
  }
}
