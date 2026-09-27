#include <GLFW/glfw3.h>

#include <atomic>
#include <mutex>

#if __has_include(<SofaImGui/guis/BaseAdditionalGUI.h>) && \
    __has_include(<SofaImGui/guis/AdditionalGUIRegistry.h>)
#define ASSIST_SOFAGLFW_HAS_ADDITIONAL_GUI 1
#include <SofaImGui/guis/BaseAdditionalGUI.h>
#include <SofaImGui/guis/AdditionalGUIRegistry.h>
#include <imgui.h>
#else
#define ASSIST_SOFAGLFW_HAS_ADDITIONAL_GUI 0
#endif

namespace {

std::atomic<GLFWwindow*> g_assistWindow { nullptr };

void showAssistWindow()
{
    GLFWwindow* window = g_assistWindow.load(std::memory_order_acquire);
    if (!window)
        return;

    glfwSetWindowShouldClose(window, GLFW_FALSE);
    glfwShowWindow(window);
    if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) == GLFW_TRUE)
        glfwRestoreWindow(window);
    glfwFocusWindow(window);
}

#if ASSIST_SOFAGLFW_HAS_ADDITIONAL_GUI
class AssistAdditionalGUI final : public sofaimgui::guis::BaseAdditionalGUI
{
public:
    std::string getWindowName() const override
    {
        return "ASSIST";
    }

private:
    void doDraw(sofa::core::sptr<sofa::simulation::Node>) override
    {
        ImGui::TextUnformatted("ASSIST and SOFA are running in the same process.");
        ImGui::Spacing();

        if (g_assistWindow.load(std::memory_order_acquire))
        {
            if (ImGui::Button("Show / focus ASSIST"))
                showAssistWindow();
        }
        else
        {
            ImGui::TextDisabled("No ASSIST host window is currently available.");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextUnformatted("Shortcut: F10 shows and focuses ASSIST.");
        ImGui::TextWrapped(
            "This panel is provided by assist_sofaglfw through SofaImGui's "
            "upstream AdditionalGUI API; SofaImGui itself is not patched.");
    }
};
#endif

} // namespace

extern "C" void assist_sofaglfw_set_assist_window(GLFWwindow* window)
{
    g_assistWindow.store(window, std::memory_order_release);
}

extern "C" void assist_sofaglfw_show_assist_window()
{
    showAssistWindow();
}

extern "C" int assist_sofaglfw_register_additional_gui()
{
#if ASSIST_SOFAGLFW_HAS_ADDITIONAL_GUI
    static std::once_flag once;
    static bool registered = false;
    std::call_once(once, [] {
        registered = sofaimgui::guis::MainAdditionGUIRegistry::registerAdditionalGUI(
            new AssistAdditionalGUI());
    });
    return registered ? 1 : 0;
#else
    return 0;
#endif
}
