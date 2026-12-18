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
 *
*/

#include "nextcloud_utils.hpp"

#include <davix_context_internal.hpp>
#include <neon/neonrequest.hpp>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <random>
#include <sstream>

namespace Davix {

std::string nextcloudJoinUrl(const std::string & base, const std::string & part) {
    if (base.empty())
        return part;
    if (part.empty())
        return base;
    const bool base_slash = (base[base.size() - 1] == '/');
    const bool part_slash = (part[0] == '/');
    if (base_slash && part_slash)
        return base + part.substr(1);
    if (!base_slash && !part_slash)
        return base + "/" + part;
    return base + part;
}

std::string nextcloudChunkName(size_t index) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%05zu", index);
    return buf;
}

std::string nextcloudMakeUploadId() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<uint64_t> dist;
    const uint64_t a = dist(gen);
    const uint64_t b = static_cast<uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::ostringstream ss;
    ss << std::hex << a << "-" << b;
    return ss.str();
}

std::string nextcloudMtimeString(time_t mtime) {
    std::ostringstream ss;
    ss << static_cast<long long>(mtime);
    return ss.str();
}

static std::string toLowerCopy(std::string s) {
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(::tolower(static_cast<unsigned char>(s[i])));
    return s;
}

bool nextcloudXmlIndicatesNextcloud(const std::string & xml) {
    return xml.find("owncloud.org/ns") != std::string::npos
        || xml.find("nextcloud.org/ns") != std::string::npos;
}

bool nextcloudHeadersIndicateNextcloud(const HeaderVec & headers) {
    for (HeaderVec::const_iterator it = headers.begin(); it != headers.end(); ++it) {
        const std::string name = toLowerCopy(it->first);
        const std::string value = toLowerCopy(it->second);
        if (name == "x-oc-mtime" && value.find("accepted") != std::string::npos)
            return true;
        if (name == "oc-fileid" || name == "oc-etag" || name == "x-oc-mtime")
            return true;
    }
    return false;
}

std::string nextcloudHostKey(const Uri & uri) {
    std::ostringstream ss;
    ss << uri.getHost();
    const int port = uri.getPort();
    if (port > 0)
        ss << ":" << port;
    return ss.str();
}

void nextcloudConsiderResponse(Context & ctx, const Uri & uri, const std::string & body, HttpRequest * req) {
    bool hit = nextcloudXmlIndicatesNextcloud(body);
    if (!hit && req != NULL) {
        HeaderVec headers;
        req->getAnswerHeaders(headers);
        hit = nextcloudHeadersIndicateNextcloud(headers);
    }
    if (hit)
        ContextExplorer::cacheNextcloudHost(ctx, nextcloudHostKey(uri), true);
}

bool davixStatUsesWebdavMapper(Context & ctx, const Uri & uri, RequestParams & params) {
    configureRequestParamsProto(uri, params);
    switch (params.getProtocol()) {
        case RequestProtocol::Webdav:
        case RequestProtocol::Nextcloud:
            return true;
        case RequestProtocol::Auto:
            return ContextExplorer::lookupNextcloudHost(ctx, nextcloudHostKey(uri)) == 1;
        default:
            return false;
    }
}

}
