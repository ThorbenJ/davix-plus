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

#ifndef DAVIX_NEXTCLOUD_UTILS_HPP
#define DAVIX_NEXTCLOUD_UTILS_HPP

#include <string>
#include <ctime>
#include <davix_internal.hpp>

namespace Davix {

const dav_size_t NEXTCLOUD_MIN_CHUNK_SIZE = 5ULL * 1024ULL * 1024ULL;

std::string nextcloudJoinUrl(const std::string & base, const std::string & part);

/// 1-based chunk name, 5-digit zero padded so lexical order matches numeric order
std::string nextcloudChunkName(size_t index);

std::string nextcloudMakeUploadId();

std::string nextcloudMtimeString(time_t mtime);

bool nextcloudXmlIndicatesNextcloud(const std::string & xml);

bool nextcloudHeadersIndicateNextcloud(const HeaderVec & headers);

std::string nextcloudHostKey(const Uri & uri);

/// cache a positive Nextcloud Auto-detect from a response body and/or headers
void nextcloudConsiderResponse(Context & ctx, const Uri & uri, const std::string & body, HttpRequest * req);

/// POSIX stat uses WebDAV PROPFIND (collections as S_ISDIR) for Webdav,
/// Nextcloud, and Auto after a Context cache hit. Mutates params for
/// URL-scheme Auto rewrite (dav://, s3://, …).
bool davixStatUsesWebdavMapper(Context & ctx, const Uri & uri, RequestParams & params);

}

#endif
