package app.organicmaps.intent;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.Uri;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.preference.PreferenceManager;
import app.organicmaps.R;
import app.organicmaps.sdk.util.concurrency.ThreadPool;
import app.organicmaps.sdk.util.concurrency.UiThread;
import app.organicmaps.sdk.util.log.Logger;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import org.json.JSONException;
import org.json.JSONObject;

/// Asks the ReMap short-link relay (github.com/jawsh207/remap-relay) for the full Google Maps link
/// behind a short link. Only the short link is sent, and only when the user turned the lookup on.
/// The relay asks Google, so the phone itself never contacts Google.
public final class ShortLinkResolver
{
  private static final String TAG = ShortLinkResolver.class.getSimpleName();
  private static final int TIMEOUT_MS = 6000;
  private static final int MAX_RESPONSE_BYTES = 16 * 1024;

  public interface Callback
  {
    /// Called on the UI thread with the full link, or with null when the lookup failed.
    void onResult(@Nullable String fullLink);
  }

  private ShortLinkResolver() {}

  /// The relay address to use, or null when the lookup is off or no relay is set.
  @Nullable
  public static String getRelayIfEnabled(@NonNull Context context)
  {
    final SharedPreferences prefs = PreferenceManager.getDefaultSharedPreferences(context);
    if (!prefs.getBoolean(context.getString(R.string.pref_short_link_lookup), false))
      return null;
    final String relay = getRelay(context);
    return isValidRelay(relay) ? relay : null;
  }

  /// The user's relay address, or the built-in one when the user has not set one. An app update
  /// that changes the built-in address therefore reaches everyone who kept the default.
  @NonNull
  public static String getRelay(@NonNull Context context)
  {
    final SharedPreferences prefs = PreferenceManager.getDefaultSharedPreferences(context);
    final String custom = prefs.getString(context.getString(R.string.pref_short_link_relay), "");
    if (custom != null && !custom.trim().isEmpty())
      return custom.trim();
    return context.getString(R.string.short_link_relay_url).trim();
  }

  /// An https:// address with a host and nothing else that could change where the request goes.
  public static boolean isValidRelay(@Nullable String relay)
  {
    if (relay == null || relay.isEmpty())
      return false;
    final Uri uri = Uri.parse(relay);
    return "https".equalsIgnoreCase(uri.getScheme()) && uri.getHost() != null && !uri.getHost().isEmpty()
        && uri.getUserInfo() == null && uri.getQuery() == null && uri.getFragment() == null;
  }

  public static void resolve(@NonNull String relay, @NonNull Uri shortLink, @NonNull Callback callback)
  {
    ThreadPool.getWorker().execute(() -> {
      final String result = resolveBlocking(relay, shortLink.toString());
      UiThread.run(() -> callback.onResult(result));
    });
  }

  @Nullable
  private static String resolveBlocking(@NonNull String relay, @NonNull String shortLink)
  {
    HttpURLConnection connection = null;
    try
    {
      final String base = relay.endsWith("/") ? relay.substring(0, relay.length() - 1) : relay;
      final URL url = new URL(base + "/resolve?url=" + Uri.encode(shortLink));
      connection = (HttpURLConnection) url.openConnection();
      connection.setConnectTimeout(TIMEOUT_MS);
      connection.setReadTimeout(TIMEOUT_MS);
      connection.setInstanceFollowRedirects(false);
      connection.setUseCaches(false);
      connection.setRequestProperty("Accept", "application/json");
      if (connection.getResponseCode() != HttpURLConnection.HTTP_OK)
      {
        Logger.w(TAG, "Relay answered " + connection.getResponseCode());
        return null;
      }
      final String fullLink = new JSONObject(readLimited(connection.getInputStream())).optString("url", "");
      return isGoogleMapsLink(fullLink) ? fullLink : null;
    }
    catch (IOException | JSONException | IllegalArgumentException e)
    {
      Logger.w(TAG, "Short link lookup failed: " + e.getClass().getSimpleName());
      return null;
    }
    finally
    {
      if (connection != null)
        connection.disconnect();
    }
  }

  @NonNull
  private static String readLimited(@NonNull InputStream in) throws IOException
  {
    try (InputStream stream = in)
    {
      final ByteArrayOutputStream out = new ByteArrayOutputStream();
      final byte[] buffer = new byte[4096];
      int n;
      while ((n = stream.read(buffer)) != -1)
      {
        if (out.size() + n > MAX_RESPONSE_BYTES)
          throw new IOException("Relay answer is too long");
        out.write(buffer, 0, n);
      }
      return out.toString(StandardCharsets.UTF_8.name());
    }
  }

  /// The relay must give back a Google Maps link and nothing else: the app only reads it, but
  /// a relay that someone else runs is still not trusted with anything more.
  static boolean isGoogleMapsLink(@Nullable String link)
  {
    if (link == null || link.isEmpty() || link.length() > 4096)
      return false;
    final Uri uri = Uri.parse(link);
    final String scheme = uri.getScheme();
    final String host = uri.getHost();
    if (host == null || !("https".equalsIgnoreCase(scheme) || "http".equalsIgnoreCase(scheme)))
      return false;
    final String lowerHost = host.toLowerCase(Locale.ROOT);
    final String path = uri.getPath() == null ? "" : uri.getPath();
    final boolean google = lowerHost.matches("^([a-z0-9-]+\\.)*google\\.([a-z]{2,3}|(com|co)\\.[a-z]{2})$");
    return google && (lowerHost.startsWith("maps.") || path.equals("/maps") || path.startsWith("/maps/"));
  }
}
