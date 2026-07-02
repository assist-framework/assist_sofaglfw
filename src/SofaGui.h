#pragma once

#include <memory>
#include <string>
#include <vector>
#include <set>
#include <iostream>
#include <unordered_map>
#include <typeindex>

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/factory/TreeFactory.h>

namespace assist::visual::imgui {

class SofaGui : public visual::BaseCustomGUI {
public:
    SofaGui() {}

    void draw(visual::MainWindow*) override {

    }

};

} // namespace assist::visual::imgui
