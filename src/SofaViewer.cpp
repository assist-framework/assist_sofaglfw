#include <SofaViewer.h>
#include <AssistSofaUpstreamBridge.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/SofaExternalViewer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/NativeWindowRegistry.h>
#include <SofaImGui/ImGuiGUI.h>
#include <sofa/gui/common/BaseGUI.h>
#include <sofa/core/visual/VisualParams.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string_view>
#include <vector>

namespace assist::visual::imgui {

namespace {
SofaViewer * activeViewer = nullptr;
GLFWkeyfun previousSofaKeyCallback = nullptr;
GLFWwindowclosefun previousAssistCloseCallback = nullptr;

bool environmentFlag(const char * name)
{
    const char * value = std::getenv(name);
    if (!value || !*value)
        return false;

    const std::string_view v(value);
    return v != "0" && v != "false" && v != "FALSE" && v != "off" && v != "OFF" && v != "no" && v != "NO";
}

SofaViewer& graphLaunchedViewer()
{
    // Process-lifetime ownership matches SofaGLFW's window/scheduler lifetime
    // and lets a graph double-click reopen/focus the same native viewer.
    static auto * viewer = new SofaViewer();
    return *viewer;
}

bool openExternalViewer(sofaplugin::SofaRoot * root)
{
    if (activeViewer)
        return activeViewer->focusSofaWindow();
    return graphLaunchedViewer().open(root);
}

const bool externalViewerRegistered = [] {
    sofaplugin::SofaExternalViewer::setLauncher(&openExternalViewer);
    return true;
}();

struct RestoreGLFWContext {
    explicit RestoreGLFWContext(GLFWwindow * context) : previous(context) {}
    ~RestoreGLFWContext() { glfwMakeContextCurrent(previous); }
    GLFWwindow * previous;
};

std::filesystem::path configurationPath() {
    if (const char * xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg)
        return std::filesystem::path(xdg) / "assist" / "sofa-glfw";
    if (const char * home = std::getenv("HOME"); home && *home)
        return std::filesystem::path(home) / ".config" / "assist" / "sofa-glfw";
    return std::filesystem::temp_directory_path() / "assist-sofa-glfw";
}

void sofaKeyCallback(GLFWwindow * window, int key, int scancode, int action, int mods)
{
    // F10 is intentionally outside SofaImGui's documented shortcuts (F11,
    // Escape, Space and Ctrl+A/B/O/R). Keep the upstream callback chained so
    // SOFA/ImGui receives every event exactly as before.
    if (action == GLFW_PRESS && key == GLFW_KEY_F10 && activeViewer)
        activeViewer->showAssistWindow();

    if (previousSofaKeyCallback && previousSofaKeyCallback != sofaKeyCallback)
        previousSofaKeyCallback(window, key, scancode, action, mods);
}

void assistCloseCallback(GLFWwindow * window)
{
    // In standalone mode the hidden ASSIST window is the process/lifetime
    // anchor. Closing it while SOFA is still open therefore means "hide
    // ASSIST", not "quit the whole application". Do not forward this one
    // close request to ASSIST: its original callback may initiate application
    // shutdown before glfwWindowShouldClose can be cleared.
    if (activeViewer && activeViewer->isOpen() && activeViewer->isStandaloneMode())
    {
        glfwSetWindowShouldClose(window, GLFW_FALSE);
        glfwHideWindow(window);
        visual::setManagedGLFWWindowParticipating(window, false);
        return;
    }

    if (previousAssistCloseCallback && previousAssistCloseCallback != assistCloseCallback)
        previousAssistCloseCallback(window);
}

}

struct SofaViewer::Impl {
    std::unique_ptr<sofaimgui::ImGuiGUI> viewer;
    sofa::simulation::NodeSPtr root;
    core::helper::Scheduler::SchedulingFunction previousAnimation;
    double previousPeriod = 0.0;
    bool hadAnimation = false;
    bool standalone = false;
    bool assistWindowHidden = false;
    bool callbacksInstalled = false;
    GLFWwindow * hostWindow = nullptr;
    GLFWwindow * sofaWindow = nullptr;
    sofa::helper::visual::DrawTool * previousDrawTool = nullptr;
    std::string previousConfigPath;
};

SofaViewer::SofaViewer() : m_impl(std::make_shared<Impl>()) {}

SofaViewer::~SofaViewer() {
    close();
}

bool SofaViewer::open(sofaplugin::SofaRoot * root) {
    if (!root || isOpen()) return false;
    if (activeViewer && activeViewer != this) {
        std::cerr << "[SofaGui] Close the other SOFA GUI before opening another.\n";
        return false;
    }

    m_impl->standalone = environmentFlag("ASSIST_SOFA_STANDALONE");
    m_impl->hostWindow = glfwGetCurrentContext();
    if (m_impl->standalone) {
        // The scheduler might leave the hidden sharing context current.
        // In standalone mode explicitly use the ASSIST MainWindow context.
        if (auto * host = visual::firstManagedGLFWWindow())
            m_impl->hostWindow = host;
    }
    RestoreGLFWContext restoreContext(m_impl->hostWindow);
    m_impl->previousConfigPath = sofa::gui::common::BaseGUI::getConfigDirectoryPath();
    sofa::gui::common::BaseGUI::setConfigDirectoryPath(configurationPath().string(), true);

    auto viewer = std::make_unique<sofaimgui::ImGuiGUI>();
    if (!viewer->init()) {
        std::cerr << "[SofaGui] Could not initialize SOFA GLFW.\n";
        sofa::gui::common::BaseGUI::setConfigDirectoryPath(m_impl->previousConfigPath);
        return false;
    }

    m_impl->root = sofa::simulation::NodeSPtr(root->getSofaObject());
    m_impl->previousDrawTool = sofa::core::visual::VisualParams::defaultInstance()->drawTool();
    viewer->setViewerResolution(1280, 800);
    viewer->setScene(m_impl->root);
    m_impl->sofaWindow = glfwGetCurrentContext();
    auto * base = dynamic_cast<sofaglfw::SofaGLFWBaseGUI *>(viewer->getViewer());
    if (!base || !base->hasWindow()) {
        std::cerr << "[SofaGui] Could not create the SOFA window.\n";
        sofa::core::visual::VisualParams::defaultInstance()->drawTool() = m_impl->previousDrawTool;
        sofa::gui::common::BaseGUI::setConfigDirectoryPath(m_impl->previousConfigPath);
        m_impl->root.reset();
        return false;
    }

    int width = 0, height = 0;
    glfwGetWindowSize(m_impl->sofaWindow, &width, &height);
    if (width < 960 || height < 640) {
        viewer->setViewerResolution(std::max(width, 960), std::max(height, 640));
        if (auto camera = base->getCamera(); camera && m_impl->root->f_bbox.getValue().isValid()) {
            const auto & bounds = m_impl->root->f_bbox.getValue();
            camera->fitBoundingBox(bounds.minBBox(), bounds.maxBBox());
        }
    }

    if (auto * schedule = core::helper::Scheduler::getSchedulingData(root)) {
        m_impl->hadAnimation = true;
        m_impl->previousAnimation = schedule->m_function;
        m_impl->previousPeriod = schedule->m_desiredEllapsedTime;
        core::helper::Scheduler::removeScheduler(root);
    }

    m_impl->viewer = std::move(viewer);
    activeViewer = this;
    // SofaGLFW retains sole ownership of its native GLFW window.
    // The ASSIST backend tracks only its participation in app lifetime.
    visual::registerExternalGLFWWindow(m_impl->sofaWindow);

    // Register the ASSIST panel through SofaImGui's public AdditionalGUI API.
    // The implementation is compiled into the SofaImGui target so it uses
    // exactly SofaImGui's own Dear ImGui ABI, while this bridge remains free of
    // SofaImGui ImGui symbols.
    assist_sofaglfw_set_assist_window(m_impl->hostWindow);
    assist_sofaglfw_register_additional_gui();

    if (m_impl->sofaWindow) {
        previousSofaKeyCallback = glfwSetKeyCallback(m_impl->sofaWindow, sofaKeyCallback);
        m_impl->callbacksInstalled = true;
    }

    if (m_impl->standalone && m_impl->hostWindow && m_impl->hostWindow != m_impl->sofaWindow) {
        previousAssistCloseCallback = glfwSetWindowCloseCallback(m_impl->hostWindow, assistCloseCallback);
        glfwSetWindowShouldClose(m_impl->hostWindow, GLFW_FALSE);
        glfwHideWindow(m_impl->hostWindow);
        visual::setManagedGLFWWindowParticipating(m_impl->hostWindow, false);
        m_impl->assistWindowHidden = true;
    }

    core::helper::Scheduler::addScheduler(this, "SofaImGui", [this, weak = std::weak_ptr<Impl>(m_impl)]() {
        auto state = weak.lock();
        if (!state || !state->viewer) return;
        RestoreGLFWContext restoreContext(state->hostWindow);
        auto * active = dynamic_cast<sofaglfw::SofaGLFWBaseGUI *>(state->viewer->getViewer());
        if (!active) return;
        glfwMakeContextCurrent(state->sofaWindow);
        active->runLoop(1);
        if (!active->getGUIEngine()) close();
    });
    return true;
}

void SofaViewer::close() {
    if (!m_impl->viewer && !m_impl->root) return;
    core::helper::Scheduler::removeScheduler(this);

    // Restore the SOFA callback only while its window is still alive. A user
    // close is processed inside SofaGLFW::runLoop(), which destroys the GLFW
    // window and clears the GUI engine before this method is entered.
    auto * closingBase = m_impl->viewer
        ? dynamic_cast<sofaglfw::SofaGLFWBaseGUI *>(m_impl->viewer->getViewer())
        : nullptr;
    const bool sofaWindowStillAlive = closingBase && closingBase->getGUIEngine();
    if (m_impl->callbacksInstalled && m_impl->sofaWindow && sofaWindowStillAlive) {
        glfwSetKeyCallback(m_impl->sofaWindow, previousSofaKeyCallback);
    }
    previousSofaKeyCallback = nullptr;
    if (m_impl->standalone && m_impl->hostWindow) {
        glfwSetWindowCloseCallback(m_impl->hostWindow, previousAssistCloseCallback);
        previousAssistCloseCallback = nullptr;
    }
    m_impl->callbacksInstalled = false;

    if (activeViewer == this) activeViewer = nullptr;
    RestoreGLFWContext restoreContext(m_impl->hostWindow);
    if (m_impl->viewer) {
        auto * base = dynamic_cast<sofaglfw::SofaGLFWBaseGUI *>(m_impl->viewer->getViewer());
        if (base && base->getGUIEngine()) {
            glfwMakeContextCurrent(m_impl->sofaWindow);
            base->getGUIEngine()->terminate();
            const bool wasAnimated = m_impl->root && m_impl->root->getAnimate();
            if (m_impl->root) m_impl->root->setAnimate(false);
            base->runLoop(1);
            if (m_impl->root) m_impl->root->setAnimate(wasAnimated);
        }
        m_impl->viewer.reset();
    }
    // Safe even if SofaGLFW destroyed this window in runLoop(): this only
    // removes its opaque pointer from the backend registry.
    visual::unregisterExternalGLFWWindow(m_impl->sofaWindow);
    sofa::core::visual::VisualParams::defaultInstance()->drawTool() = m_impl->previousDrawTool;
    sofa::gui::common::BaseGUI::setConfigDirectoryPath(m_impl->previousConfigPath);
    if (m_impl->hadAnimation && m_impl->root) {
        core::helper::Scheduler::addScheduler(m_impl->root.get(), "SofaAnimate", m_impl->previousAnimation, m_impl->previousPeriod);
    }

    // Do not reopen the hidden ASSIST bootstrap after SOFA closes.
    // The GLFW backend will stop the scheduler if no active window remains.

    assist_sofaglfw_set_assist_window(nullptr);
    m_impl->root.reset();
    m_impl->previousAnimation = {};
    m_impl->hadAnimation = false;
    m_impl->standalone = false;
    m_impl->assistWindowHidden = false;
    m_impl->sofaWindow = nullptr;
    m_impl->hostWindow = nullptr;
}

bool SofaViewer::isOpen() const {
    return m_impl->viewer != nullptr;
}

bool SofaViewer::showAssistWindow() {
    if (!m_impl->hostWindow)
        return false;

    glfwSetWindowShouldClose(m_impl->hostWindow, GLFW_FALSE);
    glfwShowWindow(m_impl->hostWindow);
    visual::setManagedGLFWWindowParticipating(m_impl->hostWindow, true);
    if (glfwGetWindowAttrib(m_impl->hostWindow, GLFW_ICONIFIED) == GLFW_TRUE)
        glfwRestoreWindow(m_impl->hostWindow);
    glfwFocusWindow(m_impl->hostWindow);
    m_impl->assistWindowHidden = false;
    return true;
}

bool SofaViewer::focusSofaWindow() {
    if (!m_impl->sofaWindow)
        return false;

    glfwShowWindow(m_impl->sofaWindow);
    if (glfwGetWindowAttrib(m_impl->sofaWindow, GLFW_ICONIFIED) == GLFW_TRUE)
        glfwRestoreWindow(m_impl->sofaWindow);
    glfwFocusWindow(m_impl->sofaWindow);
    return true;
}

bool SofaViewer::isStandaloneMode() const {
    return m_impl->standalone;
}

}
