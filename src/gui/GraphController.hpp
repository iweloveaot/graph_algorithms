#pragma once

#include <optional>

#include "DemoGraphs.hpp"
#include "GraphDocument.hpp"
#include "graph_project/Coloring.hpp"
#include "graph_project/ShortestPaths.hpp"

class GraphScene;
class MainWindow;

class GraphController {
public:
    GraphController(MainWindow& window, GraphScene& scene);

    EditorTool tool() const;
    void setTool(EditorTool tool);
    void onCanvasClick(QPointF position, Selection hit);
    void onVertexDragged(VertexId vertex, QPointF position);
    void setSelection(Selection selection);
    void deleteSelection();
    void requestWeightChange();
    void setSource(VertexId vertex);
    void setTarget(VertexId vertex);
    void runColoring(ColoringMethod method);
    void runPathSearch(PathMethod method);
    void loadDemo(DemoKind kind);
    void newGraph();

private:
    void startDocument(GraphDocument& document, const QString& title);
    void addVertex(QPointF position, Selection hit);
    void pickEdgeEnd(Selection hit);
    void setEndpoint(VertexId& endpoint, VertexId vertex);
    void finishEdit(const QString& message);
    void clearResult();
    void syncSelection();
    void showError(CoreError error);
    bool selectionExists(Selection selection) const;

    MainWindow& window_;
    GraphScene& scene_;
    GraphDocument document_;
    EditorTool tool_ = EditorTool::SelectMove;
    Selection selection_;
    VertexId pendingEdgeStart_ = noVertex;
    VertexId source_ = noVertex;
    VertexId target_ = noVertex;
    std::optional<ColoringResult> coloring_;
    std::optional<Path> path_;
    bool hasPathAnswer_ = false;
};
