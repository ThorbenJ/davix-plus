/*
 * This File is part of Davix+, a fork of CERN Davix
 * Copyright (C) Thorben Jändling 2026
 * Derived from CERN Davix (LGPL-2.1-or-later)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#include <gtest/gtest.h>
#include <cstring>
#include <sys/stat.h>
#include <davix.hpp>
#include <davix_context_internal.hpp>
#include <fileops/nextcloud_utils.hpp>
#include <fileops/posix_stat.hpp>
#include <xml/davpropxmlparser.hpp>

using namespace Davix;

// Nextcloud 35 Depth-0 PROPFIND of a files-root collection (namespaces + <d:collection/>).
static const char kNcCollectionXml[] =
    "<?xml version=\"1.0\"?>"
    "<d:multistatus xmlns:d=\"DAV:\" xmlns:s=\"http://sabredav.org/ns\""
    " xmlns:oc=\"http://owncloud.org/ns\" xmlns:nc=\"http://nextcloud.org/ns\">"
    "<d:response>"
    "<d:href>/remote.php/dav/files/localadmin/</d:href>"
    "<d:propstat>"
    "<d:prop>"
    "<d:getlastmodified>Wed, 18 Dec 2024 12:00:00 GMT</d:getlastmodified>"
    "<d:getetag>&quot;abc&quot;</d:getetag>"
    "<d:resourcetype><d:collection/></d:resourcetype>"
    "<d:quota-used-bytes>1234</d:quota-used-bytes>"
    "<d:quota-available-bytes>-3</d:quota-available-bytes>"
    "<d:getcontentlength/>"
    "<oc:fileid>1</oc:fileid>"
    "<nc:is-encrypted>0</nc:is-encrypted>"
    "</d:prop>"
    "<d:status>HTTP/1.1 200 OK</d:status>"
    "</d:propstat>"
    "</d:response>"
    "</d:multistatus>";

// Nextcloud 35 Depth-0 PROPFIND of a file (empty resourcetype, getcontentlength).
static const char kNcFileXml[] =
    "<?xml version=\"1.0\"?>"
    "<d:multistatus xmlns:d=\"DAV:\" xmlns:s=\"http://sabredav.org/ns\""
    " xmlns:oc=\"http://owncloud.org/ns\" xmlns:nc=\"http://nextcloud.org/ns\">"
    "<d:response>"
    "<d:href>/remote.php/dav/files/localadmin/notes.txt</d:href>"
    "<d:propstat>"
    "<d:prop>"
    "<d:getlastmodified>Wed, 18 Dec 2024 12:00:00 GMT</d:getlastmodified>"
    "<d:getcontentlength>65536</d:getcontentlength>"
    "<d:resourcetype/>"
    "<oc:fileid>42</oc:fileid>"
    "</d:prop>"
    "<d:status>HTTP/1.1 200 OK</d:status>"
    "</d:propstat>"
    "</d:response>"
    "</d:multistatus>";

static FileProperties parseOne(const char *xml) {
    DavPropXMLParser parser;
    EXPECT_EQ(0, parser.parseChunk(xml, strlen(xml)));
    EXPECT_EQ(0, parser.parseChunk(NULL, 0));
    EXPECT_EQ(1u, parser.getProperties().size());
    return parser.getProperties().front();
}

TEST(NextcloudStat, collectionPropfindIsDir) {
    FileProperties f = parseOne(kNcCollectionXml);
    EXPECT_TRUE(S_ISDIR(f.info.mode));
    EXPECT_FALSE(S_ISREG(f.info.mode));
    EXPECT_EQ(1234, f.info.size);
    EXPECT_EQ(1734523200, f.info.mtime);
    EXPECT_STREQ("localadmin", f.filename.c_str());
}

TEST(NextcloudStat, filePropfindIsReg) {
    FileProperties f = parseOne(kNcFileXml);
    EXPECT_TRUE(S_ISREG(f.info.mode));
    EXPECT_FALSE(S_ISDIR(f.info.mode));
    EXPECT_EQ(65536, f.info.size);
    EXPECT_EQ(1734523200, f.info.mtime);
    EXPECT_STREQ("notes.txt", f.filename.c_str());
}

TEST(NextcloudStat, mapperNextcloudUsesWebdav) {
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/");
    RequestParams p;
    p.setProtocol(RequestProtocol::Nextcloud);
    EXPECT_TRUE(davixStatUsesWebdavMapper(ctx, uri, p));
}

TEST(NextcloudStat, mapperWebdavUsesWebdav) {
    Context ctx;
    Uri uri("http://127.0.0.1/files/u/");
    RequestParams p;
    p.setProtocol(RequestProtocol::Webdav);
    EXPECT_TRUE(davixStatUsesWebdavMapper(ctx, uri, p));
}

TEST(NextcloudStat, mapperHttpStaysHead) {
    Context ctx;
    Uri uri("http://127.0.0.1/files/u/");
    RequestParams p;
    p.setProtocol(RequestProtocol::Http);
    EXPECT_FALSE(davixStatUsesWebdavMapper(ctx, uri, p));
}

TEST(NextcloudStat, mapperAutoNoCacheStaysHead) {
    Context ctx;
    Uri uri("http://127.0.0.1/files/u/");
    RequestParams p;
    EXPECT_EQ(RequestProtocol::Auto, p.getProtocol());
    EXPECT_FALSE(davixStatUsesWebdavMapper(ctx, uri, p));
}

TEST(NextcloudStat, mapperAutoCachedNextcloudUsesWebdav) {
    Context ctx;
    Uri uri("http://127.0.0.1/files/u/");
    ContextExplorer::cacheNextcloudHost(ctx, nextcloudHostKey(uri), true);
    RequestParams p;
    EXPECT_TRUE(davixStatUsesWebdavMapper(ctx, uri, p));
}

TEST(NextcloudStat, collectionPropfindCompletesPosixStat) {
    FileProperties f = parseOne(kNcCollectionXml);
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/localadmin/");
    struct stat st;
    davixCompletePosixStat(st, f.info, uri, ctx);
    EXPECT_TRUE(S_ISDIR(st.st_mode));
    EXPECT_GE(st.st_nlink, static_cast<nlink_t>(1));
    EXPECT_NE(static_cast<ino_t>(0), st.st_ino);
    EXPECT_NE(static_cast<dev_t>(0), st.st_dev);
}

TEST(NextcloudStat, filePropfindCompletesPosixStat) {
    FileProperties f = parseOne(kNcFileXml);
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/localadmin/notes.txt");
    struct stat st;
    davixCompletePosixStat(st, f.info, uri, ctx);
    EXPECT_TRUE(S_ISREG(st.st_mode));
    EXPECT_GE(st.st_nlink, static_cast<nlink_t>(1));
    EXPECT_NE(static_cast<ino_t>(0), st.st_ino);
    EXPECT_NE(static_cast<dev_t>(0), st.st_dev);
}
