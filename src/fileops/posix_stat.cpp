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

#include "posix_stat.hpp"

#include <cstdint>
#include <cstring>
#include <sstream>
#include <davix_context_internal.hpp>

namespace Davix {

static std::string posixStatCanonicalUrl(const Uri & uri) {
    std::string path = uri.getPath();
    if (path.size() > 1 && path[path.size() - 1] == '/')
        path.resize(path.size() - 1);

    std::ostringstream ss;
    ss << uri.getProtocol() << "://" << uri.getHost();
    const int port = uri.getPort();
    if (port > 0)
        ss << ':' << port;
    ss << path;
    const std::string & query = uri.getQuery();
    if (!query.empty())
        ss << '?' << query;
    return ss.str();
}

static uint64_t fnv1a64(const std::string & s) {
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < s.size(); ++i) {
        h ^= static_cast<unsigned char>(s[i]);
        h *= 1099511628211ULL;
    }
    return h;
}

void davixCompletePosixStat(struct stat & st, const StatInfo & info,
                            const Uri & uri, Context & ctx) {
    memset(&st, 0, sizeof(st));
    StatInfo copy = info;
    copy.toPosixStat(st);
    if (st.st_nlink == 0)
        st.st_nlink = S_ISDIR(st.st_mode) ? static_cast<nlink_t>(2)
                                          : static_cast<nlink_t>(1);

    ino_t ino = static_cast<ino_t>(fnv1a64(posixStatCanonicalUrl(uri)));
    st.st_ino = (ino == 0) ? static_cast<ino_t>(1) : ino;
    st.st_dev = ContextExplorer::posixDev(ctx);
}

}
