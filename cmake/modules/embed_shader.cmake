file(READ "${DIR}/${SYMBOL}.spv" _hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," _bytes "${_hex}")
file(WRITE "${DIR}/${SYMBOL}.hpp"
    "#pragma once\n\ninline constexpr unsigned char k_${SYMBOL}_spv[] = {${_bytes}};\n")
