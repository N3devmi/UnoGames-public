#include "src/UnoPad.h"
#include "src/Klondike.h"

UnoPad pad;
using namespace Klondike;
Game game;
enum View : uint8_t { BOARD, OPTIONS, CONFIRM, WON };
View view;
uint8_t cursor, source, option;
bool invalid;
uint32_t noticeAt;

// Контурные черви и бубны — красные, сплошные пики и трефы — чёрные.
const uint8_t suits[][7] PROGMEM = {
  {0x6c,0x92,0x82,0x82,0x44,0x28,0x10},
  {0x10,0x38,0x7c,0xfe,0xee,0x10,0x38},
  {0x10,0x28,0x44,0x82,0x44,0x28,0x10},
  {0x38,0x38,0x10,0x7c,0xfe,0xd6,0x38}
};
const uint8_t ten[7] PROGMEM={0x4c,0x52,0x52,0x52,0x52,0x52,0x4c};
const uint8_t recycle[8] PROGMEM={0x3c,0x42,0x85,0x87,0xe1,0xa1,0x42,0x3c};
const char ranks[] PROGMEM=" A23456789XJQK";

void face(uint8_t x, uint8_t y, uint8_t card) {
  const uint8_t value=rank(card);
  if (value==10) pad.lcd.drawBitmapP(x+1,y,1,7,ten);
  else {
    const char label[]={char(pgm_read_byte(ranks+value)),0};
    pad.lcd.drawStr(x+2,y-1,label);
  }
  pad.lcd.drawBitmapP(x+8,y,1,7,suits[suit(card)]);
}

void drawSlot(uint8_t slot, uint8_t x, uint8_t y) {
  const bool focus=slot==cursor;
  const uint8_t card=game.top(slot);
  if (focus) {
    pad.lcd.drawRBox(x,y,17,13,2);
    pad.lcd.setColorIndex(0);
  } else if (card!=NONE || slot==STOCK) pad.lcd.drawRFrame(x,y,17,13,2);
  else if (slot!=MENU) {
    for (uint8_t i=0;i<=16;i+=4) {
      pad.lcd.drawPixel(x+i,y);
      pad.lcd.drawPixel(x+i,y+12);
    }
    for (uint8_t i=3;i<12;i+=3) {
      pad.lcd.drawPixel(x,y+i);
      pad.lcd.drawPixel(x+16,y+i);
    }
  }
  if (slot==STOCK) {
    const uint8_t left=game.size-game.dealt;
    if (left) {
      char n[4];
      utoa(left,n,10);
      pad.lcd.drawStr(x+(left<10?6:3),y+1,n);
      pad.lcd.drawHLine(x+3,y+10,11);
    } else if (game.size) pad.lcd.drawBitmapP(x+4,y+2,1,8,recycle);
  } else if (slot==MENU) {
    for (uint8_t i=3;i<=9;i+=3) pad.lcd.drawHLine(x+3,y+i,10);
  } else if (card!=NONE) face(x,y+3,card);
  else if (home(slot)) pad.lcd.drawBitmapP(x+5,y+3,1,7,suits[slot-HOME]);
  pad.lcd.setColorIndex(1);
  if (source==slot) pad.lcd.drawBox(x,y+14,17,2);
  else if (source!=NONE && game.length(source,slot)) pad.lcd.drawHLine(x+5,y+14,7);
}

void drawColumn(uint8_t i) {
  const Column& p=game.piles[i];
  const uint8_t x=2+i*18;
  uint8_t y=19;
  for (uint8_t j=0;j<p.hidden;++j,y+=2) {
    pad.lcd.drawHLine(x+1,y,15);
    pad.lcd.drawPixel(x,y+1);
    pad.lcd.drawPixel(x+16,y+1);
  }
  // Длинный ряд сжимаем в середине, сохраняя видимыми начало и конец.
  const uint8_t visible=p.size-p.hidden;
  const uint8_t room=1+(47-y)/9;
  for (uint8_t j=p.hidden; j+1<p.size; ++j) {
    pad.lcd.drawHLine(x,y,17);
    pad.lcd.drawVLine(x,y,9);
    pad.lcd.drawVLine(x+16,y,9);
    face(x,y+1,p.cards[j]);
    y+=9;
    if (j==p.hidden && visible>room) {
      j+=visible-room;
      for (uint8_t k=3;k<14;k+=4) pad.lcd.drawHLine(x+k,y,2);
      ++y;
    }
  }
  drawSlot(TABLE+i,x,y);
}

void drawGame() {
  if (view==BOARD) {
    for (uint8_t i=0;i<7;++i) {
      drawSlot(i,2+i*18,0);
      drawColumn(i);
    }
    pad.lcd.drawHLine(0,17,128);
    if (invalid) {
      pad.lcd.setColorIndex(0);
      pad.lcd.drawBox(25,23,78,17);
      pad.lcd.setColorIndex(1);
      pad.lcd.drawRFrame(26,24,76,15,2);
      pad.text(46,28,F("НЕЛЬЗЯ"));
    }
    return;
  }
  if (view==WON) {
    pad.text(22,4,F("ПОБЕДА!"),2);
    pad.text(28,26,F("ХОДОВ"));
    char n[6];
    utoa(game.moves,n,10);
    pad.lcd.drawStr(69,25,n);
    pad.text(13,48,F("ОК НОВАЯ РАЗДАЧА"));
    return;
  }
  const bool confirm=view==CONFIRM;
  pad.text(4,3,confirm?F("НОВАЯ РАЗДАЧА?"):F("КОСЫНКА"));
  if (!confirm) {
    char n[6];
    utoa(game.moves,n,10);
    pad.text(62,3,F("ХОДОВ"));
    pad.lcd.drawStr(128-6*strlen(n),2,n);
  }
  pad.lcd.drawHLine(0,12,128);
  for (uint8_t i=0;i<(confirm?2:3);++i) {
    const uint8_t y=15+i*16;
    if (option==i) {
      pad.lcd.drawRBox(0,y,128,15,2);
      pad.lcd.setColorIndex(0);
    }
    if (confirm) pad.text(9,y+4,i==0?F("НЕТ"):F("ДА"));
    else if (i==0) pad.text(9,y+4,F("ПРОДОЛЖИТЬ"));
    else if (i==1) pad.text(9,y+4,F("ОТМЕНИТЬ ХОД"));
    else pad.text(9,y+4,F("НОВАЯ РАЗДАЧА"));
    pad.lcd.setColorIndex(1);
  }
}

void newDeal() {
  game.deal();
  cursor=STOCK;
  source=NONE;
  view=BOARD;
  invalid=false;
}

void choose() {
  if (cursor==MENU) {
    option=0;
    view=OPTIONS;
  } else if (source==cursor) source=NONE;
  else if (source!=NONE) {
    if (game.move(source,cursor)) {
      source=NONE;
      if (game.won()) view=WON;
    } else invalid=true;
  } else if (cursor==STOCK) invalid=!game.draw();
  else if (game.top(cursor)!=NONE) source=cursor;
  else invalid=true;
}

void menuKey(uint8_t keys) {
  const uint8_t count=view==CONFIRM?2:3;
  if (keys & pad.buttons.ok()) {
    if (view==CONFIRM) {
      if (option) newDeal();
      else view=BOARD;
    } else if (option==2) {
      option=0;
      view=CONFIRM;
    } else {
      view=BOARD;
      if (option==1) {
        const uint8_t last=game.undo();
        if (last!=NONE) cursor=last;
        else invalid=true;
        source=NONE;
      }
    }
  } else if (keys & pad.buttons.left) option=(option+count-1)%count;
  else option=(option+1)%count;
}

void setup() {
  pad.begin();
  randomSeed(micros() ^ analogRead(A0));
  newDeal();
  pad.render(drawGame);
  pad.begin();
}

void loop() {
  const uint32_t now=millis();
  const uint8_t keys=pad.poll(now);
  if (!keys && !(invalid && now-noticeAt>=480)) return;
  invalid=false;
  if (keys) {
    if (view==WON) {
      if (keys & pad.buttons.ok()) newDeal();
    } else if (view!=BOARD) menuKey(keys);
    else if (keys & pad.buttons.ok()) choose();
    else if (keys & pad.buttons.down) cursor=cursor<TABLE ? cursor+7 : cursor-7;
    else {
      const uint8_t row=cursor<TABLE ? 0 : TABLE;
      cursor=row+(cursor-row+((keys & pad.buttons.left)?6:1))%7;
    }
  }
  pad.render(drawGame);
  if (invalid) noticeAt=millis();
}
