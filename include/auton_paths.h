#pragma once
#include "ui.h"

// Planned path of each auton (from src/auton_paths.cpp, made by tools/gen_auton_paths.py).
struct AutonPathPoint { float x, y; };
struct AutonPath { const AutonPathPoint* points; int count; };
AutonPath getAutonPath(AutonMode mode);
