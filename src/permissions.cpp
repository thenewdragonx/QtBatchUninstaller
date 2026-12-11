#include "permissions.h"
#include <QSettings>
#include <QMessageBox>
#include <QCoreApplication>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#endif
PermissionPolicy readPermissions(){
#ifdef Q_OS_ANDROID
 QSettings settings;
 auto context=QNativeInterface::QAndroidApplication::context();
 PermissionPolicy result{true,settings.value("permissions/accepted",false).toBool(),context.isValid(),false,false};
 if(!result.context) return result;
 const jint flags=QJniObject::callStaticMethod<jint>("org/labft/batch/Permissions","check","(Landroid/content/Context;)I",context.object());
 QJniEnvironment env;
 if(env->ExceptionCheck()){env->ExceptionClear();return result;}
 result.visibility=(flags&1)!=0; result.deletion=(flags&2)!=0;
 return result;
#else
 return {false,true,true,true,false};
#endif
}
bool preparePermissions(QWidget* parent){
 auto state=readPermissions();
 if(state.needsIntro()){
  if(QMessageBox::question(parent,QObject::tr("Первый запуск"),
   QObject::tr("Программа получает список установленных приложений. Для удаления Android будет запрашивать подтверждение. Доступ к личным файлам не нужен. Для каждого выбранного приложения потребуется отдельное подтверждение. Продолжить?"),
   QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return false;
  QSettings settings; settings.setValue("permissions/accepted",true); settings.sync();
  state=readPermissions();
 }
 if(!state.canLoad()){
  QMessageBox::warning(parent,QObject::tr("Разрешения"),QObject::tr("Каталог недоступен. Проверьте конфигурацию приложения и повторите запуск."));
  return false;
 }
 if(state.android && !state.deletion)
  QMessageBox::warning(parent,QObject::tr("Разрешения"),QObject::tr("Разрешение запроса удаления недоступно. Просмотр списка возможен."));
 return true;
}
