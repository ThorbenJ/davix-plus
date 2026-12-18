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
#include <string>
#include <davix.hpp>
#include <fileops/davix_reliability_ops.hpp>
#include <fileops/httpiochain.hpp>

using namespace Davix;

namespace {

class ThrowStat : public HttpIOChain {
public:
    ThrowStat(StatusCode::Code c, std::string m, int *n)
        : code(c), msg(std::move(m)), calls(n) {}

    StatInfo & statInfo(IOChainContext &, StatInfo & st_info) {
        ++*calls;
        throw DavixException("test", code, msg);
        return st_info;
    }

    StatusCode::Code code;
    std::string msg;
    int *calls;
};

void runStat(ThrowStat *boom, StatInfo & info) {
    Context ctx;
    Uri uri("http://example.test/missing");
    RequestParams p;
    p.setOperationRetry(3);
    p.setOperationRetryDelay(0);
    IOChainContext ioc(ctx, uri, &p);

    HttpIOChain chain;
    chain.add(new AutoRetryOps())->add(boom);
    chain.statInfo(ioc, info);
}

} // namespace

TEST(AutoRetry, fileNotFoundIsFinal) {
    EXPECT_TRUE(davixStatusIsAutoRetryFinal(StatusCode::FileNotFound));
    int calls = 0;
    StatInfo info;
    try {
        runStat(new ThrowStat(StatusCode::FileNotFound, "File not found", &calls), info);
        FAIL() << "expected FileNotFound";
    } catch (DavixException & e) {
        EXPECT_EQ(StatusCode::FileNotFound, e.code());
        EXPECT_EQ(1, calls);
        const std::string w(e.what());
        EXPECT_EQ(std::string::npos, w.find("after"));
        EXPECT_EQ(std::string::npos, w.find("attempts"));
    }
}

TEST(AutoRetry, authenticationErrorIsFinal) {
    EXPECT_TRUE(davixStatusIsAutoRetryFinal(StatusCode::AuthenticationError));
    int calls = 0;
    StatInfo info;
    try {
        runStat(new ThrowStat(StatusCode::AuthenticationError, "Authentication Error", &calls), info);
        FAIL();
    } catch (DavixException & e) {
        EXPECT_EQ(StatusCode::AuthenticationError, e.code());
        EXPECT_EQ(1, calls);
    }
}

TEST(AutoRetry, isADirectoryIsFinal) {
    int calls = 0;
    StatInfo info;
    try {
        runStat(new ThrowStat(StatusCode::IsADirectory, "is a directory", &calls), info);
        FAIL();
    } catch (DavixException & e) {
        EXPECT_EQ(StatusCode::IsADirectory, e.code());
        EXPECT_EQ(1, calls);
    }
}

TEST(AutoRetry, unknownErrorStillRetries) {
    EXPECT_FALSE(davixStatusIsAutoRetryFinal(StatusCode::UnknownError));
    int calls = 0;
    StatInfo info;
    try {
        runStat(new ThrowStat(StatusCode::UnknownError, "transient", &calls), info);
        FAIL();
    } catch (DavixException & e) {
        EXPECT_EQ(StatusCode::UnknownError, e.code());
        EXPECT_EQ(3, calls);
        const std::string w(e.what());
        EXPECT_NE(std::string::npos, w.find("after"));
        EXPECT_NE(std::string::npos, w.find("attempts"));
    }
}
