#pragma once

#include <QMainWindow>

#include "GraphController.hpp"

class GraphScene;
class GraphView;
class QButtonGroup;
class QComboBox;
class QLabel;
class QPushButton;
class QWidget;

class MainWindow : public QMainWindow {
public:
    MainWindow();

    void refreshChoices(const GraphDocument& document, Selection selection, VertexId source, VertexId target);
    void syncSelection(Selection selection, VertexId source, VertexId target);
    void showTool(EditorTool tool);
    void showNotice(const QString& message, bool error = false);
    void showAnalysis(const QString& title, const QString& detail);
    void setWorkspaceTitle(const QString& title);
    void resetViewport();
    void showZoom(int percent);
    std::expected<std::optional<Weight>, CoreError> requestWeight(Weight current);

private:
    QWidget* buildHeader();
    QWidget* buildTools();
    QWidget* buildSidebar();
    QWidget* buildStatus();
    void chooseTool(int buttonId);
    void chooseSelection(int index);
    void chooseSource(int index);
    void chooseTarget(int index);
    void colorGraphClicked();
    void searchClicked();
    void removeClicked();
    void weightClicked();
    void newGraphClicked();
    void coloringDemoClicked();
    void weightedDemoClicked();
    void parallelDemoClicked();
    void cityDemoClicked();
    void zoomInClicked();
    void zoomOutClicked();
    void zoomResetClicked();

    GraphScene* scene_;
    GraphController controller_;
    GraphView* view_ = nullptr;
    QButtonGroup* tools_ = nullptr;
    QComboBox* selectionBox_ = nullptr;
    QComboBox* colorMethod_ = nullptr;
    QComboBox* pathMethod_ = nullptr;
    QComboBox* sourceBox_ = nullptr;
    QComboBox* targetBox_ = nullptr;
    QPushButton* searchButton_ = nullptr;
    QPushButton* deleteButton_ = nullptr;
    QPushButton* weightButton_ = nullptr;
    QLabel* workspaceTitle_ = nullptr;
    QLabel* zoomLabel_ = nullptr;
    QLabel* notice_ = nullptr;
    QLabel* counts_ = nullptr;
    QLabel* resultTitle_ = nullptr;
    QLabel* resultDetail_ = nullptr;
};
