#include "WindowsBluetoothConnector.h"
#include "Headphones.h"
#include <algorithm>
#include <chrono>
#include <cctype>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <thread>

using Clock = std::chrono::steady_clock;
static long long elapsed(Clock::time_point t) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-t).count();
}
static std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
static bool valid_address(const std::string& s) {
    if (s.size() != 17) return false;
    for (size_t i=0; i<s.size(); ++i) {
        if (i%3==2 ? s[i]!=':' : !std::isxdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}
static void help() {
    std::cout << "Commands: discover | open <headset MAC> | info | devices | capabilities |\n"
                 "          switch <source MAC> | pin on|off | release | help | quit\n"
                 "Use discover, then open the WH-1000XM5 address. Both sources must be connected.\n"
                 "Writes occur only for explicit switch or pin commands.\n";
}
static const char* result_name(int n) {
    using namespace V2Table2Command;
    switch(n) {
        case RESULT_SUCCESS: return "success";
        case RESULT_FAIL: return "refused";
        case RESULT_FAIL_CALLING: return "call active";
        case RESULT_FAIL_A2DP_NOT_CONNECTED: return "destination A2DP unavailable";
        case RESULT_FAIL_VOICE_ASSISTANT: return "voice assistant active";
        case RESULT_NO_CONFIRMATION: return "no confirmation";
        default: return "unknown result";
    }
}
// Retry read-only operations, never writes. Preserve every failed attempt for diagnosis.
static bool refresh(Headphones& h, bool need_devices, bool need_pin) {
    constexpr int attempts = 2;
    for (int i=1; i<=attempts; ++i) {
        auto t = Clock::now();
        try {
            if (need_devices) h.requestPlaybackDevices();
            if (need_pin) h.requestPlaybackPin();
            if ((!need_devices || h.hasPairedDevices()) && (!need_pin || h.hasPlaybackPinState())) {
                if (i>1) std::cout << "Read recovered on attempt " << i << " (" << elapsed(t) << " ms).\n";
                return true;
            }
            std::cout << "Read attempt " << i << "/" << attempts << " incomplete (" << elapsed(t) << " ms).\n"
                      << "See capabilities for full discovery diagnostics.\n";
        } catch (const std::exception& e) {
            std::cout << "Read attempt " << i << "/" << attempts << " failed: " << e.what() << '\n';
        }
        if (i<attempts) std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
    return false;
}
static void show_devices(Headphones& h) {
    if (!h.hasPairedDevices()) { std::cout << "Device list unavailable; no source writes allowed.\n"; return; }
    for (const auto& d : h.getPairedDevices()) {
        std::cout << d.address << " | " << d.name << " | slot=" << d.slot
                  << " | playback=" << (d.playback ? "yes" : "no") << '\n';
    }
}
int main() {
    SetConsoleOutputCP(CP_UTF8);
    std::cout << "XM5 proof of concept v0.0.3 (experimental)\n";
    help();
    try {
        BluetoothWrapper link(std::make_unique<WindowsBluetoothConnector>());
        std::unique_ptr<Headphones> headset;
        auto release = [&] { headset.reset(); link.disconnect(); };
        std::string line;
        while (std::cout << "xm5> " << std::flush, std::getline(std::cin,line)) {
            std::istringstream in(line); std::string cmd,arg,extra; in >> cmd >> arg >> extra;
            if (cmd.empty()) continue;
            try {
                if (cmd=="quit" || cmd=="exit") break;
                if (cmd=="help") { help(); continue; }
                if (cmd=="release") { release(); std::cout << "Control connection released.\n"; continue; }
                if (cmd=="discover") {
                    for (const auto& d : link.getConnectedDevices()) std::cout << d.mac << " | " << d.name << '\n';
                    continue;
                }
                if (cmd=="open") {
                    if (!valid_address(arg) || !extra.empty()) { std::cout << "Usage: open <headset MAC>\n"; continue; }
                    auto devs = link.getConnectedDevices();
                    auto it = std::find_if(devs.begin(),devs.end(),[&](const auto& d){return upper(d.mac)==upper(arg);});
                    if (it==devs.end() || upper(it->name).find("WH-1000XM5")==std::string::npos) {
                        std::cout << "Refusing: select a connected device named WH-1000XM5 (not WF).\n"; continue;
                    }
                    release();
                    try {
                        auto t=Clock::now(); link.connect(it->mac);
                        auto next=std::make_unique<Headphones>(link);
                        next->setDeviceName(it->name); next->initDevice(); next->requestMultipoint();
                        headset=std::move(next);
                        std::cout << "Initialized in " << elapsed(t) << " ms. Protocol "
                                  << (link.getProtocolVersion()==SonyProtocolVersion::V2 ? "V2" : "V1") << '\n';
                        show_devices(*headset);
                    } catch (...) { release(); throw; }
                    continue;
                }
                if (!headset || !link.isConnected()) { std::cout << "Open the headset first.\n"; continue; }
                auto& h=*headset;
                if (cmd=="info") {
                    h.requestBattery();
                    h.requestMultipoint();
                    std::cout << "Battery: " << (h.hasBattery()?std::to_string(h.getBatteryLevel())+"%":"unknown") << '\n';
                    std::cout << "Multipoint: " << (h.hasMultipointSetting()?(h.getMultipointEnabled()?"on":"off"):"unknown") << '\n';
                    std::cout << "Playback lock: " << (h.hasPlaybackPinState()?(h.isPlaybackPinned()?"on":"off"):"unknown") << '\n';
                } else if (cmd=="capabilities") {
                    h.requestMultipoint();
                    std::cout << h.getMultipointDiagnostics() << '\n';
                } else if (cmd=="devices") {
                    if (refresh(h,true,false)) show_devices(h); else std::cout << "Device list unavailable after retries.\n";
                } else if (cmd=="switch") {
                    if (!valid_address(arg) || !extra.empty()) { std::cout << "Usage: switch <source MAC>\n"; continue; }
                    auto totalStart=Clock::now();
                    if (!refresh(h,true,false)) { std::cout << "Device list unavailable; refusing write. Total=" << elapsed(totalStart) << " ms.\n"; continue; }
                    auto preflight=elapsed(totalStart);
                    const auto ds=h.getPairedDevices();
                    auto it=std::find_if(ds.begin(),ds.end(),[&](const auto& d){return d.slot>0&&upper(d.address)==upper(arg);});
                    if (it==ds.end()) { std::cout << "Destination is not connected; refusing write.\n"; continue; }
                    if (it->playback) { std::cout << "Destination already owns playback; no write sent.\n"; continue; }
                    auto t=Clock::now(); int code=h.switchPlaybackDevice(it->address); auto ack=elapsed(t);
                    bool fresh=refresh(h,true,false);
                    bool observed=false;
                    if(fresh) for(const auto& d:h.getPairedDevices()) if(upper(d.address)==upper(arg)&&d.playback) observed=true;
                    std::cout << "Result: " << result_name(code) << " (" << code << "); reply=" << ack
                              << " ms; with readback=" << elapsed(t) << " ms; preflight=" << preflight
                              << " ms; total=" << elapsed(totalStart) << " ms; target ownership=" << (observed?"observed":"not confirmed") << '\n';
                    std::cout << "Audible handoff must be verified separately.\n"; if(fresh) show_devices(h);
                } else if (cmd=="pin") {
                    if ((arg!="on"&&arg!="off") || !extra.empty()) { std::cout << "Usage: pin on|off\n"; continue; }
                    if (!refresh(h,false,true)) { std::cout << "Lock unsupported or unavailable; refusing write.\n"; continue; }
                    if (h.isPlaybackPinned()==(arg=="on")) { std::cout << "Lock already in requested state; no write sent.\n"; continue; }
                    int code=h.setPlaybackPinned(arg=="on"); bool fresh=refresh(h,false,true);
                    std::cout << "Result: " << result_name(code) << "; readback=" << (!fresh?"unknown":h.isPlaybackPinned()?"on":"off") << '\n';
                } else std::cout << "Unknown command. Type help.\n";
            } catch (const std::exception& e) { std::cerr << "Command failed: " << e.what() << '\n'; }
        }
        release();
    } catch(const std::exception& e) { std::cerr << "Fatal: " << e.what() << '\n'; return 1; }
}
