#pragma once

#include <GL/glew.h>

#define ASSERT(x) if (!(x)) __debugbreak();
#define GLCall(x) GLClearError();\
    x;\
    ASSERT(GLLogCall(#x, __FILE__, __LINE__))  // __FILE__, __LINE__ very universal 

void GLClearError();

bool GLLogCall(const char* function, const char* file, int line);

