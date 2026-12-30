#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/protocols/core/Seat.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/desktop/state/ViewState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/WLSurface.hpp>
#include <hyprland/src/managers/SessionLockManager.hpp>
#include <hyprland/src/managers/SeatManager.hpp>
#include <hyprland/src/managers/input/InputManager.hpp>
#include <set>
#include <sstream>
#include <chrono>
#include <hyprland/src/event/EventBus.hpp>
#include <lua.hpp>
namespace {
using Clock=std::chrono::steady_clock;
CHyprSignalListener mouseListener,keyListener,axisListener;
std::string session,events;
Clock::time_point deadline;
bool accepting=false,started=false;
int skip=0,remaining=0;
std::set<uint32_t> held,controls;
int beginCode=0,endCode=0;
bool mixed=false;
bool available() {
    return Clock::now()<deadline && !g_pSessionLockManager->isSessionLocked() && events.size()<32000;
}
bool control(uint32_t code,bool down,Event::SCallbackInfo& info) {
    if (!down && controls.erase(code)) {info.cancelled=true;return true;}
    if (!down || !available()) return false;
    if (!started && int(code)==beginCode) started=accepting=true;
    else if (accepting && int(code)==endCode) accepting=false;
    else return false;
    controls.insert(code);
    info.cancelled=true;
    return true;
}
bool take() {
    if (!accepting || !available()) return false;
    if (skip>0) {--skip;return false;}
    if (remaining>0 && --remaining==0) accepting=false;
    return true;
}
void onKey(IKeyboard::SKeyEvent e, Event::SCallbackInfo& info) {
    const bool down=bool(e.state);
    if (control(e.keycode,down,info) || !available()) return;
    auto w=Desktop::focusState()->window();
    if (down) {
        if (!w || !w->wlSurface() || g_pSeatManager->m_state.keyboardFocus.lock()!=w->wlSurface()->resource()) return;
        if (held.contains(e.keycode) || !take()) return;
        held.insert(e.keycode);
    } else if (!held.erase(e.keycode)) return;
    events+=std::format("K {} {} {} 0x{:x};",e.timeMs,e.keycode,int(down),reinterpret_cast<uintptr_t>(w.get()));
}
void onAxis(IPointer::SAxisEvent e, Event::SCallbackInfo&) {
    if ((!e.delta && !e.deltaDiscrete) || !take()) return;
    auto p=g_pInputManager->getMouseCoordsInternal();
    events+=std::format("S {} {} {} {} {} {} {};",e.timeMs,int(e.axis),e.delta,e.deltaDiscrete,int(e.source),int(std::floor(p.x)),int(std::floor(p.y)));
}
void capture(IPointer::SButtonEvent e, Event::SCallbackInfo& info) {
    bool down=e.state==WL_POINTER_BUTTON_STATE_PRESSED;
    if (e.button<272 || e.button>279 || control(e.button,down,info) || !available()) return;
    if (down) {
        if ((!mixed && !held.empty()) || held.contains(e.button) || !take()) return;
        auto p=g_pInputManager->getMouseCoordsInternal();
        held.insert(e.button);
        events+=std::format("D {} {} {} {};",e.timeMs,e.button,int(std::floor(p.x)),int(std::floor(p.y)));
    } else if (held.erase(e.button)) events+=std::format("U {} {};",e.timeMs,e.button);
}
int record(lua_State* L) {
    std::string id=luaL_checkstring(L,1),action=luaL_checkstring(L,2);
    auto now=Clock::now();
    if (action=="init") {
        if (!session.empty() && now<deadline) {lua_pushstring(L,"busy");return 1;}
        session=id; events.clear(); started=false; accepting=false; held.clear(); controls.clear();
        skip=luaL_checkinteger(L,3); remaining=luaL_checkinteger(L,4);
        mixed=lua_toboolean(L,5);
        beginCode=luaL_optinteger(L,6,0); endCode=luaL_optinteger(L,7,0);
        if (mixed) {
            keyListener=Event::bus()->m_events.input.keyboard.key.listen(onKey);
            axisListener=Event::bus()->m_events.input.mouse.axis.listen(onAxis);
        } else {keyListener.reset();axisListener.reset();}
        mouseListener=Event::bus()->m_events.input.mouse.button.listen(capture);
    }
    if (session!=id || (action!="init" && action!="close" && now>=deadline)) {
        lua_pushstring(L,"expired");return 1;
    }
    deadline=now+std::chrono::seconds(4);
    if (action=="start") started=accepting=true;
    if (action=="stop" || action=="control") {
        // The input listener runs just before the matching Lua key binding.
        auto pos=events.rfind("K ");
        if (pos!=std::string::npos && events.find(';',pos)==events.size()-1 &&
            events.substr(pos,events.size()-pos).find(" 1 0x")!=std::string::npos)
            events.resize(pos);
        if (action=="stop") accepting=false;
    }
    if (action=="close") {
        keyListener.reset(); axisListener.reset(); mouseListener.reset(); session.clear(); events.clear(); started=false; accepting=false; held.clear(); controls.clear();
    }
    if (action=="read") {
        if (events.size()>=32000) {events="overflow;";accepting=false;held.clear(); controls.clear();}
        auto result=events+(!started||accepting||(!endCode && !held.empty())?"wait":"done");
        events.clear();
        lua_pushlstring(L,result.data(),result.size());return 1;
    }
    lua_pushstring(L,"ok");return 1;
}
}
namespace {
using namespace IPC::Socket1;
SP<SCommand> command;
SResponse click(const SRequest &request) {
    std::istringstream input(request.command);
    std::string name;
    uintptr_t address;
    int x,y,button;
    if (!(input >> name >> std::hex >> address >> std::dec >> x >> y >> button) ||
        button < 272 || button > 279 || !address)
        return "Invalid click";
    std::string phase="click";
    if (input >> phase && phase!="down" && phase!="up" && phase!="axis" && phase!="key") return "Invalid phase";
    if (g_pSessionLockManager->isSessionLocked()) return "Session locked";
    auto w=Desktop::viewState()->query().selector(std::format("address:0x{:x}",address)).runWindow();
    if (!w || !w->mapped() || !w->wlSurface()) return "Window unavailable";
    auto surf=w->wlSurface()->resource();
    if (!surf) return "Surface unavailable";
    const auto now=uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
    if (phase=="key") {
        int code,down,mods;
        if (!(input>>code>>down>>mods) || code<1 || code>767 || (down!=1 && down!=0) || mods<0 || mods>255)
            return "Invalid key";
        auto keyboard=g_pSeatManager->m_keyboard.lock();
        if (!keyboard) return "No keyboard";
        auto previous=g_pSeatManager->m_state.keyboardFocus.lock();
        auto saved=keyboard->m_modifiersState;
        if (previous!=surf) g_pSeatManager->setKeyboardFocus(surf);
        if (g_pSeatManager->m_state.keyboardFocus.lock()!=surf) return "Keyboard focus unavailable";
        g_pSeatManager->sendKeyboardMods(mods,0,saved.locked,saved.group);
        g_pSeatManager->sendKeyboardKey(now,code,down?WL_KEYBOARD_KEY_STATE_PRESSED:WL_KEYBOARD_KEY_STATE_RELEASED);
        if (previous!=surf) g_pSeatManager->setKeyboardFocus(previous);
        g_pSeatManager->sendKeyboardMods(saved.depressed,saved.latched,saved.locked,saved.group);
        return "ok";
    }
    int axis=0,discrete=0,source=0;
    double delta=0;
    if (phase=="axis" && (!(input>>axis>>delta>>discrete>>source) || axis<0 || axis>1 || source<0 || source>3 || !std::isfinite(delta)))
        return "Invalid scroll";
    auto size=w->size(Desktop::View::IGeometric::GEOMETRIC_GOAL);
    if (x<0) x+=int(size.x);
    if (y<0) y+=int(size.y);
    if (x<0 || y<0 || x>=size.x || y>=size.y) return "Point outside window";
    int mask=0;
    input>>mask;
    if (mask<0 || mask>255) return "Invalid modifier mask";
    auto keyboard=g_pSeatManager->m_keyboard.lock();
    auto previous=g_pSeatManager->m_state.keyboardFocus.lock();
    Vector2D local{double(x),double(y)};
    g_pSeatManager->setPointerFocus(surf,local);
    bool delivered=g_pSeatManager->m_state.pointerFocus.lock()==surf;
    // Infinite Space replaces SeatManager motion coordinates with the
    // physical cursor position. Send surface-local motion to the target.
    bool sent=false;
    if (auto seat=g_pSeatManager->m_state.pointerFocusResource.lock(); delivered && seat) {
        for (auto& weak : seat->m_pointers) {
            if (auto pointer=weak.lock()) {
                pointer->sendMotion(now,local);
                sent=true;
            }
        }
    }
    if (sent && mask && keyboard) {
        if (previous!=surf) g_pSeatManager->setKeyboardFocus(surf);
        g_pSeatManager->sendKeyboardMods(mask,0,keyboard->m_modifiersState.locked,keyboard->m_modifiersState.group);
    }
    if (sent) {
        g_pSeatManager->sendPointerFrame();
        if (phase=="axis") {
            g_pSeatManager->sendPointerAxis(now,wl_pointer_axis(axis),delta,discrete/120,discrete,
                wl_pointer_axis_source(source),WL_POINTER_AXIS_RELATIVE_DIRECTION_IDENTICAL);
        } else if (phase!="up") g_pSeatManager->sendPointerButton(now,button,WL_POINTER_BUTTON_STATE_PRESSED);
        g_pSeatManager->sendPointerFrame();
        if (phase!="down" && phase!="axis") g_pSeatManager->sendPointerButton(now,button,WL_POINTER_BUTTON_STATE_RELEASED);
        g_pSeatManager->sendPointerFrame();
    }
    if (sent && mask && keyboard) {
        if (previous!=surf) g_pSeatManager->setKeyboardFocus(previous);
        auto m=keyboard->m_modifiersState;
        g_pSeatManager->sendKeyboardMods(m.depressed,m.latched,m.locked,m.group);
    }
    if (sent && phase=="down") return "ok";
    g_pSeatManager->setPointerFocus(nullptr,{});
    g_pInputManager->simulateMouseMovement();
    return sent ? "ok" : "Pointer focus unavailable";
}
}
APICALL EXPORT std::string PLUGIN_API_VERSION(){return HYPRLAND_API_VERSION;}
APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle){
    if (std::string(__hyprland_api_get_hash())!=__hyprland_api_get_client_hash())
        throw std::runtime_error("AWT: Hyprland ABI mismatch");
    if (!HyprlandAPI::addLuaFunction(handle,"awt","record",record)) throw std::runtime_error("AWT recording unavailable");
    command=HyprlandAPI::registerHyprCtlCommand(handle,{"awtclick",COMMAND_MATCH_PREFIX,click});
    if(!command) throw std::runtime_error("AWT command unavailable");
    return {"awt-click","Window-local clicks","AWT","1"};
}
APICALL EXPORT void PLUGIN_EXIT(){keyListener.reset(); axisListener.reset(); mouseListener.reset();command.reset();}
