#pragma once

#include <string>
#include "util/texto.h"
std::string gerarDelta(const Texto& base, const Texto& alvo);
Texto aplicarDelta(const Texto& base, const std::string& delta);
