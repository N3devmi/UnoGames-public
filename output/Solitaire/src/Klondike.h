#pragma once
#include <Arduino.h>

namespace Klondike {
// Вверху — колода, сброс, меню и дома. Внизу — семь столбцов.
enum Slot : uint8_t { STOCK, WASTE, MENU, HOME, TABLE = 7, END = 14, NONE = 255 };
const uint8_t HISTORY = 32;
struct Column {
  uint8_t cards[19]; // Не больше шести закрытых карт и ряда от короля до туза.
  uint8_t size, hidden;
};
struct Move {
  uint8_t from, to, count;
  bool revealed;
};

uint8_t rank(uint8_t card) { return card % 13 + 1; }
uint8_t suit(uint8_t card) { return card / 13; }
bool column(uint8_t slot) { return slot >= TABLE && slot < END; }
bool home(uint8_t slot) { return slot >= HOME && slot < TABLE; }

struct Game {
  Column piles[7];
  // До границы dealt лежат перевёрнутые карты, за ней — остаток колоды.
  uint8_t deck[24], dealt, size;
  uint8_t houses[4];
  Move history[HISTORY];
  uint8_t head, available;
  uint16_t moves;

  void deal() {
    uint8_t cards[52];
    for (uint8_t i=0; i<52; ++i) cards[i]=i;
    for (uint8_t i=51; i>0; --i) {
      const uint8_t j=random(i+1), temp=cards[i];
      cards[i]=cards[j];
      cards[j]=temp;
    }
    uint8_t next=0;
    for (uint8_t i=0; i<7; ++i) {
      Column& p=piles[i];
      p.hidden=i;
      p.size=i+1;
      memcpy(p.cards,cards+next,p.size);
      next+=p.size;
    }
    memcpy(deck,cards+next,sizeof(deck));
    memset(houses,0,sizeof(houses));
    size=sizeof(deck);
    dealt=head=available=moves=0;
  }

  uint8_t top(uint8_t slot) const {
    if (slot==WASTE && dealt) return deck[dealt-1];
    if (home(slot)) {
      const uint8_t s=slot-HOME;
      if (houses[s]) return s*13+houses[s]-1;
    }
    if (column(slot)) {
      const Column& p=piles[slot-TABLE];
      if (p.size) return p.cards[p.size-1];
    }
    return NONE;
  }

  bool won() const {
    return houses[0]+houses[1]+houses[2]+houses[3]==52;
  }

  void remember(Move m) {
    history[head]=m;
    head=(head+1)%HISTORY;
    if (available<HISTORY) ++available;
    ++moves;
  }

  bool draw() {
    if (!size) return false;
    remember({STOCK,WASTE,dealt,false});
    dealt=dealt<size ? dealt+1 : 0;
    return true;
  }

  // Упорядоченный открытый ряд даёт ровно одну допустимую длину переноса.
  uint8_t length(uint8_t from, uint8_t to) const {
    if (from==to) return 0;
    const uint8_t last=top(from);
    if (last==NONE) return 0;
    if (home(to))
      return suit(last)==to-HOME && rank(last)==houses[to-HOME]+1;
    if (!column(to)) return 0;
    const uint8_t dst=top(to);
    const uint8_t needed=dst==NONE ? 13 : rank(dst)-1;
    if (rank(last)>needed) return 0;
    const uint8_t count=needed-rank(last)+1;
    uint8_t first=last;
    if (column(from)) {
      const Column& p=piles[from-TABLE];
      if (count>p.size-p.hidden) return 0;
      first=p.cards[p.size-count];
    } else if (count!=1) return 0;
    if (dst!=NONE && (suit(first)&1)==(suit(dst)&1)) return 0;
    return count;
  }

  // Снимаем и кладём карты в том же порядке и при ходе, и при его отмене.
  void transfer(uint8_t from, uint8_t to, uint8_t count) {
    const uint8_t card=top(from);
    const uint8_t* src=&card;
    if (column(from)) {
      Column& p=piles[from-TABLE];
      p.size-=count;
      src=p.cards+p.size;
    } else if (from==WASTE) {
      memmove(deck+dealt-1,deck+dealt,size-dealt);
      --size;
      --dealt;
    } else --houses[from-HOME];

    if (column(to)) {
      Column& p=piles[to-TABLE];
      memcpy(p.cards+p.size,src,count);
      p.size+=count;
    } else if (to==WASTE) {
      memmove(deck+dealt+1,deck+dealt,size-dealt);
      deck[dealt++]=card;
      ++size;
    } else ++houses[to-HOME];
  }

  bool move(uint8_t from, uint8_t to) {
    const uint8_t count=length(from,to);
    if (!count) return false;
    transfer(from,to,count);
    bool revealed=false;
    if (column(from)) {
      Column& p=piles[from-TABLE];
      if (p.hidden && p.hidden==p.size) {
        --p.hidden;
        revealed=true;
      }
    }
    remember({from,to,count,revealed});
    return true;
  }

  uint8_t undo() {
    if (!available) return NONE;
    head=(head+HISTORY-1)%HISTORY;
    const Move& m=history[head];
    if (m.from==STOCK) dealt=m.count;
    else {
      transfer(m.to,m.from,m.count);
      if (m.revealed) ++piles[m.from-TABLE].hidden;
    }
    --available;
    --moves;
    return m.from;
  }
};
} // namespace Klondike
