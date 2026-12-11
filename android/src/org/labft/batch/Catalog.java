package org.labft.batch;
import android.content.Context;
import android.content.pm.*;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import org.json.*;
import java.io.ByteArrayOutputStream;
import android.util.Base64;
public final class Catalog {
 public static String load(Context context) throws JSONException {
  PackageManager pm=context.getPackageManager();
  JSONArray rows=new JSONArray();
  for(PackageInfo p:pm.getInstalledPackages(0)) {
   ApplicationInfo a=p.applicationInfo;
   if(a==null || p.packageName.equals(context.getPackageName()) || (a.flags & (ApplicationInfo.FLAG_SYSTEM | ApplicationInfo.FLAG_UPDATED_SYSTEM_APP))!=0) continue;
   JSONObject row=new JSONObject();
   row.put("id",p.packageName); row.put("name",a.loadLabel(pm).toString()); row.put("version",p.versionName==null?"":p.versionName);
   row.put("installed",Long.toString(p.firstInstallTime));
   long bytes=0; boolean known=true;
   java.util.HashSet<String> paths=new java.util.HashSet<>();
   if(a.sourceDir!=null) paths.add(a.sourceDir); else known=false;
   if(a.splitSourceDirs!=null) java.util.Collections.addAll(paths,a.splitSourceDirs);
   for(String path:paths) { java.io.File file=new java.io.File(path); long n=file.length(); if(n<=0 || Long.MAX_VALUE-bytes<n) {known=false;break;} bytes+=n; }
   row.put("bytes",known?Long.toString(bytes):"-1");
   try {
    Drawable d=a.loadIcon(pm); Bitmap b=Bitmap.createBitmap(64,64,Bitmap.Config.ARGB_8888);
    d.setBounds(0,0,64,64); d.draw(new Canvas(b));
    ByteArrayOutputStream out=new ByteArrayOutputStream(); b.compress(Bitmap.CompressFormat.PNG,100,out);
    row.put("icon",Base64.encodeToString(out.toByteArray(),Base64.NO_WRAP)); b.recycle();
   } catch(RuntimeException ignored) {}
   rows.put(row);
  }
  return rows.toString();
 }
}
