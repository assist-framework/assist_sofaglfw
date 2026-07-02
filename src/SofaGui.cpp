#include <SofaGui.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual::imgui {

int SofaGuiInt = visual::CustomGUIFactory::RegisterClass()
.add<SofaGui>("Custom gui to inspect registered factories");

}
