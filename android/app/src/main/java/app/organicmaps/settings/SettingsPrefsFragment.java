package app.organicmaps.settings;

import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.verify.domain.DomainVerificationManager;
import android.content.pm.verify.domain.DomainVerificationUserState;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.view.View;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.annotation.RequiresApi;
import androidx.preference.Preference;

import app.organicmaps.BuildConfig;
import app.organicmaps.R;
import app.organicmaps.editor.ProfileActivity;
import app.organicmaps.help.HelpActivity;
import app.organicmaps.sdk.editor.OsmOAuth;
import java.util.Map;

public class SettingsPrefsFragment extends BaseXmlSettingsFragment
{
  @Override
  protected int getXmlResources()
  {
    return R.xml.prefs_main;
  }

  @Override
  public void onViewCreated(@NonNull View view, @Nullable Bundle savedInstanceState)
  {
    super.onViewCreated(view, savedInstanceState);
  }

  @Override
  public void onResume()
  {
    super.onResume();
    updateProfileSettingsPrefsSummary();
    updateAboutSummary();
    updateOpenMapLinksPref();
  }

  @Override
  public boolean onPreferenceTreeClick(Preference preference)
  {
    final String key = preference.getKey();
    if (key != null && key.equals(getString(R.string.pref_osm_profile)))
    {
      startActivity(new Intent(requireActivity(), ProfileActivity.class));
    }
    else if (key != null && key.equals(getString(R.string.pref_about)))
    {
      startActivity(new Intent(requireActivity(), HelpActivity.class));
    }
    else if (key != null && key.equals(getString(R.string.pref_open_map_links))
             && Build.VERSION.SDK_INT >= Build.VERSION_CODES.S)
    {
      openMapLinksSettings();
    }
    return super.onPreferenceTreeClick(preference);
  }

  private void updateProfileSettingsPrefsSummary()
  {
    final Preference pref = getPreference(getString(R.string.pref_osm_profile));
    if (OsmOAuth.isAuthorized())
      pref.setSummary(OsmOAuth.getUsername());
    else
      pref.setSummary(R.string.not_signed_in);
  }

  private void updateAboutSummary()
  {
    final Preference pref = getPreference(getString(R.string.pref_about));
    pref.setSummary(getString(R.string.pref_about_summary, BuildConfig.VERSION_NAME));
  }

  // Since Android 12, web links open in the browser unless the user lets this app handle the site.
  // Google and Apple cannot verify this app for their sites, so the user has to turn the sites on.
  private void updateOpenMapLinksPref()
  {
    final Preference pref = findPreference(getString(R.string.pref_open_map_links));
    if (pref == null)
      return;
    if (Build.VERSION.SDK_INT < Build.VERSION_CODES.S)
    {
      // Older Android versions offer the app in the "Open with" list without any setting.
      pref.setVisible(false);
      return;
    }

    final String summary = getString(R.string.pref_open_map_links_summary);
    final int[] counts = countMapLinkHosts();
    if (counts == null || counts[1] == 0)
      pref.setSummary(summary);
    else
      pref.setSummary(summary + "\n" + getString(R.string.pref_open_map_links_status, counts[0], counts[1]));
  }

  /// @returns {sites turned on, all map sites}, or null when the system does not say.
  @RequiresApi(Build.VERSION_CODES.S)
  @Nullable
  private int[] countMapLinkHosts()
  {
    final DomainVerificationManager manager = requireContext().getSystemService(DomainVerificationManager.class);
    if (manager == null)
      return null;
    final DomainVerificationUserState state;
    try
    {
      state = manager.getDomainVerificationUserState(requireContext().getPackageName());
    }
    catch (PackageManager.NameNotFoundException e)
    {
      return null;
    }
    if (state == null)
      return null;

    int on = 0;
    int all = 0;
    for (Map.Entry<String, Integer> entry : state.getHostToStateMap().entrySet())
    {
      final String host = entry.getKey();
      if (!host.contains("google.") && !host.equals("maps.apple.com") && !host.endsWith("goo.gl"))
        continue;
      ++all;
      if (entry.getValue() != DomainVerificationUserState.DOMAIN_STATE_NONE)
        ++on;
    }
    return new int[] {on, all};
  }

  @RequiresApi(Build.VERSION_CODES.S)
  private void openMapLinksSettings()
  {
    final Uri uri = Uri.parse("package:" + requireContext().getPackageName());
    try
    {
      startActivity(new Intent(Settings.ACTION_APP_OPEN_BY_DEFAULT_SETTINGS, uri));
    }
    catch (ActivityNotFoundException e)
    {
      startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, uri));
    }
  }
}
