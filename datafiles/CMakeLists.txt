file(GLOB datfiles RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.dat)

foreach(i ${datfiles})
    install(FILES ${i} DESTINATION ${RELATIVE_DATADIR}) 
endforeach()

# The word lists (tools/build_wordlists.py) and their dictionaries' licenses
file(GLOB wordfiles RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} words/*.dawg)
install(FILES ${wordfiles} DESTINATION ${RELATIVE_DATADIR}/words)
install(DIRECTORY words/licenses DESTINATION ${RELATIVE_DATADIR}/words)
