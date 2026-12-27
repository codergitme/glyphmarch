#pragma once

#include "renderer.hpp"

#include <ostream>
#include <string>

namespace gm::output {

bool writePPM(const Framebuffer& fb, const std::string& path);
bool writeTGA(const Framebuffer& fb, const std::string& path);

// Renders framebuffer to a terminal using 24-bit truecolor ANSI half-blocks ('▀').
void printANSI(const Framebuffer& fb, std::ostream& out);

// Convenience ASCII luminance ramp renderer for terminals without truecolor.
void printASCII(const Framebuffer& fb, std::ostream& out);

}  // namespace gm::output
