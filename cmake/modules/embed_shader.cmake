file(READ "${DIR}/${SYMBOL}.${KIND}" _hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," _bytes "${_hex}")
file(WRITE "${DIR}/${SYMBOL}.hpp"
    "#pragma once\n\ninline constexpr unsigned char k_${SYMBOL}_${KIND}[] = {${_bytes}};\n")
