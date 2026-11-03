#include "internal.h"

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

GLFWbool _glfwInitJoysticksAndroid(void)
{
    return GLFW_TRUE;
}

void _glfwTerminateJoysticksAndroid(void)
{
}

GLFWbool _glfwPollJoystickAndroid(_GLFWjoystick* js, int mode)
{
    return GLFW_FALSE;
}

const char* _glfwGetMappingNameAndroid(void)
{
    return "Linux";
}

void _glfwUpdateGamepadGUIDAndroid(char* guid)
{
}
