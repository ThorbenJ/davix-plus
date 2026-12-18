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
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <davix.h>
#include <davix.hpp>
#include <fileops/httpiochain.hpp>
#include <fileops/iobuffmap.hpp>

using namespace Davix;

namespace {

class Stat404 : public HttpIOChain {
public:
    StatInfo & statInfo(IOChainContext &, StatInfo & st_info) {
        throw DavixException("test", StatusCode::FileNotFound, "File not found");
        return st_info;
    }
};

struct StageDir {
    char path[64];
    StageDir() {
        std::snprintf(path, sizeof(path), "/tmp/davix-stage-XXXXXX");
        if (mkdtemp(path) == NULL)
            path[0] = '\0';
    }
    ~StageDir() {
        if (path[0] == '\0')
            return;
        chmod(path, 0700);
        rmdir(path);
    }
};

} // namespace

TEST(IoBuffMapStage, mkstempEaccesIsPermissionRefused) {
    if (geteuid() == 0)
        GTEST_SKIP() << "root bypasses directory mode bits";

    StageDir dir;
    ASSERT_NE(dir.path[0], '\0');
    ASSERT_EQ(0, chmod(dir.path, 0500));

    Stat404 head;
    HttpIOBuffer *buf = new HttpIOBuffer();
    head.add(buf);

    Context ctx;
    Uri uri("http://example.test/newfile");
    RequestParams p;
    p.setStagingDirectory(dir.path);
    IOChainContext ioc(ctx, uri, &p);

    try {
        buf->open(ioc, O_CREAT | O_WRONLY | O_TRUNC);
        FAIL() << "expected staging EACCES";
    } catch (DavixException & e) {
        EXPECT_EQ(StatusCode::PermissionRefused, e.code());
        DavixError *err = NULL;
        e.toDavixError(&err);
        EXPECT_EQ(EACCES, davix_error_to_errno(reinterpret_cast<davix_error_t>(err)));
        DavixError::clearError(&err);
    }
}
