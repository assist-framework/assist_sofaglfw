#include <SofaViewer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <string_view>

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
        if (m_viewer.isOpen()) {
            core::helper::Scheduler::removeScheduler(this);
            return;
        }

        // SofaViewer needs the ASSIST GLFW/OpenGL context as its host. Plugin
        // loading may happen before the first visible frame, so simply wait.
        if (!glfwGetCurrentContext())
            return;

        auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        if (!roots || roots->get().empty())
            return;

        for (auto * root : roots->get()) {
            if (root && m_viewer.open(root)) {
                core::helper::Scheduler::removeScheduler(this);
                return;
            }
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
