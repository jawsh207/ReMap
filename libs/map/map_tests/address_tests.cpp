#include "testing/testing.hpp"

#include "map/api_mark_point.hpp"
#include "map/bookmark_manager.hpp"
#include "map/framework.hpp"
#include "map/place_page_info.hpp"

#include "search/reverse_geocoder.hpp"

#include "drape_frontend/visual_params.hpp"

#include "indexer/classificator_loader.hpp"
#include "indexer/data_source.hpp"
#include "indexer/feature_utils.hpp"
#include "indexer/mwm_set.hpp"
#include "indexer/search_string_utils.hpp"

#include "platform/local_country_file.hpp"
#include "platform/preferred_languages.hpp"

#include "i18n/localisation.hpp"
#include "i18n/localisation_translation.hpp"
#include "i18n/string_utf8_multilang.hpp"

#include <memory>
#include <string>

namespace address_tests
{
using namespace search;
using namespace platform;

void TestAddress(ReverseGeocoder & coder, ms::LatLon const & ll, std::string_view street,
                 std::string const & houseNumber)
{
  ReverseGeocoder::Address addr;
  coder.GetNearbyAddress(mercator::FromLatLon(ll), addr);

  std::string const expectedKey = strings::ToUtf8(GetStreetNameAsKey(street, false /* ignoreStreetSynonyms */));
  std::string const resultKey =
      strings::ToUtf8(GetStreetNameAsKey(addr.m_street.m_name, false /* ignoreStreetSynonyms */));

  TEST_EQUAL(resultKey, expectedKey, (addr));
  TEST_EQUAL(houseNumber, addr.GetHouseNumber(), (addr));
}

void TestAddress(ReverseGeocoder & coder, std::shared_ptr<MwmInfo> mwmInfo, ms::LatLon const & ll,
                 StringUtf8Multilang const & streetNames, std::string const & houseNumber)
{
  std::optional<std::string> const streetName = localisation::TranslatedFeatureName(streetNames, mwmInfo->GetRegionData().GetLanguages()).m_primary;
  if (streetName.has_value())
    TestAddress(coder, ll, streetName.value(), houseNumber);
}

UNIT_TEST(ReverseGeocoder_Smoke)
{
  classificator::Load();

  LocalCountryFile file = LocalCountryFile::MakeForTesting("minsk-pass");

  FrozenDataSource dataSource;
  auto const regResult = dataSource.RegisterMap(file);
  TEST_EQUAL(regResult.second, MwmSet::RegResult::Success, ());

  auto mwmInfo = regResult.first.GetInfo();

  TEST(mwmInfo != nullptr, ());

  ReverseGeocoder coder(dataSource);

  auto const currentLocale = localisation::GetMapLanguageCode();

  {
    StringUtf8Multilang streetNames;
    streetNames.AddString("default", "улица Мясникова");
    streetNames.AddString("int_name", "vulica Miasnikova");
    streetNames.AddString("be", "вуліца Мяснікова");
    streetNames.AddString("ru", "улица Мясникова");
    TestAddress(coder, mwmInfo, {53.89815, 27.54265}, streetNames, "32");
  }
  {
    StringUtf8Multilang streetNames;
    streetNames.AddString("default", "улица Немига");
    streetNames.AddString("int_name", "vulica Niamiha");
    streetNames.AddString("be", "вуліца Няміга");
    streetNames.AddString("ru", "улица Немига");
    TestAddress(coder, mwmInfo, {53.8997617, 27.5429365}, streetNames, "40");
  }
  {
    StringUtf8Multilang streetNames;
    streetNames.AddString("default", "Советская улица");
    streetNames.AddString("int_name", "Savieckaja vulica");
    streetNames.AddString("be", "Савецкая вуліца");
    streetNames.AddString("ru", "Советская улица");
    TestAddress(coder, mwmInfo, {53.89666, 27.54904}, streetNames, "19");
  }
  {
    StringUtf8Multilang streetNames;
    streetNames.AddString("default", "проспект Независимости");
    streetNames.AddString("int_name", "praspiekt Niezaliežnasci");
    streetNames.AddString("be", "праспект Незалежнасці");
    streetNames.AddString("ru", "проспект Независимости");
    TestAddress(coder, mwmInfo, {53.89724, 27.54983}, streetNames, "11");
  }
  {
    StringUtf8Multilang streetNames;
    streetNames.AddString("int_name", "vulica Karla Marksa");
    streetNames.AddString("default", "улица Карла Маркса");
    streetNames.AddString("be", "вуліца Карла Маркса");
    streetNames.AddString("ru", "улица Карла Маркса");
    TestAddress(coder, mwmInfo, {53.89745, 27.55835}, streetNames, "18А");
  }
}

/// Build the place card of a link that carries only coordinates and no name.
place_page::Info const & BuildApiMarkPlacePage(Framework & fm, ms::LatLon const & ll)
{
  auto editSession = fm.GetBookmarkManager().GetEditSession();
  auto * mark = editSession.CreateUserMark<ApiMarkPoint>(mercator::FromLatLon(ll));
  mark->SetName({});

  place_page::BuildInfo buildInfo;
  buildInfo.m_mercator = mercator::FromLatLon(ll);
  buildInfo.m_userMarkId = mark->GetId();
  fm.BuildAndSetPlacePageInfo(buildInfo);
  return fm.GetCurrentPlacePageInfo();
}

UNIT_TEST(ApiMarkAddress_StreetAddressThenTown)
{
  classificator::Load();

  FrameworkParams const params(false /* m_enableDiffs */);
  Framework fm(params);
  df::VisualParams::Init(1.0, 1024);

  // A point next to a building gets the street address of that building.
  {
    TEST_EQUAL(fm.RegisterMap(LocalCountryFile::MakeForTesting("minsk-pass")).second,
               MwmSet::RegResult::Success, ());

    ms::LatLon const pt(53.89815, 27.54265);
    std::string const address = BuildApiMarkPlacePage(fm, pt).GetAddress();
    TEST(!address.empty(), ("A point near a building must show a street address"));
    TEST(address.find("32") != std::string::npos, ("Expected house number 32", address));
  }

  // A point with no address nearby falls back to the town and region.
  {
    // The Framework has already loaded World.mwm from the data folder. Registering it
    // again fails with VersionTooOld, so the test uses the map that is there.
    ms::LatLon const pt(48.856517, 2.3521);  // Paris. The World map keeps no house numbers.
    std::string const expected = fm.GetBookmarkManager().GetLocalizedRegionAddress(mercator::FromLatLon(pt));
    TEST(!expected.empty(), ("The map data must name the town of this point"));

    std::string const address = BuildApiMarkPlacePage(fm, pt).GetAddress();
    TEST_EQUAL(address, expected, ("The card must fall back to the town and region"));
  }
}
}  // namespace address_tests
