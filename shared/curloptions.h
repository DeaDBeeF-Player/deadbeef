/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

// Options of libcurl which the plugins have in common. Header only, for plugins which are linked to libcurl.

#ifndef curloptions_h
#define curloptions_h

#include <curl/curl.h>
#include <stddef.h>
#include <strings.h>
#include <unistd.h>

// The first of the files (a list which ends with NULL) which can be read. NULL when libcurl has no file of its own, or
// when that one can be read: then there is nothing to change.
static inline const char *
ddb_curl_find_ca_file (const char *builtin, const char *const *files) {
    if (builtin == NULL || access (builtin, R_OK) == 0) {
        return NULL;
    }
    for (; *files; files++) {
        if (access (*files, R_OK) == 0) {
            return *files;
        }
    }
    return NULL;
}

// The file for CURLOPT_CAINFO, or NULL to leave it as it is. The libcurl of the portable package runs on distributions
// which have the certificates in another place than the one which it was built for.
static inline const char *
ddb_curl_ca_file (void) {
#if LIBCURL_VERSION_NUM >= 0x074600
    static const char *const files[] = {
        "/etc/ssl/certs/ca-certificates.crt", // Debian, Ubuntu, Arch, Gentoo, newer Fedora
        "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem", // Red Hat, Fedora
        "/etc/pki/tls/certs/ca-bundle.crt", // older Red Hat
        "/etc/ssl/ca-bundle.pem", // openSUSE
        "/etc/ssl/cert.pem", // Alpine
        NULL,
    };
    const curl_version_info_data *info = curl_version_info (CURLVERSION_NOW);
    if (info->age >= CURLVERSION_SEVENTH) {
        return ddb_curl_find_ca_file (info->cainfo, files);
    }
#endif
    return NULL;
}

// The value for CURLOPT_PROXYTYPE of the setting "network.proxy.type"
static inline long
ddb_curl_proxy_type (const char *type) {
    if (!strcasecmp (type, "HTTP_1_0")) {
        return CURLPROXY_HTTP_1_0;
    }
    if (!strcasecmp (type, "SOCKS4")) {
        return CURLPROXY_SOCKS4;
    }
    if (!strcasecmp (type, "SOCKS4A")) {
        return CURLPROXY_SOCKS4A;
    }
    if (!strcasecmp (type, "SOCKS5_HOSTNAME")) {
        return CURLPROXY_SOCKS5_HOSTNAME;
    }
    if (!strcasecmp (type, "SOCKS5")) {
        return CURLPROXY_SOCKS5;
    }
    return CURLPROXY_HTTP;
}

#endif /* curloptions_h */
