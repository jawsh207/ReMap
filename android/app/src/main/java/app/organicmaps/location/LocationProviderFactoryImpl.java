package app.organicmaps.location;

import android.content.Context;
import androidx.annotation.NonNull;
import app.organicmaps.sdk.location.AndroidNativeProvider;
import app.organicmaps.sdk.location.BaseLocationProvider;
import app.organicmaps.sdk.location.LocationProviderFactory;

/**
 * Always uses Android's own location. CoMaps can also ask Google Play services (or microG) for it;
 * ReMap leaves that out, along with the library it needs.
 */
public class LocationProviderFactoryImpl implements LocationProviderFactory
{
  @Override
  public BaseLocationProvider getProvider(@NonNull Context context, @NonNull BaseLocationProvider.Listener listener)
  {
    return new AndroidNativeProvider(context, listener);
  }
}
