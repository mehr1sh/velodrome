#pragma once
#include <GL/glew.h>
#include <string>

// Load a texture from file (stb_image). Returns GL texture ID.
GLuint loadTexture(const std::string& path);

// Generate a procedural texture and return GL texture ID.
// type: "asphalt", "concrete", "brick", "wood", "metal", "grass"
GLuint genProceduralTexture(const std::string& type, int w = 256, int h = 256);
