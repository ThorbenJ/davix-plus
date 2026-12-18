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
#include <sys/stat.h>
#include <davix.hpp>
#include <fileops/posix_stat.hpp>

using namespace Davix;

static StatInfo dirInfo() {
    StatInfo info;
    info.mode = 0777 | S_IFDIR;
    info.size = 1234;
    info.mtime = 1734523200;
    info.nlink = 0;
    return info;
}

static StatInfo fileInfo() {
    StatInfo info;
    info.mode = 0755 | S_IFREG;
    info.size = 197;
    info.mtime = 1734523200;
    info.nlink = 0;
    return info;
}

TEST(PosixStat, collectionGetsNlinkTwoAndIdentity) {
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/");
    struct stat st;
    davixCompletePosixStat(st, dirInfo(), uri, ctx);
    EXPECT_TRUE(S_ISDIR(st.st_mode));
    EXPECT_FALSE(S_ISREG(st.st_mode));
    EXPECT_EQ(static_cast<nlink_t>(2), st.st_nlink);
    EXPECT_NE(static_cast<ino_t>(0), st.st_ino);
    EXPECT_NE(static_cast<dev_t>(0), st.st_dev);
    EXPECT_EQ(static_cast<off_t>(1234), st.st_size);
}

TEST(PosixStat, headShapedFileGetsNlinkOneAndIdentity) {
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/Readme.md");
    struct stat st;
    davixCompletePosixStat(st, fileInfo(), uri, ctx);
    EXPECT_TRUE(S_ISREG(st.st_mode));
    EXPECT_FALSE(S_ISDIR(st.st_mode));
    EXPECT_EQ(static_cast<nlink_t>(1), st.st_nlink);
    EXPECT_NE(static_cast<ino_t>(0), st.st_ino);
    EXPECT_NE(static_cast<dev_t>(0), st.st_dev);
}

TEST(PosixStat, sameUrlStableInoDev) {
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/Readme.md");
    struct stat a, b;
    davixCompletePosixStat(a, fileInfo(), uri, ctx);
    davixCompletePosixStat(b, fileInfo(), uri, ctx);
    EXPECT_EQ(a.st_ino, b.st_ino);
    EXPECT_EQ(a.st_dev, b.st_dev);
}

TEST(PosixStat, distinctUrlsDistinctIno) {
    Context ctx;
    Uri dir("http://127.0.0.1/remote.php/dav/files/u/");
    Uri file("http://127.0.0.1/remote.php/dav/files/u/Readme.md");
    struct stat a, b;
    davixCompletePosixStat(a, dirInfo(), dir, ctx);
    davixCompletePosixStat(b, fileInfo(), file, ctx);
    EXPECT_NE(a.st_ino, b.st_ino);
}

TEST(PosixStat, trailingSlashSameIno) {
    Context ctx;
    Uri with("http://127.0.0.1/remote.php/dav/files/u/");
    Uri without("http://127.0.0.1/remote.php/dav/files/u");
    struct stat a, b;
    davixCompletePosixStat(a, dirInfo(), with, ctx);
    davixCompletePosixStat(b, dirInfo(), without, ctx);
    EXPECT_EQ(a.st_ino, b.st_ino);
}

TEST(PosixStat, keepsServerNlink) {
    Context ctx;
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/");
    StatInfo info = dirInfo();
    info.nlink = 5;
    struct stat st;
    davixCompletePosixStat(st, info, uri, ctx);
    EXPECT_EQ(static_cast<nlink_t>(5), st.st_nlink);
}

TEST(PosixStat, twoContextsSameInoDifferentDev) {
    Context a, b;
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/Readme.md");
    struct stat sa, sb;
    davixCompletePosixStat(sa, fileInfo(), uri, a);
    davixCompletePosixStat(sb, fileInfo(), uri, b);
    EXPECT_EQ(sa.st_ino, sb.st_ino);
    EXPECT_NE(sa.st_dev, sb.st_dev);
}

TEST(PosixStat, copiedContextKeepsDev) {
    Context a;
    Context b(a);
    Uri uri("http://127.0.0.1/remote.php/dav/files/u/Readme.md");
    struct stat sa, sb;
    davixCompletePosixStat(sa, fileInfo(), uri, a);
    davixCompletePosixStat(sb, fileInfo(), uri, b);
    EXPECT_EQ(sa.st_dev, sb.st_dev);
    EXPECT_EQ(sa.st_ino, sb.st_ino);
}
