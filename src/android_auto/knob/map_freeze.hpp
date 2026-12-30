// map_freeze.hpp - when BMW's map viewer is told to stop working on a map that our page covers (#408).
//
// The navigation's MapControl (FBlock DA; instance 01 the main map, 02 the split screen's) has ViewEnable (201). BMW's
// names for its values (NavNBTHighController): 0 "invisible rendering", 1 "visible", 2 "invisible freeze". With 0 the map
// viewer goes on loading, on older software drawing too; with 2 it takes that map out of its drawing loop.
//   - 01: iDrive compares the last status with what it wants, so it puts a 0 over our 2 at a change of page.
//   - 02: iDrive sends without a look at the status, 1 when the split screen's map opens and 0 when it closes. It waits
//     for the map mode before the 1, and a frozen map confirms its mode (read in an F30's software, 2026-12-30).
// So leaving our page needs nothing from us. A map whose status says 1 is on screen and is never frozen.
#pragma once

namespace mapfreeze {

enum Action { kNothing, kFreeze, kWake };

// one map; the caller locks
struct Map {
    unsigned addr;      // the navigation's MOST address, 0 not known
    int view;           // the last status; -1 none: older software gives none before the map was first opened. Counts like 0
    bool ask;           // the notification and a Get are due
    bool late;          // our 2 came after iDrive's 1: a map on screen is frozen
    bool sent;          // a 2 went out since our page opened: once even at 2, the map may be drawing behind that status
    long long next;     // no 2 before this (ms)

    Map() : addr(0), view(-1), ask(true), late(false), sent(false), next(0) {}

    void address(unsigned a) {
        if (!a || a == addr) return;
        addr = a; view = -1; ask = true; late = false;
    }
    void status(int v) {
        if (v == 2 && view == 1) late = true;
        view = v;
    }
    // the registration is due now (taken: false until the link was down or the address is another)
    bool takeAsk(bool up, long long now) {
        if (!up) { ask = true; return false; }
        if (!addr || !ask) return false;
        ask = false;
        next = now + 1000;
        return true;
    }
    // what to send: 2 one second after our page opened and after a 0 of iDrive's, but not within 10 s of the last 2, and
    // so every 10 s until the status says 2 (the navigation loses a value that comes before it is ready). front: our page
    // is on screen
    Action step(bool up, bool front, long long now) {
        if (!front) { sent = false; next = now + 1000; }
        if (!up || !addr) return kNothing;
        if (late) { late = false; return kWake; }
        if (!front || now < next || view == 1 || (view == 2 && sent)) return kNothing;
        sent = true;
        next = now + 10000;
        return kFreeze;
    }
};

}  // namespace mapfreeze
