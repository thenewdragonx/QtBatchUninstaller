package org.labft.batch;
import android.content.Context;
import android.content.pm.PackageManager;
import android.os.Build;
public final class Permissions {
 private Permissions() {}
 public static int check(Context context) {
  if (context == null) return 0;
  int flags = 0;
  if (Build.VERSION.SDK_INT < 30 ||
      context.checkSelfPermission("android.permission.QUERY_ALL_PACKAGES") == PackageManager.PERMISSION_GRANTED)
   flags |= 1;
  if (context.checkSelfPermission("android.permission.REQUEST_DELETE_PACKAGES") == PackageManager.PERMISSION_GRANTED)
   flags |= 2;
  return flags;
 }
}
