GtaNativeSub updater VERSION
===========================

Double-click Update.bat (or the file whose name is the Chinese word for "update").
It asks GitHub for the latest GtaNativeSub release, shows the version that is
installed on this PC, downloads the release ZIP (about 240 MB), verifies its
SHA-256 against the digest GitHub publishes and then starts the setup wizard of
the new package (verified backup first; your config.ini settings are kept).

If GitHub is blocked on your network, use a proxy:

    Update.bat -Proxy http://127.0.0.1:7890

(replace 127.0.0.1:7890 with the address of your proxy software). When -Proxy
is not given, the HTTPS_PROXY / HTTP_PROXY / ALL_PROXY environment variables and
the Windows system proxy are used automatically.

Other switches:
    -Check          only show the latest version and whether an update exists
    -DownloadOnly   download and verify now, install later with -Apply
    -Apply          install a package that was downloaded earlier
    -All            update every installed copy
    -Language zh-Hans | en | ja | ko | ru | es | pt-BR | fr | de | it | pl | zh-Hant
