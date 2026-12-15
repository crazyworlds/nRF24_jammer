#ifndef BUTTON_STUB_H
#define BUTTON_STUB_H

// -----------------------------------------------------------------------------
// NullButton: no-op stub exposing the same API as GButton.
// Used when ENABLE_BUTTONS == 0 (e.g. headless build without OLED): no pin
// occupied, no GPIO reads, the physical menu stays disabled.
// -----------------------------------------------------------------------------
class NullButton
{
public:
  void tick() {}
  bool isSingle() { return false; }
  bool isDouble() { return false; }
  bool isHold() { return false; }
  bool isHolded() { return false; }
  bool isTriple() { return false; }
  bool isClick() { return false; }
  bool isRelease() { return false; }
  void resetStates() {}
  void setTickMode(bool) {}
  void setClickTimeout(uint16_t) {}
  void setTimeout(uint16_t) {}
};

#endif // BUTTON_STUB_H
