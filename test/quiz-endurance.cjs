// node test/quiz-endurance.cjs [число запусков]
const { Board,codes,rows } = require('./quiz-board.cjs');
const assert = require('node:assert/strict');
const total = Number(process.argv[2] || 30);
const board = new Board();
board.type('B');
for(let game=0;game<2;game++) {
  if(game) board.type('A');
  for(let n=1;n<=total;n++) {
    board.choose(game);
    board.type('ABCD'[n%4]);
    for(let i=0;i<5;i++) {
      if (!game) {
        board.expectState('input',i);
        board.type(codes[i]);
      } else {
        board.expectState('show',i);
        assert.equal(board.data.target,rows[i]);
        board.skipShow();
        board.restore(rows[i]);
      }
    }
    board.expectState('finished',5);
    assert.equal(board.data.errors,0);
    assert.ok(board.data.left>0);
    board.back();
    if(n%5===0 || n===total) console.log(game?'Memory':'Decoder',n,'/',total,'OK');
  }
}
