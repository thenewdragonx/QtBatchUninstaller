#include "listposition.h"
#include <QApplication>
#include <QHash>
#include <iostream>
#define CHECK(x) do {if(!(x)){std::cerr<<#x<<'\n';return 1;}}while(false)
int main(int argc,char** argv){
 QApplication app(argc,argv);
 for(int n:{100,500,1000,5000}){
  QListWidget list; list.resize(400,500); list.setVerticalScrollMode(QAbstractItemView::ScrollPerPixel); list.setUniformItemSizes(true);
  QHash<QString,QListWidgetItem*> items;
  for(int i=0;i<n;++i){auto id=QString::number(i); auto* item=new QListWidgetItem(id,&list);item->setSizeHint(QSize(0,64));item->setCheckState(Qt::Checked);items.insert(id,item);}
  list.show();app.processEvents();list.setCurrentRow(n/2);list.verticalScrollBar()->setValue(n/2*64+17);
  auto saved=captureListPosition(list);auto* target=items.value(QString::number(n/2+2));auto font=target->font();font.setStrikeOut(true);target->setFont(font);target->setFlags(target->flags() & ~Qt::ItemIsEnabled);
  restoreListPosition(list,saved);app.processEvents();CHECK(list.count()==n);CHECK(list.verticalScrollBar()->value()==saved.pixels);CHECK(list.currentIndex()==saved.current);CHECK(target->font().strikeOut());CHECK(target->checkState()==Qt::Checked);
 }
}
