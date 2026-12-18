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
#include <davix.h>
#include <davix.hpp>

using namespace Davix;

TEST(ErrnoMap, eaccesRoundTrip) {
    DavixError *err = NULL;
    davix_errno_to_davix_error(EACCES, "test", "staging", &err);
    ASSERT_TRUE(err != NULL);
    EXPECT_EQ(StatusCode::PermissionRefused, err->getStatus());
    EXPECT_EQ(EACCES, davix_error_to_errno(reinterpret_cast<davix_error_t>(err)));
    DavixError::clearError(&err);
}

TEST(ErrnoMap, enospcRoundTrip) {
    DavixError *err = NULL;
    davix_errno_to_davix_error(ENOSPC, "test", "staging", &err);
    ASSERT_TRUE(err != NULL);
    EXPECT_EQ(StatusCode::InsufficientStorage, err->getStatus());
    EXPECT_EQ(ENOSPC, davix_error_to_errno(reinterpret_cast<davix_error_t>(err)));
    DavixError::clearError(&err);
}

TEST(ErrnoMap, eaccesException) {
    try {
        errno_to_davix_exception(EACCES, davix_scope_io_buff(),
                                 "Impossible to create staging file");
        FAIL();
    } catch (DavixException & e) {
        EXPECT_EQ(StatusCode::PermissionRefused, e.code());
        DavixError *err = NULL;
        e.toDavixError(&err);
        EXPECT_EQ(EACCES, davix_error_to_errno(reinterpret_cast<davix_error_t>(err)));
        DavixError::clearError(&err);
    }
}
