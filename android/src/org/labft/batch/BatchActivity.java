package org.labft.batch;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.*;
import android.net.Uri;
import org.qtproject.qt.android.bindings.QtActivity;

public class BatchActivity extends QtActivity {
 private static final int REQUEST = 4821;
 private volatile int outcome = 0;
 private volatile String pending;
 public boolean hasPendingRemoval() { return pending != null; }
 @Override protected void onCreate(android.os.Bundle state) {
  super.onCreate(state);
  if(state!=null){pending=state.getString("batch.pending");outcome=state.getInt("batch.outcome",0);}
 }
 @Override protected void onSaveInstanceState(android.os.Bundle state) {
  state.putString("batch.pending",pending);state.putInt("batch.outcome",outcome);
  super.onSaveInstanceState(state);
 }
 public int result() { return outcome; }
 public void requestRemoval(String id) {
  if (pending != null) return;
  outcome = 0;
  runOnUiThread(() -> {
   if (pending != null) { return; }
   outcome = 0;
   try {
    PackageManager pm = getPackageManager();
    ApplicationInfo info = pm.getApplicationInfo(id, 0);
    if (id.equals(getPackageName()) || (info.flags & (ApplicationInfo.FLAG_SYSTEM | ApplicationInfo.FLAG_UPDATED_SYSTEM_APP)) != 0 || checkSelfPermission("android.permission.REQUEST_DELETE_PACKAGES") != PackageManager.PERMISSION_GRANTED || (android.os.Build.VERSION.SDK_INT >= 30 && checkSelfPermission("android.permission.QUERY_ALL_PACKAGES") != PackageManager.PERMISSION_GRANTED)) { outcome = 3; return; }
    pending = id;
    Intent intent = new Intent(Intent.ACTION_UNINSTALL_PACKAGE, Uri.fromParts("package", id, null));
    intent.putExtra(Intent.EXTRA_RETURN_RESULT, true);
    startActivityForResult(intent, REQUEST);
   } catch (Exception e) { pending = null; outcome = 3; }
  });
 }
 @Override protected void onActivityResult(int request, int result, Intent data) {
  super.onActivityResult(request, result, data);
  if (request != REQUEST || pending == null) return;
  String id = pending; pending = null;
  if (result != Activity.RESULT_OK) { outcome = result == Activity.RESULT_CANCELED ? 2 : 3; return; }
  try { getPackageManager().getApplicationInfo(id, 0); outcome = 3; }
  catch (PackageManager.NameNotFoundException e) { outcome = 1; }
  catch (RuntimeException e) { outcome = 3; }
 }
}
