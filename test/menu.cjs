// При сравнении меню после переходов фаза снегопада может отличаться.
// Сохраняем орнамент, значки, надписи и выделение, маскируем поля по краям.
module.exports = function menuContent(uno, inverted=false) {
  const pixels=Buffer.from(uno.display.frame);
  if (inverted) for (let i=0;i<pixels.length;++i) pixels[i] ^= 0xff;
  for (let offset=12*16; offset<pixels.length; offset+=16) {
    pixels[offset] &= 0x03;
    pixels[offset+10] &= 0xf8;
    pixels.fill(0,offset+11,offset+16);
  }
  return pixels;
};
