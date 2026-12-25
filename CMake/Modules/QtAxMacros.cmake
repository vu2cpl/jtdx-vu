#
# Macros for processing ActiveX and COM controls with ActiveQt
#

if (WIN32)
  include (CMakeParseArguments)

  find_program (DUMPCPP_Executable NAMES dumpcpp.exe dumpcpp-qt6.exe dumpcpp6.exe dumpcpp-qt5.exe dumpcpp)  # JTDX-VU: MSYS2 adds a -qt5 / -qt6 suffix

  # wrap_ax_server (outfiles inputfile ...)

  function (WRAP_AX_SERVER outfiles)
    set (options)
    set (oneValueArgs)
    set (multiValueArgs OPTIONS)
    
    cmake_parse_arguments (_WRAP_AX_SERVER "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
    
    set (ax_server_files ${_WRAP_AX_SERVER_UNPARSED_ARGUMENTS})
    set (ax_server_options ${_WRAP_AX_SERVER_OPTIONS})

    foreach (it ${ax_server_files})
      get_filename_component (outfile ${it} NAME_WE)
      get_filename_component (infile ${it} ABSOLUTE)
      set (outfile ${CMAKE_CURRENT_BINARY_DIR}/${outfile})
      # JTDX-VU: Qt 6 dumpcpp runs "moc.exe" from PATH, and Qt 6 keeps moc
      # out of the bin dir (MSYS2: share/qt6/bin), so put moc's dir on PATH
      set (_dumpcpp_env)
      if (TARGET Qt6::moc)
        set (_dumpcpp_env ${CMAKE_COMMAND} -E env
          --modify "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::moc>" --)
      endif ()
      add_custom_command (
	OUTPUT ${outfile}.h ${outfile}.cpp
	COMMAND ${_dumpcpp_env} ${DUMPCPP_Executable}
	ARGS ${AX_SERVER_options} -o "${outfile}" "${infile}"
	MAIN_DEPENDENCY ${infile} VERBATIM)
      list (APPEND ${outfiles} ${outfile}.cpp)
    endforeach()
    set(${outfiles} ${${outfiles}} PARENT_SCOPE)
  endfunction ()

endif (WIN32)