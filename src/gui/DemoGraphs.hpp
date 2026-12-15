#pragma once

#include <expected>
#include <QString>

#include "EditorTypes.hpp"

class GraphDocument;

QString demoName(DemoKind kind);
std::expected<void, CoreError> buildDemo(DemoKind kind, GraphDocument& emptyDocument);
