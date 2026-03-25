add_subdirectory(Vendor/cpr)

if(WIN32)
    target_compile_definitions(cpr PUBLIC NOMINMAX)
endif()


set_target_properties(cpr PROPERTIES FOLDER "VendorApp")
set_target_properties(curl_uninstall PROPERTIES FOLDER "VendorApp")
set_target_properties(libcurl_object PROPERTIES FOLDER "VendorApp")
set_target_properties(libcurl_static PROPERTIES FOLDER "VendorApp")
set_target_properties(zlib PROPERTIES FOLDER "VendorApp")