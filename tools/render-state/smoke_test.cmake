# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# render-state with a fan on an edge and in a corner, with no --span-start:
# the fan must open away from the edge (audit TH-30: the default 270 drew a
# corner fan as a 20 px sliver). Run by CTest with -DTOOL, -DMENU, -DOUT.
foreach(case "edge;0,300;0" "corner;0,0;90" "edge;300,599;270" "list;300,300;none")  # "none": no span to check (an empty last element is dropped by older CMake, CMP0007)
    list(GET case 0 form)
    list(GET case 1 at)
    list(GET case 2 span)
    execute_process(COMMAND "${TOOL}" "${MENU}" "${OUT}/${form}.png" --size 600x600 --form ${form} --at ${at}
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "render-state --form ${form} --at ${at} failed (${rc}): ${err}")
    endif()
    if(NOT EXISTS "${OUT}/${form}.png")
        message(FATAL_ERROR "render-state --form ${form} wrote no image")
    endif()
    if(NOT span STREQUAL "none" AND NOT err MATCHES "span start ${span}\n")
        message(FATAL_ERROR "render-state --form ${form} --at ${at}: expected span start ${span}, got: ${err}")
    endif()
endforeach()

# --theme draws another theme: Petal's render is not Ember's.
foreach(name ember petal)
    if(name STREQUAL "petal")
        set(args --theme "${PETAL}")
    else()
        set(args)
    endif()
    execute_process(COMMAND "${TOOL}" "${MENU}" "${OUT}/theme-${name}.png" --size 400x400 ${args}
                    RESULT_VARIABLE rc ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "render-state ${args} failed (${rc}): ${err}")
    endif()
    file(MD5 "${OUT}/theme-${name}.png" hash_${name})
endforeach()
if(hash_ember STREQUAL hash_petal)
    message(FATAL_ERROR "render-state --theme ${PETAL} drew Ember")
endif()
