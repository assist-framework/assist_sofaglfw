// ASSIST owns GLFW's process lifetime. SofaGLFW still owns its windows.
extern "C" void assist_sofaglfw_glfw_terminate() {}
