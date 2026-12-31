function(replace_once file before after)
    file(READ "${file}" _text)
    string(FIND "${_text}" "${after}" _done)
    if(NOT _done EQUAL -1)
        return()
    endif()
    string(FIND "${_text}" "${before}" _at)
    if(_at EQUAL -1)
        message(FATAL_ERROR "creact changed: ${file} no longer has the code this patch replaces")
    endif()
    string(REPLACE "${before}" "${after}" _text "${_text}")
    file(WRITE "${file}" "${_text}")
endfunction()

# Lets clicks between the panels through to the 3D view.
replace_once(runtime/src/host/host_tree.cpp
    "root_->type = PrimitiveType::Box;"
    "root_->type = PrimitiveType::Box;\n        root_->pointerEventsNone = true;")
# A click outside the interface takes the focus off a text field.
replace_once(runtime/src/input/router/pointer_press.cpp
    "        if (!ctx_.alive(hit)) return;\n\n        if (active_ != hit)"
    "        if (!hit) focus_.set(nullptr, text_edit::FocusCause::Pointer);\n        if (!ctx_.alive(hit)) return;\n\n        if (active_ != hit)")
replace_once(runtime/src/render/backend/text/bitmap_only_font.h
    "#include <stb_truetype.h>"
    "#include <cstddef>\n\n#include <stb_truetype.h>")
replace_once(runtime/src/render/backend/text/glyph_raster.h
    "#include <stb_truetype.h>"
    "#include <cstddef>\n\n#include <stb_truetype.h>")
