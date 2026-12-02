#include "shared.h"
#include "gamepad.h"
#include "../../overlay/MD.emu/src/main/PadButtons.hh"
#include <cassert>
#include <cstdio>
#include <initializer_list>
t_input input{};
static unsigned readExtra(unsigned type, unsigned held) {
 input.dev[0]=type; input.pad[0]=held; gamepad_reset(0);
 for(int i=0;i<3;++i) { gamepad_1_write(0,0x40); gamepad_1_write(0x40,0x40); }
 return gamepad_1_read() & 15;
}
static bool readStart(unsigned held) {
 input.dev[0]=DEVICE_PAD6B; input.pad[0]=held; gamepad_reset(0);
 gamepad_1_write(0,0x40);
 return !(gamepad_1_read() & 0x20);
}
int main() {
 static_assert(MdPadButtons::comboMask == (INPUT_START|INPUT_X|INPUT_Y|INPUT_Z));
 MdPadButtons buttons;
 auto held=buttons.update(MdPadButtons::comboCode,true);
 assert(held==MdPadButtons::comboMask);
 assert(readStart(held) && readExtra(DEVICE_PAD6B,held)==8);
 assert(buttons.update(MdPadButtons::comboCode,false)==0);
 assert(!readStart(0) && readExtra(DEVICE_PAD6B,0)==15);
 // Independent key remains held after releasing the chord, and vice versa.
 for(unsigned code: {8u,9u,10u,11u}) {
  auto mask=1u<<(code-1);
  buttons={}; assert(buttons.update(code,true)==mask);
  assert(buttons.update(13,true)==MdPadButtons::comboMask);
  assert(buttons.update(13,false)==mask);
  assert(buttons.update(code,false)==0);
  buttons={};buttons.update(13,true);buttons.update(code,true);
  assert(buttons.update(code,false)==MdPadButtons::comboMask);
  assert(buttons.update(13,false)==0);
 }
 // An unrelated normal button survives chord press/release.
 buttons={};buttons.update(7,true);buttons.update(13,true);
 assert(buttons.update(13,false)==INPUT_A);
 assert(buttons.update(7,false)==0);

 assert(readExtra(DEVICE_PAD6B,0)==15);
 assert(readExtra(DEVICE_PAD6B,INPUT_X)==11);
 assert(readExtra(DEVICE_PAD6B,INPUT_Y)==13);
 assert(readExtra(DEVICE_PAD6B,INPUT_Z)==14);
 assert(readExtra(DEVICE_PAD6B,INPUT_X|INPUT_Y|INPUT_Z)==8);
 assert(readExtra(DEVICE_PAD6B,0)==15);
 for(unsigned key: {unsigned(INPUT_X),unsigned(INPUT_Y),unsigned(INPUT_Z)}) assert(readExtra(DEVICE_PAD3B,key)==15);
 std::puts("Native XYZ and START+XYZ: core protocol, releases, overlapping holds and three-button negative control passed");
}
