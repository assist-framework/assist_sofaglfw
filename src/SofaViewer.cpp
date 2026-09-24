#include <SofaViewer.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/helper/Scheduler.h>
#include <SofaImGui/ImGuiGUI.h>
#include <sofa/gui/common/BaseGUI.h>
#include <sofa/core/visual/VisualParams.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace assist::visual::imgui {

namespace {
SofaViewer * activeViewer = nullptr;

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
}

struct SofaViewer::Impl {
    std::unique_ptr<sofaimgui::ImGuiGUI> viewer;
    sofa::simulation::NodeSPtr root;
    core::helper::Scheduler::SchedulingFunction previousAnimation;
    double previousPeriod = 0.0;
    bool hadAnimation = false;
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
    m_impl->hostWindow = glfwGetCurrentContext();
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
    sofa::core::visual::VisualParams::defaultInstance()->drawTool() = m_impl->previousDrawTool;
    sofa::gui::common::BaseGUI::setConfigDirectoryPath(m_impl->previousConfigPath);
    if (m_impl->hadAnimation && m_impl->root) {
        core::helper::Scheduler::addScheduler(m_impl->root.get(), "SofaAnimate", m_impl->previousAnimation, m_impl->previousPeriod);
    }
    m_impl->root.reset();
    m_impl->previousAnimation = {};
    m_impl->hadAnimation = false;
    m_impl->sofaWindow = nullptr;
    m_impl->hostWindow = nullptr;
}

bool SofaViewer::isOpen() const {
    return m_impl->viewer != nullptr;
}

}
