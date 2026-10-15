#include <SofaGui.h>
#include <SofaViewer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/custom_gui/CustomGUI/CustomGuiContext.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/GlfwBackend.h>
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

namespace assist::visual::imgui {
namespace {

bool environmentFlag(const char * name)
{
    const char * value = std::getenv(name);
    if (!value || !*value)
        return false;

    const std::string_view v(value);
    return v != "0" && v != "false" && v != "FALSE" && v != "off" && v != "OFF" && v != "no" && v != "NO";
}

void showAssistFallback()
{
    std::vector<visual::MainWindow *> windows;
    visual::MainWindow::getBackend()->getMainWindows(windows);
    if (windows.empty()) return;
    auto * native = visual::GlfwBackend::getGLFWWindow(windows.front());
    if (!native) return;
    glfwShowWindow(native);
    visual::GlfwBackend::setManagedWindowParticipating(native, true);
    glfwFocusWindow(native);
}

class SofaStandaloneController
{
public:
    void install()
    {
        if (m_installed || !environmentFlag("ASSIST_SOFA_AUTOSTART"))
            return;

        m_installed = true;
        core::helper::Scheduler::addScheduler(this, "SofaStandaloneAutostart", [this] { tick(); });
    }

private:
    void tick()
    {
        // ASSIST loads the scene and owns the runtime. The upstream SOFA GUI
        // takes the foreground only after the ASSIST GLFW context exists.
        if (!glfwGetCurrentContext())
            return;

        auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        if (!roots || roots->get().empty()) {
            // Initial AST loading finishes before Scheduler::start; no root
            // means a bad or missing scene, not a pending asynchronous load.
            std::cerr << "[SOFA GUI] No SofaRoot; showing ASSIST instead" << std::endl;
            showAssistFallback();
            core::helper::Scheduler::removeScheduler(this);
            return;
        }

        if (roots->get().size() == 1) {
            const bool opened = m_viewer.open(roots->get().front());
            if (opened) std::cout << "[SOFA GUI] Opened legacy SOFA viewer; F10 shows ASSIST" << std::endl;
            else {
                std::cerr << "[SOFA GUI] Could not open legacy viewer; ASSIST remains available" << std::endl;
                showAssistFallback();
            }
            core::helper::Scheduler::removeScheduler(this);
            return;
        }

        auto * container = core::RootContext::getRootContext()->internalData().get_or_create<visual::CustomGuiContainer>();
        auto * backend = visual::MainWindow::getBackend();
        std::vector<visual::MainWindow *> windows;
        backend->getMainWindows(windows);
        if (windows.empty()) return;
        auto * window = visual::MainWindow::getActiveWindow();
        if (!window) window = windows.front();
        // The SOFA root selector lives in ASSIST; show the host when there
        // are multiple roots rather than leave its native window invisible.
        showAssistFallback();
        for (auto & gui : container->getCustomGui()) {
            if (auto * sofaGui = dynamic_cast<SofaGui *>(gui.get())) {
                window->selectTab(sofaGui->getName());
                core::helper::Scheduler::removeScheduler(this);
                return;
            }
        }
        if (auto * gui = container->createCustomGUI("SofaGui")) {
            gui->setWindowId(window->getId());
            window->selectTab(gui->getName());
            std::cout << "[SOFA GUI] Select a SofaRoot, then open the legacy viewer" << std::endl;
            core::helper::Scheduler::removeScheduler(this);
        }
    }

    bool m_installed { false };
    SofaViewer m_viewer;
};

SofaStandaloneController& standaloneController()
{
    // Deliberately process-lifetime: this avoids plugin/static destruction
    // ordering issues between GLFW, SOFA and the ASSIST scheduler.
    static auto * controller = new SofaStandaloneController();
    return *controller;
}

struct StandaloneBootstrap
{
    StandaloneBootstrap() { standaloneController().install(); }
};

StandaloneBootstrap g_standaloneBootstrap;

} // namespace
} // namespace assist::visual::imgui
