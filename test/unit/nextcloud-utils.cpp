#include <fileops/nextcloud_utils.hpp>
#include <davix.hpp>
#include <gtest/gtest.h>

using namespace Davix;

TEST(NextcloudUtils, joinUrl) {
    EXPECT_EQ("http://h/a/b", nextcloudJoinUrl("http://h/a", "b"));
    EXPECT_EQ("http://h/a/b", nextcloudJoinUrl("http://h/a/", "b"));
    EXPECT_EQ("http://h/a/b", nextcloudJoinUrl("http://h/a/", "/b"));
    EXPECT_EQ("http://h/a/b", nextcloudJoinUrl("http://h/a", "/b"));
    EXPECT_EQ("b", nextcloudJoinUrl("", "b"));
    EXPECT_EQ("http://h/a", nextcloudJoinUrl("http://h/a", ""));
}

TEST(NextcloudUtils, chunkNames) {
    EXPECT_EQ("00001", nextcloudChunkName(1));
    EXPECT_EQ("00010", nextcloudChunkName(10));
    EXPECT_EQ("10000", nextcloudChunkName(10000));
    EXPECT_TRUE(nextcloudChunkName(1) < nextcloudChunkName(2));
    EXPECT_TRUE(nextcloudChunkName(9) < nextcloudChunkName(10));
}

TEST(NextcloudUtils, xmlDetect) {
    EXPECT_TRUE(nextcloudXmlIndicatesNextcloud(
        "<d:multistatus xmlns:d=\"DAV:\" xmlns:oc=\"http://owncloud.org/ns\"/>"));
    EXPECT_TRUE(nextcloudXmlIndicatesNextcloud(
        "<d:prop xmlns:nc=\"http://nextcloud.org/ns\"><nc:is-encrypted>0</nc:is-encrypted></d:prop>"));
    EXPECT_FALSE(nextcloudXmlIndicatesNextcloud("<d:multistatus xmlns:d=\"DAV:\"/>"));
    EXPECT_FALSE(nextcloudXmlIndicatesNextcloud("https://example/remote.php/dav/files/alice/x"));
}

TEST(NextcloudUtils, hostKey) {
    Uri u("https://nextcloud.example:8443/remote.php/dav/files/alice/x");
    EXPECT_EQ("nextcloud.example:8443", nextcloudHostKey(u));
    Uri v("http://127.0.0.1/foo");
    EXPECT_EQ("127.0.0.1", nextcloudHostKey(v));
}

TEST(NextcloudUtils, headerDetect) {
    HeaderVec ok;
    ok.push_back(HeaderLine("X-OC-Mtime", "accepted"));
    EXPECT_TRUE(nextcloudHeadersIndicateNextcloud(ok));

    HeaderVec fileid;
    fileid.push_back(HeaderLine("OC-FileId", "123:abc"));
    EXPECT_TRUE(nextcloudHeadersIndicateNextcloud(fileid));

    HeaderVec none;
    none.push_back(HeaderLine("Server", "nginx"));
    EXPECT_FALSE(nextcloudHeadersIndicateNextcloud(none));
}
