#pragma once
#include <QMainWindow>
#include "queue.h"
#include "batchstats.h"
#include <QElapsedTimer>
#include <QHash>
#include <QTimer>
#include "listposition.h"
namespace Ui { class MainWindow; }
class MainWindow : public QMainWindow {
 Q_OBJECT
 Ui::MainWindow* ui; Queue queue; BatchStats stats; QElapsedTimer elapsed; bool stopRequested=false, blocked=false;
 QHash<QString,QListWidgetItem*> items;
 ListPosition savedPosition;
 bool loading=false, restored=false;
 QTimer saveTimer;
 void scheduleSave();
 void saveState();
 void reload(); void sortCatalog(); void updateSelection();
 void dispatch(); void endBatch();
 void finishRemoval(int code); void start(); void next(); void filter(const QString& text); void selectVisible(bool checked);
public:
 explicit MainWindow(QWidget* parent=nullptr); ~MainWindow() override;
};
