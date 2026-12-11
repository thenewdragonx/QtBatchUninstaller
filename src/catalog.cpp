#include "catalog.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#include <QCoreApplication>
#endif
QString loadCatalog(){
#ifdef Q_OS_ANDROID
 auto context=QNativeInterface::QAndroidApplication::context();
 if(!context.isValid()) return {};
 auto result=QJniObject::callStaticObjectMethod("org/labft/batch/Catalog","load","(Landroid/content/Context;)Ljava/lang/String;",context.object());
 return result.isValid()?result.toString():QString{};
#else
 QJsonArray rows;
 for(int i=1;i<=150;++i) rows.append(QJsonObject{{"id",QString("demo.app.%1").arg(i)},{"name",QString("Тестовое приложение %1").arg(i)},{"version","1.0"},{"bytes",QString::number(i*1048576LL)},{"installed",QString::number(1700000000000LL+i*86400000LL)}});
 return QString::fromUtf8(QJsonDocument(rows).toJson(QJsonDocument::Compact));
#endif
}
