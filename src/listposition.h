#pragma once
#include <QListWidget>
#include <QScrollBar>
#include <QPersistentModelIndex>
#include <QItemSelectionModel>
struct ListPosition {
 int pixels=0;
 QPersistentModelIndex current;
};
inline ListPosition captureListPosition(QListWidget& list){
 return {list.verticalScrollBar()->value(), QPersistentModelIndex(list.currentIndex())};
}
inline void restoreListPosition(QListWidget& list,const ListPosition& position){
 // Восстановление текущей строки не должно менять выделение или галочки.
 if(position.current.isValid() && position.current.flags().testFlag(Qt::ItemIsEnabled))
  list.selectionModel()->setCurrentIndex(position.current,QItemSelectionModel::NoUpdate);
 list.doItemsLayout();
 list.verticalScrollBar()->setValue(position.pixels);
}
