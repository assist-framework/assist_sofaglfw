#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/gl/OpenGlViewer.h>
#include <SofaViewer.h>

namespace assist::visual::imgui {

class SofaGui : public visual::BaseCustomGUI {
public:
    SofaGui();
    ~SofaGui() override;

    const char* description() const override {
        return "Open the legacy SOFA viewer for the current SofaRoot.";
    }

protected:
    void draw(visual::MainWindow * window) override;

private:
    gl::OpenGlViewer m_viewport;
    SofaViewer m_viewer;
    size_t m_selectedRoot { 0 };
};

}
