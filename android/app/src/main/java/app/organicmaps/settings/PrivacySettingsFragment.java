package app.organicmaps.settings;
import android.os.Bundle;
import android.text.InputType;
import android.view.View;
import android.widget.Toast;
import androidx.annotation.Keep;
import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.preference.EditTextPreference;
import androidx.preference.Preference;
import androidx.preference.TwoStatePreference;
import app.organicmaps.R;
import app.organicmaps.intent.ShortLinkResolver;
import app.organicmaps.sdk.search.SearchRecents;
import app.organicmaps.sdk.util.Config;

@Keep
public class PrivacySettingsFragment extends BaseXmlSettingsFragment
{
  @Override
  protected int getXmlResources()
  {
    return R.xml.prefs_privacy;
  }

  @Override
  public void onViewCreated(@NonNull View view, @Nullable Bundle savedInstanceState)
  {
    super.onViewCreated(view, savedInstanceState);
    initSearchPrivacyPrefsCallbacks();
    initShortLinkRelayPref();
  }

  private void initShortLinkRelayPref()
  {
    final EditTextPreference pref = findPreference(getString(R.string.pref_short_link_relay));
    if (pref == null)
      return;
    pref.setOnBindEditTextListener(editText -> {
      editText.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
      editText.setHint("https://");
    });
    pref.setSummaryProvider(preference -> {
      final String relay = ShortLinkResolver.getRelay(requireContext());
      return relay.isEmpty() ? getString(R.string.pref_short_link_relay_not_set) : relay;
    });
    pref.setOnPreferenceChangeListener((preference, newValue) -> {
      final String relay = newValue == null ? "" : newValue.toString().trim();
      if (relay.isEmpty() || ShortLinkResolver.isValidRelay(relay))
        return true;
      Toast.makeText(requireContext(), R.string.pref_short_link_relay_invalid, Toast.LENGTH_LONG).show();
      return false;
    });
  }

  private void initSearchPrivacyPrefsCallbacks()
  {
    final Preference pref = findPreference(getString(R.string.pref_search_history));
    if (pref == null)
      return;

    final boolean isHistoryEnabled = Config.isSearchHistoryEnabled();
    ((TwoStatePreference) pref).setChecked(isHistoryEnabled);
    pref.setOnPreferenceChangeListener((preference, newValue) -> {
      boolean newVal = (Boolean) newValue;
      if (newVal != Config.isSearchHistoryEnabled())
      {
        Config.setSearchHistoryEnabled(newVal);
        if (newVal)
          SearchRecents.refresh();
        else
          SearchRecents.clear();
      }
      return true;
    });
  }
}
