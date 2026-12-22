#include <UnoPad.h>
#include <PairsGame.h>

UnoPad pad;

void setup() {
  pad.begin();
  pad.render(PairsGame::drawGame);
}

void loop() {
  const uint32_t now = millis();
  const uint8_t keys = pad.poll(now);
  if (PairsGame::phase == PairsGame::MENU || PairsGame::phase == PairsGame::WON) {
    if (keys & pad.buttons.ok()) PairsGame::start(false);
    return;
  }
  PairsGame::tick(now, keys);
}
