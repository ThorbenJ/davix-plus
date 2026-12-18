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

#ifndef DAVIX_POSIX_STAT_HPP
#define DAVIX_POSIX_STAT_HPP

#include <sys/stat.h>
#include <davix.hpp>

namespace Davix {

/// Fill a POSIX struct stat from StatInfo plus URL/Context identity.
///
/// toPosixStat copies mode/size/times/uid/gid/nlink. When nlink is 0
/// (WebDAV/Nextcloud omit it), directories get 2 and everything else 1.
/// st_ino is a 64-bit FNV-1a of a canonical URL (trailing slash stripped
/// except path "/"); hash 0 becomes 1. Birthday bound ~2^32 distinct URLs
/// for a 50% collision. st_dev is per-Context and never 0.
void davixCompletePosixStat(struct stat & st, const StatInfo & info,
                            const Uri & uri, Context & ctx);

}

#endif
