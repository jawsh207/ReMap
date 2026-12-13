package app.organicmaps.sdk.settings;

public class UnitLocale
{
  // This constants should be equal with platform/settings.hpp
  public static final int UNITS_UNDEFINED = -1;
  public static final int UNITS_METRIC = 0;
  public static final int UNITS_FOOT = 1;

  private static int getDefaultUnits()
  {
    // ReMap uses miles by default, whatever the device locale is.
    return UNITS_FOOT;
  }

  private static native int getCurrentUnits();

  private static native void setCurrentUnits(int u);

  public static int getUnits()
  {
    return getCurrentUnits();
  }

  public static void setUnits(int units)
  {
    setCurrentUnits(units);
  }

  public static void initializeCurrentUnits()
  {
    final int u = getCurrentUnits();
    setCurrentUnits(u == UNITS_UNDEFINED ? getDefaultUnits() : u);
  }
}
