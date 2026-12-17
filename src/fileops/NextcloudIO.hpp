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

#ifndef NEXTCLOUD_IO_HPP
#define NEXTCLOUD_IO_HPP

#include <fileops/httpiochain.hpp>

namespace Davix {

class NextcloudIO : public HttpIOChain {
public:
    NextcloudIO();
    ~NextcloudIO();

    virtual dav_ssize_t writeFromProvider(IOChainContext & iocontext, ContentProvider &provider);

private:
    dav_ssize_t writeSinglePut(IOChainContext & iocontext, ContentProvider &provider);
    dav_ssize_t writeChunked(IOChainContext & iocontext, ContentProvider &provider);
    void abortUpload(IOChainContext & iocontext, const std::string & collection_url);
};

}

#endif
