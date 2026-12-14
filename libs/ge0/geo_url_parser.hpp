#pragma once

#include <string>

#include <boost/regex.hpp>

namespace url
{
class Url;
}  // namespace url

namespace geo
{

class GeoURLInfo
{
public:
  GeoURLInfo();

  bool IsLatLonValid() const;
  void Reset();

  void SetZoom(double x);
  bool SetLat(double x);
  bool SetLon(double x);

  double m_lat;
  double m_lon;
  double m_zoom;
  std::string m_query;
  std::string m_label;
};

class DoubleGISParser
{
public:
  DoubleGISParser();
  bool Parse(url::Url const & url, GeoURLInfo & info) const;

private:
  boost::regex m_pathRe;
  boost::regex m_paramRe;
};

class OpenStreetMapParser
{
public:
  OpenStreetMapParser();
  bool Parse(url::Url const & url, GeoURLInfo & info) const;

private:
  boost::regex m_regex;
};

// Google Maps place links keep the exact place point in the `data=` blob:
//   /maps/place/Eiffel+Tower/@48.85,2.29,17z/data=...!3d48.8583701!4d2.2944813
class GoogleMapsParser
{
public:
  GoogleMapsParser();
  bool Parse(url::Url const & url, GeoURLInfo & info) const;

private:
  boost::regex m_dataRe;
  boost::regex m_placeRe;
  boost::regex m_viewZoomRe;
};

class LatLonParser
{
public:
  LatLonParser();
  void Reset(url::Url const & url, GeoURLInfo & info);

  bool IsValid() const;
  void operator()(std::string name, std::string const & value);

private:
  // Usually (lat, lon), but some providers use (lon, lat).
  static int constexpr kLLPriority = 5;
  // We do not try to guess the projection and do not interpret (x, y)
  // as Mercator coordinates in URLs. We simply use (y, x) for (lat, lon).
  static int constexpr kXYPriority = 6;
  static int constexpr kLatLonPriority = 7;

  // Priority for accepting coordinates if we have many choices.
  // -1 - not initialized
  //  0 - coordinates in path;
  //  x - priority for query type (greater is better)
  static int GetCoordinatesPriority(std::string const & token);

  GeoURLInfo * m_info;
  bool m_swapLatLon;
  boost::regex m_regexp;
  int m_latPriority;
  int m_lonPriority;
  // A route link has the same priority for its start and its end. Once the end point
  // is set, a start point later in the link must not replace it.
  bool m_hasDestination;
};

class GeoParser
{
public:
  GeoParser();
  bool Parse(std::string const & url, GeoURLInfo & info) const;

private:
  boost::regex m_latlonRe;
  boost::regex m_zoomRe;
};

class UnifiedParser
{
public:
  bool Parse(std::string const & url, GeoURLInfo & info);

private:
  GeoParser m_geoParser;
  DoubleGISParser m_dgParser;
  OpenStreetMapParser m_osmParser;
  GoogleMapsParser m_googleParser;
  LatLonParser m_llParser;
};

}  // namespace geo
