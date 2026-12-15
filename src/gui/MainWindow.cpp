#include "MainWindow.hpp"

#include <limits>
#include <QAction>
#include <QButtonGroup>
#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "GraphScene.hpp"
#include "GraphView.hpp"

constexpr int selectionKindRole = Qt::UserRole + 1;

struct AddVertexChoices {
    const GraphDocument& document;
    QComboBox& source;
    QComboBox& target;
    QComboBox& selection;

    void operator()(VertexId vertex) const
    {
        const QString caption = document.vertexCaption(vertex);
        source.addItem(caption, vertex);
        target.addItem(caption, vertex);
        selection.addItem(QStringLiteral("Вершина %1").arg(caption), vertex);
        selection.setItemData(selection.count() - 1, static_cast<int>(SelectionKind::Vertex), selectionKindRole);
    }
};

struct AddEdgeChoices {
    const GraphDocument& document;
    QComboBox& selection;

    void operator()(const EdgeInfo<Weight>& edge) const
    {
        selection.addItem(QStringLiteral("Ребро %1 · вес %2").arg(document.edgeCaption(edge)).arg(edge.weight), edge.id);
        selection.setItemData(selection.count() - 1, static_cast<int>(SelectionKind::Edge), selectionKindRole);
    }
};

static void makeBold(QLabel& label)
{
    QFont font = label.font();
    font.setBold(true);
    label.setFont(font);
}

MainWindow::MainWindow()
    : scene_(new GraphScene(this)), controller_(*this, *scene_)
{
    setWindowTitle(QStringLiteral("Лаборатория графов"));
    resize(1100, 720);
    setMinimumSize(870, 560);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(buildHeader());
    layout->addWidget(buildTools());

    auto* content = new QHBoxLayout;
    view_ = new GraphView(*scene_, controller_, *this);
    content->addWidget(view_, 1);
    content->addWidget(buildSidebar());
    layout->addLayout(content, 1);
    layout->addWidget(buildStatus());
    setCentralWidget(central);

    auto* deleteShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), this);
    connect(deleteShortcut, &QShortcut::activated, this, &MainWindow::removeClicked);
    controller_.loadDemo(DemoKind::WeightedTriangle);
}

QWidget* MainWindow::buildHeader()
{
    auto* header = new QWidget(this);
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);

    workspaceTitle_ = new QLabel(header);
    makeBold(*workspaceTitle_);
    layout->addWidget(workspaceTitle_);
    layout->addStretch();

    auto* newGraph = new QPushButton(QStringLiteral("Новый граф"), header);
    connect(newGraph, &QPushButton::clicked, this, &MainWindow::newGraphClicked);
    layout->addWidget(newGraph);

    auto* demos = new QPushButton(QStringLiteral("Примеры"), header);
    auto* menu = new QMenu(demos);
    QAction* coloring = menu->addAction(demoName(DemoKind::Coloring));
    QAction* weighted = menu->addAction(demoName(DemoKind::WeightedTriangle));
    QAction* parallel = menu->addAction(demoName(DemoKind::ParallelEdges));
    QAction* city = menu->addAction(demoName(DemoKind::CityNetwork));
    connect(coloring, &QAction::triggered, this, &MainWindow::coloringDemoClicked);
    connect(weighted, &QAction::triggered, this, &MainWindow::weightedDemoClicked);
    connect(parallel, &QAction::triggered, this, &MainWindow::parallelDemoClicked);
    connect(city, &QAction::triggered, this, &MainWindow::cityDemoClicked);
    demos->setMenu(menu);
    layout->addWidget(demos);
    return header;
}

QWidget* MainWindow::buildTools()
{
    auto* toolbar = new QWidget(this);
    auto* layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(0, 0, 0, 0);

    const QString toolNames[] = {
        QStringLiteral("Выбор"), QStringLiteral("Вершина"), QStringLiteral("Ребро"),
        QStringLiteral("Источник"), QStringLiteral("Цель")
    };
    const QString toolTips[] = {
        QStringLiteral("Выделить объект или переместить вершину"),
        QStringLiteral("Добавить вершину в свободном месте"),
        QStringLiteral("Соединить две вершины"),
        QStringLiteral("Выбрать источник поиска на поле"),
        QStringLiteral("Выбрать цель поиска на поле")
    };
    tools_ = new QButtonGroup(this);
    for (int id = 0; id < 5; ++id) {
        auto* button = new QPushButton(toolNames[id], toolbar);
        button->setCheckable(true);
        button->setToolTip(toolTips[id]);
        tools_->addButton(button, id);
        layout->addWidget(button);
    }
    connect(tools_, &QButtonGroup::idClicked, this, &MainWindow::chooseTool);
    layout->addStretch();

    auto* zoomOut = new QPushButton(QStringLiteral("−"), toolbar);
    auto* zoomIn = new QPushButton(QStringLiteral("+"), toolbar);
    auto* zoomReset = new QPushButton(QStringLiteral("Сброс"), toolbar);
    zoomOut->setFixedWidth(30);
    zoomIn->setFixedWidth(30);
    zoomOut->setAccessibleName(QStringLiteral("Уменьшить масштаб"));
    zoomIn->setAccessibleName(QStringLiteral("Увеличить масштаб"));
    zoomReset->setAccessibleName(QStringLiteral("Сбросить масштаб и центр поля"));
    zoomLabel_ = new QLabel(QStringLiteral("100%"), toolbar);
    zoomLabel_->setFixedWidth(43);
    zoomLabel_->setAlignment(Qt::AlignCenter);
    layout->addWidget(new QLabel(QStringLiteral("Масштаб"), toolbar));
    layout->addWidget(zoomOut);
    layout->addWidget(zoomLabel_);
    layout->addWidget(zoomIn);
    layout->addWidget(zoomReset);
    connect(zoomOut, &QPushButton::clicked, this, &MainWindow::zoomOutClicked);
    connect(zoomIn, &QPushButton::clicked, this, &MainWindow::zoomInClicked);
    connect(zoomReset, &QPushButton::clicked, this, &MainWindow::zoomResetClicked);
    return toolbar;
}

QWidget* MainWindow::buildSidebar()
{
    auto* sidebar = new QWidget(this);
    sidebar->setFixedWidth(282);
    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* colorGroup = new QGroupBox(QStringLiteral("Раскраска"), sidebar);
    auto* colorLayout = new QVBoxLayout(colorGroup);
    colorMethod_ = new QComboBox(colorGroup);
    colorMethod_->setObjectName(QStringLiteral("colorMethod"));
    colorMethod_->setAccessibleName(QStringLiteral("Метод раскраски"));
    colorMethod_->addItem(QStringLiteral("First Fit по ID"), static_cast<int>(ColoringMethod::FirstFitById));
    colorMethod_->addItem(QStringLiteral("First Fit по степени"), static_cast<int>(ColoringMethod::FirstFitByDegree));
    colorMethod_->addItem(QStringLiteral("DSATUR"), static_cast<int>(ColoringMethod::Dsatur));
    colorLayout->addWidget(colorMethod_);
    auto* colorButton = new QPushButton(QStringLiteral("Раскрасить граф"), colorGroup);
    connect(colorButton, &QPushButton::clicked, this, &MainWindow::colorGraphClicked);
    colorLayout->addWidget(colorButton);
    layout->addWidget(colorGroup);

    auto* pathGroup = new QGroupBox(QStringLiteral("Кратчайший путь"), sidebar);
    auto* pathLayout = new QVBoxLayout(pathGroup);
    pathMethod_ = new QComboBox(pathGroup);
    pathMethod_->setObjectName(QStringLiteral("pathMethod"));
    pathMethod_->setAccessibleName(QStringLiteral("Алгоритм поиска пути"));
    pathMethod_->addItem(QStringLiteral("BFS · по числу рёбер"), static_cast<int>(PathMethod::Bfs));
    pathMethod_->addItem(QStringLiteral("Дейкстра · по сумме весов"), static_cast<int>(PathMethod::Dijkstra));
    pathLayout->addWidget(pathMethod_);

    auto* endpoints = new QFormLayout;
    sourceBox_ = new QComboBox(pathGroup);
    targetBox_ = new QComboBox(pathGroup);
    sourceBox_->setObjectName(QStringLiteral("sourceBox"));
    targetBox_->setObjectName(QStringLiteral("targetBox"));
    sourceBox_->setAccessibleName(QStringLiteral("Источник"));
    targetBox_->setAccessibleName(QStringLiteral("Цель"));
    endpoints->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    endpoints->addRow(QStringLiteral("Источник"), sourceBox_);
    endpoints->addRow(QStringLiteral("Цель"), targetBox_);
    pathLayout->addLayout(endpoints);
    connect(sourceBox_, &QComboBox::currentIndexChanged, this, &MainWindow::chooseSource);
    connect(targetBox_, &QComboBox::currentIndexChanged, this, &MainWindow::chooseTarget);

    searchButton_ = new QPushButton(QStringLiteral("Найти путь"), pathGroup);
    connect(searchButton_, &QPushButton::clicked, this, &MainWindow::searchClicked);
    pathLayout->addWidget(searchButton_);
    layout->addWidget(pathGroup);

    auto* selectionGroup = new QGroupBox(QStringLiteral("Выделение"), sidebar);
    auto* selectionLayout = new QVBoxLayout(selectionGroup);
    selectionBox_ = new QComboBox(selectionGroup);
    selectionBox_->setObjectName(QStringLiteral("selectionBox"));
    selectionBox_->setAccessibleName(QStringLiteral("Выделение по ID"));
    selectionBox_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    selectionBox_->setMinimumContentsLength(12);
    connect(selectionBox_, &QComboBox::currentIndexChanged, this, &MainWindow::chooseSelection);
    selectionLayout->addWidget(selectionBox_);
    auto* actions = new QHBoxLayout;
    weightButton_ = new QPushButton(QStringLiteral("Изменить вес"), selectionGroup);
    deleteButton_ = new QPushButton(QStringLiteral("Удалить"), selectionGroup);
    connect(weightButton_, &QPushButton::clicked, this, &MainWindow::weightClicked);
    connect(deleteButton_, &QPushButton::clicked, this, &MainWindow::removeClicked);
    actions->addWidget(weightButton_);
    actions->addWidget(deleteButton_);
    selectionLayout->addLayout(actions);
    layout->addWidget(selectionGroup);

    resultTitle_ = new QLabel(sidebar);
    resultDetail_ = new QLabel(sidebar);
    resultTitle_->setObjectName(QStringLiteral("resultTitle"));
    resultDetail_->setObjectName(QStringLiteral("resultDetail"));
    makeBold(*resultTitle_);
    resultTitle_->setWordWrap(true);
    resultDetail_->setWordWrap(true);
    layout->addSpacing(4);
    layout->addWidget(resultTitle_);
    layout->addWidget(resultDetail_);
    layout->addStretch();
    return sidebar;
}

QWidget* MainWindow::buildStatus()
{
    auto* status = new QWidget(this);
    auto* layout = new QVBoxLayout(status);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* info = new QHBoxLayout;
    info->addWidget(new QLabel(QStringLiteral("Колесо мыши — масштаб   ·   Средняя кнопка — панорама   ·   Delete — удалить"), status));
    info->addStretch();
    counts_ = new QLabel(status);
    counts_->setObjectName(QStringLiteral("counts"));
    info->addWidget(counts_);
    layout->addLayout(info);

    notice_ = new QLabel(status);
    notice_->setObjectName(QStringLiteral("notice"));
    notice_->setTextFormat(Qt::PlainText);
    notice_->setWordWrap(true);
    layout->addWidget(notice_);
    return status;
}

void MainWindow::refreshChoices(const GraphDocument& document, Selection selection, VertexId source, VertexId target)
{
    const QSignalBlocker sourceBlock(sourceBox_);
    const QSignalBlocker targetBlock(targetBox_);
    const QSignalBlocker selectionBlock(selectionBox_);
    sourceBox_->clear();
    targetBox_->clear();
    selectionBox_->clear();
    sourceBox_->addItem(QStringLiteral("Не выбран"), noVertex);
    targetBox_->addItem(QStringLiteral("Не выбрана"), noVertex);
    selectionBox_->addItem(QStringLiteral("Нет выделения"), 0U);
    selectionBox_->setItemData(0, static_cast<int>(SelectionKind::None), selectionKindRole);

    document.graph().forEachVertex(AddVertexChoices{document, *sourceBox_, *targetBox_, *selectionBox_});
    document.graph().forEachEdge(AddEdgeChoices{document, *selectionBox_});

    const bool hasVertices = document.graph().vertexCount() != 0;
    sourceBox_->setEnabled(hasVertices);
    targetBox_->setEnabled(hasVertices);
    selectionBox_->setEnabled(hasVertices);
    counts_->setText(QStringLiteral("Вершины: %1    Рёбра: %2")
                         .arg(document.graph().vertexCount()).arg(document.graph().edgeCount()));
    syncSelection(selection, source, target);
}

void MainWindow::syncSelection(Selection selection, VertexId source, VertexId target)
{
    const QSignalBlocker sourceBlock(sourceBox_);
    const QSignalBlocker targetBlock(targetBox_);
    const QSignalBlocker selectionBlock(selectionBox_);
    sourceBox_->setCurrentIndex(qMax(0, sourceBox_->findData(source)));
    targetBox_->setCurrentIndex(qMax(0, targetBox_->findData(target)));

    int current = 0;
    for (int index = 1; index < selectionBox_->count(); ++index) {
        if (selectionBox_->itemData(index).toUInt() == selection.id &&
            selectionBox_->itemData(index, selectionKindRole).toInt() == static_cast<int>(selection.kind)) {
            current = index;
            break;
        }
    }
    selectionBox_->setCurrentIndex(current);
    deleteButton_->setEnabled(selection.kind != SelectionKind::None);
    weightButton_->setEnabled(selection.kind == SelectionKind::Edge);
    searchButton_->setEnabled(source != noVertex && target != noVertex);
}

void MainWindow::showTool(EditorTool tool)
{
    tools_->button(static_cast<int>(tool))->setChecked(true);
    view_->showTool(tool);
}

void MainWindow::showNotice(const QString& message, bool error)
{
    notice_->setText(message);
    if (error) {
        notice_->setStyleSheet(QStringLiteral("color: #b42318; font-weight: bold;"));
    } else {
        notice_->setStyleSheet({});
    }
}

void MainWindow::showAnalysis(const QString& title, const QString& detail)
{
    resultTitle_->setText(title);
    resultDetail_->setText(detail);
}

void MainWindow::setWorkspaceTitle(const QString& title)
{
    workspaceTitle_->setText(title);
}

void MainWindow::resetViewport()
{
    view_->resetViewport();
}

void MainWindow::showZoom(int percent)
{
    zoomLabel_->setText(QStringLiteral("%1%").arg(percent));
}

std::expected<std::optional<Weight>, CoreError> MainWindow::requestWeight(Weight current)
{
    QInputDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Вес ребра"));
    dialog.setLabelText(QStringLiteral("Введите целое число от 0 до 2 147 483 647."));
    dialog.setTextValue(QString::number(current));
    dialog.setOkButtonText(QStringLiteral("Применить"));
    dialog.setCancelButtonText(QStringLiteral("Отмена"));
    if (dialog.exec() != QDialog::Accepted) {
        return std::optional<Weight>{};
    }
    bool parsed = false;
    const qlonglong value = dialog.textValue().trimmed().toLongLong(&parsed, 10);
    if (!parsed || value < 0 || value > std::numeric_limits<Weight>::max()) {
        return std::unexpected(CoreError::InvalidWeight);
    }
    return std::optional<Weight>{static_cast<Weight>(value)};
}

void MainWindow::chooseTool(int buttonId)
{
    controller_.setTool(static_cast<EditorTool>(buttonId));
}

void MainWindow::chooseSelection(int index)
{
    const auto kind = static_cast<SelectionKind>(selectionBox_->itemData(index, selectionKindRole).toInt());
    controller_.setSelection({kind, selectionBox_->itemData(index).toUInt()});
}

void MainWindow::chooseSource(int index)
{
    controller_.setSource(sourceBox_->itemData(index).toUInt());
}

void MainWindow::chooseTarget(int index)
{
    controller_.setTarget(targetBox_->itemData(index).toUInt());
}

void MainWindow::colorGraphClicked()
{
    controller_.runColoring(static_cast<ColoringMethod>(colorMethod_->currentData().toInt()));
}

void MainWindow::searchClicked()
{
    controller_.runPathSearch(static_cast<PathMethod>(pathMethod_->currentData().toInt()));
}

void MainWindow::removeClicked()
{
    controller_.deleteSelection();
}

void MainWindow::weightClicked()
{
    controller_.requestWeightChange();
}

void MainWindow::newGraphClicked()
{
    controller_.newGraph();
}

void MainWindow::coloringDemoClicked()
{
    controller_.loadDemo(DemoKind::Coloring);
}

void MainWindow::weightedDemoClicked()
{
    controller_.loadDemo(DemoKind::WeightedTriangle);
}

void MainWindow::parallelDemoClicked()
{
    controller_.loadDemo(DemoKind::ParallelEdges);
}

void MainWindow::cityDemoClicked()
{
    controller_.loadDemo(DemoKind::CityNetwork);
}

void MainWindow::zoomInClicked()
{
    view_->zoomBy(1.2);
}

void MainWindow::zoomOutClicked()
{
    view_->zoomBy(1 / 1.2);
}

void MainWindow::zoomResetClicked()
{
    resetViewport();
}
