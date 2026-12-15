package app.organicmaps.intent;

import static app.organicmaps.api.Const.EXTRA_PICK_POINT;

import android.content.ActivityNotFoundException;
import android.content.ComponentName;
import android.content.ContentResolver;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.net.Uri;
import android.widget.Toast;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.core.content.IntentCompat;
import app.organicmaps.MwmActivity;
import app.organicmaps.MwmApplication;
import app.organicmaps.R;
import app.organicmaps.editor.OsmLoginActivity;
import app.organicmaps.sdk.Framework;
import app.organicmaps.sdk.Map;
import app.organicmaps.sdk.api.ParsedRoutingData;
import app.organicmaps.sdk.api.ParsedSearchRequest;
import app.organicmaps.sdk.api.RequestType;
import app.organicmaps.sdk.api.RoutePoint;
import app.organicmaps.sdk.bookmarks.data.BookmarkManager;
import app.organicmaps.sdk.bookmarks.data.FeatureId;
import app.organicmaps.sdk.bookmarks.data.MapObject;
import app.organicmaps.sdk.routing.RoutingController;
import app.organicmaps.sdk.search.SearchEngine;
import app.organicmaps.sdk.util.StorageUtils;
import app.organicmaps.sdk.util.concurrency.ThreadPool;
import app.organicmaps.search.SearchActivity;
import com.google.android.material.dialog.MaterialAlertDialogBuilder;
import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public class Factory
{
  public static boolean isStartedForApiResult(@NonNull Intent intent)
  {
    // Previously, we relied on the implicit FORWARD_RESULT_FLAG to detect if the caller was
    // waiting for a result. However, this approach proved to be less reliable than using
    // the explicit EXTRA_PICK_POINT flag.
    // https://github.com/organicmaps/organicmaps/pull/8910
    return intent.getBooleanExtra(EXTRA_PICK_POINT, false);
  }

  public static class KmzKmlProcessor implements IntentProcessor
  {
    @Override
    public boolean process(@NonNull Intent intent, @NonNull MwmActivity activity)
    {
      // See KML/KMZ/KMB intent filters in manifest.
      final List<Uri> uris;
      if (Intent.ACTION_VIEW.equals(intent.getAction()))
        uris = Collections.singletonList(intent.getData());
      else if (Intent.ACTION_SEND.equals(intent.getAction()))
        uris = Collections.singletonList(IntentCompat.getParcelableExtra(intent, Intent.EXTRA_STREAM, Uri.class));
      else if (Intent.ACTION_SEND_MULTIPLE.equals(intent.getAction()))
        uris = intent.getParcelableArrayListExtra(Intent.EXTRA_STREAM);
      else
        uris = null;
      if (uris == null)
        return false;

      MwmApplication app = MwmApplication.from(activity);
      final File tempDir = new File(StorageUtils.getTempPath(app));
      final ContentResolver resolver = activity.getContentResolver();
      ThreadPool.getStorage().execute(() -> BookmarkManager.INSTANCE.importBookmarksFiles(resolver, uris, tempDir));
      return false;
    }
  }

  public static class UrlProcessor implements IntentProcessor
  {
    private static final int SEARCH_IN_VIEWPORT_ZOOM = 16;

    @Override
    public boolean process(@NonNull Intent intent, @NonNull MwmActivity target)
    {
      final Uri uri = intent.getData();
      if (uri == null)
        return false;

      if (isGoogleShortLink(uri))
      {
        final String relay = ShortLinkResolver.getRelayIfEnabled(target);
        if (relay == null)
        {
          showShortLinkDialog(uri, target);
          return true;
        }
        Toast.makeText(target, R.string.short_map_link_looking_up, Toast.LENGTH_SHORT).show();
        ShortLinkResolver.resolve(relay, uri, fullLink -> {
          if (target.isFinishing() || target.isDestroyed())
            return;
          if (fullLink == null || !openUrl(fullLink, target))
            showShortLinkDialog(uri, target);
        });
        return true;
      }

      return openUrl(uri.toString(), target);
    }

    /// Opens a map link that the core can read. @returns false when it cannot read the link.
    static boolean openUrl(@NonNull String url, @NonNull MwmActivity target)
    {
      switch (Framework.nativeParseAndSetApiUrl(url))
      {
      case RequestType.INCORRECT: return false;

      case RequestType.MAP:
        SearchEngine.INSTANCE.cancelInteractiveSearch();
        Map.executeMapApiRequest();
        return true;

      case RequestType.ROUTE:
        SearchEngine.INSTANCE.cancelInteractiveSearch();
        final ParsedRoutingData data = Framework.nativeGetParsedRoutingData();
        RoutingController.get().setRouterType(data.mRouterType);
        final RoutePoint from = data.mPoints[0];
        final RoutePoint to = data.mPoints[1];
        RoutingController.get().prepare(
            MapObject.createMapObject(FeatureId.EMPTY, MapObject.API_POINT, from.mName, "", from.mLat, from.mLon),
            MapObject.createMapObject(FeatureId.EMPTY, MapObject.API_POINT, to.mName, "", to.mLat, to.mLon));
        return true;
      case RequestType.SEARCH:
      {
        SearchEngine.INSTANCE.cancelInteractiveSearch();
        final ParsedSearchRequest request = Framework.nativeGetParsedSearchRequest();
        final double[] latlon = Framework.nativeGetParsedCenterLatLon();
        if (latlon != null)
        {
          Framework.nativeStopLocationFollow();
          Framework.nativeSetViewportCenter(latlon[0], latlon[1], SEARCH_IN_VIEWPORT_ZOOM);
          // We need to update viewport for search api manually because of drape engine
          // will not notify subscribers when search activity is shown.
          if (!request.mIsSearchOnMap)
            Framework.nativeSetSearchViewport(latlon[0], latlon[1], SEARCH_IN_VIEWPORT_ZOOM);
        }
        SearchActivity.start(target, request.mQuery, request.mLocale, request.mIsSearchOnMap);
        return true;
      }
      case RequestType.CROSSHAIR:
      {
        SearchEngine.INSTANCE.cancelInteractiveSearch();
        target.showPositionChooserForAPI(Framework.nativeGetParsedAppName());

        final double[] latlon = Framework.nativeGetParsedCenterLatLon();
        if (latlon != null)
        {
          Framework.nativeStopLocationFollow();
          Framework.nativeSetViewportCenter(latlon[0], latlon[1], SEARCH_IN_VIEWPORT_ZOOM);
        }

        return true;
      }
      case RequestType.OAUTH2:
      {
        SearchEngine.INSTANCE.cancelInteractiveSearch();

        final String oauth2code = Framework.nativeGetParsedOAuth2Code();
        OsmLoginActivity.OAuth2Callback(target, oauth2code);

        return true;
      }

      // Menu and Settings url types should be implemented to support deeplinking.
      case RequestType.MENU:
      case RequestType.SETTINGS:
      }

      return false;
    }
  }

  /// maps.app.goo.gl/<code> and goo.gl/maps/<code>: the place is known only to Google's servers.
  static boolean isGoogleShortLink(@NonNull Uri uri)
  {
    final String host = uri.getHost();
    if (host == null)
      return false;
    if (host.equalsIgnoreCase("maps.app.goo.gl"))
      return true;
    final String path = uri.getPath();
    return host.equalsIgnoreCase("goo.gl") && path != null && path.startsWith("/maps");
  }

  // The app does not resolve the code, because that means asking Google. The user can open the
  // link in the browser and share the full address back, which the app reads offline.
  private static void showShortLinkDialog(@NonNull Uri uri, @NonNull MwmActivity activity)
  {
    final MaterialAlertDialogBuilder builder = new MaterialAlertDialogBuilder(activity)
                                                   .setTitle(R.string.short_map_link_title)
                                                   .setMessage(R.string.short_map_link_message)
                                                   .setNegativeButton(R.string.close, null);
    final Intent browser = getBrowserIntent(uri, activity);
    if (browser != null)
      builder.setPositiveButton(R.string.short_map_link_open_browser, (dialog, which) -> {
        try
        {
          activity.startActivity(browser);
        }
        catch (ActivityNotFoundException ignored)
        {
          // The browser was removed while the dialog was open.
        }
      });
    builder.show();
  }

  /// An intent that opens |uri| in the default browser, never in this app or in Google Maps.
  @Nullable
  private static Intent getBrowserIntent(@NonNull Uri uri, @NonNull MwmActivity activity)
  {
    final PackageManager pm = activity.getPackageManager();
    // A link with no app of its own resolves to the user's default browser.
    final Intent probe = new Intent(Intent.ACTION_VIEW, Uri.parse("https://example.com/"))
                             .addCategory(Intent.CATEGORY_BROWSABLE);
    final ResolveInfo info = pm.resolveActivity(probe, PackageManager.MATCH_DEFAULT_ONLY);
    if (info == null || info.activityInfo == null || activity.getPackageName().equals(info.activityInfo.packageName))
      return null;
    final Intent view = new Intent(Intent.ACTION_VIEW, uri).addCategory(Intent.CATEGORY_BROWSABLE);
    if (!"android".equals(info.activityInfo.packageName))
      return view.setComponent(new ComponentName(info.activityInfo.packageName, info.activityInfo.name));

    // No default browser: let the user pick an app, but not this one, which would show this dialog again.
    final ArrayList<ComponentName> ours = new ArrayList<>();
    for (ResolveInfo app : pm.queryIntentActivities(view, 0))
    {
      if (app.activityInfo != null && activity.getPackageName().equals(app.activityInfo.packageName))
        ours.add(new ComponentName(app.activityInfo.packageName, app.activityInfo.name));
    }
    return Intent.createChooser(view, null)
        .putExtra(Intent.EXTRA_EXCLUDE_COMPONENTS, ours.toArray(new ComponentName[0]));
  }
}
