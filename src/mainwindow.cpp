#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QTimer>
#include <QSettings>
#include <QCoreApplication>
#include <QApplication>
#include <QGuiApplication>
#include <QDateTime>
#include <QSignalBlocker>
#include <QLocale>
#include "catalogpolicy.h"
namespace {
 enum Roles { Id=Qt::UserRole, Name, Bytes, Installed, Removed };
 class CatalogItem : public QListWidgetItem { public: using QListWidgetItem::QListWidgetItem; int mode=0; bool operator<(const QListWidgetItem& other) const override {
 if(mode==1 || mode==2){int role=mode==1?Bytes:Installed; auto a=data(role).toLongLong(), b=other.data(role).toLongLong(); if(a!=b) return descendingKnown(a,b);}
 int cmp=QString::localeAwareCompare(data(Name).toString(),other.data(Name).toString()); return cmp==0?data(Id).toString()<other.data(Id).toString():cmp<0; } };
}
#include "catalog.h"
#include "permissions.h"
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
#include <QPixmap>
#include <QIcon>
#include <QBrush>
#include <QMessageBox>
#include <QScrollBar>
#include <QItemSelectionModel>
#include "listposition.h"
#include "removalpolicy.h"
#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QCoreApplication>
#endif
MainWindow::MainWindow(QWidget* parent):QMainWindow(parent),ui(new Ui::MainWindow){
 ui->setupUi(this);
 saveTimer.setSingleShot(true); saveTimer.setInterval(350);
 connect(&saveTimer,&QTimer::timeout,this,&MainWindow::saveState);
 connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState state){if(state!=Qt::ApplicationActive){saveState();QSettings().sync();}});
 ui->list->setUniformItemSizes(true);
 ui->status->setWordWrap(true);
#ifdef Q_OS_ANDROID
 ui->banner->setText(tr("Удаление приложений с системным подтверждением"));
 ui->remove->setText(tr("Удалить выбранные"));
#endif
 connect(ui->stop,&QPushButton::clicked,this,[this]{stopRequested=true;ui->stop->setEnabled(false);ui->status->setText(tr("Остановка после текущей операции"));});
 ui->sort->addItems({tr("По названию"),tr("Размер: большие первыми"),tr("Дата: новые первыми")});
 ui->state->addItems({tr("Все"),tr("Установленные"),tr("Удалённые")});
 connect(ui->sort,&QComboBox::currentIndexChanged,this,[this]{sortCatalog();});
 connect(ui->state,&QComboBox::currentIndexChanged,this,[this]{filter(ui->search->text());});
 connect(ui->refresh,&QPushButton::clicked,this,&MainWindow::reload);
 connect(ui->list,&QListWidget::itemChanged,this,[this]{updateSelection();});
 QSettings settings;
 ui->sort->setCurrentIndex(qBound(0,settings.value("view/sort",0).toInt(),2));
 ui->state->setCurrentIndex(qBound(0,settings.value("view/filter",0).toInt(),2));
 ui->search->setText(settings.value("view/search").toString());
 connect(qApp,&QCoreApplication::aboutToQuit,this,&MainWindow::saveState);
 connect(ui->list->verticalScrollBar(),&QScrollBar::valueChanged,this,[this]{scheduleSave();});
 connect(ui->list,&QListWidget::currentItemChanged,this,[this]{scheduleSave();});
 ui->remove->setEnabled(false);
 QTimer::singleShot(0,this,&MainWindow::reload);
 connect(ui->search,&QLineEdit::textChanged,this,&MainWindow::filter);
 connect(ui->all,&QPushButton::clicked,this,[this]{selectVisible(true);});
 connect(ui->none,&QPushButton::clicked,this,[this]{selectVisible(false);});
 connect(ui->remove,&QPushButton::clicked,this,&MainWindow::start);
}
MainWindow::~MainWindow(){saveState();delete ui;}
void MainWindow::scheduleSave(){if(restored && !loading)saveTimer.start();}
void MainWindow::saveState(){
 saveTimer.stop();
 if(!restored || loading)return;
 QSettings s; QStringList checked;
 for(auto* item:items)if(!item->data(Removed).toBool() && item->checkState()==Qt::Checked)checked.append(item->data(Id).toString());
 s.setValue("view/checked",checked); s.setValue("view/search",ui->search->text());
 s.setValue("view/sort",ui->sort->currentIndex()); s.setValue("view/filter",ui->state->currentIndex());
 auto* top=ui->list->itemAt(2,2); auto* current=ui->list->currentItem();
 s.setValue("view/top",top?top->data(Id).toString():QString{});
 s.setValue("view/offset",top?ui->list->visualItemRect(top).top():0);
 s.setValue("view/current",current?current->data(Id).toString():QString{});
 s.setValue("view/pixels",ui->list->verticalScrollBar()->value());
}
void MainWindow::reload(){
 if(loading || queue.running() || blocked || !preparePermissions(this))return;
 loading=true; ui->refresh->setEnabled(false); ui->remove->setEnabled(false); ui->list->setEnabled(false);
 ui->status->setText(tr("Загрузка списка…"));
 auto* watcher=new QFutureWatcher<QString>(this);
 connect(watcher,&QFutureWatcher<QString>::finished,this,[this,watcher]{
  auto raw=watcher->result(); watcher->deleteLater(); loading=false;
  ui->refresh->setEnabled(true); ui->list->setEnabled(true);
  QJsonParseError error; auto doc=QJsonDocument::fromJson(raw.toUtf8(),&error);
  if(error.error!=QJsonParseError::NoError || !doc.isArray()){ui->status->setText(tr("Ошибка загрузки списка"));ui->remove->setEnabled(!items.isEmpty());return;}
  auto pos=captureListPosition(*ui->list); auto* current=ui->list->currentItem(); QString currentId=current?current->data(Id).toString():QString{};
  QSet<QString> checked; for(auto* item:items)if(!item->data(Removed).toBool() && item->checkState()==Qt::Checked)checked.insert(item->data(Id).toString());
  QSettings settings; const bool first=!restored;
  QString anchor; int offset=0;
  if(first){for(const auto& id:settings.value("view/checked").toStringList())checked.insert(id);
   currentId=settings.value("view/current").toString(); anchor=settings.value("view/top").toString();
   offset=settings.value("view/offset").toInt(); pos.pixels=settings.value("view/pixels").toInt();}
  else if(auto* top=ui->list->itemAt(2,2)){anchor=top->data(Id).toString();offset=ui->list->visualItemRect(top).top();}
  QSignalBlocker scrollGuard(ui->list->verticalScrollBar()); QSignalBlocker guard(ui->list); restored=false; items.clear(); ui->list->clear();
  for(const auto& value:doc.array()){
   auto row=value.toObject(); auto id=row.value("id").toString(); if(id.isEmpty() || items.contains(id))continue;
   auto name=row.value("name").toString(); bool ok=false; auto bytes=row.value("bytes").toString().toLongLong(&ok); if(!ok || bytes<0)bytes=-1;
   auto installed=row.value("installed").toString().toLongLong(&ok); if(!ok || installed<=0)installed=-1;
   auto* item=new CatalogItem(ui->list); items.insert(id,item); item->setData(Id,id);item->setData(Name,name);item->setData(Bytes,bytes);item->setData(Installed,installed);item->setData(Removed,false);
   item->setText(name+"\n"+id+"  "+row.value("version").toString()+"\n"+(bytes<0?tr("Размер неизвестен"):QLocale().formattedDataSize(bytes))+" · "+(installed<0?tr("Дата неизвестна"):QDateTime::fromMSecsSinceEpoch(installed).date().toString(Qt::ISODate)));
   item->setFlags(item->flags()|Qt::ItemIsUserCheckable);item->setCheckState(checked.contains(id)?Qt::Checked:Qt::Unchecked);item->setSizeHint(QSize(0,84));
   QPixmap pix;if(pix.loadFromData(QByteArray::fromBase64(row.value("icon").toString().toLatin1()),"PNG"))item->setIcon(QIcon(pix));
  }
  sortCatalog();filter(ui->search->text()); if(auto* item=items.value(currentId,nullptr);item && !item->isHidden())ui->list->setCurrentItem(item,QItemSelectionModel::NoUpdate);
  ui->list->doItemsLayout();ui->list->verticalScrollBar()->setValue(pos.pixels);
  if(auto* top=items.value(anchor,nullptr);top && !top->isHidden()){
   ui->list->scrollToItem(top,QAbstractItemView::PositionAtTop);
   ui->list->verticalScrollBar()->setValue(ui->list->verticalScrollBar()->value()-offset);
  }
  restored=true;
  if(first && settings.value("batch/pending",false).toBool()){
#ifdef Q_OS_ANDROID
   auto context=QNativeInterface::QAndroidApplication::context();
   blocked=!context.isValid() || context.callMethod<jboolean>("hasPendingRemoval","()Z");
#endif
   settings.setValue("batch/pending",blocked); settings.sync();
   QMessageBox::information(this,tr("Восстановление"),tr("Предыдущая очередь была прервана. Список проверен заново. Оставшиеся приложения отмечены; проверьте выбор перед новым запуском."));
  }
  ui->status->setText(tr("Приложений: %1").arg(items.size()));ui->remove->setEnabled(!blocked && !items.isEmpty());ui->refresh->setEnabled(!blocked);updateSelection();
 }); watcher->setFuture(QtConcurrent::run(loadCatalog));
}
void MainWindow::sortCatalog(){if(queue.running())return;auto pos=captureListPosition(*ui->list);for(auto* item:items)static_cast<CatalogItem*>(item)->mode=ui->sort->currentIndex();ui->list->sortItems();restoreListPosition(*ui->list,pos);scheduleSave();}
void MainWindow::updateSelection(){SizeSummary sum;for(auto* item:items)if(!item->data(Removed).toBool() && item->checkState()==Qt::Checked)sum.add(item->data(Bytes).toLongLong());ui->selection->setText(tr("Выбрано: %1; APK: %2; неизвестный размер: %3").arg(sum.count).arg(QLocale().formattedDataSize(sum.bytes)).arg(sum.unknown));scheduleSave();}

void MainWindow::filter(const QString& text){for(int i=0;i<ui->list->count();++i){auto* p=ui->list->item(i); p->setHidden(!p->text().contains(text,Qt::CaseInsensitive) || !matchesState(ui->state->currentIndex(),p->data(Removed).toBool()));}scheduleSave();}
void MainWindow::selectVisible(bool checked){if(queue.running() || loading)return; QSignalBlocker guard(ui->list); for(int i=0;i<ui->list->count();++i){auto* p=ui->list->item(i); if(!p->isHidden() && p->flags().testFlag(Qt::ItemIsEnabled))p->setCheckState(checked?Qt::Checked:Qt::Unchecked);}updateSelection();}
void MainWindow::start(){if(queue.running() || blocked || loading)return; std::vector<std::string> ids; for(int i=0;i<ui->list->count();++i){auto* p=ui->list->item(i); if(p->flags().testFlag(Qt::ItemIsEnabled)&&p->checkState()==Qt::Checked)ids.push_back(p->data(Qt::UserRole).toString().toStdString());} if(ids.empty())return;
#ifdef Q_OS_ANDROID

 if(!readPermissions().canRequestDeletion()){QMessageBox::warning(this,tr("Удаление"),tr("Нет необходимых разрешений."));return;}
 if(QMessageBox::question(this,tr("Удаление"),tr("Запросить удаление %1 приложений? Включены отмеченные строки, скрытые поиском.").arg(ids.size()))!=QMessageBox::Yes)return;
#else
 if(QMessageBox::question(this,tr("Демонстрация"),tr("Имитировать удаление %1 приложений? Включены скрытые поиском отмеченные строки.").arg(ids.size()))!=QMessageBox::Yes)return;
#endif
 if(!queue.start(ids))return; saveState(); {QSettings s;s.setValue("batch/pending",true);s.sync();} stats={};stopRequested=false;ui->stop->setEnabled(true); ui->progress->setRange(0,int(queue.total())); ui->progress->setValue(0); ui->list->setEnabled(false); ui->search->setEnabled(false); ui->all->setEnabled(false); ui->none->setEnabled(false); ui->remove->setEnabled(false);
 ui->sort->setEnabled(false);ui->state->setEnabled(false);ui->refresh->setEnabled(false);
 dispatch();
}
void MainWindow::dispatch(){
 if(stopRequested || !queue.running()){endBatch();return;}
 savedPosition = captureListPosition(*ui->list);
 elapsed.start();
#ifdef Q_OS_ANDROID
 auto context=QNativeInterface::QAndroidApplication::context();
 if(!context.isValid()){blocked=true;stopRequested=true;finishRemoval(3);return;}
 auto package=QJniObject::fromString(QString::fromStdString(*queue.current()));
 context.callMethod<void>("requestRemoval","(Ljava/lang/String;)V",package.object<jstring>());
#endif
 QTimer::singleShot(180,this,&MainWindow::next);
}
void MainWindow::next(){
#ifdef Q_OS_ANDROID
 auto context=QNativeInterface::QAndroidApplication::context();
 int code=context.isValid()?context.callMethod<jint>("result","()I"):3;
 if(code==0){
  if(elapsed.elapsed()>=300000){blocked=true;stopRequested=true;finishRemoval(3);return;}
  QTimer::singleShot(300,this,&MainWindow::next);return;
 }
 finishRemoval(code);
#else
 finishRemoval(1);
#endif
}
void MainWindow::finishRemoval(int code){
 auto id=queue.current(); if(!id)return;
 const auto result=decodeRemoval(code);
 auto* p=items.value(QString::fromStdString(*id),nullptr);
 if(p){
  if(result==RemovalResult::Removed){p->setData(Removed,true);auto f=p->font();f.setStrikeOut(true);p->setFont(f);p->setForeground(QBrush(Qt::gray));p->setBackground(QBrush(QColor(128,128,128,35)));p->setFlags(p->flags() & ~Qt::ItemIsEnabled);
#ifdef Q_OS_ANDROID
   p->setToolTip(tr("Удалено"));
#else
   p->setToolTip(tr("Имитировано удаление"));
#endif
  }else p->setToolTip(result==RemovalResult::Cancelled?tr("Отменено"):tr("Удаление не подтверждено"));
 }
 filter(ui->search->text());updateSelection();restoreListPosition(*ui->list,savedPosition);queue.complete(*id);ui->progress->setValue(int(queue.done()));
 stats.record(result); saveState(); {QSettings s;s.sync();}
 ui->status->setText(tr("Обработано: %1 / %2; удалено: %3; отменено: %4; ошибки: %5").arg(queue.done()).arg(queue.total()).arg(stats.removed).arg(stats.cancelled).arg(stats.failed));
 if(queue.running() && !stopRequested)QTimer::singleShot(180,this,&MainWindow::dispatch);else endBatch();
}
void MainWindow::endBatch(){
 queue.stop(); {QSettings s;s.setValue("batch/pending",blocked);s.sync();} saveState();ui->sort->setEnabled(true);ui->state->setEnabled(true);ui->refresh->setEnabled(!blocked);ui->stop->setEnabled(false);ui->list->setEnabled(true);ui->search->setEnabled(true);ui->all->setEnabled(true);ui->none->setEnabled(true);ui->remove->setEnabled(!blocked);
 if(blocked)ui->status->setText(ui->status->text()+tr(". Ответ не получен; завершите системный диалог и перезапустите программу."));
 else if(stopRequested)ui->status->setText(ui->status->text()+tr(". Очередь остановлена."));
}
