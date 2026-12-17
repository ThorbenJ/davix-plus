#include <davix.hpp>
#include <gtest/gtest.h>

using namespace Davix;

TEST(NextcloudParams, protocolAndDefaults) {
    RequestParams p;
    EXPECT_EQ(RequestProtocol::Auto, p.getProtocol());
    EXPECT_TRUE(p.getNextcloudFilesRoot().empty());
    EXPECT_TRUE(p.getNextcloudUploadsRoot().empty());
    EXPECT_TRUE(p.getNextcloudUserId().empty());
    EXPECT_EQ(100ULL * 1024ULL * 1024ULL, p.getNextcloudChunkThreshold());
    EXPECT_EQ(10ULL * 1024ULL * 1024ULL, p.getNextcloudChunkSize());
    EXPECT_TRUE(p.getNextcloudChunking());
    EXPECT_TRUE(p.getStagingDirectory().empty());

    p.setProtocol(RequestProtocol::Nextcloud);
    p.setNextcloudFilesRoot("http://127.0.0.1/files/alice/");
    p.setNextcloudUploadsRoot("http://127.0.0.1/uploads/alice/");
    p.setNextcloudUserId("alice");
    p.setNextcloudChunkThreshold(50ULL * 1024ULL * 1024ULL);
    p.setNextcloudChunkSize(8ULL * 1024ULL * 1024ULL);
    p.setNextcloudChunking(false);
    p.setStagingDirectory("/var/tmp/davix");

    EXPECT_EQ(RequestProtocol::Nextcloud, p.getProtocol());
    EXPECT_EQ("http://127.0.0.1/files/alice/", p.getNextcloudFilesRoot());
    EXPECT_EQ("http://127.0.0.1/uploads/alice/", p.getNextcloudUploadsRoot());
    EXPECT_EQ("alice", p.getNextcloudUserId());
    EXPECT_EQ(50ULL * 1024ULL * 1024ULL, p.getNextcloudChunkThreshold());
    EXPECT_EQ(8ULL * 1024ULL * 1024ULL, p.getNextcloudChunkSize());
    EXPECT_FALSE(p.getNextcloudChunking());
    EXPECT_EQ("/var/tmp/davix", p.getStagingDirectory());

    RequestParams copy(p);
    EXPECT_EQ(RequestProtocol::Nextcloud, copy.getProtocol());
    EXPECT_EQ("alice", copy.getNextcloudUserId());
    EXPECT_EQ("/var/tmp/davix", copy.getStagingDirectory());
}
