# NB: Upstream's own users of zlib go through the libcompress_rust crate. The fork keeps this library for the raw
#     deflate data and the CRC-32 of the zip archives that packed extensions come in (LibWebView/ExtensionPackage.cpp).
set(SOURCES
    Deflate.cpp
)

ladybird_lib(LibCompress compress)
target_link_libraries(LibCompress PRIVATE ZLIB::ZLIB)
