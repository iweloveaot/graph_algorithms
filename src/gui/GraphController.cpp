#include "GraphController.hpp"

#include <QStringList>
#include <utility>

#include "GraphScene.hpp"
#include "MainWindow.hpp"
#include "graph_project/Bfs.hpp"
#include "graph_project/Dijkstra.hpp"

GraphController::GraphController(MainWindow& window, GraphScene& scene)
    : window_(window), scene_(scene)
{
}

EditorTool GraphController::tool() const
{
    return tool_;
}

void GraphController::setTool(EditorTool tool)
{
    if (tool_ == EditorTool::AddEdge && tool != tool_) {
        pendingEdgeStart_ = noVertex;
    }
    tool_ = tool;
    window_.showTool(tool_);
    syncSelection();

    switch (tool_) {
    case EditorTool::SelectMove:
        window_.showNotice(QStringLiteral("Выберите объект или перетащите вершину."));
        break;
    case EditorTool::AddVertex:
        window_.showNotice(QStringLiteral("Щёлкните по свободному месту, чтобы добавить вершину."));
        break;
    case EditorTool::AddEdge:
        if (pendingEdgeStart_ == noVertex) {
            window_.showNotice(QStringLiteral("Выберите первую вершину ребра."));
        } else {
            window_.showNotice(QStringLiteral("Выберите вторую вершину ребра."));
        }
        break;
    case EditorTool::PickSource:
        window_.showNotice(QStringLiteral("Выберите вершину, от которой начнётся поиск."));
        break;
    case EditorTool::PickTarget:
        window_.showNotice(QStringLiteral("Выберите вершину, до которой нужно найти путь."));
        break;
    }
}

void GraphController::onCanvasClick(QPointF position, Selection hit)
{
    switch (tool_) {
    case EditorTool::SelectMove:
        setSelection(hit);
        break;
    case EditorTool::AddVertex:
        addVertex(position, hit);
        break;
    case EditorTool::AddEdge:
        pickEdgeEnd(hit);
        break;
    case EditorTool::PickSource:
    case EditorTool::PickTarget:
        if (hit.kind != SelectionKind::Vertex) {
            window_.showNotice(QStringLiteral("Щёлкните по вершине."), true);
            return;
        }
        if (tool_ == EditorTool::PickSource) {
            setSource(hit.id);
        } else {
            setTarget(hit.id);
        }
        setTool(EditorTool::SelectMove);
        break;
    }
}

void GraphController::addVertex(QPointF position, Selection hit)
{
    if (hit.kind != SelectionKind::None) {
        window_.showNotice(QStringLiteral("Для новой вершины выберите свободное место."), true);
        return;
    }
    const auto added = document_.addVertex(position);
    if (!added) {
        showError(added.error());
        return;
    }
    selection_ = {SelectionKind::Vertex, *added};
    finishEdit(QStringLiteral("Добавлена вершина %1.").arg(document_.vertexCaption(*added)));
}

void GraphController::pickEdgeEnd(Selection hit)
{
    if (hit.kind != SelectionKind::Vertex || !document_.graph().hasVertex(hit.id)) {
        window_.showNotice(QStringLiteral("Для ребра нужно выбрать вершину."), true);
        return;
    }
    if (pendingEdgeStart_ == noVertex) {
        pendingEdgeStart_ = hit.id;
        syncSelection();
        window_.showNotice(QStringLiteral("Первая вершина %1. Теперь выберите вторую.")
                               .arg(document_.vertexCaption(hit.id)));
        return;
    }

    const VertexId first = pendingEdgeStart_;
    pendingEdgeStart_ = noVertex;
    syncSelection();
    if (first == hit.id) {
        showError(CoreError::LoopNotAllowed);
        return;
    }
    const auto weight = window_.requestWeight(defaultWeight);
    if (!weight) {
        showError(weight.error());
        return;
    }
    if (!weight->has_value()) {
        window_.showNotice(QStringLiteral("Добавление ребра отменено."));
        return;
    }

    const auto added = document_.addEdge(first, hit.id, weight->value_or(defaultWeight));
    if (!added) {
        showError(added.error());
        return;
    }
    selection_ = {SelectionKind::Edge, *added};
    finishEdit(QStringLiteral("Добавлено ребро №%1.").arg(*added));
}

void GraphController::onVertexDragged(VertexId vertex, QPointF position)
{
    const auto moved = document_.moveVertex(vertex, position);
    if (!moved) {
        showError(moved.error());
        return;
    }
    scene_.updateVertexGeometry(document_, vertex);
}

bool GraphController::selectionExists(Selection selection) const
{
    if (selection.kind == SelectionKind::Vertex) {
        return document_.graph().hasVertex(selection.id);
    }
    if (selection.kind == SelectionKind::Edge) {
        return document_.graph().hasEdge(selection.id);
    }
    return selection.kind == SelectionKind::None;
}

void GraphController::setSelection(Selection selection)
{
    if (!selectionExists(selection)) {
        return;
    }
    selection_ = selection;
    syncSelection();
    if (selection.kind == SelectionKind::Vertex) {
        window_.showNotice(QStringLiteral("Выбрана вершина %1.").arg(document_.vertexCaption(selection.id)));
    } else if (selection.kind == SelectionKind::Edge) {
        const auto info = document_.graph().edge(selection.id);
        if (info) {
            window_.showNotice(QStringLiteral("Ребро %1. Вес %2.")
                                  .arg(document_.edgeCaption(*info)).arg(info->weight));
        }
    } else {
        window_.showNotice(QStringLiteral("Выберите объект или перетащите вершину."));
    }
}

void GraphController::deleteSelection()
{
    if (selection_.kind == SelectionKind::None) {
        return;
    }
    std::expected<void, CoreError> removed;
    QString message;
    if (selection_.kind == SelectionKind::Vertex) {
        removed = document_.removeVertex(selection_.id);
        message = QStringLiteral("Вершина и её рёбра удалены.");
    } else {
        removed = document_.removeEdge(selection_.id);
        message = QStringLiteral("Ребро удалено.");
    }
    if (!removed) {
        showError(removed.error());
        return;
    }
    finishEdit(message);
}

void GraphController::requestWeightChange()
{
    if (selection_.kind != SelectionKind::Edge) {
        return;
    }
    const auto edge = document_.graph().edge(selection_.id);
    if (!edge) {
        showError(edge.error());
        return;
    }
    const auto weight = window_.requestWeight(edge->weight);
    if (!weight) {
        showError(weight.error());
        return;
    }
    if (!weight->has_value()) {
        window_.showNotice(QStringLiteral("Изменение веса отменено."));
        return;
    }

    const auto changed = document_.setEdgeWeight(edge->id, weight->value_or(edge->weight));
    if (!changed) {
        showError(changed.error());
    } else if (*changed) {
        finishEdit(QStringLiteral("Вес ребра №%1 изменён.").arg(edge->id));
    } else {
        window_.showNotice(QStringLiteral("Вес уже равен этому значению."));
    }
}

void GraphController::setSource(VertexId vertex)
{
    setEndpoint(source_, vertex);
}

void GraphController::setTarget(VertexId vertex)
{
    setEndpoint(target_, vertex);
}

void GraphController::setEndpoint(VertexId& endpoint, VertexId vertex)
{
    if (vertex != noVertex && !document_.graph().hasVertex(vertex)) {
        showError(CoreError::InvalidVertex);
        return;
    }
    if (endpoint != vertex) {
        endpoint = vertex;
        if (hasPathAnswer_) {
            clearResult();
        }
        window_.showNotice(QStringLiteral("Параметры поиска обновлены."));
    }
    syncSelection();
}

void GraphController::runColoring(ColoringMethod method)
{
    auto answer = colorGraph(document_.graph(), method);
    if (!answer) {
        showError(answer.error());
        return;
    }
    coloring_ = std::move(*answer);
    path_.reset();
    hasPathAnswer_ = false;
    scene_.showColoring(*coloring_);
    window_.showAnalysis(QStringLiteral("Использовано цветов: %1").arg(coloring_->colorCount),
                         QStringLiteral("Номер цвета виден в подсказке вершины."));
    window_.showNotice(QStringLiteral("Раскраска завершена."));
}

void GraphController::runPathSearch(PathMethod method)
{
    if (!document_.graph().hasVertex(source_) || !document_.graph().hasVertex(target_)) {
        window_.showNotice(QStringLiteral("Выберите источник и цель поиска."), true);
        return;
    }

    auto search = bfs<Weight>;
    QString methodName = QStringLiteral("BFS");
    if (method == PathMethod::Dijkstra) {
        search = dijkstra<Weight>;
        methodName = QStringLiteral("Дейкстра");
    }
    const auto distances = search(document_.graph(), source_);
    if (!distances) {
        showError(distances.error());
        return;
    }
    auto answer = distances->pathTo(target_);
    if (!answer) {
        showError(answer.error());
        return;
    }

    coloring_.reset();
    path_ = std::move(*answer);
    hasPathAnswer_ = true;
    if (!path_) {
        scene_.clearResult();
        window_.showAnalysis(QStringLiteral("Путь отсутствует"),
                             QStringLiteral("%1 → %2").arg(document_.label(source_), document_.label(target_)));
        window_.showNotice(QStringLiteral("Поиск завершён: цель недостижима."));
        return;
    }

    scene_.showPath(*path_);
    QString title = QStringLiteral("Рёбер в пути: %1").arg(path_->distance);
    if (path_->unit == DistanceUnit::WeightSum) {
        title = QStringLiteral("Сумма весов: %1").arg(path_->distance);
    }
    QStringList labels;
    for (std::uint64_t index = 0; index < path_->vertices.size(); ++index) {
        if (index == 6 && path_->vertices.size() > 8) {
            labels.append(QStringLiteral("…"));
            index = path_->vertices.size() - 2;
        }
        labels.append(document_.label(path_->vertices[index]));
    }
    window_.showAnalysis(title, labels.join(QStringLiteral(" → ")));
    window_.showNotice(QStringLiteral("%1 · маршрут найден.").arg(methodName));
}

void GraphController::loadDemo(DemoKind kind)
{
    GraphDocument example;
    const auto built = buildDemo(kind, example);
    if (!built) {
        showError(built.error());
        return;
    }
    startDocument(example, demoName(kind));
    if (kind == DemoKind::CityNetwork) {
        window_.showNotice(QStringLiteral("Для сравнения путей выберите A источником и X целью."));
    }
}

void GraphController::newGraph()
{
    GraphDocument empty;
    startDocument(empty, QStringLiteral("Свой граф"));
}

void GraphController::startDocument(GraphDocument& document, const QString& title)
{
    document_.swap(document);
    selection_ = {};
    pendingEdgeStart_ = noVertex;
    source_ = noVertex;
    target_ = noVertex;
    clearResult();
    scene_.rebuild(document_);
    window_.setWorkspaceTitle(title);
    window_.refreshChoices(document_, selection_, source_, target_);
    window_.resetViewport();
    setTool(EditorTool::SelectMove);
}

void GraphController::finishEdit(const QString& message)
{
    if (!selectionExists(selection_)) {
        selection_ = {};
    }
    if (!document_.graph().hasVertex(source_)) {
        source_ = noVertex;
    }
    if (!document_.graph().hasVertex(target_)) {
        target_ = noVertex;
    }
    if (!document_.graph().hasVertex(pendingEdgeStart_)) {
        pendingEdgeStart_ = noVertex;
    }
    clearResult();
    scene_.rebuild(document_);
    window_.setWorkspaceTitle(QStringLiteral("Свой граф"));
    window_.refreshChoices(document_, selection_, source_, target_);
    syncSelection();
    window_.showNotice(message);
}

void GraphController::clearResult()
{
    coloring_.reset();
    path_.reset();
    hasPathAnswer_ = false;
    scene_.clearResult();
    window_.showAnalysis(QStringLiteral("Результат"), QStringLiteral("Запустите раскраску или поиск пути."));
}

void GraphController::syncSelection()
{
    scene_.setSelection(selection_, pendingEdgeStart_, source_, target_);
    window_.syncSelection(selection_, source_, target_);
}

void GraphController::showError(CoreError error)
{
    QString message;
    switch (error) {
    case CoreError::CapacityExceeded:
        message = QStringLiteral("Достигнут предел размера графа.");
        break;
    case CoreError::OutOfMemory:
        message = QStringLiteral("Не хватает памяти для операции.");
        break;
    case CoreError::InvalidVertex:
        message = QStringLiteral("Этой вершины уже нет в графе.");
        break;
    case CoreError::InvalidEdge:
        message = QStringLiteral("Этого ребра уже нет в графе.");
        break;
    case CoreError::LoopNotAllowed:
        message = QStringLiteral("Петли запрещены. Выберите две разные вершины.");
        break;
    case CoreError::InvalidWeight:
        message = QStringLiteral("Вес должен быть целым числом от 0 до 2 147 483 647.");
        break;
    default:
        message = QStringLiteral("Не удалось выполнить операцию.");
        break;
    }
    window_.showNotice(message, true);
}
