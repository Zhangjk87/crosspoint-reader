#include <gtest/gtest.h>

#include "custom/custom_ota.h"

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
