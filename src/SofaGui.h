#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <SofaViewer.h>

namespace assist::visual::imgui {

class SofaGui : public visual::BaseCustomGUI {
public:
    SofaGui();
    ~SofaGui() override;

protected:
    void draw(visual::MainWindow * window) override;

private:
    SofaViewer m_viewer;
};

}
