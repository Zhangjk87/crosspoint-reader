#include <Epub/CjkBreaks.h>
#include <custom_cjk.h>
#include <custom_tls.h>
#include <gtest/gtest.h>

#include "custom/custom_config.h"
#include "custom/custom_ota.h"
#include "custom/custom_reader.h"
#include "custom/custom_volume.h"

TEST(CustomOta, ReadsBuildNumber) {
  EXPECT_EQ(custom_ota::buildNumber("2.1.0+custom.12"), 12);
  EXPECT_EQ(custom_ota::buildNumber("2.1.0"), 0);
  EXPECT_EQ(custom_ota::buildNumber("2.1.0-dev-custom-x4pro-67cd59b"), 0);
  EXPECT_EQ(custom_ota::buildNumber("2.1.0+custom.x"), 0);
  EXPECT_EQ(custom_ota::buildNumber(nullptr), 0);
}

TEST(CustomOta, OffersOnlyNewerBuilds) {
  EXPECT_TRUE(custom_ota::isNewerBuild("2.1.0+custom.2", "2.1.0+custom.1"));
  EXPECT_TRUE(custom_ota::isNewerBuild("2.1.0+custom.10", "2.1.0+custom.9"));
  EXPECT_TRUE(custom_ota::isNewerBuild("2.1.0+custom.1", "2.1.0-dev-custom-x4pro-67cd59b"));
  EXPECT_FALSE(custom_ota::isNewerBuild("2.1.0+custom.1", "2.1.0+custom.1"));
  EXPECT_FALSE(custom_ota::isNewerBuild("2.1.0+custom.1", "2.1.0+custom.2"));
  EXPECT_FALSE(custom_ota::isNewerBuild("2.1.0", "2.1.0+custom.1"));
}

TEST(CustomVolume, FindsOnlyTheNextVolumeOfTheSameNovel) {
  using custom_volume::isNextVolume;
  EXPECT_TRUE(isNextVolume("Novel_Vol01_Ch001-150.epub", "Novel_Vol02_Ch151-300.epub"));
  EXPECT_TRUE(isNextVolume("小说_Vol09_Ch1201-1350.epub", "小说_Vol10_Ch1351-1370.epub"));
  EXPECT_TRUE(isNextVolume("Novel_Vol01.epub", "Novel_Vol02.epub"));
  EXPECT_FALSE(isNextVolume("Novel_Vol01_Ch001-150.epub", "Novel_Vol03_Ch301-450.epub"));
  EXPECT_FALSE(isNextVolume("Novel_Vol01_Ch001-150.epub", "Other_Vol02_Ch151-300.epub"));
  EXPECT_FALSE(isNextVolume("Novel_Vol02_Ch151-300.epub", "Novel_Vol01_Ch001-150.epub"));
  EXPECT_FALSE(isNextVolume("Novel.epub", "Novel_Vol02.epub"));
}

TEST(CustomConfig, ReadsValidValuesAndKeepsDefaults) {
  const auto config = custom_config::parse("night_start=21\r\nnight_end=6\nnight_warmth=999\nother=1\nbroken");
  EXPECT_EQ(config.nightStart, 21);
  EXPECT_EQ(config.nightEnd, 6);
  EXPECT_EQ(config.nightWarmth, 85);
}

TEST(CustomConfig, NightHoursCrossMidnight) {
  const custom_config::Config config;
  EXPECT_FALSE(custom_config::isNightHour(config, 19));
  EXPECT_TRUE(custom_config::isNightHour(config, 20));
  EXPECT_TRUE(custom_config::isNightHour(config, 0));
  EXPECT_TRUE(custom_config::isNightHour(config, 6));
  EXPECT_FALSE(custom_config::isNightHour(config, 7));
  EXPECT_FALSE(custom_config::isNightHour(custom_config::parse("night_start=8\nnight_end=8"), 8));
}

TEST(CustomCjk, KeepsPunctuationOffTheWrongLineEdge) {
  for (const uint32_t cp : {0x3002, 0xFF0C, 0x201D, 0xFF01, 0xFF1F, 0x3001, 0x300B, 0x2026, 0x00B7, 0xFF05, 0xFF5E}) {
    EXPECT_FALSE(CjkBreaks::boundaryAllowsBreak(0x4E2D, cp)) << std::hex << cp;
  }
  for (const uint32_t cp : {0x201C, 0x300A, 0xFFE5}) {
    EXPECT_FALSE(CjkBreaks::boundaryAllowsBreak(cp, 0x4E2D)) << std::hex << cp;
  }
  EXPECT_TRUE(CjkBreaks::boundaryAllowsBreak(0x4E2D, 0x6587));
}

TEST(CustomTapZone, OnlyTheTopLeftCornerGoesBack) {
  using custom_reader::inNextZone;
  EXPECT_FALSE(inNextZone(10, 10, 480, 800));
  EXPECT_TRUE(inNextZone(10, 160, 480, 800));
  EXPECT_TRUE(inNextZone(96, 10, 480, 800));
  EXPECT_TRUE(inNextZone(240, 400, 480, 800));
}

TEST(CustomVolume, DownloadsOnlyLaterVolumesOfKnownSeries) {
  using custom_volume::isNewVolume;
  const std::vector<std::string> local = {"小说_Vol09_Ch1201-1350.epub", "小说_Vol10_Ch1351-1370.epub", "Other.epub"};
  EXPECT_TRUE(isNewVolume(local, "小说_Vol11_Ch1371-1390.epub"));
  EXPECT_TRUE(isNewVolume(local, "小说_Vol12.epub"));
  EXPECT_FALSE(isNewVolume(local, "小说_Vol10_Ch1351-1370.epub"));
  EXPECT_FALSE(isNewVolume(local, "小说_Vol02_Ch151-300.epub"));
  EXPECT_FALSE(isNewVolume(local, "别的_Vol11.epub"));
  EXPECT_FALSE(isNewVolume(local, "Other.epub"));
}

TEST(CustomVolume, FindsTheRecentSection) {
  EXPECT_TRUE(custom_volume::isRecentSection("Recently Added"));
  EXPECT_TRUE(custom_volume::isRecentSection("最近添加"));
  EXPECT_FALSE(custom_volume::isRecentSection("All Books"));
}

TEST(CustomTls, VerifiesOnlyTheServerAndGitHub) {
  using custom_tls::verifies;
  EXPECT_TRUE(verifies("https://api.github.com/repos"));
  EXPECT_TRUE(verifies("https://github.com"));
  EXPECT_TRUE(verifies("https://box.tail1.ts.net:443/api"));
  EXPECT_FALSE(verifies("http://box.tail1.ts.net/api"));
  EXPECT_FALSE(verifies("https://evilgithub.com/"));
  EXPECT_FALSE(verifies("https://example.org/github.com"));
}

TEST(CustomCjk, SqueezesPairedPunctuation) {
  using custom_cjk::squeeze;
  EXPECT_EQ(squeeze(0x3002, 432, 0x201D, 432), -216);  // 。”
  EXPECT_EQ(squeeze(0x3002, 432, 0x201D, 216), -216);  // 。 before a narrow ”
  EXPECT_EQ(squeeze(0xFF1A, 432, 0x201C, 432), -216);  // ：“
  EXPECT_EQ(squeeze(0x201D, 432, 0xFF0C, 432), -216);  // ”，
  EXPECT_EQ(squeeze(0x201D, 216, 0xFF0C, 432), 0);     // a narrow ” has no blank half
  EXPECT_EQ(squeeze(0x300A, 432, 0x201C, 216), 0);     // 《 before a narrow “
  EXPECT_EQ(squeeze(0xFF1F, 430, 0x201D, 430), -172);  // ？”
  EXPECT_EQ(squeeze(0x3002, 432, 0x4E2D, 432), 0);     // 。中
  EXPECT_EQ(squeeze('.', 100, '"', 100), 0);
}
