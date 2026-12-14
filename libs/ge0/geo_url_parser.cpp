#include "geo_url_parser.hpp"

#include "coding/url.hpp"

#include "geometry/latlon.hpp"
#include "geometry/mercator.hpp"

#include "base/assert.hpp"
#include "base/logging.hpp"
#include "base/string_utils.hpp"

#include <initializer_list>
#include <string_view>

namespace geo
{
using namespace std;

namespace
{
double constexpr kEps = 1e-10;

// Same as scales::GetUpperScale() from indexer/scales.hpp.
// 1. Duplicated here to avoid a dependency on indexer/.
// 2. The value is arbitrary anyway: we want to parse a "z=%f" pair
//    from a URL parameter, and different map providers may have different
//    maximal zoom levels.
double constexpr kMaxZoom = 20.0;

bool MatchLatLonZoom(string const & s, boost::regex const & re, size_t lati, size_t loni, size_t zoomi,
                     GeoURLInfo & info)
{
  boost::smatch m;
  if (!boost::regex_search(s, m, re) || m.size() != 4)
    return false;

  double lat, lon, zoom;
  VERIFY(strings::to_double(m[lati].str(), lat), ());
  VERIFY(strings::to_double(m[loni].str(), lon), ());
  VERIFY(strings::to_double(m[zoomi].str(), zoom), ());
  if (info.SetLat(lat) && info.SetLon(lon))
  {
    info.SetZoom(zoom);
    return true;
  }

  LOG(LWARNING, ("Bad coordinates url:", s));
  return false;
}

bool MatchHost(url::Url const & url, char const * host)
{
  return url.GetHost().find(host) != std::string::npos;
}

// Canonical parsing is float-only coordinates and int-only scale.
std::string const kFloatCoord = R"(([+-]?\d+\.\d+))";
std::string const kIntScale = R"((\d+))";

// 2gis can accept float or int coordinates and scale.
std::string const kFloatIntCoord = R"(([+-]?\d+\.?\d*))";
std::string const kFloatIntScale = R"((\d+\.?\d*))";

// Google Maps keeps the exact place point in the `data=` blob of a place link.
std::string const kGoogleDataRe = R"(!3d([+-]?\d+(?:\.\d+)?)!4d([+-]?\d+(?:\.\d+)?))";
// The place name is the first path segment after /place/.
std::string const kGooglePlaceRe = R"(/place/([^/?#]+))";
// Zoom of the viewport part: /@48.85,2.29,17z
std::string const kGoogleViewZoomRe = R"(@[+-]?\d+(?:\.\d+)?,[+-]?\d+(?:\.\d+)?,(\d+(?:\.\d+)?)z(?:/|$))";

bool IsGoogleMapsHost(url::Url const & url)
{
  // google.com, www.google.de, maps.google.co.uk, ...
  return url.GetHost().find("google.") != std::string::npos;
}

// A Google Maps link, not a Google search or another Google page.
bool IsGoogleMapsUrl(url::Url const & url)
{
  return IsGoogleMapsHost(url) && (url.GetHost().starts_with("maps.") || url.GetPath().starts_with("maps"));
}

bool IsAppleMapsUrl(url::Url const & url)
{
  return url.GetHost() == "maps.apple.com";
}

bool HasCoordinates(std::string const & text)
{
  static boost::regex const kCoordsRe(kFloatCoord + ", *" + kFloatCoord);
  return boost::regex_search(text, kCoordsRe);
}

// The first parameter from |keys| that has text and no coordinates.
std::string GetTextParam(url::Url const & url, std::initializer_list<char const *> keys)
{
  for (char const * key : keys)
  {
    std::string const * value = url.GetParamValue(key);
    if (value != nullptr && !value->empty() && !HasCoordinates(*value))
      return *value;
  }
  return {};
}

// The decoded path segment after |prefix|, e.g. "Eiffel Tower" for prefix "maps/place/".
std::string GetPathSegmentAfter(url::Url const & url, std::string_view prefix)
{
  std::string const & path = url.GetPath();
  if (!path.starts_with(prefix))
    return {};
  std::string segment = url::UrlDecode(path.substr(prefix.size(), path.find('/', prefix.size()) - prefix.size()));
  if (HasCoordinates(segment) || segment.starts_with("@"))
    return {};
  return segment;
}

// The text of a Google or Apple Maps link that has no coordinates: a place name, an address or
// a search. The app searches for it in the downloaded maps, so nothing is sent to Google or Apple.
std::string GetMapsLinkQuery(url::Url const & url)
{
  if (IsGoogleMapsUrl(url))
  {
    // A route goes to its destination. api=1 links use query=, older links use q=.
    std::string text = GetTextParam(url, {"destination", "daddr", "query", "q"});
    if (text.empty())
      text = GetPathSegmentAfter(url, "maps/place/");
    if (text.empty())
      text = GetPathSegmentAfter(url, "maps/search/");
    return text;
  }
  if (IsAppleMapsUrl(url))
    return GetTextParam(url, {"destination", "daddr", "query", "q", "address", "name"});
  return {};
}
}  // namespace

LatLonParser::LatLonParser()
  : m_info(nullptr)
  , m_swapLatLon(false)
  , m_regexp(boost::regex(kFloatCoord + ", *" + kFloatCoord))
  , m_latPriority(-1)
  , m_lonPriority(-1)
  , m_hasDestination(false)
{}

void LatLonParser::Reset(url::Url const & url, GeoURLInfo & info)
{
  info.Reset();
  m_info = &info;
  m_swapLatLon = MatchHost(url, "2gis") || MatchHost(url, "yandex");
  m_latPriority = m_lonPriority = -1;
  m_hasDestination = false;
}

bool LatLonParser::IsValid() const
{
  return m_latPriority == m_lonPriority && m_latPriority != -1;
}

void LatLonParser::operator()(std::string name, std::string const & value)
{
  strings::AsciiToLower(name);
  if (name == "z" || name == "zoom")
  {
    double x;
    if (strings::to_double(value, x))
      m_info->SetZoom(x);
    return;
  }

  int const priority = GetCoordinatesPriority(name);
  if (priority == -1 || priority < m_latPriority || priority < m_lonPriority)
    return;

  // The destination wins over the start point, whatever order the link has them in.
  bool const isDestination = (name == "daddr" || name == "destination");
  if (m_hasDestination && priority == m_latPriority && (name == "saddr" || name == "origin"))
    return;

  if (priority != kXYPriority && priority != kLatLonPriority)
  {
    boost::smatch m;
    if (boost::regex_search(value, m, m_regexp) && m.size() == 3)
    {
      double lat, lon;
      VERIFY(strings::to_double(m[1].str(), lat), ());
      VERIFY(strings::to_double(m[2].str(), lon), ());

      if (m_swapLatLon)
        std::swap(lat, lon);

      if (m_info->SetLat(lat) && m_info->SetLon(lon))
      {
        m_latPriority = priority;
        m_lonPriority = priority;
        m_hasDestination = isDestination;
      }
    }

    return;
  }

  double x;
  if (strings::to_double(value, x))
  {
    if (name == "lat" || name == "mlat" || name == "y")
    {
      if (m_info->SetLat(x))
        m_latPriority = priority;
    }
    else
    {
      ASSERT(name == "lon" || name == "mlon" || name == "x", (name));
      if (m_info->SetLon(x))
        m_lonPriority = priority;
    }
  }
}

int LatLonParser::GetCoordinatesPriority(string const & token)
{
  if (token.empty())
    return 0;
  // query= is used by Google Maps api=1 links.
  if (token == "q" || token == "m" || token == "query")
    return 1;
  // origin= and destination= are used by Google Maps api=1 routes.
  if (token == "saddr" || token == "daddr" || token == "origin" || token == "destination")
    return 2;
  if (token == "sll")
    return 3;
  // coordinate= is used by Apple Maps place links.
  if (token == "coordinate" || token.find("point") != string::npos)
    return 4;
  if (token == "ll")
    return kLLPriority;
  if (token == "x" || token == "y")
    return kXYPriority;
  if (token == "lat" || token == "mlat" || token == "lon" || token == "mlon")
    return kLatLonPriority;

  return -1;
}

GeoParser::GeoParser()
  : m_latlonRe(boost::regex(R"(([+-]?\d+(?:\.\d+)?), *([+-]?\d+(?:\.\d+)?)(:?, *([+-]?\d+(?:\.\d+)?))?)"))
  , m_zoomRe(boost::regex(kFloatIntScale))
{}

bool GeoParser::Parse(std::string const & raw, GeoURLInfo & info) const
{
  info.Reset();

  /*
   * References:
   * - https://datatracker.ietf.org/doc/html/rfc5870
   * - https://developer.android.com/guide/components/intents-common#Maps
   * - https://developers.google.com/maps/documentation/urls/android-intents
   */

  /*
   * Check that URI starts with geo:
   */
  if (!raw.starts_with("geo:"))
    return false;

  /*
   * Check for trailing `(label)` which is not RFC3986-compliant (thanks, Google).
   */
  size_t end = string::npos;
  if (raw.size() > 2 && raw.back() == ')' && string::npos != (end = raw.rfind('(')))
  {
    // head (label)
    //      ^end
    info.m_label = url::UrlDecode(raw.substr(end + 1, raw.size() - end - 2));
    // Remove any whitespace between `head` and `(`.
    end--;
    while (end > 0 && (raw[end] == ' ' || raw[end] == '+'))
      end--;
  }

  url::Url url(end == string::npos ? raw : raw.substr(0, end + 1));
  if (!url.IsValid())
    return false;
  ASSERT_EQUAL(url.GetScheme(), "geo", ());

  // Fix non-RFC url/hostname, reported by an Android user, with & instead of ?
  std::string_view constexpr kWrongZoomInHost = "&z=";
  if (std::string::npos != url.GetHost().find(kWrongZoomInHost))
  {
    auto fixedUrl = raw;
    fixedUrl.replace(raw.find(kWrongZoomInHost), 1, 1, std::string::value_type{'?'});
    url = url::Url{fixedUrl};
  }

  /*
   * Parse coordinates before ';' character
   */
  std::string coordinates = url.GetHost().substr(0, url.GetHost().find(';'));
  if (!coordinates.empty())
  {
    boost::smatch m;
    if (!boost::regex_match(coordinates, m, m_latlonRe) || m.size() < 3)
    {
      // no match? try URL decoding before giving up
      coordinates = url::UrlDecode(coordinates);
      if (!boost::regex_match(coordinates, m, m_latlonRe) || m.size() < 3)
      {
        LOG(LWARNING, ("Missing coordinates in", raw));
        return false;
      }
    }

    double lat, lon;
    VERIFY(strings::to_double(m[1].str(), lat), ());
    VERIFY(strings::to_double(m[2].str(), lon), ());
    if (!mercator::ValidLat(lat) || !mercator::ValidLon(lon))
    {
      LOG(LWARNING, ("Invalid lat,lon in", raw));
      return false;
    }
    info.m_lat = lat;
    info.m_lon = lon;
  }

  /*
   * Parse q=
   */
  std::string const * q = url.GetParamValue("q");
  if (q != nullptr && !q->empty())
  {
    // Try to extract lat,lon from q=
    boost::smatch m;
    if (boost::regex_match(*q, m, m_latlonRe) && m.size() != 3)
    {
      double lat, lon;
      VERIFY(strings::to_double(m[1].str(), lat), ());
      VERIFY(strings::to_double(m[2].str(), lon), ());
      if (!mercator::ValidLat(lat) || !mercator::ValidLon(lon))
      {
        LOG(LWARNING, ("Invalid lat,lon after q=", raw));
        info.m_query = *q;
      }
      else
      {
        info.m_lat = lat;
        info.m_lon = lon;
      }
    }
    else
    {
      info.m_query = *q;
    }
    // Ignore special 0,0 lat,lon if q= presents.
    if (!info.m_query.empty() && fabs(info.m_lat) < kEps && fabs(info.m_lon) < kEps)
      info.m_lat = info.m_lon = ms::LatLon::kInvalid;
  }

  if (!info.IsLatLonValid() && info.m_query.empty())
  {
    LOG(LWARNING, ("Missing coordinates and q=", raw));
    return false;
  }

  /*
   * Parse z=
   */
  std::string const * z = url.GetParamValue("z");
  if (z != nullptr)
  {
    boost::smatch m;
    if (boost::regex_match(*z, m, m_zoomRe) && m.size() == 2)
    {
      double zoom;
      VERIFY(strings::to_double(m[0].str(), zoom), ());
      info.SetZoom(zoom);
    }
    else
    {
      LOG(LWARNING, ("Invalid z=", *z));
    }
  }

  return true;
}

DoubleGISParser::DoubleGISParser()
  : m_pathRe(boost::regex("/" + kFloatIntCoord + "," + kFloatIntCoord + "/zoom/" + kFloatIntScale))
  , m_paramRe(boost::regex(kFloatIntCoord + "," + kFloatIntCoord + "/" + kFloatIntScale))
{}

bool DoubleGISParser::Parse(url::Url const & url, GeoURLInfo & info) const
{
  info.Reset();

  // Try m=$lon,$lat/$zoom first
  auto const * value = url.GetParamValue("m");
  if (value && MatchLatLonZoom(*value, m_paramRe, 2, 1, 3, info))
    return true;

  // Parse /$lon,$lat/zoom/$zoom from path next
  return MatchLatLonZoom(url.GetHostAndPath(), m_pathRe, 2, 1, 3, info);
}

OpenStreetMapParser::OpenStreetMapParser() : m_regex(boost::regex(kIntScale + "/" + kFloatCoord + "/" + kFloatCoord)) {}

bool OpenStreetMapParser::Parse(url::Url const & url, GeoURLInfo & info) const
{
  info.Reset();

  auto const * mapV = url.GetParamValue("map");
  return (mapV && MatchLatLonZoom(*mapV, m_regex, 2, 3, 1, info));
}

GoogleMapsParser::GoogleMapsParser()
  : m_dataRe(boost::regex(kGoogleDataRe))
  , m_placeRe(boost::regex(kGooglePlaceRe))
  , m_viewZoomRe(boost::regex(kGoogleViewZoomRe))
{}

bool GoogleMapsParser::Parse(url::Url const & url, GeoURLInfo & info) const
{
  info.Reset();

  // The `data=` blob is a path segment, but a `?` may start before it.
  // Parameters are already decoded, so append them to the host and path tail.
  std::string blob = url.GetHostAndPath();
  url.ForEachParam([&blob](std::string const & key, std::string const & value)
  {
    blob.push_back('&');
    blob.append(key).push_back('=');
    blob.append(value);
  });

  boost::smatch m;
  if (!boost::regex_search(blob, m, m_dataRe) || m.size() != 3)
    return false;

  double lat, lon;
  VERIFY(strings::to_double(m[1].str(), lat), ());
  VERIFY(strings::to_double(m[2].str(), lon), ());
  if (!info.SetLat(lat) || !info.SetLon(lon))
  {
    LOG(LWARNING, ("Bad coordinates in a Google Maps link:", m[0].str(), m[1].str(), m[2].str()));
    return false;
  }

  // The path is not decoded by url::Url, so decode the place name here.
  boost::smatch pm;
  if (boost::regex_search(url.GetHostAndPath(), pm, m_placeRe) && pm.size() == 2)
    info.m_label = url::UrlDecode(pm[1].str());

  // Zoom of the map viewport part, e.g. /@48.85,2.29,17z
  boost::smatch zm;
  if (boost::regex_search(url.GetHostAndPath(), zm, m_viewZoomRe) && zm.size() == 2)
  {
    double zoom;
    if (strings::to_double(zm[1].str(), zoom))
      info.SetZoom(zoom);
  }

  // An explicit z= or zoom= parameter wins over the viewport zoom.
  auto const * z = url.GetParamValue("z");
  if (z == nullptr)
    z = url.GetParamValue("zoom");
  double zoom;
  if (z != nullptr && strings::to_double(*z, zoom))
    info.SetZoom(zoom);

  return true;
}

GeoURLInfo::GeoURLInfo()
{
  Reset();
}

bool GeoURLInfo::IsLatLonValid() const
{
  return m_lat != ms::LatLon::kInvalid && m_lon != ms::LatLon::kInvalid;
}

void GeoURLInfo::Reset()
{
  m_lat = ms::LatLon::kInvalid;
  m_lon = ms::LatLon::kInvalid;
  m_zoom = 0.0;
  m_query = "";
  m_label = "";
}

void GeoURLInfo::SetZoom(double x)
{
  if (x < 1.0)
    LOG(LWARNING, ("Invalid zoom:", x));
  else if (x > kMaxZoom)
    m_zoom = kMaxZoom;
  else
    m_zoom = x;
}

bool GeoURLInfo::SetLat(double x)
{
  if (mercator::ValidLat(x))
  {
    m_lat = x;
    return true;
  }
  return false;
}

bool GeoURLInfo::SetLon(double x)
{
  if (mercator::ValidLon(x))
  {
    m_lon = x;
    return true;
  }
  return false;
}

bool UnifiedParser::Parse(std::string const & raw, GeoURLInfo & res)
{
  if (raw.starts_with("geo:"))
    return m_geoParser.Parse(raw, res);

  url::Url url(raw);
  if (!url.IsValid())
    return false;

  if (url.GetScheme() != "https" && url.GetScheme() != "http")
    return false;

  if (MatchHost(url, "2gis") && m_dgParser.Parse(url, res))
    return true;
  else if (MatchHost(url, "openstreetmap") && m_osmParser.Parse(url, res))
    return true;
  // Fall through.

  // Google Maps place links keep the point in the `data=` blob only.
  if (IsGoogleMapsHost(url) && m_googleParser.Parse(url, res))
    return true;

  m_llParser.Reset(url, res);
  m_llParser({}, url.GetHostAndPath());
  url.ForEachParam(m_llParser);
  if (!m_llParser.IsValid())
  {
    // A Google or Apple Maps link with only a name, an address or a search text.
    std::string query = GetMapsLinkQuery(url);
    if (query.empty())
      return false;
    res.Reset();
    res.m_query = std::move(query);
    return true;
  }

  // A Google Maps search link, e.g. /maps/search/coffee/@48.85,2.29,15z: search near that point.
  if (IsGoogleMapsUrl(url))
    res.m_query = GetPathSegmentAfter(url, "maps/search/");

  // Apple Maps describes the point in the name=, address= or q= parameters.
  if (IsAppleMapsUrl(url) && res.m_label.empty())
    res.m_label = GetTextParam(url, {"name", "address", "q"});

  return true;
}

}  // namespace geo
