// Только для автоматического теста в AVR8js. Обе игры поставляются в Arcade.
#include <NewYearRules.h>
using namespace NewYear;

static bool matches(const Answer &a, const char* text) {
  for (uint8_t i=0; i<a.length; ++i) if ('A'+a.data[i]!=text[i]) return false;
  return !text[a.length];
}

static bool checkCode(uint8_t stage, uint16_t number, uint8_t mark, uint8_t word, const char* expected) {
  Answer a;
  const Cipher c = {number, mark, word};
  decode(stage,c,a);
  return matches(a,expected);
}

uint8_t verifyRules() {
  const char* fixed[5] = {"A","BBB","AABBB","CCCDDA","DDDDAABB"};
  Session s = {};
  s.game=DECODER;
  s.start(0);
  for(uint8_t i=0;i<5;i++) {
    s.passed=i;
    s.next(0);
    if(!matches(s.target,fixed[i])) return 1;
  }
  const char* digits[12] = {"A","AA","AAA","C","CC","CCC","BBB","BBBB","BBBBB","DD","DDD","DDDD"};
  for(uint8_t n=1;n<=12;n++) if(!checkCode(1,n,0,0,digits[n-1])) return 2;
  for(uint8_t mark=0;mark<4;mark++) {
    char text[10] = {};
    text[0]="ABCD"[mark];
    if(!checkCode(0,0,mark,0,text)) return 3;
    for(uint8_t word=0;word<4;word++) for(uint8_t n=1;n<=9;n++) {
      const uint8_t repeats[] = {2,3,4,1};
      memset(text,'A'+word,repeats[mark]);
      strcpy(text+repeats[mark],digits[n-1]);
      if(!checkCode(2,n,mark,word,text)) return 4;
      memset(text,(n%2?"ABCD":"BCDA")[word],3);
      strcpy(text+(mark==3?3:2),n%2?"BBA":"DDA");
      if(!checkCode(3,n,mark,word,text)) return 5;
    }
  }
  // Нечётная/чётная сумма и границы 5/6 для контрольной цифры.
  if (!checkCode(4,1000,1,1,"DDDCCD") || !checkCode(4,9999,3,0,"CCCAABB") ||
      !checkCode(4,2025,0,1,"DDDDCCD") || !checkCode(4,2026,0,1,"CCCCCCBB") ||
      !checkCode(4,1105,1,0,"DDDAAD") || !checkCode(4,1106,2,1,"CCCCCBB")) return 6;
  for(uint8_t g=0;g<2;g++) {
    s.game=Game(g);
    s.passed=5;
    for(uint16_t n=0;n<=1000;n++) {
      s.leftMs=s.duration()/1000*n;
      if(s.score()!=500+n/10) return 7;
    }
    s.leftMs=s.duration();
    for(uint8_t i=0;i<5;i++) {
      s.passed=i;
      if(s.score()!=100*i) return 8;
    }
    s.passed=5;
    s.leftMs=0;
    if(s.score()!=500) return 9;
    if(!g) {
      s.leftMs=72000UL;
      if(s.score()!=540) return 10;
      s.leftMs=71999UL;
      if(s.score()!=539) return 11;
    }
    s.start(0xfffffff0UL);
    if(!s.updateTime(0x10UL)||s.leftMs!=s.duration()-32) return 12;
    if(s.updateTime(s.startedAt+s.duration()) || s.leftMs || s.state!=FINISHED) return 13;
  }
  s.game=MEMORY;
  for(uint8_t stage=0;stage<5;stage++) {
    s.passed=stage;
    uint8_t last[7]={};
    for(uint8_t r=0;r<=16;r++) {
      s.retry=r;
      s.next(0);
      if(s.target.length!=stage+3 || (r&&!memcmp(last,s.target.data,s.target.length))) return 14;
      uint8_t used=0;
      for(uint8_t j=0;j<s.target.length;j++) {
        const uint8_t v=s.target.data[j];
        if(v>7 || (stage<3 && (used&(1<<v)))) return 15;
        used|=1<<v;
      }
      memcpy(last,s.target.data,s.target.length);
    }
  }
  return 255;
}

void setup() { GPIOR0 = verifyRules(); }
void loop() {}
