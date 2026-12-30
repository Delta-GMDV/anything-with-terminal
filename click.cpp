#include <hyprland/src/protocols/core/Seat.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/desktop/state/ViewState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/WLSurface.hpp>
#include <hyprland/src/managers/SessionLockManager.hpp>
#include <hyprland/src/managers/SeatManager.hpp>
#include <hyprland/src/managers/input/InputManager.hpp>
#include <sstream>
#include <chrono>
#include <hyprland/src/event/EventBus.hpp>
#include <lua.hpp>
namespace {
using Clock=std::chrono::steady_clock;
CHyprSignalListener mouseListener;
std::string session,events;
Clock::time_point deadline;
bool accepting=false,started=false;
int skip=0,remaining=0;
uint32_t buttonDown=0;
void capture(IPointer::SButtonEvent e, Event::SCallbackInfo&) {
    if (Clock::now()>=deadline || e.button<272 || e.button>274 ||
        g_pSessionLockManager->isSessionLocked()) return;
    if (e.state==WL_POINTER_BUTTON_STATE_PRESSED) {
        if (!accepting || buttonDown) return;
        if (skip>0) { --skip; return; }
        auto p=g_pInputManager->getMouseCoordsInternal();
        buttonDown=e.button;
        events+=std::format("D {} {} {} {};",e.timeMs,e.button,int(std::floor(p.x)),int(std::floor(p.y)));
        if (remaining>0 && --remaining==0) accepting=false;
    } else if (buttonDown==e.button) {
        events+=std::format("U {};",e.timeMs);
        buttonDown=0;
    }
    if (events.size()>32000) { events="overflow;"; accepting=false; buttonDown=0; }
}
int record(lua_State* L) {
    std::string id=luaL_checkstring(L,1),action=luaL_checkstring(L,2);
    auto now=Clock::now();
    if (action=="init") {
        if (!session.empty() && now<deadline) {lua_pushstring(L,"busy");return 1;}
        session=id; events.clear(); started=false; accepting=false; buttonDown=0;
        skip=luaL_checkinteger(L,3); remaining=luaL_checkinteger(L,4);
        mouseListener=Event::bus()->m_events.input.mouse.button.listen(capture);
    }
    if (session!=id || (action!="init" && action!="close" && now>=deadline)) {
        lua_pushstring(L,"expired");return 1;
    }
    deadline=now+std::chrono::seconds(4);
    if (action=="start") started=accepting=true;
    if (action=="stop") accepting=false;
    if (action=="close") {
        mouseListener.reset(); session.clear(); events.clear(); started=false; accepting=false; buttonDown=0;
    }
    if (action=="read") {
        auto result=events+(!started||accepting||buttonDown?"wait":"done");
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
        button < 272 || button > 274 || !address)
        return "Invalid click";
    std::string phase="click";
    if (input >> phase && phase!="down" && phase!="up") return "Invalid phase";
    if (g_pSessionLockManager->isSessionLocked()) return "Session locked";
    auto w=Desktop::viewState()->query().selector(std::format("address:0x{:x}",address)).runWindow();
    if (!w || !w->mapped() || !w->wlSurface()) return "Window unavailable";
    auto surf=w->wlSurface()->resource();
    if (!surf) return "Surface unavailable";
    auto size=w->size(Desktop::View::IGeometric::GEOMETRIC_GOAL);
    if (x<0) x+=int(size.x);
    if (y<0) y+=int(size.y);
    if (x<0 || y<0 || x>=size.x || y>=size.y) return "Point outside window";
    const auto now=uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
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
    if (sent) {
        g_pSeatManager->sendPointerFrame();
        if (phase!="up") g_pSeatManager->sendPointerButton(now,button,WL_POINTER_BUTTON_STATE_PRESSED);
        g_pSeatManager->sendPointerFrame();
        if (phase!="down") g_pSeatManager->sendPointerButton(now,button,WL_POINTER_BUTTON_STATE_RELEASED);
        g_pSeatManager->sendPointerFrame();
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
    return {"awt-click","Window-local clicks","AWT","1.2"};
}
APICALL EXPORT void PLUGIN_EXIT(){mouseListener.reset();command.reset();}
