package app.organicmaps.sdk.util;

public final class Constants
{
  public static final int KB = 1024;
  public static final int MB = 1024 * 1024;
  public static final int GB = 1024 * 1024 * 1024;

  public static final int READ_TIMEOUT_MS = 10000;
  public static final int CONNECT_TIMEOUT_MS = 5000;

  public static class Url
  {
    /**
     * Deprecated July release 2026. Note: This usage of `cm://` only applies to creating/opening sharable URL links with this schema.
     * `cm://` is used for OAuth redirection in other places.
     */
    @Deprecated
    public static final String SHORT_SHARE_PREFIX_OLD = "cm://";
    public static final String SHORT_SHARE_PREFIX = "comaps://";
    public static final String HTTP_SHARE_PREFIX = "https://comaps.at/";

    public static final String MAILTO_SCHEME = "mailto:";
    public static final String MAIL_SUBJECT = "?subject=";
    public static final String MAIL_BODY = "&body=";

    public static final String CODE_REPO = "https://github.com/jawsh207/ReMap";

    public static final String COPYRIGHT = "file:///android_asset/copyright.html";
    public static final String PRIVACY = "file:///android_asset/privacy.html";
    public static final String FAQ = "file:///android_asset/faq.html";
    public static final String OPENING_HOURS_MANUAL = "file:///android_asset/opening_hours_how_to_edit.html";

    public static final String OSM_REGISTER = "https://www.openstreetmap.org/user/new";

    private Url() {}
  }

  public static class Vendor
  {
    public static final String HUAWEI = "HUAWEI";
    public static final String XIAOMI = "XIAOMI";
  }

  private Constants() {}
}
