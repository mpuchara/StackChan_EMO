// SPDX-License-Identifier: MIT
#include "../main/hal/drivers/FTServo_Arduino/src/SCSCL.h"
#include <cassert>
#include <vector>

// Stub the physical UART layer. The production packet encoder and all SCSCL
// write methods are linked unmodified into this host test.
SCSerial::SCSerial() : SCS(), IOTimeOut(10), uart_num(0) {}
SCSerial::SCSerial(u8 end) : SCS(end), IOTimeOut(10), uart_num(0) {}
SCSerial::SCSerial(u8 end, u8 level) : SCS(end, level), IOTimeOut(10), uart_num(0) {}
int SCSerial::writeSCS(unsigned char*, int n) { return n; }
int SCSerial::writeSCS(unsigned char) { return 1; }
int SCSerial::readSCS(unsigned char*, int) { return 0; }
int SCSerial::readSCS(unsigned char*, int, unsigned long) { return 0; }
void SCSerial::rFlushSCS() {}
void SCSerial::wFlushSCS() {}

class FakeBus : public SCSCL {
public:
    FakeBus() { Level = 0; } // no physical ACK on host
    std::vector<u8> wire;
    int word(size_t pos) const { return (wire.at(pos) << 8) | wire.at(pos + 1); }
protected:
    int writeSCS(unsigned char* data, int n) override {
        wire.insert(wire.end(), data, data + n);
        return n;
    }
    int writeSCS(unsigned char b) override { wire.push_back(b); return 1; }
    void rFlushSCS() override { wire.clear(); }
};

int main() {
    FakeBus b;
    b.SetPitchSafetyLimit(900);
    assert(b.GetPitchSafetyLimit() == 764);
    assert(b.WritePos(2, 900, 20, 0) == 1);
    assert(b.wire.at(4) == INST_WRITE && b.word(6) == 764);
    assert(b.word(8) == 0 && b.word(10) == 120);
    assert(b.WritePos(1, 900, 20, 800) == 1);
    assert(b.word(6) == 900 && b.word(8) == 20 && b.word(10) == 800);
    b.SetPitchSafetyLimit(732);
    assert(b.RegWritePos(2, 65535, 100, 300) == 1);
    assert(b.wire.at(4) == INST_REG_WRITE && b.word(6) == 732 && b.word(10) == 120);
    u8 ids[]{1, 2};
    u16 pos[]{999, 999};
    u16 time[]{20, 20};
    u16 speed[]{900, 900};
    b.SyncWritePos(ids, 2, pos, time, speed);
    assert(b.wire.at(4) == INST_SYNC_WRITE);
    assert(b.word(8) == 999 && b.word(15) == 732);
    assert(b.word(17) == 0 && b.word(19) == 120);
    b.wire.clear();
    assert(b.PWMMode(2) < 0 && b.WritePWM(2, 1023) < 0 && b.SwitchMode(2, 1) < 0);
    assert(b.WritePos(0xfe, 1000, 0, 0) < 0 && b.RegWritePos(0xfe, 1000, 0, 0) < 0);
    assert(b.wire.empty());
    assert(b.WritePos(2, 680, 0, 50) == 1);
    assert(b.word(6) == 680 && b.word(10) == 50);
    return 0;
}
