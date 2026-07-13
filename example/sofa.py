import os

os.environ["SOFA_ROOT"] = "/home/hadrien/travail/Assist-dev/build/Clang-RelWithDebInfo/"
os.environ["SOFA_PLUGIN_PATH"] = "/home/hadrien/travail/Assist-dev/build/Clang-RelWithDebInfo/"
os.environ["SOFA_DATA_PATH"] = "/home/hadrien/travail/Assist-dev/assist/simulation/assist_sofa/sofa/share/"


import Sofa
import Sofa.Core
import SofaRuntime
import Sofa.Gui

def createScene(root):
    root.gravity = [0.0, -9.81, 0.0]
    root.dt = 0.01

    # IMPORTANT: RequiredPlugin (nouvelle manière SOFA)
    root.addObject('RequiredPlugin', pluginName=[
        "Sofa.Component.StateContainer",
        "Sofa.Component.ODESolver.Backward",
        "Sofa.Component.LinearSolver.Direct",
        "Sofa.Component.SolidMechanics.Spring",
        "Sofa.Component.MechanicalLoad",
        "Sofa.Component.Mass",
        "Sofa.Component.LinearSolver.Iterative",
        "SofaImGui"
    ])

    node = root.addChild("cube")

    node.addObject('MechanicalObject', name='dofs', position=[[0.0, 0.0, 0.0], [0.1, 0.0, 0.0], [0.0, 0.1, 0.0]])
    node.addObject('UniformMass', totalMass=1.0)
    node.addObject('MeshSpringForceField', stiffness=100.0, damping=1.0)
    node.addObject('EulerImplicitSolver')
    node.addObject('CGLinearSolver', iterations=25, tolerance=1e-9)

    return root

def main():
    root = Sofa.Core.Node("root")

    createScene(root)

    Sofa.Simulation.init(root)

    Sofa.Gui.GUIManager.Init("Sofa GUI", "imgui")
    Sofa.Gui.GUIManager.createGUI(root, __file__)
    Sofa.Gui.GUIManager.SetDimension(1200, 900)
    Sofa.Gui.GUIManager.MainLoop(root)
    Sofa.Gui.GUIManager.closeGUI()


if __name__ == "__main__":
    main()
